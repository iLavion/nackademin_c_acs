CC      ?= gcc
CFLAGS  ?= -std=c23 -Wall -Wextra -Werror -DNDEBUG -Iinclude
LDFLAGS ?=
LDLIBS  ?= -luuid -lcjson

BUILD_DIR := build/make
SRCS      := $(wildcard src/*.c) $(wildcard src/core/*.c) $(wildcard src/acs/*.c) src/platform/posix.c
OBJS      := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))
TARGET    := $(BUILD_DIR)/nackademin_c_acs

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all run clean
