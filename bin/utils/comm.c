/**
 * @file     comm.c
 * @brief    Ring 3 comm utility targeting POSIX.1-2024 XCU (-1, -2, -3)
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

/* need:: COMP_LIBC_0021 */

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr, "comm: usage: comm [-123] file1 file2\n");
}

/* read_next_line() returns 1 for a line, 0 at EOF, and -1 on a read error. */
static int read_next_line(FILE *fp, char **buf, size_t *cap) {
    ssize_t n = getline(buf, cap, fp);
    if (n < 0) {
        return ferror(fp) ? -1 : 0;
    }
    size_t len = (size_t)n;
    if (len > 0u && (*buf)[len - 1u] == '\n') {
        (*buf)[--len] = '\0';
    }
    return 1;
}

static void emit_col(int col, const char *s, int s1, int s2, int s3) {
    if ((col == 1 && s1) || (col == 2 && s2) || (col == 3 && s3)) {
        return;
    }
    int tabs = 0;
    if (col == 2 && !s1) {
        tabs = 1;
    } else if (col == 3) {
        tabs = (!s1 ? 1 : 0) + (!s2 ? 1 : 0);
    }
    for (int i = 0; i < tabs; i++) {
        (void)putchar('\t');
    }
    (void)fputs(s, stdout);
    (void)putchar('\n');
}

/*
 * main() compares two sorted files line by line and writes the three columns.
 * The -1, -2, and -3 options suppress one output column each. A - operand
 * selects stdin. A leading -- ends option processing. Open, read, and stdout
 * write errors and operand errors give status 2, and success gives status 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int s1 = 0;
    int s2 = 0;
    int s3 = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "123")) != -1) {
        if (opt == '1') {
            s1 = 1;
        } else if (opt == '2') {
            s2 = 1;
        } else if (opt == '3') {
            s3 = 1;
        } else {
            usage();
            return 2;
        }
    }
    if (argc - optind != 2) {
        usage();
        return 2;
    }

    const char *p1 = argv[optind];
    const char *p2 = argv[optind + 1];
    FILE *f1 = (strcmp(p1, "-") == 0) ? stdin : fopen(p1, "r");
    if (!f1) {
        perror(p1);
        return 2;
    }
    FILE *f2 = (strcmp(p2, "-") == 0) ? stdin : fopen(p2, "r");
    if (!f2) {
        perror(p2);
        if (f1 != stdin) {
            (void)fclose(f1);
        }
        return 2;
    }

    char *l1 = NULL;
    char *l2 = NULL;
    size_t c1 = 0u;
    size_t c2 = 0u;
    int rc = 0;
    int read_err = 0;
    const char *err_path = NULL;
    int h1 = read_next_line(f1, &l1, &c1);
    int h2 = 0;
    if (h1 < 0) {
        read_err = errno;
        err_path = p1;
        rc = 2;
    } else {
        h2 = read_next_line(f2, &l2, &c2);
        if (h2 < 0) {
            read_err = errno;
            err_path = p2;
            rc = 2;
        }
    }

    while (rc == 0 && (h1 == 1 || h2 == 1)) {
        if (h2 == 0) {
            emit_col(1, l1, s1, s2, s3);
            h1 = read_next_line(f1, &l1, &c1);
        } else if (h1 == 0) {
            emit_col(2, l2, s1, s2, s3);
            h2 = read_next_line(f2, &l2, &c2);
        } else {
            int cmp = strcoll(l1, l2);
            if (cmp < 0) {
                emit_col(1, l1, s1, s2, s3);
                h1 = read_next_line(f1, &l1, &c1);
            } else if (cmp > 0) {
                emit_col(2, l2, s1, s2, s3);
                h2 = read_next_line(f2, &l2, &c2);
            } else {
                emit_col(3, l1, s1, s2, s3);
                h1 = read_next_line(f1, &l1, &c1);
                if (h1 < 0) {
                    read_err = errno;
                    err_path = p1;
                    rc = 2;
                    break;
                }
                h2 = read_next_line(f2, &l2, &c2);
            }
        }
        if (h1 < 0) {
            read_err = errno;
            err_path = p1;
            rc = 2;
        } else if (h2 < 0) {
            read_err = errno;
            err_path = p2;
            rc = 2;
        }
    }

    free(l1);
    free(l2);
    if (err_path != NULL) {
        errno = read_err;
        perror(err_path);
    }
    if (f1 != stdin) {
        (void)fclose(f1);
    }
    if (f2 != stdin) {
        (void)fclose(f2);
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        rc = 2;
    }
    return rc;
}
