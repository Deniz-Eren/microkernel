/**
 * @file     cmp.c
 * @brief    Ring 3 cmp utility targeting POSIX.1-2024 XCU (-l, -s)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <nl_types.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_LIBC_0021 */

#define CMP_MSG_SET 1
#define CMP_MSG_USAGE 1

/* usage() writes the catalog usage diagnostic to stderr. */
static void usage(nl_catd catd) {
    const char *msg = catgets(catd, CMP_MSG_SET, CMP_MSG_USAGE,
                              "cmp: usage: cmp [-l | -s] file1 file2");
    (void)fprintf(stderr, "%s\n", msg);
}

/* close_cat() closes the message catalog when catopen() succeeded. */
static void close_cat(nl_catd catd) {
    if (catd != (nl_catd)-1) {
        (void)catclose(catd);
    }
}

/*
 * main() compares two files byte by byte. The default mode reports the first
 * difference on stdout. The -l mode reports every differing byte. The -s mode
 * reports through the exit status only. A stdout write failure gives status 2,
 * and operand errors give status 2.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    nl_catd catd = catopen("cmp", NL_CAT_LOCALE);

    int opt_l = 0;
    int opt_s = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "ls")) != -1) {
        if (opt == 'l') {
            opt_l = 1;
        } else if (opt == 's') {
            opt_s = 1;
        } else {
            usage(catd);
            close_cat(catd);
            return 2;
        }
    }
    if (opt_l && opt_s) {
        usage(catd);
        close_cat(catd);
        return 2;
    }
    if (argc - optind != 2) {
        usage(catd);
        close_cat(catd);
        return 2;
    }

    const char *n1 = argv[optind];
    const char *n2 = argv[optind + 1];
    FILE *f1 = (strcmp(n1, "-") == 0) ? stdin : fopen(n1, "rb");
    if (!f1) {
        if (!opt_s) {
            perror(n1);
        }
        close_cat(catd);
        return 2;
    }
    FILE *f2 = (strcmp(n2, "-") == 0) ? stdin : fopen(n2, "rb");
    if (!f2) {
        if (!opt_s) {
            perror(n2);
        }
        if (f1 != stdin) {
            (void)fclose(f1);
        }
        close_cat(catd);
        return 2;
    }

    unsigned long long byte_pos = 1ULL;
    unsigned long long line_no = 1ULL;
    int rc = 0;
    for (;;) {
        int c1 = fgetc(f1);
        if (ferror(f1)) {
            if (!opt_s) {
                perror(n1);
            }
            rc = 2;
            break;
        }
        int c2 = fgetc(f2);
        if (ferror(f2)) {
            if (!opt_s) {
                perror(n2);
            }
            rc = 2;
            break;
        }
        if (c1 == EOF && c2 == EOF) {
            break;
        }
        if (c1 == EOF || c2 == EOF) {
            rc = 1;
            if (!opt_s) {
                (void)fprintf(stderr, "cmp: EOF on %s\n",
                              (c1 == EOF) ? n1 : n2);
            }
            break;
        }
        if (c1 != c2) {
            rc = 1;
            if (opt_s) {
                break;
            }
            if (opt_l) {
                (void)printf("%llu %o %o\n", byte_pos, (unsigned)c1,
                             (unsigned)c2);
            } else {
                (void)printf("%s %s differ: char %llu, line %llu\n", n1, n2,
                             byte_pos, line_no);
                break;
            }
        }
        if (c1 == '\n') {
            line_no++;
        }
        byte_pos++;
    }

    if (f1 != stdin) {
        (void)fclose(f1);
    }
    if (f2 != stdin) {
        (void)fclose(f2);
    }
    int status = rc;
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        status = 2;
    }
    close_cat(catd);
    return status;
}
