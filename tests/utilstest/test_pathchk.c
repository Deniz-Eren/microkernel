/**
 * @file     test_pathchk.c
 * @brief    QEMU test for the POSIX.1-2024 XCU pathchk utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0073 */

#define PC_USAGE "pathchk: usage: pathchk [-p] [-P] pathname...\n"

/* Expect exit status 0, empty stdout, and empty stderr. */
static int expect_ok(char *const argv[], const char *what, struct util_run *r) {
    if (util_run_capture("/bin/pathchk", argv, NULL, r) != 0 ||
        r->status != 0 || r->out[0] != '\0' || r->err[0] != '\0') {
        printf("[FAIL] pathchk %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect exit status 1, empty stdout, and a non-empty stderr diagnostic. */
static int expect_err(char *const argv[], const char *what,
                      struct util_run *r) {
    if (util_run_capture("/bin/pathchk", argv, NULL, r) != 0 ||
        r->status != 1 || r->out[0] != '\0' || r->err[0] == '\0') {
        printf("[FAIL] pathchk %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect the exact usage diagnostic on stderr with empty stdout and status 1.
 */
static int expect_usage(char *const argv[], const char *what,
                        struct util_run *r) {
    if (util_run_capture("/bin/pathchk", argv, NULL, r) != 0 ||
        r->status != 1 || r->out[0] != '\0' || strcmp(r->err, PC_USAGE) != 0) {
        printf("[FAIL] pathchk %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Build a pathname of exact length len whose components hold at most 14
 * portable chars and join with single slashes. */
static int build_p_path(char *buf, size_t len) {
    if (len == 0u) {
        buf[0] = '\0';
        return 0;
    }
    size_t n = (len + 15u) / 15u;       /* component count */
    size_t excess = 15u * n - 1u - len; /* bytes to trim from the tail */
    size_t trim_last = 0u;
    size_t trim_prev = 0u;
    if (excess > 13u) {
        trim_last = 13u;
        trim_prev = excess - 13u;
    } else {
        trim_last = excess;
    }
    size_t i = 0u;
    for (size_t c = 0; c < n; c++) {
        size_t clen = 14u;
        if (c + 1u == n) {
            clen -= trim_last;
        } else if (c + 2u == n) {
            clen -= trim_prev;
        }
        if (clen == 0u) {
            return -1;
        }
        if (c > 0u) {
            buf[i++] = '/';
        }
        for (size_t k = 0; k < clen; k++) {
            buf[i++] = (char)('a' + (k % 26u));
        }
    }
    buf[len] = '\0';
    return (i == len) ? 0 : -1;
}

/* Fill buf with a "pc_" prefix plus 'x' chars for a component of length len. */
static void build_long_comp(char *buf, size_t len) {
    buf[0] = 'p';
    buf[1] = 'c';
    buf[2] = '_';
    for (size_t k = 3; k < len; k++) {
        buf[k] = 'x';
    }
    buf[len] = '\0';
}

/* Prepend "/tmp/" to a built component path and return the total length. */
static size_t tmp_prefix_path(char *dst, const char *src, size_t srclen) {
    memcpy(dst, "/tmp/", 5u);
    memcpy(dst + 5u, src, srclen);
    dst[5u + srclen] = '\0';
    return 5u + srclen;
}

int test_pathchk_utility(void) {
    struct util_run r = {0};
    char saved_cwd[256];
    char long256[300];
    char long130[300];
    char p250[300];
    char p251[300];
    char full255[300];
    char full256[300];
    char nonascii[16];
    mode_t saved_umask;
    int rc = -1;

    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL) {
        printf("[FAIL] pathchk test getcwd failed\n");
        return -1;
    }
    saved_umask = umask(0u);
    (void)umask(saved_umask);
    if (chdir("/tmp") != 0) {
        printf("[FAIL] pathchk test chdir failed\n");
        return -1;
    }
    (void)umask(022u);

    /* Seed a regular file, a directory, a hyphen name, a space name, and a
     * directory without search permission. */
    if (util_write_text_file("pc_file", "x\n") != 0 ||
        mkdir("pc_dir", 0755u) != 0 ||
        util_write_text_file("-foo", "x\n") != 0 ||
        util_write_text_file("pc file.txt", "x\n") != 0 ||
        mkdir("pc_nx", 0000u) != 0 || chmod("pc_nx", 0400u) != 0) {
        printf("[FAIL] pathchk test seed files failed\n");
        goto cleanup;
    }

    /* 1. Valid paths in default mode: an existing file, an existing directory,
     *    a missing leaf in an existing directory, the root, spaces and
     *    punctuation, and a leading hyphen reached with --. */
    char *a0[] = {"pathchk", "pc_file", NULL};
    char *a1[] = {"pathchk", "pc_dir", NULL};
    char *a2[] = {"pathchk", "pc_dir/nosuch", NULL};
    char *a3[] = {"pathchk", "/", NULL};
    char *a4[] = {"pathchk", "pc file.txt", NULL};
    char *a5[] = {"pathchk", "pc x@!.y", NULL};
    char *a6[] = {"pathchk", "--", "-foo", NULL};
    char *a7[] = {"pathchk", "pc_nx", NULL};
    if (expect_ok(a0, "existing file", &r) != 0 ||
        expect_ok(a1, "existing directory", &r) != 0 ||
        expect_ok(a2, "missing leaf", &r) != 0 ||
        expect_ok(a3, "root", &r) != 0 ||
        expect_ok(a4, "space and dot", &r) != 0 ||
        expect_ok(a5, "punctuation missing leaf", &r) != 0 ||
        expect_ok(a6, "-- leading hyphen", &r) != 0 ||
        expect_ok(a7, "unsearchable final directory", &r) != 0) {
        goto cleanup;
    }

    /* 2. Default-mode file system errors: a non-directory intermediate
     *    component or trailing slash, an unsearchable directory prefix or cwd,
     *    a component over NAME_MAX, a component over the file system limit, and
     *    a pathname at or over PATH_MAX (including NUL). A 255-byte pathname
     *    still passes. */
    build_long_comp(long256, 256u);
    build_long_comp(long130, 130u);
    if (build_p_path(p250, 250u) != 0 || build_p_path(p251, 251u) != 0) {
        printf("[FAIL] pathchk test path build failed\n");
        goto cleanup;
    }
    tmp_prefix_path(full255, p250, 250u);
    tmp_prefix_path(full256, p251, 251u);
    char *b0[] = {"pathchk", "/tmp/pc_file/child", NULL};
    char *b0s[] = {"pathchk", "pc_file/", NULL};
    char *b1[] = {"pathchk", "pc_nx/child", NULL};
    char *b1s[] = {"pathchk", "pc_nx/", NULL};
    char *b2[] = {"pathchk", long256, NULL};
    char *b3[] = {"pathchk", long130, NULL};
    char *b4[] = {"pathchk", full256, NULL};
    char *b5[] = {"pathchk", full255, NULL};
    if (expect_err(b0, "ENOTDIR intermediate", &r) != 0 ||
        expect_err(b0s, "ENOTDIR trailing slash", &r) != 0 ||
        expect_err(b1, "EACCES directory", &r) != 0 ||
        expect_err(b1s, "EACCES trailing slash", &r) != 0 ||
        expect_err(b2, "component over NAME_MAX", &r) != 0 ||
        expect_err(b3, "component over fs limit", &r) != 0 ||
        expect_err(b4, "path 256 fails PATH_MAX", &r) != 0 ||
        expect_ok(b5, "path 255 fits PATH_MAX", &r) != 0) {
        goto cleanup;
    }
    /* Relative pathname inside an unsearchable cwd fails, while "." passes. */
    pid_t cw_pid = fork();
    if (cw_pid < 0) {
        printf("[FAIL] pathchk unsearchable cwd fork failed\n");
        goto cleanup;
    }
    if (cw_pid == 0) {
        if (chdir("pc_nx") != 0) {
            _exit(10);
        }
        struct util_run cr = {0};
        char *rel_bad[] = {"pathchk", "child", NULL};
        char *rel_dot[] = {"pathchk", ".", NULL};
        if (util_run_capture("/bin/pathchk", rel_bad, NULL, &cr) != 0 ||
            cr.status != 1 || cr.err[0] == '\0') {
            _exit(11);
        }
        if (util_run_capture("/bin/pathchk", rel_dot, NULL, &cr) != 0 ||
            cr.status != 0 || cr.err[0] != '\0') {
            _exit(12);
        }
        _exit(0);
    }
    int cw_st = 0;
    if (waitpid(cw_pid, &cw_st, 0) != cw_pid || !WIFEXITED(cw_st) ||
        WEXITSTATUS(cw_st) != 0) {
        printf("[FAIL] pathchk unsearchable cwd check failed st=%d\n",
               WIFEXITED(cw_st) ? WEXITSTATUS(cw_st) : -1);
        goto cleanup;
    }

    /* 3. -p boundaries: a 14-char component passes and 15 fails, a 255-byte
     *    pathname passes and 256 fails, portable chars pass, and space, at,
     *    tilde, and non-ASCII bytes fail. -p does not touch the file system, so
     *    /tmp/pc_file/child still passes. */
    nonascii[0] = 'p';
    nonascii[1] = 'c';
    nonascii[2] = (char)0xC3;
    nonascii[3] = (char)0xA9;
    nonascii[4] = 'f';
    nonascii[5] = 'i';
    nonascii[6] = 'l';
    nonascii[7] = 'e';
    nonascii[8] = '\0';
    char *d0[] = {"pathchk", "-p", "abcdefghijklmn", NULL};
    char *d1[] = {"pathchk", "-p", "abcdefghijklmno", NULL};
    char *d2[] = {"pathchk", "-p", "Aa0._-Zz9", NULL};
    char *d3[] = {"pathchk", "-p", "pc file.txt", NULL};
    char *d4[] = {"pathchk", "-p", "pc@file", NULL};
    char *d5[] = {"pathchk", "-p", "pc~file", NULL};
    char *d6[] = {"pathchk", "-p", nonascii, NULL};
    char *d7[] = {"pathchk", "-p", "/tmp/pc_file/child", NULL};
    char *d8[] = {"pathchk", "-p", full255, NULL};
    char *d9[] = {"pathchk", "-p", full256, NULL};
    if (expect_ok(d0, "-p component 14", &r) != 0 ||
        expect_err(d1, "-p component 15", &r) != 0 ||
        expect_ok(d2, "-p portable chars", &r) != 0 ||
        expect_err(d3, "-p space", &r) != 0 ||
        expect_err(d4, "-p at", &r) != 0 ||
        expect_err(d5, "-p tilde", &r) != 0 ||
        expect_err(d6, "-p non-ASCII", &r) != 0 ||
        expect_ok(d7, "-p ignores file system", &r) != 0 ||
        expect_ok(d8, "-p path 255", &r) != 0 ||
        expect_err(d9, "-p path 256", &r) != 0) {
        goto cleanup;
    }

    /* 4. -P checks: an empty pathname fails with -P and passes without it,
     *    leading hyphens fail on the first and nested components, non-leading
     *    hyphens pass, and -pP and -Pp enforce both checks. */
    char *e0[] = {"pathchk", "", NULL};
    char *e1[] = {"pathchk", "-P", "", NULL};
    char *e2[] = {"pathchk", "-p", "", NULL};
    char *e3[] = {"pathchk", "-pP", "", NULL};
    char *e4[] = {"pathchk", "-P", "--", "-a", NULL};
    char *e4b[] = {"pathchk", "-P", "--", "-", NULL};
    char *e5[] = {"pathchk", "-P", "dir/-b", NULL};
    char *e6[] = {"pathchk", "-P", "/tmp/-baz", NULL};
    char *e7[] = {"pathchk", "-P", "a-b", NULL};
    char *e8[] = {"pathchk", "-Pp", "a-b", NULL};
    char *e9[] = {"pathchk", "-pP", "pc@file", NULL};
    char *e10[] = {"pathchk", "-Pp", "dir/-b", NULL};
    char *e11[] = {"pathchk", "-p", "-P", "pc@file", NULL};
    char *e12[] = {"pathchk", "-pP", "Aa0._-", NULL};
    if (expect_ok(e0, "empty default", &r) != 0 ||
        expect_err(e1, "-P empty", &r) != 0 ||
        expect_ok(e2, "-p empty", &r) != 0 ||
        expect_err(e3, "-pP empty", &r) != 0 ||
        expect_err(e4, "-P -- leading hyphen", &r) != 0 ||
        expect_err(e4b, "-P -- single hyphen", &r) != 0 ||
        expect_err(e5, "-P nested hyphen", &r) != 0 ||
        expect_err(e6, "-P tmp hyphen", &r) != 0 ||
        expect_ok(e7, "-P inner hyphen", &r) != 0 ||
        expect_ok(e8, "-Pp inner hyphen", &r) != 0 ||
        expect_err(e9, "-pP non-portable", &r) != 0 ||
        expect_err(e10, "-Pp nested hyphen", &r) != 0 ||
        expect_err(e11, "-p -P non-portable", &r) != 0 ||
        expect_ok(e12, "-pP portable", &r) != 0) {
        goto cleanup;
    }

    /* 5. Multiple operands: all valid operands give status 0. A mix of invalid
     *    and valid operands checks every operand, writes the diagnostics, keeps
     *    stdout empty, and gives status 1. */
    char *f0[] = {"pathchk", "pc_file", "pc_dir", "/", NULL};
    char *f1[] = {"pathchk", "-p",      "pc_file", "pc@bad1",
                  "pc_dir",  "pc@bad2", NULL};
    char *f2[] = {"pathchk", "-p", "pc_file", "pc@x", "pc_dir", NULL};
    if (expect_ok(f0, "all valid operands", &r) != 0) {
        goto cleanup;
    }
    if (util_run_capture("/bin/pathchk", f1, NULL, &r) != 0 || r.status != 1 ||
        r.out[0] != '\0' || strstr(r.err, "pc@bad1") == NULL ||
        strstr(r.err, "pc@bad2") == NULL) {
        printf("[FAIL] pathchk two invalid operands st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        goto cleanup;
    }
    if (expect_err(f2, "mixed operands", &r) != 0) {
        goto cleanup;
    }

    printf("[OK] pathchk utility operands, options, and exit status "
           "verified\n");

    /* 6. Unknown options with and without a valid trailing operand and a
     *    missing operand write the exact usage diagnostic with status 1. */
    char *g0[] = {"pathchk", "-z", NULL};
    char *g1[] = {"pathchk", "-z", "/tmp", NULL};
    char *g2[] = {"pathchk", "-pPz", "x", NULL};
    char *g3[] = {"pathchk", NULL};
    if (expect_usage(g0, "unknown option", &r) != 0 ||
        expect_usage(g1, "unknown option with operand", &r) != 0 ||
        expect_usage(g2, "grouped unknown option", &r) != 0 ||
        expect_usage(g3, "missing operand", &r) != 0) {
        goto cleanup;
    }

    /* 7. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    char *h0[] = {"pathchk", "pc_file", NULL};
    char *h1[] = {"pathchk", "-p", "pc@x", NULL};
    int env_ok = (expect_ok(h0, "locale env valid", &r) == 0 &&
                  expect_err(h1, "locale env invalid", &r) == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        goto cleanup;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] pathchk test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    char *h2[] = {"pathchk", "pc_file", NULL};
    int sig_ok = (expect_ok(h2, "inherited SIG_IGN", &r) == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        goto cleanup;
    }

    printf("[OK] pathchk environment, streams, and signal defaults "
           "verified\n");
    rc = 0;

cleanup:
    (void)unlink("pc file.txt");
    (void)unlink("-foo");
    (void)unlink("pc_file");
    (void)chmod("pc_nx", 0755u);
    (void)rmdir("pc_nx");
    (void)rmdir("pc_dir");
    (void)umask(saved_umask);
    (void)chdir(saved_cwd);
    return rc;
}
