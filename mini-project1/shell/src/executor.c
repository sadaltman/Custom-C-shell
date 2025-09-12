// LLM GENERATED CODE BEGINS

#include "executor.h"
#include "builtins.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/types.h>
#include <string.h>
#include <termios.h> // For tcsetpgrp
#include <signal.h>

#define MAX_JOBS 10000

// Make job_list and job_count accessible to other files
BackgroundJob job_list[MAX_JOBS];
int job_count = 0;
// Removed 'static' to make this variable globally accessible
int next_job_id = 1;
pid_t foreground_pid = 0; // Tracks the PID of the current foreground process group

void check_completed_jobs() {
    for (int i = 0; i < job_count; i++) {
        int status;
        pid_t result = waitpid(job_list[i].pid, &status, WNOHANG);
        if (result == job_list[i].pid) {
            fprintf(stderr, "\n");
            if (WIFEXITED(status)) {
                fprintf(stderr, "%s with pid %d exited normally\n", job_list[i].command_name, job_list[i].pid);
            } else {
                fprintf(stderr, "%s with pid %d exited abnormally\n", job_list[i].command_name, job_list[i].pid);
            }
            free(job_list[i].command_name);
            free(job_list[i].status);
            for (int j = i; j < job_count - 1; j++) {
                job_list[j] = job_list[j + 1];
            }
            job_count--;
            i--;
        }
    }
}

static void add_job(pid_t pid, CommandLine *cmd_line, const char *status) {
    if (job_count >= MAX_JOBS) {
        fprintf(stderr, "Job list is full.\n");
        return;
    }
//## MARKED SECTION STARTS
    char full_command[1024] = "";
    for (int i = 0; i < cmd_line->num_commands; i++) {
        Command *cmd = cmd_line->commands[i];
        for (int j = 0; j < cmd->argc; j++) {
            strcat(full_command, cmd->argv[j]);
            if (j < cmd->argc -1) strcat(full_command, " ");
        }
        if (i < cmd_line->num_commands - 1) {
            strcat(full_command, " | ");
        }
    }
    // if (cmd_line->background) {
    //     strcat(full_command, " &");
    // }

    job_list[job_count].pid = pid;
    job_list[job_count].job_id = next_job_id++;
    job_list[job_count].command_name = strdup(full_command);
    job_list[job_count].status = strdup(status);

    if (strcmp(status, "Running") == 0) {
        fprintf(stderr, "[%d] %d\n", job_list[job_count].job_id, pid);
    } else if (strcmp(status, "Stopped") == 0) {
        fprintf(stderr, "\n[%d] Stopped %s\n", job_list[job_count].job_id, job_list[job_count].command_name);
    }
    job_count++;
}


static void execute_single_command(Command *command, bool is_background) {
    if (command->argc == 0) return;

    bool is_builtin = (strcmp(command->argv[0], "hop") == 0 ||
                       strcmp(command->argv[0], "reveal") == 0 ||
                       strcmp(command->argv[0], "log") == 0 ||
                       strcmp(command->argv[0], "activities") == 0 ||
                       strcmp(command->argv[0], "ping") == 0 ||
                       strcmp(command->argv[0], "fg") == 0 ||
                       strcmp(command->argv[0], "bg") == 0);

    // Case 1: FOREGROUND built-in command. Execute directly in the parent shell.
    if (is_builtin && !is_background) {
        int saved_stdin = -1;
        int saved_stdout = -1;

        // Handle multiple output redirections
        for (int i = 0; i < command->numOutputFiles; i++) {
            int flags = command->append[i] ? (O_WRONLY | O_CREAT | O_APPEND) : (O_WRONLY | O_CREAT | O_TRUNC);
            int fd_out = open(command->outputFiles[i], flags, 0644);
            if (fd_out == -1) {
                printf("Unable to create file for writing\n");
                return;
            }
            if (i == command->numOutputFiles - 1) { // Last file is for stdout
                saved_stdout = dup(STDOUT_FILENO);
                dup2(fd_out, STDOUT_FILENO);
            }
            close(fd_out);
        }

        // Handle multiple input redirections
        for (int i = 0; i < command->numInputFiles; i++) {
            int fd_in = open(command->inputFiles[i], O_RDONLY);
            if (fd_in == -1) {
                printf("No such file or directory\n");
                if (saved_stdout != -1) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }
                return;
            }
            if (i == command->numInputFiles - 1) { // Last file is for stdin
                saved_stdin = dup(STDIN_FILENO);
                dup2(fd_in, STDIN_FILENO);
            }
            close(fd_in);
        }

        handle_builtin_command(command);

        if (saved_stdout != -1) {
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdout);
        }
        if (saved_stdin != -1) {
            dup2(saved_stdin, STDIN_FILENO);
            close(saved_stdin);
        }
        return; // Finished execution in parent.
    }

    // Case 2: EXTERNAL commands OR BACKGROUND built-ins. These must be forked.
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
    } else if (pid == 0) {
        // --- Child Process ---
        setpgid(0, 0);
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        signal(SIGTTIN, SIG_DFL);
        signal(SIGTTOU, SIG_DFL);

        if (is_background && command->numInputFiles == 0) {
            int fd_in = open("/dev/null", O_RDONLY);
            if (fd_in != -1) {
                dup2(fd_in, STDIN_FILENO);
                close(fd_in);
            }
        }
        
        // Handle multiple input redirections in child
        for (int i = 0; i < command->numInputFiles; i++) {
            int fd_in = open(command->inputFiles[i], O_RDONLY);
            if (fd_in == -1) {
                printf("No such file or directory\n");
                exit(EXIT_FAILURE);
            }
            if (i == command->numInputFiles - 1) {
                dup2(fd_in, STDIN_FILENO);
            }
            close(fd_in);
        }

        // Handle multiple output redirections in child
        for (int i = 0; i < command->numOutputFiles; i++) {
            int flags = command->append[i] ? (O_WRONLY | O_CREAT | O_APPEND) : (O_WRONLY | O_CREAT | O_TRUNC);
            int fd_out = open(command->outputFiles[i], flags, 0644);
            if (fd_out == -1) {
                printf("Unable to create file for writing\n");
                exit(EXIT_FAILURE);
            }
            if (i == command->numOutputFiles - 1) {
                dup2(fd_out, STDOUT_FILENO);
            }
            close(fd_out);
        }

        // Now, execute the command within the child process
        if (is_builtin) {
            handle_builtin_command(command);
            exit(EXIT_SUCCESS);
        } else {
            if (execvp(command->argv[0], command->argv) == -1) {
                printf("Command not found!\n");
                exit(EXIT_FAILURE);
            }
        }
    } else {
        // --- Parent Process ---
        setpgid(pid, pid);
        if (!is_background) {
            foreground_pid = pid;
            tcsetpgrp(STDIN_FILENO, pid);
            int status;
            waitpid(pid, &status, WUNTRACED);
            tcsetpgrp(STDIN_FILENO, getpgrp());
            foreground_pid = 0;
            if (WIFSTOPPED(status)) {
//## MARKED SECTION STARTS
                add_job(pid, (CommandLine[]){{.num_commands = 1, .commands = &command, .background = false}}, "Stopped");
            }
        } else {
            add_job(pid, (CommandLine[]){{.num_commands = 1, .commands = &command, .background = true}}, "Running");
//## MARKED SECTION ENDS
            }
    }
}

