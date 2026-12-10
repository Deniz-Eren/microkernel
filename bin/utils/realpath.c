/**
 * @file     realpath.c
 * @brief    POSIX.1-2024 XCU realpath utility (resolve a pathname)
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

#define RP_SYMLOOP_MAX 32u

static int usage_error(void) {
    (void)fputs("realpath: usage: realpath [-E|-e] file\n", stderr);
    return 1;
}

static int print_path(const char *path) {
    if (puts(path) == EOF || ferror(stdout) != 0 || fflush(stdout) != 0) {
        perror("stdout");
        return 1;
    }
    return 0;
}

/* Copy src into dst with a guaranteed terminating NUL byte. */
static void copy_str(char *dst, size_t cap, const char *src) {
    (void)strncpy(dst, src, cap);
    dst[cap - 1u] = '\0';
}

/* Lexically normalize an absolute path: collapse slashes, drop dots, apply
 * dot-dot, and remove the trailing slash except for the root. */
static void norm_abs(const char *in, char *out, size_t cap) {
    size_t o = 0u;
    const char *p = in;
    while (*p != '\0') {
        while (*p == '/') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        const char *s = p;
        while (*p != '\0' && *p != '/') {
            p++;
        }
        size_t len = (size_t)(p - s);
        if (len == 1u && s[0] == '.') {
            continue;
        }
        if (len == 2u && s[0] == '.' && s[1] == '.') {
            while (o > 0u && out[o - 1u] != '/') {
                o--;
            }
            if (o > 0u) {
                o--;
            }
            continue;
        }
        if (o + 1u + len + 1u > cap) {
            break;
        }
        out[o++] = '/';
        memcpy(out + o, s, len);
        o += len;
    }
    if (o == 0u) {
        out[0] = '/';
        o = 1u;
    }
    out[o] = '\0';
}

/* Replace an in-place absolute path with its parent directory. */
static void parent_dir(char *path) {
    char *slash = strrchr(path, '/');
    if (slash == NULL || slash == path) {
        path[0] = '/';
        path[1] = '\0';
        return;
    }
    *slash = '\0';
}

/* Resolve a missing final component for -E: follow symbolic links in cur and
 * require the parent of the expanded pathname to be an existing directory. */
static int expand_missing(const char *path, char *out, size_t cap) {
    char cur[PATH_MAX];
    char next[PATH_MAX];
    char target[PATH_MAX];
    char base[NAME_MAX + 1];
    struct stat st;
    norm_abs(path, cur, sizeof(cur));
    unsigned guard = 0u;
    for (;;) {
        if (lstat(cur, &st) != 0) {
            if (errno != ENOENT) {
                return -1;
            }
            break;
        }
        if (!S_ISLNK(st.st_mode)) {
            if (strlen(cur) + 1u > cap) {
                errno = ENAMETOOLONG;
                return -1;
            }
            memcpy(out, cur, strlen(cur) + 1u);
            return 0;
        }
        if (++guard > RP_SYMLOOP_MAX) {
            errno = ELOOP;
            return -1;
        }
        ssize_t tlen = readlink(cur, target, sizeof(target) - 1u);
        if (tlen < 0) {
            return -1;
        }
        target[tlen] = '\0';
        if (tlen == 0) {
            break;
        }
        if (target[0] == '/') {
            norm_abs(target, cur, sizeof(cur));
            continue;
        }
        copy_str(next, sizeof(next), cur);
        parent_dir(next);
        size_t dl = strlen(next);
        if (dl + 1u + (size_t)tlen + 1u > sizeof(next)) {
            errno = ENAMETOOLONG;
            return -1;
        }
        next[dl] = '/';
        memcpy(next + dl + 1u, target, (size_t)tlen + 1u);
        norm_abs(next, cur, sizeof(cur));
    }
    char *slash = strrchr(cur, '/');
    if (slash == NULL) {
        copy_str(base, sizeof(base), cur);
    } else {
        copy_str(base, sizeof(base), slash + 1);
    }
    parent_dir(cur);
    if (stat(cur, &st) != 0) {
        return -1;
    }
    if (!S_ISDIR(st.st_mode)) {
        errno = ENOTDIR;
        return -1;
    }
    if (realpath(cur, next) == NULL) {
        return -1;
    }
    size_t rl = strlen(next);
    size_t add = (rl > 1u) ? 1u : 0u;
    if (rl + add + strlen(base) + 1u > cap) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(out, next, rl);
    if (add != 0u) {
        out[rl++] = '/';
    }
    memcpy(out + rl, base, strlen(base) + 1u);
    return 0;
}

/* Resolve the -E case after realpath() fails with ENOENT: walk the components
 * of the absolute operand and expand the missing final component. */
static int resolve_e_missing(const char *path, char *out, size_t cap) {
    char work[PATH_MAX];
    char cand[PATH_MAX];
    char cwd[PATH_MAX];
    char comp[NAME_MAX + 1];
    work[0] = '\0';
    const char *abs = path;
    if (path[0] != '/') {
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            return -1;
        }
        size_t cl = strlen(cwd);
        if (cl + 1u + strlen(path) + 1u > sizeof(cwd)) {
            errno = ENAMETOOLONG;
            return -1;
        }
        cwd[cl] = '/';
        memcpy(cwd + cl + 1u, path, strlen(path) + 1u);
        abs = cwd;
    }
    const char *p = abs;
    while (*p != '\0') {
        while (*p == '/') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        const char *s = p;
        while (*p != '\0' && *p != '/') {
            p++;
        }
        size_t len = (size_t)(p - s);
        /* A trailing slash does not make the component non-final. */
        int last = 1;
        for (const char *q = p; *q != '\0'; q++) {
            if (*q != '/') {
                last = 0;
                break;
            }
        }
        if (len == 1u && s[0] == '.') {
            continue;
        }
        if (len > NAME_MAX) {
            errno = ENAMETOOLONG;
            return -1;
        }
        memcpy(comp, s, len);
        comp[len] = '\0';
        if (strcmp(comp, "..") == 0) {
            char *slash = strrchr(work, '/');
            if (slash != NULL) {
                *slash = '\0';
            }
            continue;
        }
        if (work[0] == '\0') {
            (void)snprintf(cand, sizeof(cand), "/%s", comp);
        } else {
            (void)snprintf(cand, sizeof(cand), "%s/%s", work, comp);
        }
        if (!last) {
            if (realpath(cand, work) == NULL) {
                return -1;
            }
            continue;
        }
        if (realpath(cand, out) != NULL) {
            return 0;
        }
        if (errno != ENOENT) {
            return -1;
        }
        return expand_missing(cand, out, cap);
    }
    copy_str(out, cap, "/");
    return 0;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    opterr = 0;
    int allow_missing = 1;
    int c;
    while ((c = getopt(argc, argv, "Ee")) != -1) {
        if (c == 'E') {
            allow_missing = 1;
        } else if (c == 'e') {
            allow_missing = 0;
        } else {
            return usage_error();
        }
    }
    if (argc - optind != 1) {
        return usage_error();
    }
    const char *file = argv[optind];
    char out[PATH_MAX];
    if (realpath(file, out) != NULL) {
        return print_path(out);
    }
    if (file[0] == '\0' || allow_missing == 0 || errno != ENOENT) {
        perror(file);
        return 1;
    }
    /* The -E scan ignores trailing slashes like the XBD 4.16 expansion. */
    if (resolve_e_missing(file, out, sizeof(out)) != 0) {
        perror(file);
        return 1;
    }
    return print_path(out);
}
