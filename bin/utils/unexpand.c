/**
 * @file     unexpand.c
 * @brief    Ring 3 unexpand utility targeting POSIX.1-2024 XCU (-a, -t)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

/* need:: COMP_LIBC_0023 */

#define MAX_TABS 64

static size_t g_tabs[MAX_TABS];
static size_t g_ntabs;

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr,
                  "unexpand: usage: unexpand [-a|-t tablist] [file ...]\n");
}

/* parse_num() reads one positive decimal number at *pp and advances it. */
static int parse_num(const char **pp, size_t *out) {
    const char *p = *pp;
    if (*p < '0' || *p > '9') {
        return -1;
    }
    size_t v = 0u;
    while (*p >= '0' && *p <= '9') {
        size_t digit = (size_t)(*p - '0');
        if (v > (SIZE_MAX - digit) / 10u) {
            return -1;
        }
        v = v * 10u + digit;
        p++;
    }
    *pp = p;
    *out = v;
    return v > 0u ? 0 : -1;
}

static int is_blank_ch(char c) {
    return c == ' ' || c == '\t';
}

/*
 * parse_tabs() fills g_tabs with the tab stop list. Each item is a positive
 * decimal column and the items must increase. Commas, spaces, and tabs join the
 * items, and a trailing comma or empty list gives -1.
 */
static int parse_tabs(const char *spec) {
    g_ntabs = 0u;
    const char *p = spec;
    while (is_blank_ch(*p)) {
        p++;
    }
    if (*p == '\0') {
        return -1;
    }
    for (;;) {
        if (g_ntabs >= MAX_TABS) {
            return -1;
        }
        size_t v = 0u;
        if (parse_num(&p, &v) != 0) {
            return -1;
        }
        if (g_ntabs > 0u && v <= g_tabs[g_ntabs - 1u]) {
            return -1;
        }
        g_tabs[g_ntabs++] = v;
        if (*p == '\0') {
            break;
        }
        if (*p == ',') {
            p++;
            while (is_blank_ch(*p)) {
                p++;
            }
            if (*p == '\0') {
                return -1; /* trailing comma */
            }
        } else if (is_blank_ch(*p)) {
            while (is_blank_ch(*p)) {
                p++;
            }
            if (*p == '\0') {
                break;
            }
            if (*p == ',') {
                p++;
                while (is_blank_ch(*p)) {
                    p++;
                }
                if (*p == '\0') {
                    return -1; /* trailing comma */
                }
            }
        } else {
            return -1;
        }
    }
    return 0;
}

/*
 * next_stop() stores the next tab stop past col and gives 1. It gives 0 when a
 * multiple tab stop list has no stop past col. The default and the single-stop
 * forms always have a next stop.
 */
static int next_stop(size_t col, size_t *out) {
    if (g_ntabs == 0u) {
        *out = col + (8u - (col % 8u));
        return 1;
    }
    if (g_ntabs == 1u) {
        *out = col + (g_tabs[0] - (col % g_tabs[0]));
        return 1;
    }
    for (size_t i = 0u; i < g_ntabs; i++) {
        if (g_tabs[i] > col) {
            *out = g_tabs[i];
            return 1;
        }
    }
    return 0;
}

/* tab_advance() gives the column after a tab character written at col. */
static size_t tab_advance(size_t col) {
    size_t ns = 0u;
    if (next_stop(col, &ns)) {
        return ns;
    }
    return col + 1u; /* past the last explicit tab stop */
}

/*
 * unexpand_line() converts one line without the newline. It converts the
 * leading blank runs by default and all blank runs of two or more blanks with
 * -a or -t. Each existing tab passes through unchanged. A trailing block of two
 * or more spaces becomes the maximum tabs plus the minimum spaces. A single
 * space never becomes a tab.
 */
