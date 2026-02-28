CC := gcc
CFLAGS := -Wall -Wextra -std=c11
STRICT_FLAGS := -Werror
TARGET := filesort
SRC := main.c
ROOT_DIR := $(CURDIR)
SAMPLES_DIR := $(ROOT_DIR)/samples

.PHONY: all build strict run run-samples clean

all: build

build: $(TARGET)

strict: CFLAGS += $(STRICT_FLAGS)
strict: clean build

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $<

run: build
	./$(TARGET)

run-samples: build
	./$(TARGET) $(SAMPLES_DIR) --dry-run

clean:
	rm -f $(TARGET)
