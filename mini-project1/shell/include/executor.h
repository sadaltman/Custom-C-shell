// LLM GENERATED CODE BEGINS

#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h" // For the struct definitions
#include <sys/types.h>
// Represents a background job
typedef struct {
    pid_t pid;
    char *command_name;
    int job_id;
    char *status; // "Running" or "Stopped"
} BackgroundJob;

// This function's only job is to execute a command structure.
void execute_command_line(CommandLine *cmd_line);

// Checks for and reports the status of completed background jobs.
void check_completed_jobs();

// Global variable to track the current foreground process group ID
extern pid_t foreground_pid;

#endif
// LLM GENERATED CODE ENDS