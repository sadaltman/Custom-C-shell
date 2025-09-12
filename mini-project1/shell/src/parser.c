// LLM GENERATED CODE BEGINS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h> 
#include <parser.h>

static char **tokens = NULL;
static int current_token = 0;
//ai
static bool parse_shell_cmd();
static bool parse_cmd_group();
static bool parse_atomic();
static bool parse_redirection();
//ai
static bool is_special(const char *s) {
    if (!s) return false;
    return strcmp(s, "|") == 0 || strcmp(s, "&") == 0 || strcmp(s, "&&") == 0 ||
           strcmp(s, ";") == 0 || strcmp(s, "<") == 0 || strcmp(s, ">") == 0 ||
           strcmp(s, ">>") == 0;
}

static bool is_separator(const char *s) {
    if (!s) return false;
    return strcmp(s, "&") == 0 || strcmp(s, "&&") == 0 || strcmp(s, ";") == 0;
}

static bool is_redirection(const char *s) {
    if (!s) return false;
    return strcmp(s, "<") == 0 || strcmp(s, ">") == 0 || strcmp(s, ">>") == 0;
}

static const char* peek() {
    if (tokens == NULL || tokens[current_token] == NULL) {
        return NULL;
    }
    return tokens[current_token];
}

static void consume() {
    if (peek() != NULL) current_token++;
}

static void free_tokens() {
    if (tokens == NULL) return;
    for (int i = 0; tokens[i] != NULL; i++) {
        free(tokens[i]);
    }
    free(tokens);
    tokens = NULL;
}

static bool tokenize(const char *input) {
    int capacity = 16; //temp placeholder
    tokens = malloc(capacity * sizeof(char *));
    if (!tokens) return false;

    int count = 0;
    const char *p = input;

    while (*p) {
        while (*p && isspace((unsigned char)*p)) {
            p++;
        }
        if (!*p) break;

        const char *tokenstart = p;
        int len = 0;
        if (strncmp(p, "&&", 2) == 0) {
            len = 2;
            p += 2;
        } else if (strncmp(p, ">>", 2) == 0) {
            len = 2;
            p += 2;
        } else if (strchr("|&;<>", *p)) {
            len = 1;
            p += 1;
        } else {
            while (*p && !isspace((unsigned char)*p) && !strchr("|&;<>", *p)) {
                p++;
            }
            len = p - tokenstart;
        }
        
        if (count >= capacity - 1) {
            capacity *= 2;
            char **new_tokens = realloc(tokens, capacity * sizeof(char *));
            if (!new_tokens) { free_tokens(); return false; }
            tokens = new_tokens;
        }

        tokens[count] = malloc(len + 1);
        if (!tokens[count]) { free_tokens(); return false; }
        strncpy(tokens[count], tokenstart, len);
        tokens[count][len] = '\0';
        count++;
    }
    tokens[count] = NULL; 
    return true;
}

static bool parse_shell_cmd() {
    if (!parse_cmd_group()) return false;

    while (peek() != NULL && is_separator(peek())) {
        const char* sep = peek();
        consume(); 
        
            //trailing & fix
        if (strcmp(sep, "&") == 0 && peek() == NULL) {
            break; 
        }

        if (peek() == NULL || is_special(peek())) {
            // Error: separator not followed by a command
            return false;
        }

        if (!parse_cmd_group()) {
            return false;
        }
    }

    return true;
}

// Grammar Rule: cmd_group -> atomic (| atomic)*
static bool parse_cmd_group() {
    if (!parse_atomic()) return false;

    while (peek() != NULL && strcmp(peek(), "|") == 0) {
        consume(); 
        if (!parse_atomic()) return false;
    }
    return true;
}

static bool parse_atomic() {

    if (peek() == NULL || is_special(peek())) {
        return false;
    }
    consume(); 

    while (peek() != NULL && !is_separator(peek()) && strcmp(peek(), "|") != 0) {
        if (is_redirection(peek())) {
            if (!parse_redirection()) return false;
        } else if (!is_special(peek())) {
            consume(); 
        } else {
            return false;
        }
    }
    return true;
}

static bool parse_redirection() {
    consume(); 
    if (peek() == NULL || is_special(peek())) {
        return false;
    }
    consume(); 
    return true;
}

bool parse_input(const char *input) {
    if (input == NULL) return false;
    
    if (!tokenize(input)) {
        fprintf(stderr, "Failed to allocate memory for tokens.\n");
        return false;
    }

    current_token = 0;
    if (peek() == NULL) {
        free_tokens();
        return true;
    }

    bool success = parse_shell_cmd();

    if (peek() != NULL) {
        success = false;
    }

    free_tokens();
    return success;
}

void free_command_line(CommandLine *cmd_line) {
    if (!cmd_line) return;
    for (int i = 0; i < cmd_line->num_commands; i++) {
        Command *command = cmd_line->commands[i];
        if (command) {
            for (int j = 0; j < command->argc; j++) {
                free(command->argv[j]);
            }
            free(command->argv);

            for (int j = 0; j < command->numInputFiles; j++) {
                free(command->inputFiles[j]);
            }
            free(command->inputFiles);

            for (int j = 0; j < command->numOutputFiles; j++) {
                free(command->outputFiles[j]);
            }
            free(command->outputFiles);
            free(command->append);

            free(command);
        }
    }
    free(cmd_line->commands);
    free(cmd_line);
}

// LLM GENERATED CODE ENDS