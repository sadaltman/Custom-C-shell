#include "log.h"
#include "prompt.h"
#include "builtins.h" 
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
    //path to txtfile
    snprintf(history_path, sizeof(history_path), "%s/%s", shell_home_dir, historyfile);

    FILE *file = fopen(history_path, "r");
    if (file == NULL) {
        return; 
    }

    char *line = NULL;
    size_t len = 0;
    while (getline(&line, &len, file) != -1) {
        if (hcount < logmax) {
            // remove newline character
            line[strcspn(line, "\n")] = 0;
            history[hcount++] = strdup(line);
        }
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

int handle_log_command(int argc, char *argv[]) {
    if (argc == 1) {
        for (int i = 0; i < hcount; i++) {
            printf("%s\n", history[i]);
        }
    }
    else if (argc == 2 && strcmp(argv[1], "purge") == 0) {
        for (int i = 0; i < hcount; i++) {
            free(history[i]);
            history[i] = NULL;
        }
        hcount = 0;
    }
    //AI
    else if (argc == 3 && strcmp(argv[1], "execute") == 0) {
        int index = atoi(argv[2]);
        int target_index = hcount - index;

        if (index > 0 && target_index >= 0 && target_index < hcount) {
            char *command_to_run = history[target_index];

            char *builtins_copy = strdup(command_to_run);

            if (builtins_copy) {
                handle_command(builtins_copy);
            } else {
                perror("strdup");
            }
            free(builtins_copy);
        } else {
            printf("Invalid log index.\n");
        }
    } else {
        printf("Invalid log command.\n");
    }
//AI
    return 1; 
}