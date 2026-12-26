import ast
from pathlib import Path
from types import SimpleNamespace
import unittest

from ntp_clock import NtpClock, TimeSyncError

EPOCH = 1800000000.0


def sample(**changes):
    values = dict(dest_time=EPOCH + 346.18, offset=-346.18, delay=0.04, leap=0, stratum=2)
    values.update(changes)
    return SimpleNamespace(**values)


class Client:
    def __init__(self, responses):
        self.responses = list(responses)
        self.calls = []

    def request(self, host, **kwargs):
        self.calls.append(host)
        result = self.responses.pop(0) if self.responses else TimeoutError()
        if isinstance(result, Exception):
            raise result
        return result


class ClockTests(unittest.TestCase):
    def make_clock(self, responses, **kwargs):
        self.mono = 0.0
        self.wall = EPOCH + 346.18
        self.client = Client(responses)
        return NtpClock(servers=('one', 'two'), client=self.client,
                        monotonic=lambda: self.mono, wall_time=lambda: self.wall, **kwargs)

    def test_fast_system_clock_is_corrected(self):
        clock = self.make_clock([sample()])
        self.assertAlmostEqual(clock.timestamp(), EPOCH)
        self.assertAlmostEqual(clock.status()['correction_seconds'], -346.18)

    def test_system_clock_jump_does_not_change_running_application_clock(self):
        clock = self.make_clock([sample()])
        clock.timestamp()
        self.wall += 90000
        self.mono += 100
        self.assertAlmostEqual(clock.timestamp(), EPOCH + 100)
        self.assertEqual(len(self.client.calls), 1)

    def test_server_fallback_and_invalid_sample_rejection(self):
        clock = self.make_clock([sample(leap=3), sample()])
        self.assertAlmostEqual(clock.timestamp(), EPOCH)
        self.assertEqual(self.client.calls, ['one', 'two'])

    def test_timed_resynchronization(self):
        clock = self.make_clock([sample(), sample(dest_time=EPOCH + 357.18)],
                                sync_interval=10, retry_interval=1)
        clock.timestamp()
        self.mono = 11
        self.assertAlmostEqual(clock.timestamp(), EPOCH + 11)
        self.assertEqual(len(self.client.calls), 2)

    def test_initial_failure_never_returns_unsynchronized_system_time(self):
        clock = self.make_clock([TimeoutError(), TimeoutError()])
        with self.assertRaises(TimeSyncError):
            clock.timestamp()
        self.assertIsNone(clock.peek())
        with self.assertRaises(TimeSyncError):
            clock.timestamp()
        self.assertEqual(len(self.client.calls), 2)

    def test_holdover_expires_when_ntp_stays_unavailable(self):
        clock = self.make_clock([sample()], sync_interval=10, max_holdover=20, retry_interval=1)
        clock.timestamp()
        self.mono = 11
        self.assertAlmostEqual(clock.timestamp(), EPOCH + 11)
        self.mono = 21
        with self.assertRaises(TimeSyncError):
            clock.timestamp()

    def test_jwt_uses_ntp_clock_and_fails_if_time_is_unavailable(self):
        source = Path(__file__).resolve().parents[1] / 'server.py'
        nodes = [node for node in ast.parse(source.read_text(encoding='utf-8')).body
                 if isinstance(node, (ast.FunctionDef, ast.ClassDef)) and
                 node.name in ('try_generate_jwt', 'WeatherServiceError')]
        captured = {}
        def encode(payload, key, **kwargs):
            captured.update(payload)
            return 'test-token'
        clock = self.make_clock([sample()])
        scope = {'CLOCK': clock, 'TimeSyncError': TimeSyncError, 'ISS': 'test-issuer',
                 'API_HOST': 'example.invalid', 'jwt': SimpleNamespace(encode=encode)}
        exec(compile(ast.Module(body=nodes, type_ignores=[]), 'server.py', 'exec'), scope)
        self.assertEqual(scope['try_generate_jwt']('key', 'kid', 'sub'), 'test-token')
        self.assertEqual(captured['iat'], int(EPOCH) - 30)
        self.assertEqual(captured['exp'], int(EPOCH) + 3000)
        scope['CLOCK'] = self.make_clock([TimeoutError(), TimeoutError()])
        with self.assertRaises(scope['WeatherServiceError']):
            scope['try_generate_jwt']('key', 'kid', 'sub')


if __name__ == '__main__':
    unittest.main()
