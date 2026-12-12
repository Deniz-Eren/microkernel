/**
 * @file     readlink.c
 * @brief    POSIX.1-2024 XCU readlink utility (display symlink target)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* need:: COMP_IPC_0017 */

static int usage_error(void) {
    (void)fputs("readlink: usage: readlink [-n] file\n", stderr);
    return 1;
}

static int stdout_error(void) {
    perror("stdout");
    return 1;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    opterr = 0;
    int no_nl = 0;
    int c;
    while ((c = getopt(argc, argv, "n")) != -1) {
        if (c == 'n') {
            no_nl = 1;
        } else {
            return usage_error();
        }
    }
    if (argc - optind != 1) {
        return usage_error();
    }

    size_t cap = 64u;
    char *buf = malloc(cap);
    if (buf == NULL) {
        perror("readlink");
        return 1;
    }
    ssize_t n = -1;
    for (;;) {
        n = readlink(argv[optind], buf, cap);
        if (n < 0) {
            perror(argv[optind]);
            free(buf);
            return 1;
        }
        if ((size_t)n < cap) {
            break;
        }
        if (cap > (size_t)SSIZE_MAX / 2u) {
            errno = ENOMEM;
            perror("readlink");
            free(buf);
            return 1;
        }
        cap *= 2u;
        char *nb = realloc(buf, cap);
        if (nb == NULL) {
            perror("readlink");
            free(buf);
            return 1;
        }
        buf = nb;
    }

    int rc = 0;
    if (fwrite(buf, 1u, (size_t)n, stdout) != (size_t)n ||
        (!no_nl && fputc('\n', stdout) == EOF)) {
        rc = stdout_error();
    }
    free(buf);
    if (rc != 0) {
        return rc;
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        return stdout_error();
    }
    return 0;
}
