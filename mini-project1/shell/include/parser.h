// LLM GENERATED CODE BEGINS

#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

// Represents a single command, e.g., "cat file.txt"
typedef struct {
    char **argv;
    int argc;
    char **inputFiles;
    int numInputFiles;
    char **outputFiles;
    int numOutputFiles;
    bool *append; // true if '>>', false if '>'
} Command;

// Represents a full command line
typedef struct {
    Command **commands;
    int num_commands;
    bool background; // Flag to indicate background execution
} CommandLine;

// Your original syntax checking function from parser.c
bool parse_input(const char *input);

// Function to free the structure that the builder creates
void free_command_line(CommandLine *cmd_line);

#endif

// LLM GENERATED CODE ENDS
