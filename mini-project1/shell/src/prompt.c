// LLM GENERATED CODE BEGINS

#include "prompt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <pwd.h>

#define HOSTNAME_MAX_LEN 256 // Define compliant length

char *shell_home_dir = NULL;

void init_shell() {
    shell_home_dir = getcwd(NULL, 0);
    if (shell_home_dir == NULL) {
        exit(EXIT_FAILURE);
    }
}

void cleanup_shell() {
    free(shell_home_dir);
}

void display_prompt() {
    char *cwd = NULL;
    char *hostname = NULL;
    struct passwd *pw = NULL;

    pw = getpwuid(geteuid());
    if (pw == NULL) {
        perror("getpwuid error");
        return;
    }
    char *username = pw->pw_name;
    
    // Use the defined constant
    hostname = malloc(HOSTNAME_MAX_LEN);
    if (hostname == NULL) {
        perror("malloc for hostname");
        return;
    }
    if (gethostname(hostname, HOSTNAME_MAX_LEN) != 0) {
        perror("gethostname error");
        free(hostname);
        return;
    }
    cwd = getcwd(NULL, 0);
    if (cwd == NULL) {
        perror("getcwd error");
        free(hostname);
        return;
    }

    printf("<%s@%s:", username, hostname);

    if (strcmp(cwd, shell_home_dir) == 0) {
        printf("~");
    }
    // subdirectory of home
    else if (strstr(cwd, shell_home_dir) == cwd) {
        printf("~%s", cwd + strlen(shell_home_dir));
    }
        else {
        printf("%s", cwd);
    }

    printf("> ");
    fflush(stdout);

    free(hostname);
    free(cwd);
}

// LLM GENERATED CODE BEGINS
