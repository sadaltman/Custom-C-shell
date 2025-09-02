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

static char *previous_cwd = NULL;

static void handle_hop(int argc, char *argv[]);
static void handle_reveal(int argc, char *argv[]);
static int stringcomp(const void *a, const void *b);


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
    }
    //return 1 means succesfully handled
    return 0; // Not a built-in, return 0
}


void cleanup_builtins() {
    free(previous_cwd);
}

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
                printf("hop: No such directory: %s\n", target_dir);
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
        if (argv[i][0] == '-') {
            for (size_t j = 1; argv[i][j] != '\0'; j++) {
                if (argv[i][j] == 'a') show_all = 1;
                else if (argv[i][j] == 'l') line_by_line = 1;
            }
        } else {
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