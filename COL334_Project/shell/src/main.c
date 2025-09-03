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

        add_to_log(line);

        if (!parse_input(line)) {
            printf("Invalid Syntax!\n");
        } else {
            char *line_copy = strdup(line);
            char *command = strtok(line_copy, ";");

            while (command != NULL) {
                if (strlen(command) > 0) {
                    CommandLine *cmd_line = build_command_line(command);
                    execute_command_line(cmd_line);
                    free_command_line(cmd_line);
                }
                command = strtok(NULL, ";");
            }
            free(line_copy);
        }
    }
    free(line);
    return 0;
}