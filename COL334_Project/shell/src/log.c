#include "log.h"
#include "prompt.h"
#include "parser.h"     // <-- ADDED for structs and checker
#include "builder.h"    // <-- ADDED for the builder
#include "executor.h"   // <-- ADDED for the executor
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define logmax 15
#define historyfile ".myshell_history"

static char *history[logmax];
static int hcount = 0;
static char history_path[1024];

void init_log() {
    for (int i = 0; i < logmax; i++) {
        history[i] = NULL;
    }
    snprintf(history_path, sizeof(history_path), "%s/%s", shell_home_dir, historyfile);

    FILE *file = fopen(history_path, "r");
    if (file == NULL) {
        return;
    }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, file) != -1 && hcount < logmax) {
        line[strcspn(line, "\n")] = 0;
        history[hcount++] = strdup(line);
    }

    free(line);
    fclose(file);
}

void cleanup_log() {
    FILE *file = fopen(history_path, "w");
    if (file == NULL) {
        perror("fopen for history");
        return;
    }
    for (int i = 0; i < hcount; i++) {
        fprintf(file, "%s\n", history[i]);
        free(history[i]);
    }

    fclose(file);
}

void add_to_log(const char *command) {
    if (strncmp(command, "log", 3) == 0 && (command[3] == ' ' || command[3] == '\0')) {
        return;
    }

    if (hcount > 0 && strcmp(history[hcount - 1], command) == 0) {
        return;
    }

    if (hcount == logmax) {
        free(history[0]);
        for (int i = 0; i < logmax - 1; i++) {
            history[i] = history[i + 1];
        }
        hcount--;
    }

    history[hcount++] = strdup(command);
}

// THIS FUNCTION IS NOW FULLY IMPLEMENTED FOR THE NEW ARCHITECTURE
int handle_log_command(int argc, char *argv[]) {
    if (argc == 1) {
        for (int i = 0; i < hcount; i++) {
            printf("%s\n", history[i]);
        }
    } else if (argc == 2 && strcmp(argv[1], "purge") == 0) {
        for (int i = 0; i < hcount; i++) {
            free(history[i]);
            history[i] = NULL;
        }
        hcount = 0;
    } else if (argc == 3 && strcmp(argv[1], "execute") == 0) {
        int index = atoi(argv[2]);
        if (index <= 0 || index > hcount) {
            printf("Invalid log index.\n");
            return 1;
        }
        
        // The log is 1-indexed from newest to oldest
        char *command_to_run = history[hcount - index];
        printf("Executing: %s\n", command_to_run);

        // 1. Check syntax with the original parser
        if (!parse_input(command_to_run)) {
            printf("Invalid Syntax in history!\n");
        } else {
            // 2. If valid, build the structure
            CommandLine *cmd_line = build_command_line(command_to_run);

            // 3. Execute the command (this will handle builtins or external)
            execute_command_line(cmd_line);

            // 4. Free the structure
            free_command_line(cmd_line);
        }
    } else {
        printf("Invalid log command.\n");
    }
    return 1;
}