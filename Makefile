# Optional wrapper. The Python builder is also usable without GNU Make.
PYTHON ?= python3
.PHONY: all clean test
all:
	$(PYTHON) tools/build.py
clean:
	$(PYTHON) tools/build.py --clean
test:
	$(PYTHON) -m unittest discover -s tests -v
