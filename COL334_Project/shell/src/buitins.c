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

#define MAX_ARGS 64

static char *previous_cwd = NULL;

static void handle_hop(int argc, char *argv[]);

static void handle_reveal(int argc, char *argv[]);

static int stringcomp(const void *a, const void *b) {
    return strcmp(*(const char **)a, *(const char **)b);
}

void cleanup_builtins() {
    free(previous_cwd);
}

int handle_command(char *line) {
    char *argv[MAX_ARGS];
    int argc = 0;

    char *token = strtok(line, " \t\n");
    while (token != NULL && argc < MAX_ARGS - 1) {
        argv[argc++] = token;
        token = strtok(NULL, " \t\n");
    }
    argv[argc] = NULL;

    if (argc == 0) {
        return 0; 
    }

    if (strcmp(argv[0], "hop") == 0) {
        handle_hop(argc, argv);
        return 1; 
    } else if (strcmp(argv[0], "reveal") == 0) {
        handle_reveal(argc, argv);
        return 1; 
    } else if (strcmp(argv[0], "log") == 0) {
        return handle_log_command(argc, argv);
    }

    return 0; 
}
//AI
static void handle_reveal(int argc, char *argv[]) {
    int show_all = 0;
    int line_by_line = 0;
    char *targetloc = NULL;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            for (size_t j = 1; argv[i][j] != '\0'; j++) {
                if (argv[i][j] == 'a') {
                    show_all = 1;
                } else if (argv[i][j] == 'l') {
                    line_by_line = 1;
                }
            }
        } else {
            targetloc = argv[i];
        }
    }

    char *original_cwd = getcwd(NULL, 0);
    if (!original_cwd) {
        perror("reveal: getcwd");
        return;
    }

    char *target_path = NULL;

    if (targetloc == NULL || strcmp(targetloc, ".") == 0) {
        target_path = strdup(original_cwd);
    } else if (strcmp(targetloc, "~") == 0) {
        target_path = strdup(shell_home_dir);
    } else if (strcmp(targetloc, "..") == 0) {
        if (chdir("..") == 0) {
            target_path = getcwd(NULL, 0);
            chdir(original_cwd); 
        } 
    } else if (strcmp(targetloc, "-") == 0) {
        if (previous_cwd) {
            target_path = strdup(previous_cwd);
        } else {
            target_path = strdup(original_cwd); 
        }
    } else {
        if (targetloc[0] == '/') { // Absolute path
             target_path = strdup(targetloc);
        } else { // Relative path
            size_t new_path_len = strlen(original_cwd) + strlen(targetloc) + 2;
            target_path = (char *)malloc(new_path_len);
            if(target_path) {
                snprintf(target_path, new_path_len, "%s/%s", original_cwd, targetloc);
            }
        }
    }


    DIR *dir = opendir(target_path);
    if (!dir) {
        printf("No such directory!\n");
        free(original_cwd);
        free(target_path);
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
        if(!line_by_line) {
           printf("\n");
        }
        free(entries);
    }


    free(original_cwd);
    free(target_path);
}
//AI

static void handle_hop(int argc, char *argv[]) {
    char *current_cwd = getcwd(NULL, 0);
    if (!current_cwd) {
        perror("hop: getcwd");
        return;
    }
    int changed = 0;

    if (argc == 1) {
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
                target_dir = ".."; //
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
                perror("hop");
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