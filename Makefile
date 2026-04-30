# Variables
CC = gcc
CFLAGS = -Wall -O3 $(shell pkg-config --cflags jack sdl2)
LIBS = $(shell pkg-config --libs jack sdl2)

# Directory Names
SRC_DIR = src
BUILD_DIR = build

# Files
TARGET = $(BUILD_DIR)/guitar_fx
SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/dsp.c \
       $(SRC_DIR)/dsp.h

# This converts "main.c" into "build/main.o"
OBJS = $(SRCS:%.c=$(BUILD_DIR)/%.o)

# Default target
all: $(TARGET)

# Rule to link the final executable
$(TARGET): $(OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(OBJS) -o $(TARGET) $(LIBS)

# Rule to compile source files into object files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build artifacts
clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