void execute_command_line(CommandLine *cmd_line) {
    if (!cmd_line || cmd_line->num_commands == 0) return;

    if (cmd_line->num_commands == 1) {
        execute_single_command(cmd_line->commands[0], cmd_line->background);
        return;
    }

    int num_cmds = cmd_line->num_commands;
    int num_pipes = num_cmds - 1;
    int pipes[num_pipes][2];
    pid_t pids[num_cmds];
    pid_t pgid = 0;

    for (int i = 0; i < num_pipes; i++) {
        if (pipe(pipes[i]) == -1) { perror("pipe"); return; }
    }

    for (int i = 0; i < num_cmds; i++) {
        pids[i] = fork();
        if (pids[i] == -1) { perror("fork"); return; }

        if (pids[i] == 0) { // Child process
            pgid = (i == 0) ? getpid() : pgid;
            setpgid(0, pgid);
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGTTIN, SIG_DFL);
            signal(SIGTTOU, SIG_DFL);
            Command *command = cmd_line->commands[i];

            if (i > 0) dup2(pipes[i - 1][0], STDIN_FILENO);
            if (i < num_cmds - 1) dup2(pipes[i][1], STDOUT_FILENO);

            if (cmd_line->background && i == 0 && command->numInputFiles == 0) {
                int fd_in = open("/dev/null", O_RDONLY);
                if (fd_in != -1) { dup2(fd_in, STDIN_FILENO); close(fd_in); }
            }
            
            // Handle multiple input redirections in child
            for (int j = 0; j < command->numInputFiles; j++) {
                int fd_in = open(command->inputFiles[j], O_RDONLY);
                if (fd_in == -1) {
                    printf("No such file or directory\n");
                    exit(EXIT_FAILURE);
                }
                if (j == command->numInputFiles - 1) {
                    dup2(fd_in, STDIN_FILENO);
                }
                close(fd_in);
            }

            // Handle multiple output redirections in child
            for (int j = 0; j < command->numOutputFiles; j++) {
                int flags = command->append[j] ? (O_WRONLY | O_CREAT | O_APPEND) : (O_WRONLY | O_CREAT | O_TRUNC);
                int fd_out = open(command->outputFiles[j], flags, 0644);
                if (fd_out == -1) {
                    printf("Unable to create file for writing\n");
                    exit(EXIT_FAILURE);
                }
                if (j == command->numOutputFiles - 1) {
                    dup2(fd_out, STDOUT_FILENO);
                }
                close(fd_out);
            }

            for (int j = 0; j < num_pipes; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            if (handle_builtin_command(command)) {
                exit(EXIT_SUCCESS);
            }

            if (execvp(command->argv[0], command->argv) == -1) {
                printf("Command not found!\n");
                exit(EXIT_FAILURE);
            }
        }
         else { // Parent process
            if (i == 0) {
                pgid = pids[0]; // First child's PID becomes the PGID
            }
            setpgid(pids[i], pgid);
        }
    }

    for (int i = 0; i < num_pipes; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    if (!cmd_line->background) {
        foreground_pid = pgid;
        tcsetpgrp(STDIN_FILENO, pgid); // Pass terminal control to pipeline

        int status;
        for (int i = 0; i < num_cmds; i++) {
            waitpid(pids[i], &status, WUNTRACED);
            if (WIFSTOPPED(status)) {
                add_job(pgid, cmd_line, "Stopped");
                break;
            }
        }

        tcsetpgrp(STDIN_FILENO, getpgrp()); // Take terminal control back
        foreground_pid = 0;
    } else {
        add_job(pgid, cmd_line, "Running");
    }
}

// LLM GENERATED CODE ENDS