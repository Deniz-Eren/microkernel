/**
 * @file     test_paste.c
 * @brief    QEMU test for the POSIX.1-2024 XCU paste utility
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

/* need:: VER_LIBC_0055 */

static const char *k_usage = "paste: usage: paste [-s] [-d list] file ...\n";
static const char *k_empty_delim = "paste: empty delimiter list\n";

static int run_paste(char *const argv[], const char *input,
                     struct util_run *res) {
    return util_run_capture("/bin/paste", argv, input, res);
}

static int write_paste_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] paste test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_paste(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] paste %s st=%d out='%s' err='%s' want st=%d "
               "out='%s' err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

/* expect_diag() checks status and empty stdout plus a non-empty stderr. */
static int expect_diag(char *const argv[], const char *input, int want_st,
                       const char *want_out, struct util_run *res,
                       const char *what) {
    if (run_paste(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || res->err[0] == '\0') {
        printf("[FAIL] paste %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_paste_utility(void) {
    struct util_run r = {0};
    int rc = 0;

    if (write_paste_file("/tmp/paste_a.txt", "a1\na2\na3\n") != 0 ||
        write_paste_file("/tmp/paste_b.txt", "b1\nb2\n") != 0 ||
        write_paste_file("/tmp/paste_nn.txt", "n1\nn2") != 0 ||
        write_paste_file("/tmp/paste_empty.txt", "") != 0 ||
        write_paste_file("/tmp/paste_x.txt", "x\n") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 1. Default parallel merge with EOF, empty files, and short last lines. */
    char *p1[] = {"paste", "/tmp/paste_a.txt", "/tmp/paste_b.txt", NULL};
    char *p2[] = {"paste", "/tmp/paste_a.txt", "/tmp/paste_nn.txt", NULL};
    char *p3[] = {"paste", "/tmp/paste_nn.txt", "/tmp/paste_a.txt", NULL};
    char *p4[] = {"paste", "/tmp/paste_empty.txt", "/tmp/paste_b.txt", NULL};
    char *p5[] = {"paste", "/tmp/paste_empty.txt", "/tmp/paste_empty.txt",
                  NULL};
    char *p6[] = {"paste", "/tmp/paste_a.txt", "/tmp/paste_empty.txt", NULL};
    if (expect_run(p1, NULL, 0, "a1\tb1\na2\tb2\na3\t\n", "", &r,
                   "parallel two files") != 0 ||
        expect_run(p2, NULL, 0, "a1\tn1\na2\tn2\na3\t\n", "", &r,
                   "short last file") != 0 ||
        expect_run(p3, NULL, 0, "n1\ta1\nn2\ta2\n\ta3\n", "", &r,
                   "no final newline") != 0 ||
        expect_run(p4, NULL, 0, "\tb1\n\tb2\n", "", &r, "empty first file") !=
            0 ||
        expect_run(p5, NULL, 0, "", "", &r, "both files empty") != 0 ||
        expect_run(p6, NULL, 0, "a1\t\na2\t\na3\t\n", "", &r,
                   "empty second file") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 2. The -d list cycles and reads the \n, \t, \\, and \0 escapes. */
    char *d1[] = {"paste", "-d", ",", "/tmp/paste_a.txt", "/tmp/paste_b.txt",
                  NULL};
    char *d2[] = {"paste", "-d", "\\0", "/tmp/paste_a.txt", "/tmp/paste_b.txt",
                  NULL};
    char *d3[] = {"paste", "-d", "\\\\", "/tmp/paste_a.txt", "/tmp/paste_b.txt",
                  NULL};
    char *d4[] = {"paste", "-d", "\\t", "/tmp/paste_a.txt", "/tmp/paste_b.txt",
                  NULL};
    char *d5[] = {"paste",
                  "-d",
                  "xy",
                  "/tmp/paste_a.txt",
                  "/tmp/paste_b.txt",
                  "/tmp/paste_empty.txt",
                  NULL};
    char *d6[] = {"paste", "-d", "\\n", "/tmp/paste_a.txt", "/tmp/paste_b.txt",
                  NULL};
    if (expect_run(d1, NULL, 0, "a1,b1\na2,b2\na3,\n", "", &r, "-d comma") !=
            0 ||
        expect_run(d2, NULL, 0, "a1b1\na2b2\na3\n", "", &r, "-d zero escape") !=
            0 ||
        expect_run(d3, NULL, 0, "a1\\b1\na2\\b2\na3\\\n", "", &r,
                   "-d backslash escape") != 0 ||
        expect_run(d4, NULL, 0, "a1\tb1\na2\tb2\na3\t\n", "", &r,
                   "-d tab escape") != 0 ||
        expect_run(d5, NULL, 0, "a1xb1y\na2xb2y\na3xy\n", "", &r,
                   "-d cycling") != 0 ||
        expect_run(d6, NULL, 0, "a1\nb1\na2\nb2\na3\n\n", "", &r,
                   "-d newline escape") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 3. A UTF-8 multibyte delimiter is one element under LC_ALL=C.UTF-8. */
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    char *u1[] = {
        "paste", "-d", "\xC3\xA9", "/tmp/paste_a.txt", "/tmp/paste_b.txt",
        NULL};
    char *u2[] = {"paste",
                  "-d",
                  "\xC3\xA9X",
                  "/tmp/paste_a.txt",
                  "/tmp/paste_b.txt",
                  "/tmp/paste_empty.txt",
                  NULL};
    int u_ok = (expect_run(u1, NULL, 0,
                           "a1\xC3\xA9"
                           "b1\na2\xC3\xA9"
                           "b2\na3\xC3\xA9"
                           "\n",
                           "", &r, "utf8 delimiter") == 0 &&
                expect_run(u2, NULL, 0,
                           "a1\xC3\xA9"
                           "b1X\na2\xC3\xA9"
                           "b2X\na3\xC3\xA9"
                           "X\n",
                           "", &r, "utf8 delimiter cycling") == 0);
    (void)unsetenv("LC_ALL");
    if (!u_ok) {
        rc = -1;
        goto cleanup;
    }

    /* 4. The -s option joins each file into one line and resets -d per file. */
    char *s1[] = {"paste", "-s", "/tmp/paste_a.txt", NULL};
    char *s2[] = {"paste", "-s", "/tmp/paste_a.txt", "/tmp/paste_b.txt", NULL};
    char *s3[] = {"paste", "-s", "/tmp/paste_empty.txt", "/tmp/paste_x.txt",
                  NULL};
    char *s4[] = {"paste", "-s", "-d", ",", "/tmp/paste_a.txt", NULL};
    char *s5[] = {
        "paste", "-s", "-d", "ab", "/tmp/paste_a.txt", "/tmp/paste_b.txt",
        NULL};
    char *s6[] = {"paste", "-s", "/tmp/paste_nn.txt", NULL};
    char *s7[] = {"paste", "-s", "/tmp/paste_empty.txt", NULL};
    if (expect_run(s1, NULL, 0, "a1\ta2\ta3\n", "", &r, "-s single file") !=
            0 ||
        expect_run(s2, NULL, 0, "a1\ta2\ta3\nb1\tb2\n", "", &r,
                   "-s two files") != 0 ||
        expect_run(s3, NULL, 0, "\nx\n", "", &r, "-s empty file") != 0 ||
        expect_run(s4, NULL, 0, "a1,a2,a3\n", "", &r, "-s -d comma") != 0 ||
        expect_run(s5, NULL, 0, "a1aa2ba3\nb1ab2\n", "", &r, "-s -d reset") !=
            0 ||
        expect_run(s6, NULL, 0, "n1\tn2\n", "", &r, "-s no final newline") !=
            0 ||
        expect_run(s7, NULL, 0, "\n", "", &r, "-s only empty file") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 5. Each - operand reads stdin circularly, line by line. */
    char *i1[] = {"paste", "-", "-", NULL};
    char *i2[] = {"paste", "-", NULL};
    char *i3[] = {"paste", "-", "-", "-", NULL};
    if (expect_run(i1, "1\n2\n3\n4\n", 0, "1\t2\n3\t4\n", "", &r,
                   "- - even lines") != 0 ||
        expect_run(i1, "1\n2\n3\n", 0, "1\t2\n3\t\n", "", &r,
                   "- - odd lines") != 0 ||
        expect_run(i2, "s1\ns2\n", 0, "s1\ns2\n", "", &r, "single - stdin") !=
            0 ||
        expect_run(i3, "1\n2\n3\n4\n", 0, "1\t2\t3\n4\t\t\n", "", &r,
                   "- - - stdin") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 6. A leading -- ends option processing for a leading-hyphen file. */
    (void)mkdir("/tmp/paste_dd", 0755u);
    if (write_paste_file("/tmp/paste_dd/-s", "h1\nh2\n") != 0) {
        (void)unlink("/tmp/paste_dd/-s");
        (void)rmdir("/tmp/paste_dd");
        rc = -1;
        goto cleanup;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/paste_dd") != 0) {
        printf("[FAIL] paste double-dash chdir failed\n");
        (void)unlink("/tmp/paste_dd/-s");
        (void)rmdir("/tmp/paste_dd");
        rc = -1;
        goto cleanup;
    }
    char *dd1[] = {"paste", "--", "-s", NULL};
    int dd_ok = (expect_run(dd1, NULL, 0, "h1\nh2\n", "", &r,
                            "-- leading hyphen") == 0);
    if (chdir(saved_cwd) != 0) {
        printf("[FAIL] paste double-dash chdir back failed\n");
        dd_ok = 0;
    }
    (void)unlink("/tmp/paste_dd/-s");
    (void)rmdir("/tmp/paste_dd");
    if (!dd_ok) {
        rc = -1;
        goto cleanup;
    }

    /* 7. Missing operands, bad options, and empty -d lists give diagnostics. */
    char *x0[] = {"paste", NULL};
    char *x1[] = {"paste", "-z", "/tmp/paste_a.txt", NULL};
    char *x2[] = {"paste", "-d", "", "/tmp/paste_a.txt", NULL};
    if (expect_run(x0, NULL, 1, "", k_usage, &r, "no operands") != 0 ||
        expect_run(x1, NULL, 1, "", k_usage, &r, "bad option") != 0 ||
        expect_run(x2, NULL, 1, "", k_empty_delim, &r, "empty -d list") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 8. Open and directory errors give a diagnostic and status 1. */
    char *y1[] = {"paste", "/tmp/paste_missing.txt", "/tmp/paste_a.txt", NULL};
    char *y2[] = {"paste", "-s", "/tmp/paste_missing.txt", "/tmp/paste_x.txt",
                  NULL};
    (void)mkdir("/tmp/paste_dir", 0755u);
    char *y3[] = {"paste", "/tmp/paste_dir", NULL};
    char *y4[] = {"paste", "-s", "/tmp/paste_dir", NULL};
    int y_ok = (expect_diag(y1, NULL, 1, "", &r, "missing file") == 0);
    if (y_ok) {
        /* The serial run continues with the good file and reports the error. */
        y_ok = (run_paste(y2, NULL, &r) == 0 && r.status == 1 &&
                strcmp(r.out, "x\n") == 0 && r.err[0] != '\0');
        if (!y_ok) {
            printf("[FAIL] paste -s bad file st=%d out='%s' err='%s'\n",
                   r.status, r.out, r.err);
        }
    }
    if (y_ok) {
        y_ok = (expect_diag(y3, NULL, 1, "", &r, "directory operand") == 0 &&
                expect_diag(y4, NULL, 1, "", &r, "-s directory operand") == 0);
    }
    (void)rmdir("/tmp/paste_dir");
    if (!y_ok) {
        rc = -1;
        goto cleanup;
    }

    printf("[OK] paste utility options, operands, and exit status verified\n");

    /* 9. The V1_chap08 variables keep the output byte transparent. */
    char *e1[] = {"paste", "/tmp/paste_a.txt", "/tmp/paste_b.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok =
        (run_paste(e1, NULL, &r) == 0 && r.status == 0 &&
         strcmp(r.out, "a1\tb1\na2\tb2\na3\t\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] paste locale env st=%d out='%s'\n", r.status, r.out);
        rc = -1;
        goto cleanup;
    }

    /* 10. A closed stdout gives status 1 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] paste write-error fork failed\n");
        rc = -1;
        goto cleanup;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/paste", p1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] paste closed-stdout status st=0x%x\n", wst);
        rc = -1;
        goto cleanup;
    }

    /* 11. An inherited SIG_IGN disposition does not change paste runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] paste test SIGUSR1 ignore failed\n");
        rc = -1;
        goto cleanup;
    }
    int sig_ok = (run_paste(p1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "a1\tb1\na2\tb2\na3\t\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] paste under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        rc = -1;
        goto cleanup;
    }

    printf("[OK] paste environment, streams, and signal defaults verified\n");

cleanup:
    (void)unlink("/tmp/paste_a.txt");
    (void)unlink("/tmp/paste_b.txt");
    (void)unlink("/tmp/paste_nn.txt");
    (void)unlink("/tmp/paste_empty.txt");
    (void)unlink("/tmp/paste_x.txt");
    return rc;
}
