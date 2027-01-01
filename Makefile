CMAKE ?= cmake
BUILD_DIR ?= build
BUILD_TYPE ?= Debug
TARGET ?= QtFFmpegPlayer

.PHONY: all configure build run clean rebuild test help

all: build

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

build: configure
	$(CMAKE) --build $(BUILD_DIR) --parallel

run:
	$(BUILD_DIR)/bin/$(TARGET)

stream:
	python3 streamer/command.py

test: build
	cd $(BUILD_DIR) && ctest --output-on-failure

clean:
	$(CMAKE) -E remove_directory $(BUILD_DIR)

rebuild: clean build

help:
	@printf '%s\n' \
		"Usage:" \
		"  make              Configure and build the project" \
		"  make configure    Configure CMake build files" \
		"  make build        Build $(TARGET)" \
		"  make run          Build and run $(TARGET)" \
		"  make test         Run CTest tests" \
		"  make clean        Remove the build directory" \
		"  make rebuild      Clean and rebuild" \
		"" \
		"Options:" \
		"  make BUILD_TYPE=Release" \
		"  make BUILD_DIR=build-release"
