PYTHON ?= python3
ifeq ($(origin CC),default)
CC := $(shell command -v cc 2>/dev/null || command -v clang-18 2>/dev/null || command -v gcc 2>/dev/null || echo cc)
endif

.PHONY: test pytest ctest payload

test: pytest ctest

pytest:
	$(PYTHON) -m unittest discover -s tests -v

ctest: build/test_proc
	./build/test_proc

build/test_proc: tests/test_proc.c payload/proc_select.c payload/proc.h
	mkdir -p build
	$(CC) -Wall -Wextra -O2 -o $@ tests/test_proc.c payload/proc_select.c

payload:
	$(MAKE) -C payload
