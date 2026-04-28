# Variables
CC = gcc
CFLAGS = -Wall -O3 $(shell pkg-config --cflags jack sdl2)
LIBS = $(shell pkg-config --libs jack sdl2)
TARGET = guitar_fx
SRC = main.c

# Default target
all: $(TARGET)

# Link the executable
$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

# Clean up build artifacts
clean:
	rm -f $(TARGET)

# Phony targets (not actual files)
.PHONY: all clean
