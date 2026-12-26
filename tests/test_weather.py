"""Run with: python -m unittest discover -s tests -v. No API calls or keys."""
import ast
import math
from datetime import datetime
from operator import itemgetter
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


def load_weather_functions():
    # Load the real functions without executing server configuration/private keys.
    tree = ast.parse((ROOT / 'server.py').read_text(encoding='utf-8'))
    nodes = [n for n in tree.body if isinstance(n, (ast.FunctionDef, ast.ClassDef)) and
             n.name in {'get_weather_index', 'build_weather_json', 'normalize_coordinates', 'WeatherServiceError'}]
    scope = {'datetime': datetime, 'itemgetter': itemgetter, 'math': math,
             'API_HOST': 'example.invalid', 'weather_now': datetime.now}
    exec(compile(ast.Module(body=nodes, type_ignores=[]), 'server.py', 'exec'), scope)
    return scope


class WeatherRegressionTests(unittest.TestCase):
    def test_snow_and_mixed_precipitation(self):
        classify = load_weather_functions()['get_weather_index']
        for text in ['小雪', '中雪', '大雪', '暴雪', '阵雪', '雨夹雪', '多云转雪', '晴转雪']:
            with self.subTest(text=text):
                self.assertEqual(classify(text), '36')

    def test_other_weather(self):
        classify = load_weather_functions()['get_weather_index']
        for text, expected in [('晴', '0'), ('多云', '2'), ('阴', '4'),
                               ('小雨', '25'), ('雾', '42'), (None, '')]:
            with self.subTest(text=text):
                self.assertEqual(classify(text), expected)

    def test_current_and_seven_day_forecast(self):
        scope = load_weather_functions()
        today = datetime.now().strftime('%Y-%m-%d')
        def fake_get(url, **kwargs):
            if url.endswith('/now'):
                data = {'code': '200', 'now': {'text': '雨夹雪', 'temp': '-2'}}
            elif url.endswith('/7d'):
                data = {'code': '200', 'daily': [{'fxDate': today, 'textDay': '小雪',
                                   'textNight': '雨夹雪', 'tempMin': '-5',
                                   'tempMax': '0'} for _ in range(7)]}
            else:
                data = {}
            return {'data': data}
        scope.update(safe_get=fake_get, try_generate_jwt=lambda *args: 'test-token',
                     PRIVATE_KEY='', KID='', SUB='', get_lunar_date=lambda: '测试农历',
                     get_gaode_regeo_from_coord=lambda _: '测试城市')
        result = scope['build_weather_json']('116.31,39.95')
        self.assertEqual(result['now']['cond_index'], '36')
        for key in ['code_d_index', 'code_n_index']:
            self.assertEqual(result['daily'][key].split(','), ['36'] * 7)

    def test_qingdao_coordinates_and_chinese_comma(self):
        normalize = load_weather_functions()['normalize_coordinates']
        for text in ['120.2889,36.3357', '120.2889，36.3357']:
            with self.subTest(text=text):
                self.assertEqual(normalize(text), '120.29,36.34')

    def test_only_unambiguous_reversal_is_corrected(self):
        normalize = load_weather_functions()['normalize_coordinates']
        self.assertEqual(normalize('37.859,112.522'), '112.52,37.86')
        self.assertEqual(normalize('45,30'), '45.00,30.00')

    def test_invalid_coordinates_are_rejected(self):
        normalize = load_weather_functions()['normalize_coordinates']
        for text in ['nan,36', '120,inf', '200,95', '青岛', '1,2,3']:
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    normalize(text)

    def test_auth_failure_is_not_presented_as_mock_weather(self):
        scope = load_weather_functions()
        scope.update(safe_get=lambda *args, **kw: {'status_code': 401, 'error': 'Unauthorized'},
                     try_generate_jwt=lambda *args: 'test-token', PRIVATE_KEY='', KID='', SUB='')
        with self.assertRaisesRegex(scope['WeatherServiceError'], '401'):
            scope['build_weather_json']('120.2889,36.3357')


if __name__ == '__main__':
    unittest.main()
