###LLM GENERATED CODE BEGINS
# Compiler and flags
CC = gcc
CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Werror -Wno-unused-parameter -fno-asm

# Libraries to link for OpenSSL (MD5)
LDLIBS = -lcrypto

# Target executables
TARGETS = client server

# Default rule: build all targets
all: $(TARGETS)

# Rule to build the client
client: client.c sham.h
	$(CC) $(CFLAGS) client.c -o client $(LDLIBS)

# Rule to build the server
server: server.c sham.h
	$(CC) $(CFLAGS) server.c -o server $(LDLIBS)

# Rule to clean up build artifacts and log files
clean:
	rm -f $(TARGETS) client_log.txt server_log.txt *.o

.PHONY: all clean

#### LLM GENERATED CODE ENDS