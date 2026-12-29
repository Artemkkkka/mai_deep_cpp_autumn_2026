import json
import unittest

import ujson

import cjson


class TestCjson(unittest.TestCase):
    def test_example(self):
        json_str = '{"hello": 10, "world": "value"}'
        cjson_doc = cjson.loads(json_str)
        self.assertEqual(cjson_doc, json.loads(json_str))
        self.assertEqual(cjson_doc, ujson.loads(json_str))
        self.assertEqual(cjson.dumps(cjson_doc), json_str)

    def test_numbers(self):
        json_str = '{"a": -5, "b": 3.14, "c": 1e-05, "d": 123456789012345678901234567890}'
        self.assertEqual(cjson.loads(json_str), json.loads(json_str))
        self.assertEqual(cjson.dumps(json.loads(json_str)), json_str)

    def test_strings(self):
        doc = {"ключ": 'кавычка " слеш \\ перенос \n', "emoji": "🎄", "": "\x01"}
        self.assertEqual(cjson.loads(json.dumps(doc)), doc)
        self.assertEqual(json.loads(cjson.dumps(doc)), doc)

    def test_empty(self):
        self.assertEqual(cjson.loads(" { } "), {})
        self.assertEqual(cjson.dumps({}), "{}")

    def test_loads_errors(self):
        for text in ["", "[]", "{", '{"a"}', '{"a": }', '{a: 1}', '{"a": 01}',
                     '{"a": 1,}', '{"a": "b}', '{"a": 1} x']:
            with self.subTest(text=text), self.assertRaises(ValueError):
                cjson.loads(text)
        with self.assertRaises(TypeError):
            cjson.loads(1)
        with self.assertRaisesRegex(ValueError, "Ожидалось ':'"):
            cjson.loads('{"a"}')

    def test_dumps_errors(self):
        for doc in [[], {1: 2}, {"a": None}, {"a": True}, {"a": []}]:
            with self.subTest(doc=doc), self.assertRaisesRegex(TypeError, "тип|Ключ|dict"):
                cjson.dumps(doc)
        with self.assertRaises(ValueError):
            cjson.dumps({"a": float("nan")})


if __name__ == "__main__":
    unittest.main()