static void unexpand_line(const char *s, size_t len, int convert_all) {
    size_t col = 0u;
    size_t i = 0u;
    int started = 0;
    mbstate_t st;
    memset(&st, 0, sizeof(st));
    while (i < len) {
        if (is_blank_ch(s[i])) {
            size_t j = i;
            while (j < len && is_blank_ch(s[j])) {
                j++;
            }
            size_t e = col;
            for (size_t k = i; k < j; k++) {
                e = (s[k] == '\t') ? tab_advance(e) : e + 1u;
            }
            int eligible = (j - i >= 2u) && (convert_all || !started);
            if (!eligible) {
                for (size_t k = i; k < j; k++) {
                    (void)putchar(s[k]);
                }
                col = e;
                i = j;
                continue;
            }
            size_t pos = col;
            size_t cur = col;
            size_t pending_spaces = 0u;
            for (size_t k = i; k < j; k++) {
                if (s[k] == ' ') {
                    cur++;
                    pending_spaces++;
                    size_t ns = 0u;
                    if (pending_spaces >= 2u && next_stop(pos, &ns) &&
                        ns == cur) {
                        (void)putchar('\t');
                        pos = cur;
                        pending_spaces = 0u;
                    }
                } else {
                    size_t target = tab_advance(cur);
                    size_t ns = 0u;
                    if (next_stop(pos, &ns) && ns <= target) {
                        while (next_stop(pos, &ns) && ns <= target) {
                            (void)putchar('\t');
                            pos = ns;
                        }
                        while (pos < target) {
                            (void)putchar(' ');
                            pos++;
                        }
                    } else {
                        while (pos < cur) {
                            (void)putchar(' ');
                            pos++;
                        }
                        (void)putchar('\t');
                        pos = target;
                    }
                    cur = target;
                    pending_spaces = 0u;
                }
            }
            if (pending_spaces >= 2u) {
                size_t ns = 0u;
                while (next_stop(pos, &ns) && ns <= cur) {
                    (void)putchar('\t');
                    pos = ns;
                }
            }
            while (pos < cur) {
                (void)putchar(' ');
                pos++;
            }
            col = e;
            i = j;
            continue;
        }
        started = 1;
        if (s[i] == '\b') {
            (void)putchar('\b');
            if (col > 0u) {
                col--;
            }
            i++;
        } else {
            size_t clen = mbrtowc(NULL, s + i, len - i, &st);
            if (clen == 0u) {
                clen = 1u;
            } else if (clen == (size_t)-1 || clen == (size_t)-2) {
                memset(&st, 0, sizeof(st));
                clen = 1u;
            }
            (void)fwrite(s + i, 1u, clen, stdout);
            col++;
            i += clen;
        }
    }
}

/* unexpand_stream() converts one stream and gives 0 on success or -1 on
 * error. */
static int unexpand_stream(FILE *fp, int convert_all) {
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
        unexpand_line(line, len, convert_all);
        if (had_nl) {
            (void)putchar('\n');
        }
    }
    free(line);
    return ferror(fp) ? -1 : 0;
}

/*
 * main() converts blank characters to tabs in each input line. The default
 * converts only the leading blanks of each line with 8-column stops. The -a
 * option converts every run of two or more blanks. The -t option sets the tab
 * stops and implies -a. A - operand selects stdin and a leading -- ends option
 * processing. Option, tablist, read, and stdout write errors give status 1, and
 * success gives 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int convert_all = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "at:")) != -1) {
        if (opt == 'a') {
            convert_all = 1;
        } else if (opt == 't') {
            if (parse_tabs(optarg) != 0) {
                usage();
                return 1;
            }
            convert_all = 1; /* -t implies -a per POSIX.1-2024 */
        } else {
            usage();
            return 1;
        }
    }
    int rc = 0;
    if (optind >= argc) {
        if (unexpand_stream(stdin, convert_all) != 0) {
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
            if (unexpand_stream(fp, convert_all) != 0) {
                perror(argv[i]);
                rc = 1;
            }
            if (fp != stdin) {
                (void)fclose(fp);
            }
        }
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        perror("stdout");
        rc = 1;
    }
    return rc;
}
