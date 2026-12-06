/**
 * @file     env.c
 * @brief    Ring 3 env utility targeting the POSIX.1-2024 XCU interface
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_PROC_0007 */

/* exec_utility() runs utility and maps exec failures to 126 or 127. */
static int exec_utility(char **argv) {
    (void)execvp(argv[0], argv);
    int err = errno;
    perror(argv[0]);
    return err == ENOENT ? 127 : 126;
}

/*
 * main() modifies the environment and invokes utility. The -i option ignores
 * the inherited environment. The name=value operands modify the environment
 * before utility runs, and a PATH operand sets the search path. Without a
 * utility operand, env writes one NAME=VALUE pair per line to stdout. A stdout
 * write error gives status 1, and exec failures give 126 or 127.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int idx = 1;
    int ignore_env = 0;
    while (idx < argc) {
        if (strcmp(argv[idx], "-i") == 0 || strcmp(argv[idx], "-") == 0) {
            ignore_env = 1;
            idx++;
        } else if (strcmp(argv[idx], "--") == 0) {
            idx++;
            break;
        } else {
            break;
        }
    }
    if (ignore_env) {
        static char *empty_env[1] = {NULL};
        environ = empty_env;
    }
    while (idx < argc && strchr(argv[idx], '=') != NULL) {
        char *eq = strchr(argv[idx], '=');
        *eq = '\0';
        (void)setenv(argv[idx], eq + 1, 1);
        *eq = '=';
        idx++;
    }
    if (idx < argc) {
        return exec_utility(&argv[idx]);
    }
    for (char **e = environ; e != NULL && *e != NULL; e++) {
        if (puts(*e) == EOF) {
            break;
        }
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        return 1;
    }
    return 0;
}
