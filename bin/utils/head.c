/**
 * @file     head.c
 * @brief    Ring 3 head utility targeting POSIX.1-2024 XCU (-c and -n counts)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_PROC_0007 */

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr,
                  "head: usage: head [-c number|-n number] [file ...]\n");
}

/* parse_num() gives one positive decimal integer from s, or -1 on a bad form.
 */
static long parse_num(const char *s) {
    long v = 0;
    if (s[0] < '0' || s[0] > '9') {
        return -1;
    }
    for (const char *p = s; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            return -1;
        }
        long digit = (long)(*p - '0');
        if (v > (LONG_MAX - digit) / 10) {
            return -1;
        }
        v = v * 10 + digit;
    }
    return v > 0 ? v : -1;
}

/*
 * head_stream() copies at most limit lines or bytes from fp. A -c count counts
 * bytes and a -n count counts newline-terminated lines, so a final line without
 * a newline still copies in full. Give 0 on success, -1 on an input read error,
 * or 1 on an output write error.
 */
static int head_stream(FILE *fp, long limit, int by_bytes) {
    long count = 0;
    int ch;
    while (count < limit && (ch = fgetc(fp)) != EOF) {
        if (putchar(ch) == EOF) {
            return 1;
        }
        if (by_bytes != 0) {
            count++;
        } else if (ch == '\n') {
            count++;
        }
    }
    return ferror(fp) ? -1 : 0;
}

/*
 * main() copies the first lines or bytes of each input. The -c option counts
 * bytes and the -n option counts lines, and the default is 10 lines. A -
 * operand selects stdin and a leading -- ends option processing. Each output
 * after the first carries a leading newline before its "==> name <==" header.
 * Option, count, read, and stdout write errors give status 1, and success gives
 * 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    long limit = 10;
    int by_bytes = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "c:n:")) != -1) {
        if (opt != 'c' && opt != 'n') {
            usage();
            return 1;
        }
        long v = parse_num(optarg);
        if (v < 0) {
            usage();
            return 1;
        }
        limit = v;
        by_bytes = (opt == 'c') ? 1 : 0;
    }
    int rc = 0;
    if (optind >= argc) {
        int st = head_stream(stdin, limit, by_bytes);
        if (st < 0) {
            perror("stdin");
            rc = 1;
        } else if (st > 0) {
            rc = 1;
        }
    } else {
        int multi = (argc - optind) > 1;
        int wrote_header = 0;
        for (int i = optind; i < argc; i++) {
            int is_stdin = (strcmp(argv[i], "-") == 0);
            FILE *fp = is_stdin ? stdin : fopen(argv[i], "r");
            if (!fp) {
                perror(argv[i]);
                rc = 1;
                continue;
            }
            if (multi) {
                if (wrote_header) {
                    (void)putchar('\n');
                }
                (void)printf("==> %s <==\n", argv[i]);
                wrote_header = 1;
            }
            int st = head_stream(fp, limit, by_bytes);
            if (st < 0) {
                perror(is_stdin ? "stdin" : argv[i]);
                rc = 1;
            } else if (st > 0) {
                rc = 1;
            }
            if (!is_stdin) {
                (void)fclose(fp);
            }
        }
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        rc = 1;
    }
    return rc;
}
