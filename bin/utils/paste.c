/**
 * @file     paste.c
 * @brief    Ring 3 paste utility targeting POSIX.1-2024 XCU (-d, -s)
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
#include <wchar.h>

/* need:: COMP_LIBC_0020 */

#define MAX_DELIMS 256
#define DELIM_STORAGE 512

/*
 * g_delim_bytes stores the raw delimiter bytes. g_delim_off and g_delim_len
 * give the offset and length of each element. An element with length 0 is the
 * empty string delimiter from the \0 escape.
 */
static char g_delim_bytes[DELIM_STORAGE];
static size_t g_delim_off[MAX_DELIMS];
static size_t g_delim_len[MAX_DELIMS];
static size_t g_ndelims;

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr, "paste: usage: paste [-s] [-d list] file ...\n");
}

/* write_delim() writes element idx of the list circularly to stdout. */
static void write_delim(size_t idx) {
    size_t e = idx % g_ndelims;
    if (g_delim_len[e] > 0u) {
        (void)fwrite(g_delim_bytes + g_delim_off[e], 1u, g_delim_len[e],
                     stdout);
    }
}

/*
 * parse_delims() fills the global list from the -d argument. It reads the
 * \n, \t, \\, and \0 escapes, where \0 gives the empty string delimiter. It
 * decodes each other element with mbrtowc(), so a multibyte character is one
 * element. It gives the element count or 0 for an empty list.
 */
static size_t parse_delims(const char *spec) {
    g_ndelims = 0u;
    size_t pos = 0u;
    const char *p = spec;
    mbstate_t st;
    memset(&st, 0, sizeof(st));
    while (*p != '\0') {
        if (g_ndelims >= MAX_DELIMS || pos + MB_LEN_MAX > DELIM_STORAGE) {
            break;
        }
        size_t start = pos;
        if (*p == '\\' && p[1] != '\0') {
            p++;
            switch (*p) {
            case 'n':
                g_delim_bytes[pos++] = '\n';
                break;
            case 't':
                g_delim_bytes[pos++] = '\t';
                break;
            case '\\':
                g_delim_bytes[pos++] = '\\';
                break;
            case '0':
                break; /* empty string delimiter, zero bytes */
            default:
                g_delim_bytes[pos++] = *p;
                break;
            }
            p++;
        } else {
            size_t rem = strlen(p);
            if (rem > MB_LEN_MAX) {
                rem = MB_LEN_MAX;
            }
            wchar_t wc;
            size_t clen = mbrtowc(&wc, p, rem, &st);
            if (clen == 0u || clen == (size_t)-1 || clen == (size_t)-2) {
                memset(&st, 0, sizeof(st));
                clen = 1u;
            }
            if (pos + clen > DELIM_STORAGE) {
                clen = DELIM_STORAGE - pos;
            }
            memcpy(g_delim_bytes + pos, p, clen);
            pos += clen;
            p += clen;
        }
        g_delim_off[g_ndelims] = start;
        g_delim_len[g_ndelims] = pos - start;
        g_ndelims++;
    }
    return g_ndelims;
}

/*
 * paste_serial() joins all lines of each stream into one line with the circular
 * delimiters. The delimiter index resets for each file operand. An empty file
 * gives a line with only a newline. A read error gives a perror() diagnostic,
 * and the function continues with the remaining streams.
 */
static int paste_serial(FILE **fps, const char **names, int nfiles) {
    char *line = NULL;
    size_t cap = 0u;
    int rc = 0;
    for (int i = 0; i < nfiles; i++) {
        size_t di = 0u;
        int have = 0;
        int read_err = 0;
        for (;;) {
            ssize_t n = getline(&line, &cap, fps[i]);
            if (n < 0) {
                if (ferror(fps[i]) != 0) {
                    perror(names[i]);
                    rc = -1;
                    read_err = 1;
                }
                break;
            }
            size_t len = (size_t)n;
            if (len > 0u && line[len - 1u] == '\n') {
                len--;
            }
            if (have) {
                write_delim(di++);
            }
            if (len > 0u) {
                (void)fwrite(line, 1u, len, stdout);
            }
            have = 1;
        }
        if (!read_err) {
            (void)putchar('\n');
        }
    }
    free(line);
    return rc;
}

/*
 * paste_parallel() joins corresponding lines of all streams with the circular
 * delimiters and ends each line with a newline. End-of-file on one stream acts
 * as empty lines until every stream reaches end-of-file. A read error gives a
 * perror() diagnostic and stops with status -1.
 */
