/**
 * @file     split.c
 * @brief    Ring 3 split utility targeting POSIX.1-2024 XCU (-a, -b, -l)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <limits.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_LIBC_0023 */

#define SPLIT_MAX_SUFFIX NAME_MAX
#define SPLIT_DEF_SUFFIX_LEN 2
#define SPLIT_DEF_LINE_COUNT 1000UL
#define SPLIT_PATH_BUF 4096u

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr, "split: usage: split [-a suffix_length] "
                          "[-l line_count | -b n[k|m]] [file [name]]\n");
}

/*
 * parse_pos() reads a positive decimal integer with digits only. It rejects
 * empty strings, signs, other characters, trailing junk, zero, and overflow. It
 * gives 0 on success and -1 on any invalid input.
 */
static int parse_pos(const char *s, unsigned long *out) {
    unsigned long v = 0ul;
    int ndigit = 0;
    for (const char *p = s; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            return -1;
        }
        unsigned long d = (unsigned long)(*p - '0');
        if (v > (ULONG_MAX - d) / 10ul) {
            return -1; /* multiplication or addition would overflow */
        }
        v = v * 10ul + d;
        ndigit++;
    }
    if (ndigit == 0 || v == 0ul) {
        return -1;
    }
    *out = v;
    return 0;
}

/*
 * parse_bytes() reads a positive decimal integer with an optional 'k' (* 1024)
 * or 'm' (* 1048576) multiplier. It checks the multiplication for overflow
 * before it scales the value. It gives 0 on success and -1 on any invalid
 * input.
 */
static int parse_bytes(const char *arg, unsigned long *out) {
    const char *p = arg;
    unsigned long v = 0ul;
    int ndigit = 0;
    while (*p >= '0' && *p <= '9') {
        unsigned long d = (unsigned long)(*p - '0');
        if (v > (ULONG_MAX - d) / 10ul) {
            return -1;
        }
        v = v * 10ul + d;
        p++;
        ndigit++;
    }
    if (ndigit == 0 || v == 0ul) {
        return -1;
    }
    unsigned long mult = 1ul;
    if (*p == 'k' || *p == 'm') {
        mult = (*p == 'k') ? 1024ul : 1048576ul;
        if (v > ULONG_MAX / mult) {
            return -1; /* scaling would overflow */
        }
        v *= mult;
        p++;
    }
    if (*p != '\0') {
        return -1;
    }
    *out = v;
    return 0;
}

/*
 * make_suffix() writes idx as exactly width lowercase letters in a base-26
 * system, where 0 gives all 'a' letters. It gives 0 on success and -1 when idx
 * does not fit in width letters.
 */
static int make_suffix(unsigned long idx, int width, char *out) {
    for (int i = width - 1; i >= 0; i--) {
        out[i] = (char)('a' + (idx % 26ul));
        idx /= 26ul;
    }
    out[width] = '\0';
    return (idx == 0ul) ? 0 : -1;
}

/*
 * check_prefix() rejects a prefix whose basename plus the suffix length would
 * exceed NAME_MAX bytes, so no output file gets created for that error.
 */
static int check_prefix(const char *prefix, int width) {
    const char *slash = strrchr(prefix, '/');
    const char *base = (slash != NULL) ? (slash + 1) : prefix;
    size_t blen = strlen(base);
    if (blen + (size_t)width > (size_t)NAME_MAX) {
        (void)fprintf(stderr, "split: output file name too long\n");
        return -1;
    }
    return 0;
}

/*
 * open_chunk() opens prefix plus the base-26 suffix for idx in mode "wb". It
 * checks snprintf() truncation so a long prefix never truncates silently. It
 * returns the stream, or NULL with a diagnostic on a name or open error.
 */
