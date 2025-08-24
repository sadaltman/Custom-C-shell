#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include "prompt.h"
#include "parser.h"
#include "builtins.h"
#include "log.h"      

int main() {
    init_shell();
    init_log();       
    atexit(cleanup_shell);
    atexit(cleanup_builtins);
    atexit(cleanup_log); 

    char *line = NULL;
    size_t len = 0;
    long long nread;

    while (1) {
        display_prompt();
        nread = getline(&line, &len, stdin);
        if (nread == -1) {
            printf("\nlogout\n");
            break;
        }
        if (nread > 0 && line[nread - 1] == '\n') {
            line[nread - 1] = '\0';
        }
        if (!parse_input(line)) {
            printf("Invalid Syntax!\n"); 
        } else {
            if (strlen(line) > 0) {
                 add_to_log(line);
            }

            char *line_copy = strdup(line);

            handle_command(line_copy);
            free(line_copy);
        }
    }

    free(line);
    return 0;
}