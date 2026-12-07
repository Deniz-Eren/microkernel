/**
 * @file     expand.c
 * @brief    Ring 3 expand utility targeting POSIX.1-2024 XCU (-t tablist)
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
    (void)fprintf(stderr, "expand: usage: expand [-t tablist] [file ...]\n");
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

/* spaces_for_tab() gives the space count from col to the next tab stop. */
static size_t spaces_for_tab(size_t col) {
    if (g_ntabs == 0u) {
        return 8u - (col % 8u);
    }
    if (g_ntabs == 1u) {
        return g_tabs[0] - (col % g_tabs[0]);
    }
    for (size_t i = 0u; i < g_ntabs; i++) {
        if (g_tabs[i] > col) {
            return g_tabs[i] - col;
        }
    }
    return 1u; /* past last explicit tab stop */
}

/* expand_stream() expands one stream and gives 0 on success or -1 on error. */
static int expand_stream(FILE *fp) {
    char *line = NULL;
    size_t cap = 0u;
    ssize_t n;
    while ((n = getline(&line, &cap, fp)) >= 0) {
        size_t len = (size_t)n;
        size_t col = 0u;
        mbstate_t st;
        memset(&st, 0, sizeof(st));
        size_t i = 0u;
        while (i < len) {
            unsigned char b = (unsigned char)line[i];
            if (b == '\t') {
                size_t sp = spaces_for_tab(col);
                for (size_t k = 0u; k < sp; k++) {
                    (void)putchar(' ');
                }
                col += sp;
                i++;
            } else if (b == '\n') {
                (void)putchar('\n');
                col = 0u;
                i++;
            } else if (b == '\b') {
                (void)putchar('\b');
                if (col > 0u) {
                    col--;
                }
                i++;
            } else {
                size_t clen = mbrtowc(NULL, line + i, len - i, &st);
                if (clen == 0u) {
                    clen = 1u;
                } else if (clen == (size_t)-1 || clen == (size_t)-2) {
                    memset(&st, 0, sizeof(st));
                    clen = 1u;
                }
                (void)fwrite(line + i, 1u, clen, stdout);
                col++;
                i += clen;
            }
        }
    }
    free(line);
    return ferror(fp) ? -1 : 0;
}

/*
 * main() replaces each horizontal tab with spaces to the next tab stop. The -t
 * option sets a uniform width or a strictly increasing tab stop list. A -
 * operand selects stdin and a leading -- ends option processing. Option,
 * tablist, read, and stdout write errors give status 1, and success gives 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "t:")) != -1) {
        if (opt == 't') {
            if (parse_tabs(optarg) != 0) {
                usage();
                return 1;
            }
        } else {
            usage();
            return 1;
        }
    }
    int rc = 0;
    if (optind >= argc) {
        if (expand_stream(stdin) != 0) {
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
            if (expand_stream(fp) != 0) {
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