static FILE *open_chunk(const char *prefix, unsigned long idx, int width,
                        char *path, size_t psz) {
    char suf[SPLIT_MAX_SUFFIX + 1];
    if (width <= 0 || width > SPLIT_MAX_SUFFIX ||
        make_suffix(idx, width, suf) != 0) {
        (void)fprintf(stderr, "split: output file suffix exhausted\n");
        return NULL;
    }
    int n = snprintf(path, psz, "%s%s", prefix, suf);
    if (n < 0 || (size_t)n >= psz) {
        (void)fprintf(stderr, "split: output file name too long\n");
        return NULL;
    }
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        perror(path);
    }
    return fp;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int suffix_len = SPLIT_DEF_SUFFIX_LEN;
    int byte_mode = 0;
    int seen_l = 0;
    int seen_b = 0;
    unsigned long limit = SPLIT_DEF_LINE_COUNT;
    opterr = 0;
    int opt;
    while ((opt = getopt(argc, argv, "a:b:l:")) != -1) {
        unsigned long v = 0ul;
        switch (opt) {
        case 'a':
            if (parse_pos(optarg, &v) != 0 ||
                v > (unsigned long)SPLIT_MAX_SUFFIX) {
                usage();
                return 1;
            }
            suffix_len = (int)v;
            break;
        case 'b':
            seen_b = 1;
            if (parse_bytes(optarg, &v) != 0) {
                usage();
                return 1;
            }
            byte_mode = 1;
            limit = v;
            break;
        case 'l':
            seen_l = 1;
            if (parse_pos(optarg, &v) != 0) {
                usage();
                return 1;
            }
            limit = v;
            break;
        default:
            usage();
            return 1;
        }
    }
    if (seen_l && seen_b) {
        usage();
        return 1;
    }
    int nops = argc - optind;
    if (nops > 2) {
        usage();
        return 1;
    }
    const char *in_path = (nops >= 1) ? argv[optind] : "-";
    const char *prefix = (nops >= 2) ? argv[optind + 1] : "x";
    if (check_prefix(prefix, suffix_len) != 0) {
        return 1;
    }
    FILE *in = (strcmp(in_path, "-") == 0) ? stdin : fopen(in_path, "rb");
    if (!in) {
        perror(in_path);
        return 1;
    }

    FILE *out = NULL;
    char path[SPLIT_PATH_BUF] = "";
    unsigned long idx = 0ul;
    unsigned long cnt = 0ul;
    int rc = 0;

    if (byte_mode) {
        uint8_t buf[BUFSIZ];
        for (;;) {
            size_t got = fread(buf, 1u, sizeof(buf), in);
            if (got == 0u) {
                if (ferror(in) != 0) {
                    perror(in_path);
                    rc = 1;
                }
                break;
            }
            size_t off = 0u;
            while (off < got) {
                if (out == NULL || cnt >= limit) {
                    if (out != NULL && fclose(out) != 0) {
                        perror(path);
                        rc = 1;
                    }
                    out = open_chunk(prefix, idx++, suffix_len, path,
                                     sizeof(path));
                    if (out == NULL) {
                        rc = 1;
                        goto done;
                    }
                    cnt = 0ul;
                }
                size_t space = limit - cnt;
                size_t take = (got - off < space) ? (got - off) : space;
                if (fwrite(buf + off, 1u, take, out) != take) {
                    perror(path);
                    rc = 1;
                    goto done;
                }
                off += take;
                cnt += take;
            }
        }
    } else {
        int ch;
        while ((ch = fgetc(in)) != EOF) {
            if (out == NULL || cnt >= limit) {
                if (out != NULL && fclose(out) != 0) {
                    perror(path);
                    rc = 1;
                }
                out = open_chunk(prefix, idx++, suffix_len, path, sizeof(path));
                if (out == NULL) {
                    rc = 1;
                    goto done;
                }
                cnt = 0ul;
            }
            if (fputc(ch, out) == EOF) {
                perror(path);
                rc = 1;
                goto done;
            }
            if (ch == '\n') {
                cnt++;
            }
        }
        if (ferror(in) != 0) {
            perror(in_path);
            rc = 1;
        }
    }

done:
    if (out != NULL && fclose(out) != 0) {
        perror(path);
        rc = 1;
    }
    if (in != stdin) {
        (void)fclose(in);
    }
    return rc;
}
