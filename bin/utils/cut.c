/**
 * @file     cut.c
 * @brief    Ring 3 cut utility targeting POSIX.1-2024 XCU (-b, -c, -f, -d, -s)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_LIBC_0020 */

#define MAX_RANGES 128

typedef struct {
    size_t lo;
    size_t hi; /* SIZE_MAX = open-ended */
} cut_range_t;

static cut_range_t g_ranges[MAX_RANGES];
static size_t g_nranges;

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr, "cut: usage: cut -b list [-n] | -c list | -f list "
                          "[-d delim] [-s] [file ...]\n");
}

/* parse_num() reads one positive decimal number at *pp and advances it. */
static int parse_num(const char **pp, size_t *out) {
    const char *p = *pp;
    if (*p < '0' || *p > '9') {
        return -1;
    }
    size_t v = 0u;
    while (*p >= '0' && *p <= '9') {
        if (v > SIZE_MAX / 10u) {
            return -1;
        }
        v = v * 10u + (size_t)(*p - '0');
        p++;
    }
    *pp = p;
    *out = v;
    return v > 0u ? 0 : -1;
}

/*
 * parse_ranges() fills g_ranges with the comma-separated list items. Each item
 * is n, n-, or n-m with n and m positive and m not less than n. An open-ended
 * item stores SIZE_MAX as hi. A bad item gives -1.
 */
static int parse_ranges(const char *spec) {
    g_nranges = 0u;
    const char *p = spec;
    while (*p != '\0') {
        if (g_nranges >= MAX_RANGES) {
            return -1;
        }
        size_t lo = 0u;
        if (parse_num(&p, &lo) != 0) {
            return -1;
        }
        size_t hi = lo;
        int open_end = 0;
        if (*p == '-') {
            p++;
            if (*p >= '0' && *p <= '9') {
                if (parse_num(&p, &hi) != 0 || hi < lo) {
                    return -1;
                }
            } else {
                open_end = 1;
            }
        }
        g_ranges[g_nranges].lo = lo;
        g_ranges[g_nranges].hi = open_end ? (size_t)-1 : hi;
        g_nranges++;
        if (*p == '\0') {
            break;
        }
        if (*p != ',') {
            return -1;
        }
        p++;
        if (*p == '\0') {
            return -1; /* trailing comma */
        }
    }
    return g_nranges > 0u ? 0 : -1;
}

static int is_selected(size_t pos) {
    for (size_t i = 0u; i < g_nranges; i++) {
        if (pos >= g_ranges[i].lo && pos <= g_ranges[i].hi) {
            return 1;
        }
    }
    return 0;
}

/* cut_stream() cuts one stream and gives 0 on success or -1 on a read error. */
static int cut_stream(FILE *fp, int mode, char delim, int suppress) {
    char *line = NULL;
    size_t cap = 0u;
    ssize_t n;
    while ((n = getline(&line, &cap, fp)) >= 0) {
        size_t len = (size_t)n;
        int had_nl = 0;
        if (len > 0u && line[len - 1u] == '\n') {
            len--;
            had_nl = 1;
        }
        if (mode == 'b' || mode == 'c') {
            for (size_t i = 0u; i < len; i++) {
                if (is_selected(i + 1u)) {
                    (void)putchar((unsigned char)line[i]);
                }
            }
            if (had_nl) {
                (void)putchar('\n');
            }
            continue;
        }
        /* Field mode (-f). */
        int has_delim = (memchr(line, delim, len) != NULL);
        if (!has_delim) {
            if (!suppress) {
                if (len > 0u) {
                    (void)fwrite(line, 1u, len, stdout);
                }
                if (had_nl) {
                    (void)putchar('\n');
                }
            }
            continue;
        }
        size_t field = 1u;
        size_t start = 0u;
        int printed = 0;
        for (size_t i = 0u; i <= len; i++) {
            if (i == len || (unsigned char)line[i] == (unsigned char)delim) {
                if (is_selected(field)) {
                    if (printed) {
                        (void)putchar(delim);
                    }
                    if (i > start) {
                        (void)fwrite(line + start, 1u, i - start, stdout);
                    }
                    printed = 1;
                }
                field++;
                start = i + 1u;
            }
        }
        if (had_nl) {
            (void)putchar('\n');
        }
    }
    free(line);
    return ferror(fp) ? -1 : 0;
}

/*
 * main() writes selected byte, character, or field ranges from each input line.
 * Exactly one of -b, -c, and -f names a range list. The -d option sets a
 * one-byte delimiter for -f, -s suppresses lines without a delimiter, and -n
 * applies only to -b. A - operand selects stdin. A leading -- ends option
 * processing. Option, list, read, and stdout write errors give status 1, and
 * success gives status 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int mode = 0;
    const char *list = NULL;
    char delim = '\t';
    int have_n = 0;
    int have_d = 0;
    int have_s = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "b:c:d:f:ns")) != -1) {
        switch (opt) {
        case 'b':
        case 'c':
        case 'f':
            if (mode != 0) {
                usage();
                return 1;
            }
            mode = opt;
            list = optarg;
            break;
        case 'd':
            have_d = 1;
            if (optarg[0] == '\0' || optarg[1] != '\0') {
                (void)fprintf(stderr, "cut: delimiter must be one byte\n");
                return 1;
            }
            delim = optarg[0];
            break;
        case 'n':
            have_n = 1;
            break;
        case 's':
            have_s = 1;
            break;
        default:
            usage();
            return 1;
        }
    }
    if (mode == 0 || (have_n && mode != 'b') ||
        (mode != 'f' && (have_d || have_s))) {
        usage();
        return 1;
    }
    if (parse_ranges(list) != 0) {
        usage();
        return 1;
    }
    int suppress = have_s;
    int rc = 0;
    if (optind >= argc) {
        if (cut_stream(stdin, mode, delim, suppress) != 0) {
            perror("stdin");
            rc = 1;
        }
    } else {
        for (int i = optind; i < argc; i++) {
            FILE *fp =
                (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
            if (!fp) {
                perror(argv[i]);
                rc = 1;
                continue;
            }
            if (cut_stream(fp, mode, delim, suppress) != 0) {
                perror(argv[i]);
                rc = 1;
            }
            if (fp != stdin) {
                (void)fclose(fp);
            }
        }
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        rc = 1;
    }
    return rc;
}
