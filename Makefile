.DEFAULT_GOAL := help
ARDUINO_CLI ?= arduino-cli
FQBN ?= arduino:avr:uno
PORT ?= COM3
CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Wpedantic -O2
SKETCH := $(CURDIR)
BUILD_DIR := $(CURDIR)/build

.PHONY: help compile compile-synthetic upload upload-synthetic test pc-tools
help:
	@echo "Targets: compile, compile-synthetic, upload, upload-synthetic, test, pc-tools"

compile:
	$(ARDUINO_CLI) compile --fqbn $(FQBN) --build-path "$(BUILD_DIR)/uno" "$(SKETCH)"

compile-synthetic:
	$(ARDUINO_CLI) compile --fqbn $(FQBN) --build-path "$(BUILD_DIR)/synthetic" --build-property compiler.cpp.extra_flags=-DGPS_INPUT_SYNTHETIC=1 "$(SKETCH)"

upload:
	$(ARDUINO_CLI) upload --fqbn $(FQBN) --port $(PORT) --input-dir "$(BUILD_DIR)/uno" "$(SKETCH)"

upload-synthetic:
	$(ARDUINO_CLI) upload --fqbn $(FQBN) --port $(PORT) --input-dir "$(BUILD_DIR)/synthetic" "$(SKETCH)"

test:
	python -c "from pathlib import Path; Path('build').mkdir(exist_ok=True)"
	$(CC) $(CFLAGS) -I. gps.c scheduler.c tests/test_gps.c -o "$(BUILD_DIR)/test_gps"
	$(CC) $(CFLAGS) -I. filter.c geofence.c menu.c alert.c tests/test_geofence.c -o "$(BUILD_DIR)/test_geofence" -lm
	"$(BUILD_DIR)/test_gps"
	"$(BUILD_DIR)/test_geofence"

pc-tools:
	python -c "from pathlib import Path; Path('build').mkdir(exist_ok=True)"
	$(CC) $(CFLAGS) -I. -Ipc pc/pc_logger.c pc/log_row.c pc/log_stats.c pc/serial_port.c -o "$(BUILD_DIR)/pc_logger" -lm
	$(CC) $(CFLAGS) -I. -Ipc pc/plot_map.c pc/log_row.c geofence.c filter.c -o "$(BUILD_DIR)/plot_map" -lm
	$(CC) $(CFLAGS) -I. -Ipc pc/eval_crossing.c pc/log_row.c -o "$(BUILD_DIR)/eval_crossing"