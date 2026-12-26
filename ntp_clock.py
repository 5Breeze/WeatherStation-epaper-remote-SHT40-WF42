"""An application UTC clock synchronized by ntplib, without changing OS time."""
from datetime import datetime, timezone
import logging
import math
import threading
import time

import ntplib

DEFAULT_SERVERS = ('ntp.aliyun.com', 'ntp1.aliyun.com', 'ntp2.aliyun.com')


class TimeSyncError(RuntimeError):
    pass


class NtpClock:
    def __init__(self, servers=DEFAULT_SERVERS, sync_interval=3600, timeout=1.5,
                 max_holdover=21600, retry_interval=60, client=None,
                 monotonic=time.monotonic, wall_time=time.time, logger=None):
        if isinstance(servers, str):
            servers = servers.split(',')
        self.servers = tuple(str(host).strip() for host in servers if str(host).strip())
        if not self.servers or timeout <= 0 or sync_interval <= 0 or max_holdover < sync_interval:
            raise ValueError('Invalid NTP clock configuration')
        self.sync_interval = float(sync_interval)
        self.timeout = float(timeout)
        self.max_holdover = float(max_holdover)
        self.retry_interval = float(retry_interval)
        self.client = client or ntplib.NTPClient()
        self.monotonic = monotonic
        self.wall_time = wall_time
        self.logger = logger or logging.getLogger('weather.ntp')
        self._epoch = None
        self._anchor = None
        self._last_attempt = None
        self._server = None
        self._lock = threading.Lock()
        self._stop = threading.Event()
        self._thread = None

    def _available(self, now):
        return self._anchor is not None and 0 <= now - self._anchor <= self.max_holdover

    def synchronize(self, force=False):
        with self._lock:
            now = self.monotonic()
            if not force and self._available(now) and now - self._anchor < self.sync_interval:
                return False
            if not force and self._last_attempt is not None and now - self._last_attempt < self.retry_interval:
                if self._available(now):
                    return False
                raise TimeSyncError('NTP unavailable; waiting before retry. Check outbound UDP port 123.')
            self._last_attempt = now
            failures = []
            for host in self.servers:
                try:
                    sample = self.client.request(host, version=4, timeout=self.timeout)
                    epoch = float(sample.dest_time) + float(sample.offset)
                    delay = float(sample.delay)
                    if (not math.isfinite(epoch) or not math.isfinite(delay) or
                            not 1 <= sample.stratum <= 15 or not 0 <= sample.leap <= 2 or
                            not 0 <= delay <= 2.0):
                        raise ValueError('unsynchronized or excessively delayed NTP sample')
                    utc_text = datetime.fromtimestamp(epoch, timezone.utc).isoformat()
                    self._epoch = epoch
                    self._anchor = self.monotonic()
                    self._server = host
                    self.logger.info('[ntp] synced server=%s correction=%+.3fs utc=%s',
                                     host, epoch - self.wall_time(),
                                     utc_text)
                    return True
                except Exception as exc:
                    failures.append(host + ': ' + type(exc).__name__)
            message = 'NTP sync failed (' + '; '.join(failures) + '); check outbound UDP port 123.'
            self.logger.warning('[ntp] %s', message)
            if self._available(self.monotonic()):
                return False
            raise TimeSyncError(message)

    def peek(self):
        """Get a valid holdover time without starting a network operation."""
        with self._lock:
            now = self.monotonic()
            return self._epoch + now - self._anchor if self._available(now) else None

    def timestamp(self):
        self.synchronize()
        value = self.peek()
        if value is None:
            raise TimeSyncError('No valid NTP time; JWT was not issued.')
        return value

    def local_datetime(self):
        return datetime.fromtimestamp(self.timestamp())

    def status(self):
        value = self.peek()
        return {'synchronized': value is not None, 'server': self._server,
                'utc': datetime.fromtimestamp(value, timezone.utc).isoformat() if value is not None else None,
                'correction_seconds': round(value - self.wall_time(), 3) if value is not None else None}

    def start(self):
        if self._thread is not None and self._thread.is_alive():
            return
        self._stop.clear()
        def update():
            while not self._stop.wait(min(self.retry_interval, self.sync_interval)):
                try:
                    self.synchronize()
                except TimeSyncError:
                    pass
        self._thread = threading.Thread(target=update, name='weather-ntp', daemon=True)
        self._thread.start()

    def stop(self):
        self._stop.set()
        if self._thread is not None:
            self._thread.join(timeout=0.1)
