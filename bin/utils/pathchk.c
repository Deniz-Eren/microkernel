/**
 * @file     pathchk.c
 * @brief    POSIX.1-2024 XCU pathchk utility (check pathnames for portability)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* need:: COMP_IPC_0017 */

/* POSIX Portable Filename Character Set: A-Z, a-z, 0-9, '.', '_', and '-'. The
 * check uses the exact ASCII set, not the locale-dependent isalnum(). */
static int is_portable_char(unsigned char ch) {
    return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
           (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-';
}

/* Write the usage diagnostic for an invalid option line or missing operand. */
static void usage(void) {
    (void)fprintf(stderr, "pathchk: usage: pathchk [-p] [-P] pathname...\n");
}

/* Advance *p past the next pathname component and return its length, or 0 at
 * the end of the string. */
static size_t next_component(const char **p) {
    const char *s = *p;
    while (*s == '/') {
        s++;
    }
    if (*s == '\0') {
        *p = s;
        return 0;
    }
    const char *start = s;
    while (*s != '\0' && *s != '/') {
        s++;
    }
    *p = s;
    return (size_t)(s - start);
}

/* Check every component length against limit. */
static int check_component_lengths(const char *path, size_t limit) {
    const char *p = path;
    size_t clen;
    while ((clen = next_component(&p)) != 0) {
        if (clen > limit) {
            (void)fprintf(stderr, "pathchk: component exceeds limit: %s\n",
                          path);
            return 1;
        }
    }
    return 0;
}

/* -P check: reject components whose first character is a hyphen. */
static int check_P(const char *path) {
    const char *p = path;
    size_t clen;
    while ((clen = next_component(&p)) != 0) {
        const char *start = p - clen;
        if (start[0] == '-') {
            (void)fprintf(stderr, "pathchk: leading '-' in component: %s\n",
                          path);
            return 1;
        }
    }
    return 0;
}

/* -p checks: portable limits and the portable filename character set. These
 * checks do not touch the underlying file system. */
static int check_p(const char *path, size_t len) {
    if (len >= (size_t)_POSIX_PATH_MAX) {
        (void)fprintf(stderr, "pathchk: path exceeds limit: %s\n", path);
        return 1;
    }
    const char *p = path;
    size_t clen;
    while ((clen = next_component(&p)) != 0) {
        const char *start = p - clen;
        for (size_t k = 0; k < clen; k++) {
            if (!is_portable_char((unsigned char)start[k])) {
                (void)fprintf(stderr,
                              "pathchk: non-portable char in component: %s\n",
                              path);
                return 1;
            }
        }
        if (clen > (size_t)_POSIX_NAME_MAX) {
            (void)fprintf(stderr, "pathchk: component exceeds limit: %s\n",
                          path);
            return 1;
        }
    }
    return 0;
}

/* Default-mode checks: length limits, non-directory components, and
 * unsearchable directories on the underlying file system. stat() follows
 * symbolic links as pathname resolution does, so a symlinked directory prefix
 * such as /bin resolves correctly. */
static int check_fs(const char *path, size_t len) {
    /* Verify search permission on the starting directory when traversing into
     * components below it. */
    if (path[0] == '/') {
        if (len > 1u && access("/", X_OK) != 0) {
            (void)fprintf(stderr, "pathchk: directory not searchable: %s\n",
                          path);
            return 1;
        }
    } else if (strcmp(path, ".") != 0 && access(".", X_OK) != 0) {
        (void)fprintf(stderr, "pathchk: directory not searchable: %s\n", path);
        return 1;
    }

    char *buf = malloc(len + 1u);
    if (buf == NULL) {
        perror("pathchk");
        return 1;
    }

    /* Walk the existing component prefixes. A missing component (ENOENT) is not
     * an error. A non-directory component (ENOTDIR) and an unsearchable
     * directory prefix (EACCES) are. */
    size_t last_dir_len = 0u;
    size_t pos = 0;
    while (pos < len) {
        size_t start = pos;
        while (start < len && path[start] == '/') {
            start++;
        }
        if (start >= len) {
            break;
        }
        size_t end = start;
        while (end < len && path[end] != '/') {
            end++;
        }
        memcpy(buf, path, end);
        buf[end] = '\0';
        struct stat st;
        if (stat(buf, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                last_dir_len = end;
                if (end < len && access(buf, X_OK) != 0) {
                    (void)fprintf(stderr,
                                  "pathchk: directory not searchable: %s\n",
                                  path);
                    free(buf);
                    return 1;
                }
            } else if (end < len) {
                (void)fprintf(stderr,
                              "pathchk: component not a directory: %s\n", path);
                free(buf);
                return 1;
            }
            pos = end;
        } else {
            int e = errno;
            if (e == ENOENT) {
                break; /* Missing components are not an error. */
            }
            free(buf);
            if (e == ENOTDIR) {
                (void)fprintf(stderr,
                              "pathchk: component not a directory: %s\n", path);
                return 1;
            }
            if (e == EACCES) {
                (void)fprintf(stderr, "pathchk: directory not searchable: %s\n",
                              path);
                return 1;
            }
            if (e == ENAMETOOLONG) {
                (void)fprintf(stderr, "pathchk: component exceeds limit: %s\n",
                              path);
                return 1;
            }
            (void)fprintf(stderr, "pathchk: cannot check pathname: %s\n", path);
            return 1;
        }
    }

    /* Use pathconf() on the longest existing directory prefix (or "/" / "."),
     * falling back to PATH_MAX and NAME_MAX if pathconf() is unavailable. */
    const char *pc_dir = (path[0] == '/') ? "/" : ".";
    if (last_dir_len > 0u) {
        buf[last_dir_len] = '\0';
        pc_dir = buf;
    }
    size_t path_lim = (size_t)PATH_MAX;
    size_t name_lim = (size_t)NAME_MAX;
    long pc = pathconf(pc_dir, _PC_PATH_MAX);
    if (pc > 0) {
        path_lim = (size_t)pc;
    }
    pc = pathconf(pc_dir, _PC_NAME_MAX);
    if (pc > 0) {
        name_lim = (size_t)pc;
    }
    free(buf);
    if (len >= path_lim) {
        (void)fprintf(stderr, "pathchk: path exceeds limit: %s\n", path);
        return 1;
    }
    return check_component_lengths(path, name_lim);
}

/* Check one pathname against the selected checks. Return 0 when the pathname
 * passes all checks. */
static int check_path(const char *path, int opt_p, int opt_P) {
    size_t len = strlen(path);
    if (len == 0u) {
        if (opt_P) {
            (void)fprintf(stderr, "pathchk: empty pathname\n");
            return 1;
        }
        /* Default and -p modes do not flag an empty pathname. */
        return 0;
    }
    if (opt_p) {
        if (check_p(path, len) != 0) {
            return 1;
        }
    } else if (check_fs(path, len) != 0) {
        return 1;
    }
    if (opt_P && check_P(path) != 0) {
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int opt_p = 0;
    int opt_P = 0;
    opterr = 0;
    int c;
    while ((c = getopt(argc, argv, "pP")) != -1) {
        if (c == 'p') {
            opt_p = 1;
        } else if (c == 'P') {
            opt_P = 1;
        } else {
            usage();
            return 1;
        }
    }
    if (optind >= argc) {
        usage();
        return 1;
    }
    int rc = 0;
    for (int i = optind; i < argc; i++) {
        /* Process operands left to right and continue after an error. */
        if (check_path(argv[i], opt_p, opt_P) != 0) {
            rc = 1;
        }
    }
    return rc;
}
