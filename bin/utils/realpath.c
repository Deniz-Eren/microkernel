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

/* Pop the last component from a canonical absolute path, keeping "/". */
static void pop_component(char *resolved, size_t *rlen) {
    if (*rlen <= 1u) {
        return;
    }
    while (*rlen > 1u && resolved[*rlen - 1u] != '/') {
        (*rlen)--;
    }
    if (*rlen > 1u) {
        (*rlen)--;
    }
    resolved[*rlen] = '\0';
}

/* Resolve file component by component according to POSIX XBD 4.16. When
 * allow_missing is non-zero (-E), a missing final component is permitted once
 * all preceding components resolve to existing directories. */
static int resolve_path_xbd(const char *file, int allow_missing, char *out,
                            size_t cap) {
    if (file[0] == '\0') {
        errno = ENOENT;
        return -1;
    }
    char resolved[PATH_MAX];
    size_t rlen = 0u;
    if (file[0] == '/') {
        resolved[0] = '/';
        resolved[1] = '\0';
        rlen = 1u;
    } else {
        if (getcwd(resolved, sizeof(resolved)) == NULL) {
            return -1;
        }
        rlen = strlen(resolved);
        if (rlen == 0u) {
            errno = ENOENT;
            return -1;
        }
    }

    char rem[PATH_MAX * 2];
    size_t flen = strlen(file);
    if (flen >= sizeof(rem)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(rem, file, flen + 1u);

    char cand[PATH_MAX];
    char target[PATH_MAX];
    char next_rem[PATH_MAX * 2];
    size_t rpos = 0u;
    unsigned symloops = 0u;

    while (rem[rpos] != '\0') {
        while (rem[rpos] == '/') {
            rpos++;
        }
        if (rem[rpos] == '\0') {
            break;
        }
        const char *s = rem + rpos;
        size_t clen = 0u;
        while (s[clen] != '\0' && s[clen] != '/') {
            clen++;
        }
        rpos += clen;
        int had_slash = (rem[rpos] == '/');
        while (rem[rpos] == '/') {
            rpos++;
        }
        int last = (rem[rpos] == '\0');

        if (clen > (size_t)NAME_MAX) {
            errno = ENAMETOOLONG;
            return -1;
        }
        if (clen == 1u && s[0] == '.') {
            continue;
        }
        if (clen == 2u && s[0] == '.' && s[1] == '.') {
            pop_component(resolved, &rlen);
            continue;
        }

        size_t sep = (rlen > 1u) ? 1u : 0u;
        if (rlen + sep + clen + 1u > sizeof(cand)) {
            errno = ENAMETOOLONG;
            return -1;
        }
        memcpy(cand, resolved, rlen);
        size_t clen_full = rlen;
        if (sep != 0u) {
            cand[clen_full++] = '/';
        }
        memcpy(cand + clen_full, s, clen);
        clen_full += clen;
        cand[clen_full] = '\0';

        struct stat st;
        if (lstat(cand, &st) != 0) {
            if (errno == ENOENT && allow_missing != 0 && last != 0) {
                memcpy(resolved, cand, clen_full + 1u);
                rlen = clen_full;
                break;
            }
            return -1;
        }

        if (S_ISLNK(st.st_mode)) {
            if (++symloops > RP_SYMLOOP_MAX) {
                errno = ELOOP;
                return -1;
            }
            ssize_t tlen = readlink(cand, target, sizeof(target));
            if (tlen < 0) {
                return -1;
            }
            if ((size_t)tlen >= sizeof(target)) {
                errno = ENAMETOOLONG;
                return -1;
            }
            if (tlen == 0) {
                errno = ENOENT;
                return -1;
            }
            size_t tail_len = strlen(rem + rpos);
            size_t mid = (!last || had_slash) ? 1u : 0u;
            if ((size_t)tlen + mid + tail_len + 1u > sizeof(next_rem)) {
                errno = ENAMETOOLONG;
                return -1;
            }
            memcpy(next_rem, target, (size_t)tlen);
            size_t npos = (size_t)tlen;
            if (mid != 0u) {
                next_rem[npos++] = '/';
            }
            if (tail_len > 0u) {
                memcpy(next_rem + npos, rem + rpos, tail_len);
                npos += tail_len;
            }
            next_rem[npos] = '\0';
            if (target[0] == '/') {
                resolved[0] = '/';
                resolved[1] = '\0';
                rlen = 1u;
            }
            memcpy(rem, next_rem, npos + 1u);
            rpos = 0u;
            continue;
        }

        if ((!last || had_slash) && !S_ISDIR(st.st_mode)) {
            errno = ENOTDIR;
            return -1;
        }
        memcpy(resolved, cand, clen_full + 1u);
        rlen = clen_full;
    }

    if (rlen + 1u > cap) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(out, resolved, rlen + 1u);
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
    if (resolve_path_xbd(file, allow_missing, out, sizeof(out)) != 0) {
        perror(file);
        return 1;
    }
    return print_path(out);
}
