#include "prompt.h"
#include "parser.h"
#include "builder.h"
#include "executor.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <builtins.h>
int main() {
    init_shell();
    init_log();
    atexit(cleanup_shell);
    atexit(cleanup_builtins);
    atexit(cleanup_log);

    char *line = NULL;
    size_t len = 0;

    while (1) {
        display_prompt();
        if (getline(&line, &len, stdin) == -1) {
            printf("\nlogout\n");
            break;
        }
        line[strcspn(line, "\n")] = 0; 

        if (strlen(line) == 0) continue;

        if (!parse_input(line)) {
            printf("Invalid Syntax!\n");
        } else {
            
            CommandLine *cmd_line = build_command_line(line);
            
            add_to_log(line);

            
            execute_command_line(cmd_line);

            
            free_command_line(cmd_line);
        }
    }
    free(line);
    return 0;
}