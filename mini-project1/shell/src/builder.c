// LLM GENERATED CODE BEGINS

#include "builder.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

// This function has been rewritten to be quote-aware.
static int tokenize_line(const char *line, char* tokens[], int max_tokens) {
    int count = 0;
    char* line_copy = strdup(line);
    char *p = line_copy;

    while (*p && count < max_tokens - 1) {
        while (*p && isspace((unsigned char)*p)) p++; // Skip leading whitespace
        if (!*p) break;

        char *token_start = p;
        char quote_char = 0;

        if (*p == '\'' || *p == '\"') {
            quote_char = *p;
            token_start++; // Start token after the quote
            p++;
            while (*p && *p != quote_char) {
                p++;
            }
            if (*p == quote_char) {
                *p = '\0'; // Terminate the token string at the closing quote
                p++; // Move past the closing quote
            }
        } else {
            // Unquoted token logic
            if (strncmp(p, ">>", 2) == 0 || strncmp(p, "&&", 2) == 0) {
                 p += 2;
            } else if (strchr("|&;<>", *p)) {
                 p += 1;
            } else {
                while (*p && !isspace((unsigned char)*p) && !strchr("|&;<>", *p)) {
                    p++;
                }
            }
            if (isspace((unsigned char)*p)) {
                *p = '\0';
                p++;
            } else if (strchr("|&;<>", *p)) {
                 // don't increment p, let the next loop handle the special char
                 *p = '\0';
            }
        }

        tokens[count] = strdup(token_start);
        count++;
    }
    tokens[count] = NULL;
    free(line_copy);
    return count;
}


CommandLine* build_command_line(const char *line) {
    if (!line) return NULL;

    CommandLine *cmd_line = calloc(1, sizeof(CommandLine));
    if (!cmd_line) return NULL;

    char *tokens[256];
    int token_count = tokenize_line(line, tokens, 256);

    if (token_count > 0) {
        cmd_line->num_commands = 1;
        cmd_line->commands = malloc(sizeof(Command*));
        cmd_line->commands[0] = calloc(1, sizeof(Command));
        cmd_line->commands[0]->argv = malloc(256 * sizeof(char*));
    } else {
        free(cmd_line);
        for (int i = 0; i < token_count; i++) free(tokens[i]);
        return NULL;
    }

    Command *current_cmd = cmd_line->commands[0];

    for (int i = 0; i < token_count; i++) {
        if (strcmp(tokens[i], "|") == 0) {
            current_cmd->argv[current_cmd->argc] = NULL;
            
            cmd_line->num_commands++;
            cmd_line->commands = realloc(cmd_line->commands, cmd_line->num_commands * sizeof(Command*));
            current_cmd = calloc(1, sizeof(Command));
            current_cmd->argv = malloc(256 * sizeof(char*));
            cmd_line->commands[cmd_line->num_commands - 1] = current_cmd;
            continue;
        }

        if (strcmp(tokens[i], "<") == 0) {
            i++; if (i < token_count) {
                current_cmd->numInputFiles++;
                current_cmd->inputFiles = realloc(current_cmd->inputFiles, current_cmd->numInputFiles * sizeof(char*));
                current_cmd->inputFiles[current_cmd->numInputFiles - 1] = strdup(tokens[i]);
            }
        } else if (strcmp(tokens[i], ">") == 0) {
            i++; if (i < token_count) {
                current_cmd->numOutputFiles++;
                current_cmd->outputFiles = realloc(current_cmd->outputFiles, current_cmd->numOutputFiles * sizeof(char*));
                current_cmd->append = realloc(current_cmd->append, current_cmd->numOutputFiles * sizeof(bool));
                current_cmd->outputFiles[current_cmd->numOutputFiles - 1] = strdup(tokens[i]);
                current_cmd->append[current_cmd->numOutputFiles - 1] = false;
            }
        } else if (strcmp(tokens[i], ">>") == 0) {
            i++; if (i < token_count) {
                current_cmd->numOutputFiles++;
                current_cmd->outputFiles = realloc(current_cmd->outputFiles, current_cmd->numOutputFiles * sizeof(char*));
                current_cmd->append = realloc(current_cmd->append, current_cmd->numOutputFiles * sizeof(bool));
                current_cmd->outputFiles[current_cmd->numOutputFiles - 1] = strdup(tokens[i]);
                current_cmd->append[current_cmd->numOutputFiles - 1] = true;
            }
        } else {
            current_cmd->argv[current_cmd->argc++] = strdup(tokens[i]);
        }
    }
    
    if (cmd_line->num_commands > 0) {
        current_cmd->argv[current_cmd->argc] = NULL;
    }

    for (int i = 0; i < token_count; i++) {
        free(tokens[i]);
    }
    
    return cmd_line;
}

// LLM GENERATED CODE ENDS