#include "executor.h"
#include "builtins.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/types.h>

// Helper function to execute a single command (with redirection)
static void execute_single_command(Command *command) {
    if (command->argc == 0 || handle_builtin_command(command)) {
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
    } else if (pid == 0) {
        // Child process
        if (command->inputFile) {
            int fd_in = open(command->inputFile, O_RDONLY);
            if (fd_in == -1) { perror(command->inputFile); exit(EXIT_FAILURE); }
            dup2(fd_in, STDIN_FILENO);
            close(fd_in);
        }
        if (command->outputFile) {
            int flags = command->append ? (O_WRONLY | O_CREAT | O_APPEND) : (O_WRONLY | O_CREAT | O_TRUNC);
            int fd_out = open(command->outputFile, flags, 0644);
            if (fd_out == -1) { perror(command->outputFile); exit(EXIT_FAILURE); }
            dup2(fd_out, STDOUT_FILENO);
            close(fd_out);
        }
        if (execvp(command->argv[0], command->argv) == -1) {
            perror(command->argv[0]);
            exit(EXIT_FAILURE);
        }
    } else {
        // Parent process
        wait(NULL);
    }
}

void execute_command_line(CommandLine *cmd_line) {
    if (!cmd_line || cmd_line->num_commands == 0) return;

    if (cmd_line->num_commands == 1) {
        execute_single_command(cmd_line->commands[0]);
        return;
    }

    int num_cmds = cmd_line->num_commands;
    int num_pipes = num_cmds - 1;
    int pipes[num_pipes][2];
    pid_t pids[num_cmds];

    // Create all pipes
    for (int i = 0; i < num_pipes; i++) {
        if (pipe(pipes[i]) == -1) { perror("pipe"); return; }
    }

    // Fork a child for each command
    for (int i = 0; i < num_cmds; i++) {
        pids[i] = fork();
        if (pids[i] == -1) { perror("fork"); return; }

        if (pids[i] == 0) { // Child process
            Command *command = cmd_line->commands[i];

            // Redirect input from the previous command's pipe
            if (i > 0) {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }
            // Redirect output to the next command's pipe
            if (i < num_cmds - 1) {
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            // Handle file redirection, which can override pipe redirection
            if (command->inputFile) {
                int fd_in = open(command->inputFile, O_RDONLY);
                if (fd_in == -1) { perror(command->inputFile); exit(EXIT_FAILURE); }
                dup2(fd_in, STDIN_FILENO);
                close(fd_in);
            }
            if (command->outputFile) {
                int flags = command->append ? (O_WRONLY | O_CREAT | O_APPEND) : (O_WRONLY | O_CREAT | O_TRUNC);
                int fd_out = open(command->outputFile, flags, 0644);
                if (fd_out == -1) { perror(command->outputFile); exit(EXIT_FAILURE); }
                dup2(fd_out, STDOUT_FILENO);
                close(fd_out);
            }

            // Close all pipe file descriptors in the child
            for (int j = 0; j < num_pipes; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            
            // Execute command
            if (execvp(command->argv[0], command->argv) == -1) {
                perror(command->argv[0]);
                exit(EXIT_FAILURE);
            }
        }
    }

    // Parent closes all its copies of pipe descriptors
    for (int i = 0; i < num_pipes; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    // Parent waits for all children to finish
    for (int i = 0; i < num_cmds; i++) {
        waitpid(pids[i], NULL, 0);
    }
}