#ifndef BUILTINS_H
#define BUILTINS_H

#include "parser.h" 

//to execute command
int handle_builtin_command(Command *command);

void cleanup_builtins();

#endif