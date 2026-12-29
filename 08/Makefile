PYTHON=python

all: install

install:
	$(PYTHON) setup.py install

test: install
	$(PYTHON) test_cjson.py

perf: install
	$(PYTHON) perf_cjson.py

clean:
	rm -rf build dist *.egg-info
