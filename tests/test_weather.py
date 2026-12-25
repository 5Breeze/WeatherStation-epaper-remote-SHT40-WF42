"""Run with: python -m unittest discover -s tests -v. No API calls or keys."""
import ast
from datetime import datetime
from operator import itemgetter
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


def load_weather_functions():
    # Load the real functions without executing server configuration/private keys.
    tree = ast.parse((ROOT / 'server.py').read_text(encoding='utf-8'))
    nodes = [n for n in tree.body if isinstance(n, ast.FunctionDef) and
             n.name in {'get_weather_index', 'build_weather_json'}]
    scope = {'datetime': datetime, 'itemgetter': itemgetter}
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
                data = {'now': {'text': '雨夹雪', 'temp': '-2'}}
            elif url.endswith('/7d'):
                data = {'daily': [{'fxDate': today, 'textDay': '小雪',
                                   'textNight': '雨夹雪', 'tempMin': '-5',
                                   'tempMax': '0'} for _ in range(7)]}
            else:
                data = {}
            return {'data': data}
        scope.update(safe_get=fake_get, try_generate_jwt=lambda *args: None,
                     PRIVATE_KEY='', KID='', SUB='', get_lunar_date=lambda: '测试农历',
                     get_gaode_regeo_from_coord=lambda _: '测试城市')
        result = scope['build_weather_json']('116.31,39.95')
        self.assertEqual(result['now']['cond_index'], '36')
        for key in ['code_d_index', 'code_n_index']:
            self.assertEqual(result['daily'][key].split(','), ['36'] * 7)


if __name__ == '__main__':
    unittest.main()
