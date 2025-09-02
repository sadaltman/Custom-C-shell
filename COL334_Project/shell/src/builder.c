#include "builder.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

CommandLine* build_command_line(const char *line) {
    char *line_copy = strdup(line);
    char *argv[256];
    int argc = 0;

    char *token = strtok(line_copy, " \t\n\r");
    while (token != NULL) {
        argv[argc++] = strdup(token);
        token = strtok(NULL, " \t\n\r");
    }
    free(line_copy);

    if (argc == 0) return NULL;

    CommandLine *cmd_line = malloc(sizeof(CommandLine));
    cmd_line->num_commands = 1;
    cmd_line->commands = malloc(sizeof(Command*));

    Command *command = malloc(sizeof(Command));
    command->argc = argc;
    command->argv = malloc((argc + 1) * sizeof(char*));
    for (int i = 0; i < argc; i++) {
        command->argv[i] = argv[i];
    }
    command->argv[argc] = NULL;
    command->inputFile = NULL;
    command->outputFile = NULL;
    command->append = false;
    
    cmd_line->commands[0] = command;
    return cmd_line;
}