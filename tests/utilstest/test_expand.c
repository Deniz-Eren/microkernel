/**
 * @file     test_expand.c
 * @brief    QEMU test for the POSIX.1-2024 XCU expand utility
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

/* need:: VER_LIBC_0052 */

static const char *k_usage = "expand: usage: expand [-t tablist] [file ...]\n";

static int run_expand(char *const argv[], const char *input,
                      struct util_run *res) {
    return util_run_capture("/bin/expand", argv, input, res);
}

static int write_expand_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] expand test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_expand(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] expand %s st=%d out='%s' err='%s' want st=%d "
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
    if (run_expand(argv, input, res) != 0 || res->status != want_st ||
        res->out[0] != '\0' ||
        (want_err != NULL && strcmp(res->err, want_err) != 0) ||
        (want_err == NULL && res->err[0] == '\0')) {
        printf("[FAIL] expand %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_expand_utility(void) {
    struct util_run r = {0};

    if (write_expand_file("/tmp/expand_tabs.txt", "a\tbb\tccc\tdDDD\n") != 0 ||
        write_expand_file("/tmp/expand_nn.txt", "a\tb") != 0 ||
        write_expand_file("/tmp/expand_empty.txt", "") != 0) {
        return -1;
    }

    /* 1. The default 8-column tab stops expand tabs on a file and stdin. */
    char *f1[] = {"expand", "/tmp/expand_tabs.txt", NULL};
    char *s0[] = {"expand", NULL};
    if (expect_run(f1, NULL, 0, "a       bb      ccc     dDDD\n", "", &r,
                   "default stops file") != 0 ||
        expect_run(s0, "a\tb\n", 0, "a       b\n", "", &r,
                   "default stops stdin") != 0) {
        return -1;
    }

    /* 2. The -t option sets a uniform tab width. */
    char *t1[] = {"expand", "-t", "4", "/tmp/expand_tabs.txt", NULL};
    char *t2[] = {"expand", "-t", "4", "/tmp/expand_nn.txt", NULL};
    if (expect_run(t1, NULL, 0, "a   bb  ccc dDDD\n", "", &r, "-t 4") != 0 ||
        expect_run(t2, NULL, 0, "a   b", "", &r, "-t 4 no newline") != 0) {
        return -1;
    }

    /* 3. The -t option accepts a strictly increasing tab stop list. */
    char *l1[] = {"expand", "-t", "2,5", "/tmp/expand_tabs.txt", NULL};
    char *l2[] = {"expand", "-t", "4 8", "/tmp/expand_tabs.txt", NULL};
    char *l3[] = {"expand", "-t", "4  8", "/tmp/expand_tabs.txt", NULL};
    char *l4[] = {"expand", "-t", "4, 8", NULL};
    if (expect_run(l1, NULL, 0, "a bb ccc dDDD\n", "", &r, "-t 2,5") != 0 ||
        expect_run(l2, NULL, 0, "a   bb  ccc dDDD\n", "", &r,
                   "-t space list") != 0 ||
        expect_run(l3, NULL, 0, "a   bb  ccc dDDD\n", "", &r,
                   "-t multi-space list") != 0 ||
        expect_run(l4, "abcd\tX\n", 0, "abcd    X\n", "", &r,
                   "-t exact stop") != 0) {
        return -1;
    }

    /* 4. The '-' operand, several files, backspace, and UTF-8 work. */
    char *s1[] = {"expand", "-t", "4", "/tmp/expand_tabs.txt", "-", NULL};
    char *s2[] = {"expand", "/tmp/expand_empty.txt", NULL};
    if (expect_run(s1, "x\ty\n", 0, "a   bb  ccc dDDD\nx   y\n", "", &r,
                   "'-' operand") != 0 ||
        expect_run(s2, NULL, 0, "", "", &r, "empty file") != 0 ||
        expect_run(s0, "ab\b\t\n", 0, "ab\b       \n", "", &r,
                   "backspace column") != 0 ||
        expect_run(s0, "\b\t\n", 0, "\b        \n", "", &r,
                   "backspace at col 0") != 0) {
        return -1;
    }
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    int utf8_ok = (expect_run(s0, "caf\xC3\xA9\tX\n", 0, "caf\xC3\xA9    X\n",
                              "", &r, "utf8 column") == 0);
    (void)unsetenv("LC_ALL");
    if (!utf8_ok) {
        return -1;
    }
    (void)mkdir("/tmp/expand_dd", 0755u);
    if (write_expand_file("/tmp/expand_dd/-4", "q\tr\n") != 0) {
        (void)unlink("/tmp/expand_dd/-4");
        (void)rmdir("/tmp/expand_dd");
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/expand_dd") != 0) {
        printf("[FAIL] expand double-dash chdir failed\n");
        (void)unlink("/tmp/expand_dd/-4");
        (void)rmdir("/tmp/expand_dd");
        return -1;
    }
    char *dd1[] = {"expand", "--", "-4", NULL};
    int dd_ok = (expect_run(dd1, NULL, 0, "q       r\n", "", &r,
                            "-- leading hyphen") == 0);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/expand_dd/-4");
    (void)rmdir("/tmp/expand_dd");
    if (!dd_ok) {
        return -1;
    }

    printf("[OK] expand utility options, operands, and exit status verified\n");

    /* 5. Option and tablist errors write the usage and give status 1. */
    char *x0[] = {"expand", "-z", "/tmp/expand_tabs.txt", NULL};
    char *x1[] = {"expand", "-t", NULL};
    char *x2[] = {"expand", "-t", "0", "/tmp/expand_tabs.txt", NULL};
    char *x3[] = {"expand", "-t", "5,3", "/tmp/expand_tabs.txt", NULL};
    char *x4[] = {"expand", "-t", "1,", "/tmp/expand_tabs.txt", NULL};
    char *x5[] = {"expand", "-t", "x", "/tmp/expand_tabs.txt", NULL};
    char *x6[] = {"expand", "-t", "", "/tmp/expand_tabs.txt", NULL};
    if (expect_err(x0, NULL, 1, k_usage, &r, "bad option") != 0 ||
        expect_err(x1, NULL, 1, k_usage, &r, "-t missing list") != 0 ||
        expect_err(x2, NULL, 1, k_usage, &r, "zero stop") != 0 ||
        expect_err(x3, NULL, 1, k_usage, &r, "non-increasing list") != 0 ||
        expect_err(x4, NULL, 1, k_usage, &r, "trailing comma") != 0 ||
        expect_err(x5, NULL, 1, k_usage, &r, "non-digit list") != 0 ||
        expect_err(x6, NULL, 1, k_usage, &r, "empty list") != 0) {
        return -1;
    }
    char *y1[] = {"expand", "/tmp/expand_missing.txt", NULL};
    (void)mkdir("/tmp/expand_dir", 0755u);
    char *y2[] = {"expand", "/tmp/expand_dir", NULL};
    if (expect_err(y1, NULL, 1, NULL, &r, "missing file") != 0 ||
        expect_err(y2, NULL, 1, NULL, &r, "directory operand") != 0) {
        (void)rmdir("/tmp/expand_dir");
        return -1;
    }
    (void)rmdir("/tmp/expand_dir");

    /* 6. The V1_chap08 variables keep the output byte transparent. */
    char *e1[] = {"expand", "/tmp/expand_tabs.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_expand(e1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "a       bb      ccc     dDDD\n") == 0 &&
                  r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] expand locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 7. A closed stdout gives status 1 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] expand write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/expand", f1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] expand closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 8. An inherited SIG_IGN disposition does not change expand runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] expand test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_expand(f1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "a       bb      ccc     dDDD\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] expand under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        return -1;
    }

    (void)unlink("/tmp/expand_tabs.txt");
    (void)unlink("/tmp/expand_nn.txt");
    (void)unlink("/tmp/expand_empty.txt");

    printf("[OK] expand environment, streams, and signal defaults verified\n");
    return 0;
}
