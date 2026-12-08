/**
 * @file     test_unexpand.c
 * @brief    QEMU test for the POSIX.1-2024 XCU unexpand utility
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

/* need:: VER_LIBC_0058 */

static const char *k_usage =
    "unexpand: usage: unexpand [-a|-t tablist] [file ...]\n";

static int run_unexpand(char *const argv[], const char *input,
                        struct util_run *res) {
    return util_run_capture("/bin/unexpand", argv, input, res);
}

static int write_ue_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] unexpand test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_unexpand(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] unexpand %s st=%d out='%s' err='%s' want st=%d "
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
    if (run_unexpand(argv, input, res) != 0 || res->status != want_st ||
        res->out[0] != '\0' ||
        (want_err != NULL && strcmp(res->err, want_err) != 0) ||
        (want_err == NULL && res->err[0] == '\0')) {
        printf("[FAIL] unexpand %s st=%d out='%s' err='%s'\n", what,
               res->status, res->out, res->err);
        return -1;
    }
    return 0;
}

int test_unexpand_utility(void) {
    struct util_run r = {0};
    int rc = -1;
    char saved_cwd[256] = {0};
    int in_dd = 0;

    if (write_ue_file("/tmp/unexpand_a.txt", "        x  y\n") != 0 ||
        write_ue_file("/tmp/unexpand_b.txt", "ab      cd\n") != 0 ||
        write_ue_file("/tmp/unexpand_empty.txt", "") != 0) {
        goto cleanup;
    }

    /* 1. The default converts only leading blanks with 8-column stops. */
    char *f1[] = {"unexpand", "/tmp/unexpand_a.txt", NULL};
    char *s0[] = {"unexpand", NULL};
    if (expect_run(f1, NULL, 0, "\tx  y\n", "", &r, "default leading file") !=
            0 ||
        expect_run(s0, "                z\n", 0, "\t\tz\n", "", &r,
                   "default 16 spaces") != 0 ||
        expect_run(s0, " x\n", 0, " x\n", "", &r, "default single space") !=
            0) {
        goto cleanup;
    }

    /* 2. The -a option converts every run of two or more blanks. */
    char *a0[] = {"unexpand", "/tmp/unexpand_b.txt", NULL};
    char *a1[] = {"unexpand", "-a", "/tmp/unexpand_b.txt", NULL};
    if (expect_run(a0, NULL, 0, "ab      cd\n", "", &r,
                   "default keeps inner blanks") != 0 ||
        expect_run(a1, NULL, 0, "ab\tcd\n", "", &r, "-a all blanks") != 0) {
        goto cleanup;
    }

    /* 3. The -t option sets a uniform width and implies -a. */
    char *t1[] = {"unexpand", "-t", "8", "/tmp/unexpand_b.txt", NULL};
    char *t2[] = {"unexpand", "-t", "4", NULL};
    if (expect_run(t1, NULL, 0, "ab\tcd\n", "", &r, "-t implies -a") != 0 ||
        expect_run(t2, "abcd      ef\n", 0, "abcd\t  ef\n", "", &r,
                   "-t 4 width") != 0) {
        goto cleanup;
    }

    /* 4. The -t option accepts comma and multi-blank stop lists. */
    char *l1[] = {"unexpand", "-t", "2,5", NULL};
    char *l2[] = {"unexpand", "-t", "2 5", NULL};
    char *l3[] = {"unexpand", "-t", "2, 5", NULL};
    char *l4[] = {"unexpand", "-t", "2  5", NULL};
    if (expect_run(l1, "ab   cd\n", 0, "ab\tcd\n", "", &r, "-t 2,5") != 0 ||
        expect_run(l2, "ab   cd\n", 0, "ab\tcd\n", "", &r, "-t blank list") !=
            0 ||
        expect_run(l3, "ab   cd\n", 0, "ab\tcd\n", "", &r,
                   "-t comma-blank list") != 0 ||
        expect_run(l4, "ab   cd\n", 0, "ab\tcd\n", "", &r,
                   "-t multi-blank list") != 0) {
        goto cleanup;
    }

    /* 5. A single space never becomes a tab. */
    char *p1[] = {"unexpand", "-a", NULL};
    char *p2[] = {"unexpand", "-t", "4,5", NULL};
    if (expect_run(s0, "abcdefg ", 0, "abcdefg ", "", &r,
                   "standalone single space") != 0 ||
        expect_run(p1, "abcdefg ", 0, "abcdefg ", "", &r, "-a single space") !=
            0 ||
        expect_run(p2, "\t ", 0, "\t ", "", &r, "trailing space after tab") !=
            0) {
        goto cleanup;
    }

    /* 6. Mixed space+tab runs coalesce, and tabs past the last stop stay. */
    char *k1[] = {"unexpand", "-t", "4,8", NULL};
    if (expect_run(s0, "    \tfoo\n", 0, "\tfoo\n", "", &r,
                   "4 spaces then tab") != 0 ||
        expect_run(s0, "        \tfoo\n", 0, "\t\tfoo\n", "", &r,
                   "8 spaces then tab") != 0 ||
        expect_run(s0, " \tfoo\n", 0, "\tfoo\n", "", &r,
                   "single space then tab") != 0 ||
        expect_run(t2, "a  \t  b\n", 0, "a\t  b\n", "", &r,
                   "-t 4 mixed inner run") != 0 ||
        expect_run(k1, "abcdefgh\t \tX\n", 0, "abcdefgh\t \tX\n", "", &r,
                   "tab past last stop") != 0) {
        goto cleanup;
    }

    /* 7. A backspace decrements the column count and clamps at zero. */
    char *b1[] = {"unexpand", "-t", "4", NULL};
    if (expect_run(b1, "a\bc   d\n", 0, "a\bc\td\n", "", &r,
                   "backspace decrement") != 0 ||
        expect_run(b1, "abc   d\n", 0, "abc\t  d\n", "", &r,
                   "no backspace control") != 0 ||
        expect_run(p1, "\b        x\n", 0, "\b\tx\n", "", &r,
                   "backspace at col 0") != 0) {
        goto cleanup;
    }

    /* 8. UTF-8 characters advance the column by one position. */
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    int utf8_ok = (expect_run(p1, "caf\xC3\xA9    X\n", 0, "caf\xC3\xA9\tX\n",
                              "", &r, "utf8 column") == 0);
    (void)unsetenv("LC_ALL");
    if (!utf8_ok) {
        goto cleanup;
    }

    /* 9. Raw high bytes advance one column in the C locale. */
    (void)setenv("LC_ALL", "C", 1);
    int raw_ok = (expect_run(p1, "\xE9       X\n", 0, "\xE9\tX\n", "", &r,
                             "raw high byte") == 0);
    (void)unsetenv("LC_ALL");
    if (!raw_ok) {
        goto cleanup;
    }

    /* 10. The '-' operand, several files, and an empty file work. */
    char *m1[] = {"unexpand", "/tmp/unexpand_a.txt", "-", NULL};
    char *m2[] = {"unexpand", "/tmp/unexpand_a.txt", "/tmp/unexpand_b.txt",
                  NULL};
    char *m3[] = {"unexpand", "/tmp/unexpand_empty.txt", NULL};
    if (expect_run(m1, "        w\n", 0, "\tx  y\n\tw\n", "", &r,
                   "'-' operand") != 0 ||
        expect_run(m2, NULL, 0, "\tx  y\nab      cd\n", "", &r,
                   "multiple files") != 0 ||
        expect_run(m3, NULL, 0, "", "", &r, "empty file") != 0) {
        goto cleanup;
    }

    /* 11. A missing file continues with the remaining files. */
    char *c1[] = {"unexpand", "/tmp/unexpand_missing.txt",
                  "/tmp/unexpand_a.txt", NULL};
    if (run_unexpand(c1, NULL, &r) != 0 || r.status != 1 ||
        strcmp(r.out, "\tx  y\n") != 0 || r.err[0] == '\0') {
        printf("[FAIL] unexpand missing-then-valid st=%d out='%s'\n", r.status,
               r.out);
        goto cleanup;
    }

    /* 12. The -- option ends option processing for a leading hyphen. */
    (void)mkdir("/tmp/unexpand_dd", 0755u);
    if (write_ue_file("/tmp/unexpand_dd/-h", "        q\n") != 0) {
        goto cleanup;
    }
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/unexpand_dd") != 0) {
        printf("[FAIL] unexpand double-dash chdir failed\n");
        goto cleanup;
    }
    in_dd = 1;
    char *d1[] = {"unexpand", "--", "-h", NULL};
    int dd_ok =
        (expect_run(d1, NULL, 0, "\tq\n", "", &r, "-- leading hyphen") == 0);
    (void)chdir(saved_cwd);
    in_dd = 0;
    if (!dd_ok) {
        goto cleanup;
    }

    /* 13. Option and tablist errors write the usage and give status 1. */
    char *x0[] = {"unexpand", "-z", "/tmp/unexpand_a.txt", NULL};
    char *x1[] = {"unexpand", "-t", NULL};
    char *x2[] = {"unexpand", "-t", "", "/tmp/unexpand_a.txt", NULL};
    char *x3[] = {"unexpand", "-t", "0", "/tmp/unexpand_a.txt", NULL};
    char *x4[] = {"unexpand", "-t", "5,3", "/tmp/unexpand_a.txt", NULL};
    char *x5[] = {"unexpand", "-t", "4,4", "/tmp/unexpand_a.txt", NULL};
    char *x6[] = {"unexpand", "-t", "1,", "/tmp/unexpand_a.txt", NULL};
    char *x7[] = {"unexpand", "-t", ",1", "/tmp/unexpand_a.txt", NULL};
    char *x8[] = {"unexpand", "-t", "1,,2", "/tmp/unexpand_a.txt", NULL};
    char *x9[] = {"unexpand", "-t", "+4", "/tmp/unexpand_a.txt", NULL};
    char *xa[] = {"unexpand", "-t", "x", "/tmp/unexpand_a.txt", NULL};
    if (expect_err(x0, NULL, 1, k_usage, &r, "bad option") != 0 ||
        expect_err(x1, NULL, 1, k_usage, &r, "-t missing list") != 0 ||
        expect_err(x2, NULL, 1, k_usage, &r, "empty list") != 0 ||
        expect_err(x3, NULL, 1, k_usage, &r, "zero stop") != 0 ||
        expect_err(x4, NULL, 1, k_usage, &r, "non-increasing list") != 0 ||
        expect_err(x5, NULL, 1, k_usage, &r, "equal stops") != 0 ||
        expect_err(x6, NULL, 1, k_usage, &r, "trailing comma") != 0 ||
        expect_err(x7, NULL, 1, k_usage, &r, "leading comma") != 0 ||
        expect_err(x8, NULL, 1, k_usage, &r, "double comma") != 0 ||
        expect_err(x9, NULL, 1, k_usage, &r, "signed stop") != 0 ||
        expect_err(xa, NULL, 1, k_usage, &r, "non-digit list") != 0) {
        goto cleanup;
    }

    /* 14. A missing file and a directory operand give status 1. */
    char *y1[] = {"unexpand", "/tmp/unexpand_missing.txt", NULL};
    char *y2[] = {"unexpand", "/tmp/unexpand_dd", NULL};
    if (expect_err(y1, NULL, 1, NULL, &r, "missing file") != 0 ||
        expect_err(y2, NULL, 1, NULL, &r, "directory operand") != 0) {
        goto cleanup;
    }

    printf("[OK] unexpand utility options, operands, and exit status "
           "verified\n");

    /* 15. The V1_chap08 variables keep the output byte transparent. */
    char *e1[] = {"unexpand", "/tmp/unexpand_a.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_unexpand(e1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "\tx  y\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] unexpand locale env st=%d out='%s'\n", r.status, r.out);
        goto cleanup;
    }

    /* 16. A closed stdout gives status 1 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] unexpand write-error fork failed\n");
        goto cleanup;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/unexpand", f1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] unexpand closed-stdout status st=0x%x\n", wst);
        goto cleanup;
    }

    /* 17. An inherited SIG_IGN disposition does not change unexpand runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] unexpand test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    int sig_ok = (run_unexpand(f1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "\tx  y\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] unexpand under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        goto cleanup;
    }

    printf("[OK] unexpand environment, streams, and signal defaults "
           "verified\n");
    rc = 0;

cleanup:
    (void)unlink("/tmp/unexpand_a.txt");
    (void)unlink("/tmp/unexpand_b.txt");
    (void)unlink("/tmp/unexpand_empty.txt");
    if (in_dd) {
        (void)chdir(saved_cwd);
    }
    (void)unlink("/tmp/unexpand_dd/-h");
    (void)rmdir("/tmp/unexpand_dd");
    return rc;
}
