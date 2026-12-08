/**
 * @file     wc.c
 * @brief    Ring 3 wc utility targeting POSIX.1-2024 XCU (-c, -l, -m, -w)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>

/* need:: COMP_PROC_0007 */

struct wc_counts {
    unsigned long lines;
    unsigned long words;
    unsigned long bytes;
    unsigned long chars;
};

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr, "wc: usage: wc [-c|-m] [-lw] [file ...]\n");
}

/*
 * count_stream() counts lines, words, bytes, and characters on one stream. It
 * counts a line at each '\n' byte and a word between whitespace runs. It
 * decodes characters with mbrtowc() and one persistent mbstate_t, counts an
 * embedded NUL byte as one character, and counts each invalid byte as one
 * character. A single-byte locale decodes bytes one by one, so iswspace()
 * matches the single-byte whitespace classification. An incomplete sequence at
 * a chunk boundary stays in the mbstate_t until the next chunk completes it. It
 * gives 0 on success and -1 on a read error.
 */
static int count_stream(FILE *fp, struct wc_counts *cnt) {
    unsigned char buf[BUFSIZ];
    mbstate_t st;
    memset(&st, 0, sizeof st);
    int in_word = 0;
    int pending = 0; /* an incomplete sequence sits in the shift state */
    unsigned long lines = 0;
    unsigned long words = 0;
    unsigned long bytes = 0;
    unsigned long chars = 0;
    for (;;) {
        size_t got = fread(buf, 1, sizeof buf, fp);
        bytes += got;
        if (got == 0) {
            if (pending != 0) {
                chars++; /* an incomplete sequence at EOF is one character */
            }
            break;
        }
        size_t i = 0;
        while (i < got) {
            wchar_t wc;
            size_t r = mbrtowc(&wc, (const char *)(buf + i), got - i, &st);
            int valid;
            size_t adv;
            pending = 0;
            if (r == 0) {
                adv = 1;
                wc = L'\0';
                valid = 1; /* an embedded NUL byte is one character */
            } else if (r == (size_t)-1) {
                memset(&st, 0, sizeof st);
                adv = 1;
                valid = 0; /* one invalid byte counts as one character */
            } else if (r == (size_t)-2) {
                /* the shift state consumed the rest of this chunk */
                pending = 1;
                break;
            } else {
                adv = r;
                valid = 1;
            }
            chars++;
            if (valid && iswspace(wc)) {
                in_word = 0;
            } else if (!in_word) {
                in_word = 1;
                words++;
            }
            if (valid && wc == L'\n') {
                lines++;
            }
            i += adv;
        }
    }
    if (ferror(fp) != 0) {
        return -1;
    }
    cnt->lines = lines;
    cnt->words = words;
    cnt->bytes = bytes;
    cnt->chars = chars;
    return 0;
}

static void print_counts(int show_l, int show_w, int show_count,
                         unsigned long lines, unsigned long words,
                         unsigned long count, const char *name) {
    int first = 1;
    if (show_l) {
        (void)printf("%lu", lines);
        first = 0;
    }
    if (show_w) {
        (void)printf("%s%lu", first ? "" : " ", words);
        first = 0;
    }
    if (show_count) {
        (void)printf("%s%lu", first ? "" : " ", count);
    }
    if (name != NULL) {
        (void)printf(" %s", name);
    }
    (void)putchar('\n');
}

/*
 * main() counts lines, words, bytes, and characters for each input. The default
 * reports lines, words, and bytes. The -l, -w, -c, and -m options select single
 * fields, and -c and -m exclude each other. A - operand selects stdin and a
 * leading -- ends option processing. Multiple file operands give a total line.
 * Option, input, and stdout errors give status 1 and success gives 0.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int show_l = 0;
    int show_w = 0;
    int show_bytes = 0;
    int show_chars = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "clmw")) != -1) {
        if (opt == 'c') {
            show_bytes = 1;
        } else if (opt == 'l') {
            show_l = 1;
        } else if (opt == 'm') {
            show_chars = 1;
        } else if (opt == 'w') {
            show_w = 1;
        } else {
            usage();
            return 1;
        }
    }
    if (show_bytes != 0 && show_chars != 0) {
        usage();
        return 1;
    }
    if (!show_l && !show_w && !show_bytes && !show_chars) {
        show_l = 1;
        show_w = 1;
        show_bytes = 1;
    }
    int show_count = show_bytes | show_chars;
    int rc = 0;
    if (optind >= argc) {
        struct wc_counts cnt;
        if (count_stream(stdin, &cnt) != 0) {
            perror("stdin");
            rc = 1;
        } else {
            print_counts(show_l, show_w, show_count, cnt.lines, cnt.words,
                         show_bytes ? cnt.bytes : cnt.chars, NULL);
        }
    } else {
        int nfiles = argc - optind;
        unsigned long tl = 0;
        unsigned long tw = 0;
        unsigned long tc = 0;
        for (int i = optind; i < argc; i++) {
            FILE *fp =
                (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
            if (!fp) {
                perror(argv[i]);
                rc = 1;
                continue;
            }
            struct wc_counts cnt;
            int err = count_stream(fp, &cnt) != 0;
            if (fp != stdin) {
                (void)fclose(fp);
            }
            if (err) {
                perror(argv[i]);
                rc = 1;
                continue;
            }
            print_counts(show_l, show_w, show_count, cnt.lines, cnt.words,
                         show_bytes ? cnt.bytes : cnt.chars, argv[i]);
            tl += cnt.lines;
            tw += cnt.words;
            tc += show_bytes ? cnt.bytes : cnt.chars;
        }
        if (nfiles > 1) {
            print_counts(show_l, show_w, show_count, tl, tw, tc, "total");
        }
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        rc = 1;
    }
    return rc;
}
