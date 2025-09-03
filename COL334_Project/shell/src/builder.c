#include "builder.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

// Helper to tokenize the input line.
static int tokenize_line(const char *line, char* tokens[], int max_tokens) {
    int count = 0;
    char* line_copy = strdup(line);
    char *p = line_copy;

    while (*p && count < max_tokens - 1) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;

        const char *tokenstart = p;
        int len = 0;

        if (strncmp(p, ">>", 2) == 0 || strncmp(p, "&&", 2) == 0) {
            len = 2; p += 2;
        } else if (strchr("|&;<>", *p)) {
            len = 1; p += 1;
        } else {
            while (*p && !isspace((unsigned char)*p) && !strchr("|&;<>", *p)) p++;
            len = p - tokenstart;
        }
        
        tokens[count] = malloc(len + 1);
        if (!tokens[count]) break;
        strncpy(tokens[count], tokenstart, len);
        tokens[count][len] = '\0';
        count++;
    }
    tokens[count] = NULL;
    free(line_copy);
    return count;
}

CommandLine* build_command_line(const char *line) {
    if (!line) return NULL;

    CommandLine *cmd_line = malloc(sizeof(CommandLine));
    cmd_line->num_commands = 0;
    cmd_line->commands = NULL;

    char *tokens[256];
    int token_count = tokenize_line(line, tokens, 256);

    // Stop parsing at the first sequential or background operator for now.
    for (int i = 0; i < token_count; i++) {
        if (strcmp(tokens[i], ";") == 0 || strcmp(tokens[i], "&") == 0) {
            token_count = i;
            break;
        }
    }

    if (token_count > 0) {
        // Start with one command.
        cmd_line->num_commands = 1;
        cmd_line->commands = malloc(sizeof(Command*));
        cmd_line->commands[0] = calloc(1, sizeof(Command));
        cmd_line->commands[0]->argv = malloc(256 * sizeof(char*));
    }

    Command *current_cmd = cmd_line->commands[0];

    for (int i = 0; i < token_count; i++) {
        if (strcmp(tokens[i], "|") == 0) {
            // Null-terminate the current command's args.
            current_cmd->argv[current_cmd->argc] = NULL;
            
            // Create a new command for the pipeline.
            cmd_line->num_commands++;
            cmd_line->commands = realloc(cmd_line->commands, cmd_line->num_commands * sizeof(Command*));
            current_cmd = calloc(1, sizeof(Command));
            current_cmd->argv = malloc(256 * sizeof(char*));
            cmd_line->commands[cmd_line->num_commands - 1] = current_cmd;
            continue;
        }

        // Handle redirections as before.
        if (strcmp(tokens[i], "<") == 0) {
            i++; if (i < token_count) { free(current_cmd->inputFile); current_cmd->inputFile = strdup(tokens[i]); }
        } else if (strcmp(tokens[i], ">") == 0) {
            i++; if (i < token_count) { free(current_cmd->outputFile); current_cmd->outputFile = strdup(tokens[i]); current_cmd->append = false; }
        } else if (strcmp(tokens[i], ">>") == 0) {
            i++; if (i < token_count) { free(current_cmd->outputFile); current_cmd->outputFile = strdup(tokens[i]); current_cmd->append = true; }
        } else {
            // Add token to current command's argument list.
            current_cmd->argv[current_cmd->argc++] = strdup(tokens[i]);
        }
    }
    
    // Null-terminate the last command's args.
    if (cmd_line->num_commands > 0) {
        current_cmd->argv[current_cmd->argc] = NULL;
    }

    for (int i = 0; i < token_count; i++) {
        free(tokens[i]);
    }
    
    return cmd_line;
}