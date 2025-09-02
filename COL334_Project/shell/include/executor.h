#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h" // For the struct definitions

// This function's only job is to execute a command structure.
void execute_command_line(CommandLine *cmd_line);

#endif