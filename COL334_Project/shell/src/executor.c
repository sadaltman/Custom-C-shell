#include "executor.h"
#include "builtins.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

void execute_command_line(CommandLine *cmd_line) {
    if (!cmd_line || cmd_line->num_commands == 0) return;

    Command *command = cmd_line->commands[0];
    if (command->argc == 0) return;

    if (handle_builtin_command(command)) {
        return; 
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
    } else if (pid == 0) { 
        if (execvp(command->argv[0], command->argv) == -1) {
            perror(command->argv[0]);
            exit(EXIT_FAILURE);
        }
    } else { 
        wait(NULL);
    }
}