static int paste_parallel(FILE **fps, const char **names, int nfiles) {
    char **lines = (char **)calloc((size_t)nfiles, sizeof(char *));
    size_t *caps = (size_t *)calloc((size_t)nfiles, sizeof(size_t));
    ssize_t *lens = (ssize_t *)calloc((size_t)nfiles, sizeof(ssize_t));
    int *done = (int *)calloc((size_t)nfiles, sizeof(int));
    if (!lines || !caps || !lens || !done) {
        free(lines);
        free(caps);
        free(lens);
        free(done);
        return -1;
    }
    int rc = 0;
    for (;;) {
        int any = 0;
        for (int i = 0; i < nfiles; i++) {
            if (done[i]) {
                lens[i] = -1;
                continue;
            }
            ssize_t n = getline(&lines[i], &caps[i], fps[i]);
            if (n < 0) {
                if (ferror(fps[i]) != 0) {
                    perror(names[i]);
                    rc = -1;
                    goto out;
                }
                done[i] = 1;
                lens[i] = -1;
            } else {
                size_t len = (size_t)n;
                if (len > 0u && lines[i][len - 1u] == '\n') {
                    len--;
                }
                lens[i] = (ssize_t)len;
                any = 1;
            }
        }
        if (!any) {
            break;
        }
        for (int i = 0; i < nfiles; i++) {
            if (i > 0) {
                write_delim((size_t)(i - 1));
            }
            if (lens[i] > 0) {
                (void)fwrite(lines[i], 1u, (size_t)lens[i], stdout);
            }
        }
        (void)putchar('\n');
    }
out:
    for (int i = 0; i < nfiles; i++) {
        free(lines[i]);
    }
    free(lines);
    free(caps);
    free(lens);
    free(done);
    return rc;
}

/*
 * main() joins the lines of the file operands. The synopsis requires at least
 * one file operand. The -d option sets the circular delimiter list and the -s
 * option joins each file into one line. A - operand selects stdin and is read
 * circularly for each instance. A leading -- ends option processing. In
 * parallel mode an open or read error gives a perror() diagnostic and status 1
 * with no output. In serial mode the utility continues after a bad file.
 * Option, operand, input, and stdout write errors give status 1.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    g_delim_bytes[0] = '\t';
    g_delim_off[0] = 0u;
    g_delim_len[0] = 1u;
    g_ndelims = 1u;
    int serial = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "d:s")) != -1) {
        switch (opt) {
        case 'd':
            if (parse_delims(optarg) == 0u) {
                (void)fprintf(stderr, "paste: empty delimiter list\n");
                return 1;
            }
            break;
        case 's':
            serial = 1;
            break;
        default:
            usage();
            return 1;
        }
    }
    int nfiles = argc - optind;
    if (nfiles <= 0) {
        usage();
        return 1;
    }

    const char **names = (const char **)calloc((size_t)nfiles, sizeof(char *));
    FILE **fps = (FILE **)calloc((size_t)nfiles, sizeof(FILE *));
    if (!names || !fps) {
        free(names);
        free(fps);
        return 1;
    }
    int rc = 0;
    int ok = 1;
    for (int i = 0; i < nfiles; i++) {
        names[i] = argv[optind + i];
        if (strcmp(names[i], "-") == 0) {
            fps[i] = stdin;
        } else {
            fps[i] = fopen(names[i], "r");
            if (!fps[i]) {
                perror(names[i]);
                ok = 0;
            }
        }
    }
    if (ok || serial) {
        FILE **ofps = (FILE **)calloc((size_t)nfiles, sizeof(FILE *));
        const char **onames =
            (const char **)calloc((size_t)nfiles, sizeof(char *));
        if (ofps && onames) {
            int n = 0;
            for (int i = 0; i < nfiles; i++) {
                if (fps[i]) {
                    ofps[n] = fps[i];
                    onames[n] = names[i];
                    n++;
                }
            }
            if (n > 0) {
                int r = serial ? paste_serial(ofps, onames, n)
                               : paste_parallel(ofps, onames, n);
                if (r != 0) {
                    rc = 1;
                }
            }
        } else {
            rc = 1;
        }
        free(ofps);
        free(onames);
    }
    if (!ok) {
        rc = 1;
    }
    for (int i = 0; i < nfiles; i++) {
        if (fps[i] && fps[i] != stdin) {
            (void)fclose(fps[i]);
        }
    }
    free(names);
    free(fps);
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        rc = 1;
    }
    return rc;
}
