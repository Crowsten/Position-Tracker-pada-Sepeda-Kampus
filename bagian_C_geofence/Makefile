CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -Itracker
FQBN    = arduino:avr:uno
PORT   ?= /dev/ttyUSB0
CORE    = tracker/geofence.c tracker/menu.c tracker/alert.c
HEADERS = $(wildcard tracker/*.h pc/*.h)

.PHONY: all test firmware upload clean
all: build/plot_map build/eval_crossing test

build:
	mkdir -p build

build/plot_map: pc/plot_map.c tracker/geofence.c $(HEADERS) | build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ -lm

build/eval_crossing: pc/eval_crossing.c $(HEADERS) | build
	$(CC) $(CFLAGS) $< -o $@

build/test_geofence: test/test_geofence.c $(CORE) $(HEADERS) | build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ -lm

test: build/test_geofence
	./build/test_geofence

# Requires arduino-cli with the arduino:avr core
firmware:
	arduino-cli compile --fqbn $(FQBN) tracker

upload: firmware
	arduino-cli upload -p $(PORT) --fqbn $(FQBN) tracker

clean:
	rm -rf build
