/**
 * @file     logname.c
 * @brief    POSIX.1-2024 XCU logname utility (return user's login name)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdio.h>
#include <unistd.h>

/* need:: COMP_PROC_0010 */

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    opterr = 0;
    int c;
    while ((c = getopt(argc, argv, "")) != -1) {
        (void)fprintf(stderr, "logname: usage: logname\n");
        return 1;
    }
    if (optind < argc) {
        (void)fprintf(stderr, "logname: usage: logname\n");
        return 1;
    }

    char *name = getlogin();
    if (!name || !name[0]) {
        (void)fprintf(stderr, "logname: no login name\n");
        return 1;
    }
    if (puts(name) == EOF || ferror(stdout) != 0 || fflush(stdout) != 0) {
        perror("stdout");
        return 1;
    }
    return 0;
}
