/**
 * @file     mkfifo.c
 * @brief    POSIX.1-2024 XCU mkfifo utility (make FIFO special files)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

/* need:: COMP_IPC_0017 */

/* Parse an octal or chmod-style symbolic -m mode relative to a=rw. */
static int parse_mode(const char *spec, mode_t *out_mode) {
    if (spec == NULL || spec[0] == '\0') {
        return -1;
    }
    if (spec[0] >= '0' && spec[0] <= '7') {
        char *end = NULL;
        errno = 0;
        unsigned long v = strtoul(spec, &end, 8);
        if (errno != 0 || end == spec || *end != '\0' || v > 07777UL) {
            return -1;
        }
        *out_mode = (mode_t)v;
        return 0;
    }
    mode_t um = umask(0u);
    (void)umask(um);
    mode_t mode = 0666u; /* The assumed initial mode is a=rw. */
    const char *p = spec;
    while (*p != '\0') {
        unsigned who = 0u;
        while (*p == 'u' || *p == 'g' || *p == 'o' || *p == 'a') {
            if (*p == 'u') {
                who |= 1u;
            } else if (*p == 'g') {
                who |= 2u;
            } else if (*p == 'o') {
                who |= 4u;
            } else {
                who |= 7u;
            }
            p++;
        }
        int explicit_who = (who != 0u);
        if (!explicit_who) {
            who = 7u;
        }
        if (*p != '+' && *p != '-' && *p != '=') {
            return -1;
        }
        while (*p == '+' || *p == '-' || *p == '=') {
            char op = *p++;
            mode_t bits = 0u;
            while (*p == 'r' || *p == 'w' || *p == 'x' || *p == 'X' ||
                   *p == 's' || *p == 't') {
                char c = *p++;
                if (c == 'r') {
                    if (who & 1u) {
                        bits |= S_IRUSR;
                    }
                    if (who & 2u) {
                        bits |= S_IRGRP;
                    }
                    if (who & 4u) {
                        bits |= S_IROTH;
                    }
                } else if (c == 'w') {
                    if (who & 1u) {
                        bits |= S_IWUSR;
                    }
                    if (who & 2u) {
                        bits |= S_IWGRP;
                    }
                    if (who & 4u) {
                        bits |= S_IWOTH;
                    }
                } else if (c == 'x') {
                    if (who & 1u) {
                        bits |= S_IXUSR;
                    }
                    if (who & 2u) {
                        bits |= S_IXGRP;
                    }
                    if (who & 4u) {
                        bits |= S_IXOTH;
                    }
                } else if (c == 'X') {
                    /* X sets execute only for a directory or a file with
                     * existing execute bits. The assumed initial mode a=rw has
                     * neither, so X adds no bits to a new FIFO. */
                } else if (c == 's') {
                    if (who & 1u) {
                        bits |= S_ISUID;
                    }
                    if (who & 2u) {
                        bits |= S_ISGID;
                    }
                } else if (c == 't') {
                    bits |= S_ISVTX;
                }
            }
            if (!explicit_who) {
                bits &= ~um;
            }
            mode_t wmask = 0u;
            if (who & 1u) {
                wmask |= S_IRWXU | S_ISUID;
            }
            if (who & 2u) {
                wmask |= S_ISGID | S_IRWXG;
            }
            if (who & 4u) {
                wmask |= S_ISVTX | S_IRWXO;
            }
            if (op == '+') {
                mode |= bits;
            } else if (op == '-') {
                mode &= ~bits;
            } else {
                mode = (mode & ~wmask) | bits;
            }
        }
        if (*p == ',') {
            p++;
        } else if (*p != '\0') {
            return -1;
        }
    }
    *out_mode = mode;
    return 0;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    mode_t orig_umask = umask(0u);
    (void)umask(orig_umask);
    int have_mode = 0;
    mode_t mode = 0666u;
    opterr = 0;
    int c;
    while ((c = getopt(argc, argv, "m:")) != -1) {
        if (c == 'm') {
            /* A repeated -m replaces the earlier mode. */
            if (parse_mode(optarg, &mode) != 0) {
                (void)fprintf(stderr, "mkfifo: invalid mode: %s\n", optarg);
                return 1;
            }
            have_mode = 1;
        } else {
            (void)fprintf(stderr, "mkfifo: usage: mkfifo [-m mode] file...\n");
            return 1;
        }
    }
    if (optind >= argc) {
        (void)fprintf(stderr, "mkfifo: usage: mkfifo [-m mode] file...\n");
        return 1;
    }
    if (have_mode) {
        /* Clear the umask so mkfifo() never strips explicit -m bits. */
        (void)umask(0u);
    }
    int rc = 0;
    for (int i = optind; i < argc; i++) {
        /* Process operands left to right and continue after an error. */
        mode_t m = have_mode ? (mode & 0777u) : (0666u & ~orig_umask);
        if (mkfifo(argv[i], m) != 0) {
            perror(argv[i]);
            rc = 1;
        } else if (have_mode && (mode & (S_ISUID | S_ISGID | S_ISVTX)) != 0u &&
                   chmod(argv[i], mode) != 0) {
            perror(argv[i]);
            rc = 1;
        }
    }
    return rc;
}
