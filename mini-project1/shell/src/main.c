// LLM GENERATED CODE BEGINS

#include "prompt.h"
#include "parser.h"
#include "builder.h"
#include "executor.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <builtins.h>
#include <signal.h>
#include <unistd.h>
#include <termios.h>

// Extern declarations for job control
extern BackgroundJob job_list[];
extern int job_count;

// Handler for SIGINT (Ctrl-C). It sends SIGINT to the foreground process group.
void sigint_handler(int sig) {
    (void)sig; // Unused parameter
    if (foreground_pid > 0) {
        kill(-foreground_pid, SIGINT);
    }
}


int main() {
    init_shell();
    init_log();
    // The shell must ignore job control signals to avoid terminating/stopping itself.
    signal(SIGINT, sigint_handler);
        signal(SIGTSTP, SIG_IGN); // The shell itself should IGNORE suspend signals.
        signal(SIGTTIN, SIG_IGN); // Ignore terminal read by background process
    signal(SIGTTOU, SIG_IGN); // Ignore terminal write by background process

    // Make the shell its own process group leader
    setpgid(0, 0);
    // Take control of the terminal
    tcsetpgrp(STDIN_FILENO, getpgrp());
    atexit(cleanup_shell);
    atexit(cleanup_builtins);
    atexit(cleanup_log);

    char *line = NULL;
    size_t len = 0;

    while (1) {
            check_completed_jobs();
        display_prompt();
        if (getline(&line, &len, stdin) == -1) {
            // EOF (Ctrl-D) detected
            printf("logout\n");
            // Send SIGKILL to all running jobs
            for (int i = 0; i < job_count; i++) {
                kill(job_list[i].pid, SIGKILL);
            }
            break; // Exit shell gracefully
        }

        check_completed_jobs();

        line[strcspn(line, "\n")] = 0;

        if (strlen(line) == 0) continue;

        add_to_log(line);

        if (!parse_input(line)) {
            printf("Invalid Syntax!\n");
        } else {
            char *line_copy = strdup(line);
            if (!line_copy) { perror("strdup"); continue; }
            
            char *p = line_copy;
            while (*p) {
                while (*p && isspace((unsigned char)*p)) p++;
                if (!*p) break;

                char *start = p;
                char *end = p;
                while (*end != ';' && *end != '&' && *end != '\0') {
                    end++;
                }
                
                bool is_background = (*end == '&');
                char separator = *end;

                if (separator != '\0') {
                    *end = '\0';
                }

                if (strlen(start) > 0) {
                    CommandLine *cmd_line = build_command_line(start);
                    if (cmd_line) {
                        cmd_line->background = is_background;
                        execute_command_line(cmd_line);
                        free_command_line(cmd_line);
                    }
                }
                
                if (separator == '\0') {
                    break;
                }
                p = end + 1;
            }
            free(line_copy);
        }
    }
    free(line);
    return 0;
}

// LLM GENERATED CODE ENDS
