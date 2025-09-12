## LLM GENERATED CODE BEGINS
# Compiler and flags
CC = gcc
CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Werror -Wno-unused-parameter -fno-asm
INCLUDES = -Iinclude

# Source files and object files
SRCS = $(wildcard src/*.c)
OBJS = $(SRCS:.c=.o)

# Target executable
TARGET = shell.out

# Default rule: build the executable
all: $(TARGET)

# Rule to link the object files into the final executable
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

# Rule to compile .c source files into .o object files
# The dependency on prompt.h ensures files are recompiled if the header changes.
src/%.o: src/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Rule to clean up build artifacts
clean:
	rm -f src/*.o $(TARGET)

.PHONY: all clean

## LLM GENERATED CODE ENDS