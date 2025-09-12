// LLM GENERATED CODE BEGINS

#include "builtins.h"
#include "prompt.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <strings.h>
#include <signal.h> // Required for kill()
#include <termios.h> // for tcsetpgrp
#include <sys/wait.h>
// Extern declarations for job list from executor.c
extern BackgroundJob job_list[];
extern int job_count;
extern pid_t foreground_pid;
extern int next_job_id;

static char *previous_cwd = NULL;

static void handle_hop(int argc, char *argv[]);
static void handle_reveal(int argc, char *argv[]);
static void handle_ping(int argc, char *argv[]);
static void handle_fg(int argc, char *argv[]);
static void handle_bg(int argc, char *argv[]);
static int stringcomp(const void *a, const void *b);
static int job_comparator(const void *a, const void *b);


int handle_builtin_command(Command *command) {
    if (command->argc == 0) {
        return 0;
    }

    if (strcmp(command->argv[0], "hop") == 0) {
        handle_hop(command->argc, command->argv);
        return 1; 
    } else if (strcmp(command->argv[0], "reveal") == 0) {
        handle_reveal(command->argc, command->argv);
        return 1; 
    } else if (strcmp(command->argv[0], "log") == 0) {
        handle_log_command(command->argc, command->argv);
        return 1; 
    } else if (strcmp(command->argv[0], "activities") == 0) {
        handle_activities();
        return 1;
    } else if (strcmp(command->argv[0], "ping") == 0) {
        handle_ping(command->argc, command->argv);
        return 1;
    } else if (strcmp(command->argv[0], "fg") == 0) {
        handle_fg(command->argc, command->argv);
        return 1;
    } else if (strcmp(command->argv[0], "bg") == 0) {
        handle_bg(command->argc, command->argv);
        return 1;
    }
    //return 1 means succesfully handled
    return 0; // Not a built-in, return 0
}


void cleanup_builtins() {
    free(previous_cwd);
}
//AI
void handle_activities() {
    if (job_count == 0) {
        return;
    }
    BackgroundJob sorted_jobs[job_count];
    memcpy(sorted_jobs, job_list, job_count * sizeof(BackgroundJob));

    qsort(sorted_jobs, job_count, sizeof(BackgroundJob), job_comparator);

    for (int i = 0; i < job_count; i++) {
        printf("[%d] : %s - %s\n", sorted_jobs[i].pid, sorted_jobs[i].command_name, sorted_jobs[i].status);
    }
}
static int job_comparator(const void *a, const void *b) {
    BackgroundJob *jobA = (BackgroundJob *)a;
    BackgroundJob *jobB = (BackgroundJob *)b;
    return strcmp(jobA->command_name, jobB->command_name);
}

/**
 * @brief Handles the 'ping' built-in command to send a signal to a process.
 * @param argc The number of arguments.
 * @param argv The argument vector. Expects "ping", <pid>, and <signal_number>.
 */
static void handle_ping(int argc, char *argv[]) {
    if (argc != 3) {
        printf("ping: Invalid syntax. Usage: ping <pid> <signal_number>\n");
        return;
    }

    pid_t pid = atoi(argv[1]);
    if (pid <= 0) {
        printf("ping: Invalid PID.\n");
        return;
    }

    int signal_number = atoi(argv[2]);
    int actual_signal = signal_number % 32;

    if (kill(pid, actual_signal) == 0) {
        printf("Sent signal %d to process with pid %d\n", signal_number, pid);
    } else {
        if (errno == ESRCH) {
            printf("No such process found\n");
        } else {
            perror("ping");
        }
    }
}

// Helper function to find a job by its job ID
static BackgroundJob* find_job_by_id(int job_id) {
    for (int i = 0; i < job_count; i++) {
        if (job_list[i].job_id == job_id) {
            return &job_list[i];
        }
    }
    return NULL;
}

// Helper function to remove a job from the job list
static void remove_job_by_id(int job_id) {
    for (int i = 0; i < job_count; i++) {
        if (job_list[i].job_id == job_id) {
            free(job_list[i].command_name);
            free(job_list[i].status);
            for (int j = i; j < job_count - 1; j++) {
                job_list[j] = job_list[j + 1];
            }
            job_count--;
            return;
        }
    }
}

// Handler for the 'fg' built-in command
static void handle_fg(int argc, char *argv[]) {
    if (argc > 2) {
        printf("fg: Invalid syntax. Usage: fg [job_id]\n");
        return;
    }

    BackgroundJob *job = NULL;
    if (argc == 2) {
        int job_id = atoi(argv[1]);
        job = find_job_by_id(job_id);
    } else { // argc == 1, use most recent job
        int max_id = -1;
        if (job_count > 0) {
             for (int i = 0; i < job_count; i++) {
                if (job_list[i].job_id > max_id) {
                    max_id = job_list[i].job_id;
                    job = &job_list[i];
                }
            }
        }
    }

    if (job == NULL) {
        printf("No such job\n");
        return;
    }

    pid_t pid = job->pid;
    char* command_name = strdup(job->command_name);

    printf("%s\n", command_name);

    tcsetpgrp(STDIN_FILENO, pid);
    foreground_pid = pid;

    if (kill(-pid, SIGCONT) < 0) {
        perror("fg: kill (SIGCONT)");
        tcsetpgrp(STDIN_FILENO, getpgrp()); // Give control back to shell
        foreground_pid = 0;
        free(command_name);
        return;
    }

    remove_job_by_id(job->job_id);

    int status;
    waitpid(pid, &status, WUNTRACED);

    tcsetpgrp(STDIN_FILENO, getpgrp());
    foreground_pid = 0;

    if (WIFSTOPPED(status)) {
        // Job was stopped again, add it back to the list
        job_list[job_count].pid = pid;
        job_list[job_count].job_id = next_job_id++;
        job_list[job_count].command_name = command_name;
        job_list[job_count].status = strdup("Stopped");
        fprintf(stderr, "\n[%d] Stopped %s\n", job_list[job_count].job_id, job_list[job_count].command_name);
        job_count++;
    } else {
        free(command_name);
    }
}

