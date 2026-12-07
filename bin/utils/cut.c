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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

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
 * parse_ranges() fills g_ranges with comma- or blank-separated list items. Each
 * item is n, n-, -m, or n-m with n and m positive and m not less than n. An
 * open-ended item stores SIZE_MAX as hi. A bad item gives -1.
 */
static int parse_ranges(const char *spec) {
    g_nranges = 0u;
    const char *p = spec;
    while (is_blank_ch(*p)) {
        p++;
    }
    if (*p == '\0') {
        return -1;
    }
    for (;;) {
        if (g_nranges >= MAX_RANGES) {
            return -1;
        }
        size_t lo = 1u;
        size_t hi = SIZE_MAX;
        if (*p == '-') {
            p++;
            if (parse_num(&p, &hi) != 0) {
                return -1;
            }
        } else {
            if (parse_num(&p, &lo) != 0) {
                return -1;
            }
            hi = lo;
            if (*p == '-') {
                p++;
                if (*p >= '0' && *p <= '9') {
                    if (parse_num(&p, &hi) != 0 || hi < lo) {
                        return -1;
                    }
                } else {
                    hi = SIZE_MAX;
                }
            }
        }
        g_ranges[g_nranges].lo = lo;
        g_ranges[g_nranges].hi = hi;
        g_nranges++;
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

static size_t next_char_len(const char *s, size_t rem, mbstate_t *st) {
    size_t clen = mbrtowc(NULL, s, rem, st);
    if (clen == 0u) {
        return 1u;
    }
    if (clen == (size_t)-1 || clen == (size_t)-2) {
        memset(st, 0, sizeof(*st));
        return 1u;
    }
    return clen;
}

static int line_has_delim(const char *line, size_t len, const char *delim,
                          size_t delim_len) {
    if (delim_len == 1u) {
        return memchr(line, (unsigned char)delim[0], len) != NULL;
    }
    for (size_t i = 0u; i + delim_len <= len; i++) {
        if (memcmp(line + i, delim, delim_len) == 0) {
            return 1;
        }
    }
    return 0;
}

/* cut_stream() cuts one stream and gives 0 on success or -1 on a read error. */
static int cut_stream(FILE *fp, int mode, int no_split, const char *delim,
                      size_t delim_len, int suppress) {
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
        if (mode == 'b' && !no_split) {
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
        if (mode == 'b' || mode == 'c') {
            mbstate_t st;
            memset(&st, 0, sizeof(st));
            size_t pos = 0u;
            size_t i = 0u;
            while (i < len) {
                size_t clen = next_char_len(line + i, len - i, &st);
                pos++;
                size_t key = (mode == 'c') ? pos : (i + clen);
                if (is_selected(key)) {
                    (void)fwrite(line + i, 1u, clen, stdout);
                }
                i += clen;
            }
            if (had_nl) {
                (void)putchar('\n');
            }
            continue;
        }
        /* Field mode (-f). */
        if (!line_has_delim(line, len, delim, delim_len)) {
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
        size_t i = 0u;
        while (i < len) {
            if (i + delim_len <= len &&
                memcmp(line + i, delim, delim_len) == 0) {
                if (is_selected(field)) {
                    if (printed) {
                        (void)fwrite(delim, 1u, delim_len, stdout);
                    }
                    if (i > start) {
                        (void)fwrite(line + start, 1u, i - start, stdout);
                    }
                    printed = 1;
                }
                field++;
                i += delim_len;
                start = i;
            } else {
                i++;
            }
        }
        if (is_selected(field)) {
            if (printed) {
                (void)fwrite(delim, 1u, delim_len, stdout);
            }
            if (len > start) {
                (void)fwrite(line + start, 1u, len - start, stdout);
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
 * single-character delimiter for -f, -s suppresses lines without a delimiter,
 * and -n applies only to -b. A - operand selects stdin. A leading -- ends
 * option processing. Option, list, read, and stdout write errors give status 1,
 * and success gives status 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int mode = 0;
    const char *list = NULL;
    char delim_buf[8] = {'\t'};
    size_t delim_len = 1u;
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
        case 'd': {
            have_d = 1;
            size_t dlen = strlen(optarg);
            if (dlen == 0u || dlen > sizeof(delim_buf)) {
                (void)fprintf(stderr, "cut: delimiter must be one character\n");
                return 1;
            }
            mbstate_t st;
            memset(&st, 0, sizeof(st));
            size_t clen = mbrtowc(NULL, optarg, dlen, &st);
            if (clen == (size_t)-1 || clen == (size_t)-2) {
                if (dlen != 1u) {
                    (void)fprintf(stderr,
                                  "cut: delimiter must be one character\n");
                    return 1;
                }
                clen = 1u;
            } else if (clen != dlen) {
                (void)fprintf(stderr, "cut: delimiter must be one character\n");
                return 1;
            }
            memcpy(delim_buf, optarg, clen);
            delim_len = clen;
            break;
        }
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
        if (cut_stream(stdin, mode, have_n, delim_buf, delim_len, suppress) !=
            0) {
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
            if (cut_stream(fp, mode, have_n, delim_buf, delim_len, suppress) !=
                0) {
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
