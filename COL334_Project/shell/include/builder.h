#ifndef BUILDER_H
#define BUILDER_H

#include "parser.h" 

// this function's only job is to build the command structure.
CommandLine* build_command_line(const char *line);

#endif