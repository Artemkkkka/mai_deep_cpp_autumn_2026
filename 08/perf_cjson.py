import json
import random
import string
import time

import ujson

import cjson

DOCS_COUNT = 5000
KEYS_COUNT = 200


def random_string():
    return "".join(random.choices(string.ascii_letters + " ", k=20))


def random_value():
    return random.choice([random_string(), random.randint(-10**9, 10**9), random.random()])


def measure(func, data):
    start = time.perf_counter()
    for item in data:
        func(item)
    return (time.perf_counter() - start) * 1000


def main():
    random.seed(42)
    docs = [
        {f"key_{i}": random_value() for i in range(KEYS_COUNT)}
        for _ in range(DOCS_COUNT)
    ]
    strings = [json.dumps(doc) for doc in docs]

    assert all(cjson.loads(text) == doc for text, doc in zip(strings, docs))
    assert all(json.loads(cjson.dumps(doc)) == doc for doc in docs)

    for module in (json, ujson, cjson):
        print(f"{module.__name__:6} loads: {measure(module.loads, strings):8.1f} ms")
        print(f"{module.__name__:6} dumps: {measure(module.dumps, docs):8.1f} ms")


if __name__ == "__main__":
    main()
