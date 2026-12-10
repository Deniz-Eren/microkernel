/**
 * @file     tty.c
 * @brief    POSIX.1-2024 XCU tty utility (return user's terminal name)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdio.h>
#include <unistd.h>

/* need:: COMP_PROC_0009 */

static int usage_error(void) {
    (void)fputs("tty: usage: tty\n", stderr);
    return 2;
}

static int stdout_error(void) {
    (void)fflush(stdout);
    perror("stdout");
    return 2;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    opterr = 0;
    int c;
    while ((c = getopt(argc, argv, "")) != -1) {
        (void)c;
        return usage_error();
    }
    if (optind < argc) {
        return usage_error();
    }

    char *name = ttyname(STDIN_FILENO);
    if (name != NULL) {
        if (printf("%s\n", name) == EOF) {
            return stdout_error();
        }
    } else if (puts("not a tty") == EOF) {
        return stdout_error();
    }
    if (ferror(stdout) != 0) {
        return stdout_error();
    }
    if (fflush(stdout) != 0) {
        return stdout_error();
    }
    return name != NULL ? 0 : 1;
}
