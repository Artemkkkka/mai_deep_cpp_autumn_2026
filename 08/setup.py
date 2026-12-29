from setuptools import Extension, setup

setup(
    name="cjson",
    version="1.0",
    ext_modules=[
        Extension(
            "cjson",
            sources=["cjson.cpp"],
            extra_compile_args=["-std=c++20", "-Wall", "-Wextra"],
        )
    ],
)