// Handler for the 'bg' built-in command
static void handle_bg(int argc, char *argv[]) {
    if (argc != 2) {
        printf("bg: Invalid syntax. Usage: bg <job_id>\n");
        return;
    }

    int job_id = atoi(argv[1]);
    BackgroundJob *job = find_job_by_id(job_id);
    if (job == NULL) {
        printf("No such job\n");
        return;
    }

    if (strcmp(job->status, "Running") == 0) {
        printf("Job already running\n");
        return;
    }
    
    if (kill(-job->pid, SIGCONT) < 0) {
        perror("bg: kill (SIGCONT)");
        return;
    }
    
    free(job->status);
    job->status = strdup("Running");
    printf("[%d] %s &\n", job->job_id, job->command_name);
}
//AI

static void handle_hop(int argc, char *argv[]) {
    char *current_cwd = getcwd(NULL, 0);
    if (!current_cwd) {
        perror("hop: getcwd");
        return;
    }
    int changed = 0;

    if (argc == 1) { // hop with no arguments
        if (chdir(shell_home_dir) == 0) {
            changed = 1;
        } else {
            perror("hop");
        }
    } else {
        for (int i = 1; i < argc; i++) {
            char *target_dir = NULL;
            if (strcmp(argv[i], "~") == 0) {
                target_dir = shell_home_dir;
            } else if (strcmp(argv[i], ".") == 0) {
                continue;
            } else if (strcmp(argv[i], "..") == 0) {
                target_dir = "..";
            } else if (strcmp(argv[i], "-") == 0) {
                if (previous_cwd) {
                    target_dir = previous_cwd;
                } else {
                    continue;
                }
            } else {
                target_dir = argv[i];
            }

            if (chdir(target_dir) == 0) {
                changed = 1;
            } else {
                printf("No such directory!\n");
                changed = 0; 
                break;
            }
        }
    }

    if (changed) {
        free(previous_cwd);
        previous_cwd = current_cwd;
    } else {
        free(current_cwd);
    }
}

static int stringcomp(const void *a, const void *b) {
    return strcmp(*(const char **)a, *(const char **)b);
}

static void handle_reveal(int argc, char *argv[]) {
    int show_all = 0;
    int line_by_line = 0;
    char *targetloc = NULL;
    int path_arg_count = 0;

for (int i = 1; i < argc; i++) {
    // Check if the argument is a flag (and not just "-")
    if (argv[i][0] == '-' && strcmp(argv[i], "-") != 0) {
        for (size_t j = 1; argv[i][j] != '\0'; j++) {
            if (argv[i][j] == 'a') show_all = 1;
            else if (argv[i][j] == 'l') line_by_line = 1;
        }
    } else { // This is a path argument (like ".", "..", "~", "-", or a name)
        if (path_arg_count > 0) {
            printf("reveal: Invalid Syntax!\n");
            return;
        }
        targetloc = argv[i];
        path_arg_count++;
    }
}

    char *original_cwd = getcwd(NULL, 0);
    if (!original_cwd) {
        perror("reveal: getcwd");
        return;
    }

    char target_path[1024];

    if (targetloc == NULL) {
        strcpy(target_path, original_cwd);
    } else if (strcmp(targetloc, "~") == 0) {
        strcpy(target_path, shell_home_dir);
    } else if (strcmp(targetloc, ".") == 0) {
        strcpy(target_path, original_cwd);
    } else if (strcmp(targetloc, "..") == 0) {
        snprintf(target_path, sizeof(target_path), "%s/..", original_cwd);
    } else if (strcmp(targetloc, "-") == 0) {
        if (previous_cwd) {
            strcpy(target_path, previous_cwd);
        } else {
            printf("No such directory!\n");
            free(original_cwd);
            return;
        }
    } else {
        strcpy(target_path, targetloc);
    }

    DIR *dir = opendir(target_path);
    if (!dir) {
        printf("No such directory!\n");
        free(original_cwd);
        return;
    }

    struct dirent *entry;
    char **entries = NULL;
    size_t count = 0;
    while ((entry = readdir(dir)) != NULL) {
        if (!show_all && entry->d_name[0] == '.') {
            continue;
        }
        entries = realloc(entries, (count + 1) * sizeof(char *));
        entries[count] = strdup(entry->d_name);
        count++;
    }
    closedir(dir);

    if (entries) {
        qsort(entries, count, sizeof(char *), stringcomp);
        for (size_t i = 0; i < count; i++) {
            printf("%s", entries[i]);
            if (line_by_line) {
                printf("\n");
            } else if (i < count - 1) {
                printf(" ");
            }
            free(entries[i]);
        }
        if (!line_by_line && count > 0) {
           printf("\n");
        }
        free(entries);
    }

    free(original_cwd);
}

// LLM GENERATED CODE ENDS