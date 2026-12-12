/**
 * @file     mkdir.c
 * @brief    Ring 3 mkdir utility targeting POSIX.1-2024 XCU (-p, -m)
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
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* need:: COMP_PROC_0007 */

/* Return 1 when path names an existing directory. */
static int existing_dir(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* Parse an octal or chmod-style symbolic -m mode relative to a=rwx. */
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
    mode_t mode = 0777u; /* The assumed initial mode is a=rwx. */
    const char *p = spec;
    while (*p != '\0') {
        unsigned who = 0u;
        int has_a = 0;
        while (*p == 'u' || *p == 'g' || *p == 'o' || *p == 'a') {
            if (*p == 'u') {
                who |= 1u;
            } else if (*p == 'g') {
                who |= 2u;
            } else if (*p == 'o') {
                who |= 4u;
            } else {
                who |= 7u;
                has_a = 1;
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
            if (*p == 'u' || *p == 'g' || *p == 'o') {
                char src = *p++;
                unsigned rwx = (src == 'u')   ? ((mode >> 6) & 7u)
                               : (src == 'g') ? ((mode >> 3) & 7u)
                                              : (mode & 7u);
                if (who & 1u) {
                    bits |= (mode_t)(rwx << 6);
                }
                if (who & 2u) {
                    bits |= (mode_t)(rwx << 3);
                }
                if (who & 4u) {
                    bits |= (mode_t)rwx;
                }
            } else {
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
                    } else if (c == 'x' || c == 'X') {
                        /* New directories always satisfy X. */
                        if (who & 1u) {
                            bits |= S_IXUSR;
                        }
                        if (who & 2u) {
                            bits |= S_IXGRP;
                        }
                        if (who & 4u) {
                            bits |= S_IXOTH;
                        }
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
                wmask |= S_IRWXO;
            }
            if (!explicit_who || has_a) {
                wmask |= S_ISVTX;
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
            if (*p == '\0') {
                return -1;
            }
        } else if (*p != '\0') {
            return -1;
        }
    }
    *out_mode = mode;
    return 0;
}

/* Create the final directory with an exact -m mode or the default umask. */
static int create_final(const char *path, int have_mode, mode_t mode,
                        int ignore_existing) {
    if (have_mode) {
        /* Clear the umask so mkdir() applies the exact requested mode. */
        mode_t saved = umask(0u);
        int r = mkdir(path, mode);
        (void)umask(saved);
        if (r != 0) {
            int err = errno;
            if (ignore_existing && err == EEXIST && existing_dir(path)) {
                return 0;
            }
            errno = err;
            perror(path);
            return -1;
        }
        if ((mode & (S_ISUID | S_ISGID | S_ISVTX)) != 0u &&
            chmod(path, mode) != 0) {
            perror(path);
            return -1;
        }
        return 0;
    }
    /* mkdir() masks the mode with the process umask in libc. */
    if (mkdir(path, 0777u) != 0) {
        int err = errno;
        if (ignore_existing && err == EEXIST && existing_dir(path)) {
            return 0;
        }
        errno = err;
        perror(path);
        return -1;
    }
    return 0;
}

/* Create dir and, with -p, each missing parent component. */
static int make_dir(const char *path, int parents, int have_mode, mode_t mode,
                    mode_t orig_umask) {
    if (path[0] == '\0') {
        errno = ENOENT;
        perror(path);
        return -1;
    }
    if (!parents) {
        return create_final(path, have_mode, mode, 0);
    }
    char *work = strdup(path);
    if (work == NULL) {
        perror("mkdir");
        return -1;
    }
    size_t len = strlen(work);
    while (len > 1u && work[len - 1u] == '/') {
        work[--len] = '\0';
    }
    /* Intermediate parents get the default mode plus u+wx so that -p works
     * under a restrictive umask. Never apply -m mode to them. */
    mode_t inter = (0777u & ~orig_umask) | S_IWUSR | S_IXUSR;
    int rc = 0;
    for (char *p = work + 1; *p != '\0' && rc == 0; p++) {
        if (*p != '/') {
            continue;
        }
        *p = '\0';
        if (mkdir(work, 0) == 0) {
            if (chmod(work, inter) != 0) {
                perror(work);
                rc = -1;
            }
        } else if (errno != EEXIST) {
            perror(work);
            rc = -1;
        } else {
            struct stat st;
            if (stat(work, &st) != 0) {
                errno = EEXIST;
                perror(work);
                rc = -1;
            } else if (!S_ISDIR(st.st_mode)) {
                errno = ENOTDIR;
                perror(work);
                rc = -1;
            }
        }
        *p = '/';
    }
    if (rc == 0) {
        rc = create_final(work, have_mode, mode, 1);
    }
    free(work);
    return rc;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    mode_t orig_umask = umask(0u);
    (void)umask(orig_umask);
    int parents = 0;
    int have_mode = 0;
    mode_t mode = 0777u;
    opterr = 0;
    int c;
    while ((c = getopt(argc, argv, "pm:")) != -1) {
        if (c == 'p') {
            parents = 1;
        } else if (c == 'm') {
            /* A repeated -m replaces the earlier mode. */
            if (parse_mode(optarg, &mode) != 0) {
                (void)fprintf(stderr, "mkdir: invalid mode: %s\n", optarg);
                return 1;
            }
            have_mode = 1;
        } else {
            (void)fprintf(stderr,
                          "mkdir: usage: mkdir [-p] [-m mode] dir...\n");
            return 1;
        }
    }
    if (optind >= argc) {
        (void)fprintf(stderr, "mkdir: usage: mkdir [-p] [-m mode] dir...\n");
        return 1;
    }
    int rc = 0;
    for (int i = optind; i < argc; i++) {
        /* Process operands left to right and continue after an error. */
        if (make_dir(argv[i], parents, have_mode, mode, orig_umask) != 0) {
            rc = 1;
        }
    }
    return rc;
}
