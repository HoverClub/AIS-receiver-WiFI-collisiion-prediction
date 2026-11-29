VENV_DIR := .venv
PYTHON := $(VENV_DIR)/bin/python
PIO := $(VENV_DIR)/bin/pio
ENV ?= d1mini_debug
SMOKE_PORT ?= /dev/ttyUSB0

.PHONY: setup build test smoke-test clean

setup:
	python3 -m venv $(VENV_DIR)
	. $(VENV_DIR)/bin/activate && python -m pip install --upgrade pip && python -m pip install platformio

build:
	. $(VENV_DIR)/bin/activate && pio run -e $(ENV)

test: build

smoke-test:
	. $(VENV_DIR)/bin/activate && PORT=$(SMOKE_PORT) ./scripts/hardware_smoke_test.sh $(SMOKE_PORT)

clean:
	rm -rf .pio
