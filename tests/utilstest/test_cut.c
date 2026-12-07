/**
 * @file     test_cut.c
 * @brief    QEMU test for the POSIX.1-2024 XCU cut utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0050 */

static const char *k_usage =
    "cut: usage: cut -b list [-n] | -c list | -f list [-d delim] [-s] "
    "[file ...]\n";

static int run_cut(char *const argv[], const char *input,
                   struct util_run *res) {
    return util_run_capture("/bin/cut", argv, input, res);
}

static int write_cut_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] cut test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_cut(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] cut %s st=%d out='%s' err='%s' want st=%d "
               "out='%s' err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

static int expect_err(char *const argv[], const char *input, int want_st,
                      const char *want_err, struct util_run *res,
                      const char *what) {
    if (run_cut(argv, input, res) != 0 || res->status != want_st ||
        res->out[0] != '\0' ||
        (want_err != NULL && strcmp(res->err, want_err) != 0) ||
        (want_err == NULL && res->err[0] == '\0')) {
        printf("[FAIL] cut %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_cut_utility(void) {
    struct util_run r = {0};

    if (write_cut_file("/tmp/cut_bytes.txt", "abcdefgh\n") != 0 ||
        write_cut_file("/tmp/cut_tab.txt", "a\tbb\tccc\tdDDD\n") != 0 ||
        write_cut_file("/tmp/cut_colon.txt", "1:aa:bb\nplain\n3:cc:dd\n") !=
            0 ||
        write_cut_file("/tmp/cut_empty.txt", "") != 0 ||
        write_cut_file("/tmp/cut_nn.txt", "abcd") != 0) {
        return -1;
    }

    /* 1. The -b option selects byte positions, -m ranges, and blank lists. */
    char *b1[] = {"cut", "-b", "1-3", "/tmp/cut_bytes.txt", NULL};
    char *b2[] = {"cut", "-b", "2,5", "/tmp/cut_bytes.txt", NULL};
    char *b3[] = {"cut", "-b", "6-", "/tmp/cut_bytes.txt", NULL};
    char *b4[] = {"cut", "-b", "1-8", "/tmp/cut_bytes.txt", NULL};
    char *b5[] = {"cut", "-b", "-3", "/tmp/cut_bytes.txt", NULL};
    char *b6[] = {"cut", "-b", "1-2  5", "/tmp/cut_bytes.txt", NULL};
    if (expect_run(b1, NULL, 0, "abc\n", "", &r, "-b 1-3") != 0 ||
        expect_run(b2, NULL, 0, "be\n", "", &r, "-b 2,5") != 0 ||
        expect_run(b3, NULL, 0, "fgh\n", "", &r, "-b 6-") != 0 ||
        expect_run(b4, NULL, 0, "abcdefgh\n", "", &r, "-b 1-8") != 0 ||
        expect_run(b5, NULL, 0, "abc\n", "", &r, "-b -3") != 0 ||
        expect_run(b6, NULL, 0, "abe\n", "", &r, "-b blank list") != 0) {
        return -1;
    }

    /* 2. The -c option selects characters and keeps a missing newline. */
    char *c1[] = {"cut", "-c", "2-4", "/tmp/cut_bytes.txt", NULL};
    char *c2[] = {"cut", "-c", "2-3", "/tmp/cut_nn.txt", NULL};
    char *c3[] = {"cut", "-c", "1", "/tmp/cut_empty.txt", NULL};
    if (expect_run(c1, NULL, 0, "bcd\n", "", &r, "-c 2-4") != 0 ||
        expect_run(c2, NULL, 0, "bc", "", &r, "-c no newline") != 0 ||
        expect_run(c3, NULL, 0, "", "", &r, "-c empty file") != 0) {
        return -1;
    }

    /* 3. The -f option selects tab fields with default and range lists. */
    char *f1[] = {"cut", "-f", "2", "/tmp/cut_tab.txt", NULL};
    char *f2[] = {"cut", "-f", "1,3", "/tmp/cut_tab.txt", NULL};
    char *f3[] = {"cut", "-f", "2-3", "/tmp/cut_tab.txt", NULL};
    char *f4[] = {"cut", "-f", "4-", "/tmp/cut_tab.txt", NULL};
    char *f5[] = {"cut", "-f", "9", "/tmp/cut_tab.txt", NULL};
    char *f6[] = {"cut", "-f", "-2", "/tmp/cut_tab.txt", NULL};
    char *f7[] = {"cut", "-f", "1 3", "/tmp/cut_tab.txt", NULL};
    if (expect_run(f1, NULL, 0, "bb\n", "", &r, "-f 2") != 0 ||
        expect_run(f2, NULL, 0, "a\tccc\n", "", &r, "-f 1,3") != 0 ||
        expect_run(f3, NULL, 0, "bb\tccc\n", "", &r, "-f 2-3") != 0 ||
        expect_run(f4, NULL, 0, "dDDD\n", "", &r, "-f 4-") != 0 ||
        expect_run(f5, NULL, 0, "\n", "", &r, "-f missing field") != 0 ||
        expect_run(f6, NULL, 0, "a\tbb\n", "", &r, "-f -2") != 0 ||
        expect_run(f7, NULL, 0, "a\tccc\n", "", &r, "-f blank list") != 0) {
        return -1;
    }

    /* 4. The -d and -s options set a delimiter and suppress plain lines. */
    char *d1[] = {"cut", "-d:", "-f", "2", "/tmp/cut_colon.txt", NULL};
    char *d2[] = {"cut", "-d:", "-s", "-f", "2", "/tmp/cut_colon.txt", NULL};
    char *d3[] = {"cut", "-d:", "-f", "1,3", "/tmp/cut_colon.txt", NULL};
    if (expect_run(d1, NULL, 0, "aa\nplain\ncc\n", "", &r, "-d: -f 2") != 0 ||
        expect_run(d2, NULL, 0, "aa\ncc\n", "", &r, "-s suppression") != 0 ||
        expect_run(d3, NULL, 0, "1:bb\nplain\n3:dd\n", "", &r, "-f 1,3") != 0) {
        return -1;
    }

    /* 5. The -n option applies to -b, stdin, '-', multiple files, and --. */
    char *n1[] = {"cut", "-nb", "1-2", NULL};
    char *n1b[] = {"cut", "-b", "1-2", "-n", NULL};
    char *n2[] = {"cut", "-c", "3-", "/tmp/cut_bytes.txt", "-", NULL};
    char *n3[] = {"cut", "-c", "1", "/tmp/cut_bytes.txt", "/tmp/cut_nn.txt",
                  NULL};
    /* The second file has no final newline, so its slice stays unterminated. */
    if (expect_run(n1, "abcdef\n", 0, "ab\n", "", &r, "-nb stdin") != 0 ||
        expect_run(n1b, "abcdef\n", 0, "ab\n", "", &r, "-b -n stdin") != 0 ||
        expect_run(n2, "XYZW\n", 0, "cdefgh\nZW\n", "", &r, "'-' operand") !=
            0 ||
        expect_run(n3, NULL, 0, "a\na", "", &r, "two files") != 0) {
        return -1;
    }
    (void)mkdir("/tmp/cut_dd", 0755u);
    if (write_cut_file("/tmp/cut_dd/-c", "abc\n") != 0) {
        (void)unlink("/tmp/cut_dd/-c");
        (void)rmdir("/tmp/cut_dd");
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/cut_dd") != 0) {
        printf("[FAIL] cut double-dash chdir failed\n");
        (void)unlink("/tmp/cut_dd/-c");
        (void)rmdir("/tmp/cut_dd");
        return -1;
    }
    char *dd1[] = {"cut", "-b", "2", "--", "-c", NULL};
    int dd_ok =
        (expect_run(dd1, NULL, 0, "b\n", "", &r, "-- leading hyphen") == 0);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/cut_dd/-c");
    (void)rmdir("/tmp/cut_dd");
    if (!dd_ok) {
        return -1;
    }

    /* 5b. UTF-8 -c, -b -n, and multibyte -d work under LC_ALL=C.UTF-8. */
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    char *u1[] = {"cut", "-c", "4", NULL};
    char *u2[] = {"cut", "-b", "1-4", "-n", NULL};
    char *u3[] = {"cut", "-b", "1-5", "-n", NULL};
    char *u4[] = {"cut", "-b", "5-", "-n", NULL};
    char *u5[] = {"cut", "-d", "\xC3\xA9", "-f", "1,3", NULL};
    int utf8_ok = (expect_run(u1, "caf\xC3\xA9\n", 0, "\xC3\xA9\n", "", &r,
                              "utf8 -c 4") == 0 &&
                   expect_run(u2, "caf\xC3\xA9\n", 0, "caf\n", "", &r,
                              "utf8 -b 1-4 -n") == 0 &&
                   expect_run(u3, "caf\xC3\xA9\n", 0, "caf\xC3\xA9\n", "", &r,
                              "utf8 -b 1-5 -n") == 0 &&
                   expect_run(u4, "caf\xC3\xA9\n", 0, "\xC3\xA9\n", "", &r,
                              "utf8 -b 5- -n") == 0 &&
                   expect_run(u5,
                              "a\xC3\xA9"
                              "b\xC3\xA9"
                              "c\n",
                              0,
                              "a\xC3\xA9"
                              "c\n",
                              "", &r, "utf8 -d delim") == 0);
    (void)unsetenv("LC_ALL");
    if (!utf8_ok) {
        return -1;
    }

    printf("[OK] cut utility options, operands, and exit status verified\n");

    /* 6. Option and range-list errors write the usage and give status 1. */
    char *x0[] = {"cut", NULL};
    char *x1[] = {"cut", "-b", NULL};
    char *x2[] = {"cut", "-z", "1", "/tmp/cut_bytes.txt", NULL};
    char *x3[] = {"cut", "-b", "1", "-f", "1", "/tmp/cut_bytes.txt", NULL};
    char *x4[] = {"cut", "-c", "1", "-n", "/tmp/cut_bytes.txt", NULL};
    char *x5[] = {"cut", "-d:", "1", "/tmp/cut_bytes.txt", NULL};
    char *x6[] = {"cut", "-s", "1", "/tmp/cut_bytes.txt", NULL};
    char *x7[] = {"cut", "-b", "0", "/tmp/cut_bytes.txt", NULL};
    char *x8[] = {"cut", "-b", "3-1", "/tmp/cut_bytes.txt", NULL};
    char *x9[] = {"cut", "-b", "1,", "/tmp/cut_bytes.txt", NULL};
    char *x10[] = {"cut", "-b", "x", "/tmp/cut_bytes.txt", NULL};
    char *x11[] = {"cut", "-b", "", "/tmp/cut_bytes.txt", NULL};
    if (expect_err(x0, NULL, 1, k_usage, &r, "no options") != 0 ||
        expect_err(x1, NULL, 1, k_usage, &r, "-b missing list") != 0 ||
        expect_err(x2, NULL, 1, k_usage, &r, "bad option") != 0 ||
        expect_err(x3, NULL, 1, k_usage, &r, "two selection options") != 0 ||
        expect_err(x4, NULL, 1, k_usage, &r, "-n with -c") != 0 ||
        expect_err(x5, NULL, 1, k_usage, &r, "-d without -f") != 0 ||
        expect_err(x6, NULL, 1, k_usage, &r, "-s without -f") != 0 ||
        expect_err(x7, NULL, 1, k_usage, &r, "zero position") != 0 ||
        expect_err(x8, NULL, 1, k_usage, &r, "reversed range") != 0 ||
        expect_err(x9, NULL, 1, k_usage, &r, "trailing comma") != 0 ||
        expect_err(x10, NULL, 1, k_usage, &r, "non-digit list") != 0 ||
        expect_err(x11, NULL, 1, k_usage, &r, "empty list") != 0) {
        return -1;
    }
    char *y1[] = {"cut", "-d", "ab", "-f", "1", "/tmp/cut_bytes.txt", NULL};
    char *y2[] = {"cut", "-b", "1", "/tmp/cut_missing.txt", NULL};
    (void)mkdir("/tmp/cut_dir", 0755u);
    char *y3[] = {"cut", "-b", "1", "/tmp/cut_dir", NULL};
    if (expect_err(y1, NULL, 1, NULL, &r, "multi-byte delimiter") != 0 ||
        expect_err(y2, NULL, 1, NULL, &r, "missing file") != 0 ||
        expect_err(y3, NULL, 1, NULL, &r, "directory operand") != 0) {
        (void)rmdir("/tmp/cut_dir");
        return -1;
    }
    (void)rmdir("/tmp/cut_dir");

    /* 7. The V1_chap08 variables keep the output byte transparent. */
    char *e1[] = {"cut", "-c", "2-4", "/tmp/cut_bytes.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_cut(e1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "bcd\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] cut locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 8. A closed stdout gives status 1 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] cut write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/cut", b1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] cut closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 9. An inherited SIG_IGN disposition does not change cut runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] cut test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_cut(b1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "abc\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] cut under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    (void)unlink("/tmp/cut_bytes.txt");
    (void)unlink("/tmp/cut_tab.txt");
    (void)unlink("/tmp/cut_colon.txt");
    (void)unlink("/tmp/cut_empty.txt");
    (void)unlink("/tmp/cut_nn.txt");

    printf("[OK] cut environment, streams, and signal defaults verified\n");
    return 0;
}
