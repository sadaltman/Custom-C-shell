// LLM GENERATED CODE BEGINS

#include "log.h"
#include "prompt.h"
#include "parser.h"
#include "builder.h"
#include "executor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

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

int handle_log_command(int argc, char *argv[]) {
    if (argc == 1) {
        for (int i = 0; i < hcount; i++) {
            printf("%s\n", history[i]);
        }
        return 1; // Handled
    } else if (argc == 2 && strcmp(argv[1], "purge") == 0) {
        for (int i = 0; i < hcount; i++) {
            free(history[i]);
            history[i] = NULL;
        }
        hcount = 0;
        return 1; // Handled
    } else if (argc == 3 && strcmp(argv[1], "execute") == 0) {
        int index = atoi(argv[2]);
        if (index <= 0 || index > hcount) {
            printf("Invalid log index.\n");
            return 1;
        }
        
        char *command_to_run = history[hcount - index];

        // Fork to create a new process for the command execution.
        // This prevents the main shell from being replaced or terminated.
        pid_t pid = fork();

        if (pid < 0) {
            // Fork failed
            perror("fork");
            return 1;
        }

        if (pid == 0) {
            // --- Child Process ---
            // The child process will execute the command from history.
            
            if (!parse_input(command_to_run)) {
                printf("Invalid Syntax in history!\n");
                exit(EXIT_FAILURE);
            }

            CommandLine *cmd_line = build_command_line(command_to_run);
            if (cmd_line) {
                // Use the shell's own execution logic to run the command.
                // This properly handles pipelines and redirections.
                execute_command_line(cmd_line);
                free_command_line(cmd_line);
            }
            // The child's job is done, it must exit.
            exit(EXIT_SUCCESS);

        } else {
            // --- Parent Process (the shell) ---
            int status;
            // The shell waits for the child process to complete.
            waitpid(pid, &status, 0);
        }
        return 1; // The built-in command was handled.
    } else {
        printf("Invalid log command.\n");
    }
    return 1; // Handled, even if invalid syntax
}

// LLM GENERATED CODE BEGINS
