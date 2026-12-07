/**
 * @file     uniq.c
 * @brief    Ring 3 uniq utility targeting POSIX.1-2024 XCU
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
#include <strings.h>
#include <unistd.h>
#include <wchar.h>

/* need:: COMP_LIBC_0020 */

/* usage() writes the standard usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr,
                  "uniq: usage: uniq [-c|-d|-u] [-f fields] [-i] [-s char] "
                  "[input_file [output_file]]\n");
}

/*
 * parse_count() reads a non-negative decimal number. It accepts digits only,
 * and the value must fit in a long. It returns -1 for an empty string, a sign,
 * a non-digit, or an overflow.
 */
static long parse_count(const char *s) {
    if (s[0] < '0' || s[0] > '9') {
        return -1L;
    }
    long v = 0L;
    for (const char *p = s; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            return -1L;
        }
        if (v > (LONG_MAX - (long)(*p - '0')) / 10L) {
            return -1L;
        }
        v = v * 10L + (long)(*p - '0');
    }
    return v;
}

/*
 * skip_fields_key() returns the key start after fields fields. A field is zero
 * or more <blank> characters followed by zero or more non-<blank> characters.
 * Any <blank> characters after a field stay in the key.
 */
static const char *skip_fields_key(const char *p, long fields) {
    for (long f = 0L; f < fields; f++) {
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        while (*p != '\0' && *p != ' ' && *p != '\t') {
            p++;
        }
    }
    return p;
}

/*
 * skip_chars_key() returns the key start after chars characters. The function
 * decodes each character with mbrtowc(), so one multibyte character counts as
 * one character. An invalid or incomplete sequence skips one byte and resets
 * the shift state so raw high bytes work in the C locale.
 */
static const char *skip_chars_key(const char *p, long chars) {
    if (chars <= 0L) {
        return p;
    }
    mbstate_t st;
    memset(&st, 0, sizeof(st));
    for (long c = 0L; c < chars && *p != '\0'; c++) {
        size_t rem = strlen(p);
        if (rem > MB_LEN_MAX) {
            rem = MB_LEN_MAX;
        }
        wchar_t wc;
        size_t n = mbrtowc(&wc, p, rem, &st);
        if (n == 0u) {
            break;
        }
        if (n == (size_t)-1 || n == (size_t)-2) {
            memset(&st, 0, sizeof(st));
            n = 1u;
        }
        p += n;
    }
    return p;
}

/* lines_equal() compares the two keys with strcoll() or case folding. */
static int lines_equal(const char *a, const char *b, long skip_fields,
                       long skip_chars, int ignore_case) {
    const char *ka =
        skip_chars_key(skip_fields_key(a, skip_fields), skip_chars);
    const char *kb =
        skip_chars_key(skip_fields_key(b, skip_fields), skip_chars);
    return ignore_case ? (strcasecmp(ka, kb) == 0) : (strcoll(ka, kb) == 0);
}

/*
 * emit_line() writes one output line when the -d and -u filters allow it. The
 * two filters together suppress every line. The -c option prefixes the count.
 */
static void emit_line(FILE *out, const char *line, unsigned long count,
                      int opt_c, int opt_d, int opt_u) {
    if (opt_d && count < 2ul) {
        return;
    }
    if (opt_u && count != 1ul) {
        return;
    }
    if (opt_c) {
        (void)fprintf(out, "%lu %s\n", count, line);
    } else {
        (void)fprintf(out, "%s\n", line);
    }
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int opt_c = 0;
    int opt_d = 0;
    int opt_u = 0;
    int opt_i = 0;
    long skip_fields = 0L;
    long skip_chars = 0L;
    opterr = 0;
    int opt;
    while ((opt = getopt(argc, argv, "cduif:s:")) != -1) {
        switch (opt) {
        case 'c':
            opt_c = 1;
            break;
        case 'd':
            opt_d = 1;
            break;
        case 'u':
            opt_u = 1;
            break;
        case 'i':
            opt_i = 1;
            break;
        case 'f': {
            long v = parse_count(optarg);
            if (v < 0L) {
                usage();
                return 1;
            }
            skip_fields = v;
            break;
        }
        case 's': {
            long v = parse_count(optarg);
            if (v < 0L) {
                usage();
                return 1;
            }
            skip_chars = v;
            break;
        }
        default:
            usage();
            return 1;
        }
    }
    if (argc - optind > 2) {
        usage();
        return 1;
    }

    FILE *in = stdin;
    const char *in_name = "stdin";
    if (optind < argc && strcmp(argv[optind], "-") != 0) {
        in_name = argv[optind];
        in = fopen(in_name, "r");
        if (in == NULL) {
            perror(in_name);
            return 1;
        }
    }
    FILE *out = stdout;
    if (optind + 1 < argc && strcmp(argv[optind + 1], "-") != 0) {
        out = fopen(argv[optind + 1], "w");
        if (out == NULL) {
            perror(argv[optind + 1]);
            if (in != stdin) {
                (void)fclose(in);
            }
            return 1;
        }
    }

    char *prev = NULL;
    unsigned long count = 0ul;
    char *line = NULL;
    size_t lcap = 0u;
    int rc = 0;
    ssize_t n;
    while ((n = getline(&line, &lcap, in)) >= 0) {
        size_t len = (size_t)n;
        if (len > 0u && line[len - 1u] == '\n') {
            line[--len] = '\0';
        }
        if (prev && lines_equal(prev, line, skip_fields, skip_chars, opt_i)) {
            count++;
            continue;
        }
        if (prev) {
            emit_line(out, prev, count, opt_c, opt_d, opt_u);
            free(prev);
        }
        prev = (char *)malloc(len + 1u);
        if (prev == NULL) {
            rc = 1;
            break;
        }
        memcpy(prev, line, len + 1u);
        count = 1ul;
    }
    if (rc == 0 && prev) {
        emit_line(out, prev, count, opt_c, opt_d, opt_u);
        free(prev);
        prev = NULL;
    }
    free(line);
    free(prev);
    if (ferror(in)) {
        (void)fprintf(stderr, "uniq: %s: read error\n", in_name);
        rc = 1;
    }
    if (in != stdin) {
        (void)fclose(in);
    }
    if (ferror(out)) {
        (void)fprintf(stderr, "uniq: write error\n");
        rc = 1;
    } else if (fflush(out) != 0) {
        (void)fprintf(stderr, "uniq: write error\n");
        rc = 1;
    }
    if (out != stdout && fclose(out) != 0) {
        (void)fprintf(stderr, "uniq: close error\n");
        rc = 1;
    }
    return rc;
}
