CC = cc
CPPFLAGS = -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -D_DEFAULT_SOURCE -Iinclude
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g
LDFLAGS =
LDLIBS =

SOURCES := $(wildcard src/*.c)
BUILD_DIR ?= build
BIN_DIR ?= bin
OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
TARGET := $(BIN_DIR)/c-shell

.PHONY: all run test sanitize clean
all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BIN_DIR)
	$(CC) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BIN_DIR) $(BUILD_DIR):
	mkdir -p $@

run: all
	./$(TARGET)

test: all
	python3 tests/smoke.py ./$(TARGET)
	python3 tests/interactive.py ./$(TARGET)

sanitize:
	$(MAKE) BUILD_DIR=build/sanitize BIN_DIR=bin/sanitize CFLAGS='$(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='$(LDFLAGS) -fsanitize=address,undefined' test

clean:
	$(RM) -r build bin

-include $(OBJECTS:.o=.d)
