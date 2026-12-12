# Build, flash and watch the ESP32 drawing gadget.
#   make help                  list commands
#   make flash                 build + upload the default app
#   make flash APP=calibration same, for another app in apps/

APP   ?= hardware_check
PORT  ?= $(firstword $(wildcard /dev/cu.usbserial-* /dev/cu.SLAB_USBtoUART* /dev/cu.wchusbserial* /dev/ttyUSB*))
BAUD  ?= 115200
SECS  ?= 8

FQBN      := esp32:esp32:esp32
CLI       := arduino-cli
BUILD_DIR := build/$(APP)
SKETCH    := apps/$(APP)
APPS      := $(notdir $(wildcard apps/*))

# Pinned versions, installed by `make setup`.
CORE := esp32:esp32@3.3.12
LIBS := "Adafruit ILI9341@1.7.0" "Adafruit GFX Library@1.13.0" "XPT2046_Touchscreen@1.4"

.DEFAULT_GOAL := help
.PHONY: help setup build flash monitor run log screenshot apps ports ide clean check-app check-port

help: ## Show this help
	@awk 'BEGIN {FS = ":.*## "} /^[a-z-]+:.*## / {printf "  make %-11s %s\n", $$1, $$2}' $(MAKEFILE_LIST)
	@echo
	@echo "  Options:  APP=<name> (default: $(APP))   PORT=<device>   SECS=<n> for log"
	@echo "  Apps:     $(APPS)"

setup: ## Install the ESP32 toolchain and libraries (once per computer)
	$(CLI) core update-index
	$(CLI) core install $(CORE)
	$(CLI) lib install $(LIBS)

build: check-app ## Compile the app
	$(CLI) compile --fqbn $(FQBN) --libraries lib --build-path $(BUILD_DIR) --warnings default $(SKETCH)
	@python3 tools/ide_config.py $(BUILD_DIR)

flash: build check-port ## Compile, then upload to the board
	$(CLI) upload --fqbn $(FQBN) --port $(PORT) --input-dir $(BUILD_DIR) $(SKETCH)

monitor: check-port ## Live serial output (Ctrl-C to quit)
	$(CLI) monitor --port $(PORT) --config baudrate=$(BAUD)

run: flash monitor ## Flash, then open the monitor

log: check-port ## Restart the board and print SECS seconds of output (script-friendly)
	@python3 tools/serial_log.py $(PORT) --baud $(BAUD) --seconds $(SECS)

screenshot: check-port ## Save what the app is drawing to build/screenshot.png (apps that support it)
	@python3 tools/screenshot.py $(PORT) --baud $(BAUD)

apps: ## List the apps
	@for app in $(APPS); do echo "  $$app"; done

ports: ## List serial ports
	$(CLI) board list

ide: build ## Refresh editor autocomplete (also done by every build)

clean: ## Delete build output
	rm -rf build

check-app:
	@test -f $(SKETCH)/$(APP).ino || { echo "Unknown app '$(APP)'. Available: $(APPS)"; exit 1; }

check-port:
	@test -n "$(PORT)" || { echo "No board found. Plug it in with a data cable, or pass PORT=/dev/..."; exit 1; }
