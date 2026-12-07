/**
 * @file     test_head.c
 * @brief    QEMU test for the POSIX.1-2024 XCU head utility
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

/* need:: VER_LIBC_0054 */

static const char *k_usage =
    "head: usage: head [-c number|-n number] [file ...]\n";

static int run_head(char *const argv[], const char *input,
                    struct util_run *res) {
    return util_run_capture("/bin/head", argv, input, res);
}

static int write_head_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] head test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_head(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] head %s st=%d out='%s' err='%s' want st=%d "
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
    if (run_head(argv, input, res) != 0 || res->status != want_st ||
        res->out[0] != '\0' ||
        (want_err != NULL && strcmp(res->err, want_err) != 0) ||
        (want_err == NULL && res->err[0] == '\0')) {
        printf("[FAIL] head %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_head_utility(void) {
    struct util_run r = {0};

    if (write_head_file("/tmp/head_a.txt", "line1\nline2\nline3\n") != 0 ||
        write_head_file("/tmp/head_b.txt", "b1\nb2\n") != 0 ||
        write_head_file("/tmp/head_one.txt", "one\n") != 0 ||
        write_head_file("/tmp/head_nn.txt", "a\nbb") != 0 ||
        write_head_file("/tmp/head_empty.txt", "") != 0 ||
        write_head_file("/tmp/head_12.txt",
                        "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n") != 0) {
        return -1;
    }
    int bfd = open("/tmp/head_bin.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (bfd < 0 || write(bfd, "a\0b\0c", 5) != 5 || close(bfd) != 0) {
        if (bfd >= 0) {
            (void)close(bfd);
        }
        printf("[FAIL] head binary fixture write failed\n");
        return -1;
    }

    /* 1. The default -n 10 truncates at 10 lines and copies short files. */
    char *f1[] = {"head", "/tmp/head_a.txt", NULL};
    char *f12[] = {"head", "/tmp/head_12.txt", NULL};
    char *s0[] = {"head", NULL};
    if (expect_run(f1, NULL, 0, "line1\nline2\nline3\n", "", &r,
                   "default short file") != 0 ||
        expect_run(f12, NULL, 0, "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n", "", &r,
                   "default 10-line truncation") != 0 ||
        expect_run(s0, "s1\ns2\n", 0, "s1\ns2\n", "", &r, "default stdin") !=
            0) {
        return -1;
    }

    /* 2. The -n option counts lines and keeps a final partial line. */
    char *n1[] = {"head", "-n", "2", "/tmp/head_a.txt", NULL};
    char *n2[] = {"head", "-n", "2", "/tmp/head_nn.txt", NULL};
    char *n3[] = {"head", "-n", "1", "/tmp/head_one.txt", NULL};
    if (expect_run(n1, NULL, 0, "line1\nline2\n", "", &r, "-n 2") != 0 ||
        expect_run(n2, NULL, 0, "a\nbb", "", &r, "-n 2 partial line") != 0 ||
        expect_run(n3, NULL, 0, "one\n", "", &r, "-n 1 short file") != 0) {
        return -1;
    }

    /* 3. The -c option counts bytes including NULs, and large copies all. */
    char *c1[] = {"head", "-c", "6", "/tmp/head_a.txt", NULL};
    char *c2[] = {"head", "-c", "5", "/tmp/head_a.txt", NULL};
    char *c3[] = {"head", "-c", "99", "/tmp/head_a.txt", NULL};
    char *c4[] = {"head", "-c", "4", "/tmp/head_bin.dat", NULL};
    if (expect_run(c1, NULL, 0, "line1\n", "", &r, "-c 6") != 0 ||
        expect_run(c2, NULL, 0, "line1", "", &r, "-c 5 mid-line") != 0 ||
        expect_run(c3, NULL, 0, "line1\nline2\nline3\n", "", &r, "-c large") !=
            0) {
        return -1;
    }
    if (run_head(c4, NULL, &r) != 0 || r.status != 0 || r.out_len != 4u ||
        memcmp(r.out, "a\0b\0", 4u) != 0 || r.err[0] != '\0') {
        printf("[FAIL] head -c binary NUL st=%d len=%zu\n", r.status,
               r.out_len);
        return -1;
    }

    /* 4. Multiple files, '-', an empty file, and a leading hyphen work. */
    char *m1[] = {"head", "/tmp/head_a.txt", "/tmp/head_b.txt", NULL};
    char *m2[] = {"head", "-n", "1", "/tmp/head_b.txt", "-", NULL};
    char *m3[] = {"head", "/tmp/head_empty.txt", "/tmp/head_b.txt", NULL};
    char *m4[] = {"head", "-n", "1", "-", "/tmp/head_b.txt", NULL};
    if (expect_run(m1, NULL, 0,
                   "==> /tmp/head_a.txt <==\nline1\nline2\nline3\n"
                   "\n==> /tmp/head_b.txt <==\nb1\nb2\n",
                   "", &r, "two file headers") != 0 ||
        expect_run(m2, "x\ny\n", 0,
                   "==> /tmp/head_b.txt <==\nb1\n\n==> - <==\nx\n", "", &r,
                   "'-' operand second") != 0 ||
        expect_run(m3, NULL, 0,
                   "==> /tmp/head_empty.txt <==\n"
                   "\n==> /tmp/head_b.txt <==\nb1\nb2\n",
                   "", &r, "empty file header") != 0 ||
        expect_run(m4, "x\ny\n", 0,
                   "==> - <==\nx\n\n==> /tmp/head_b.txt <==\nb1\n", "", &r,
                   "'-' operand first") != 0) {
        return -1;
    }
    (void)mkdir("/tmp/head_dd", 0755u);
    if (write_head_file("/tmp/head_dd/-5", "z1\nz2\n") != 0) {
        (void)unlink("/tmp/head_dd/-5");
        (void)rmdir("/tmp/head_dd");
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/head_dd") != 0) {
        printf("[FAIL] head double-dash chdir failed\n");
        (void)unlink("/tmp/head_dd/-5");
        (void)rmdir("/tmp/head_dd");
        return -1;
    }
    char *dd1[] = {"head", "--", "-5", NULL};
    int dd_ok = (expect_run(dd1, NULL, 0, "z1\nz2\n", "", &r,
                            "-- leading hyphen") == 0);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/head_dd/-5");
    (void)rmdir("/tmp/head_dd");
    if (!dd_ok) {
        return -1;
    }

    printf("[OK] head utility options, operands, and exit status verified\n");

    /* 5. Option and count errors write the usage and give status 1. */
    char *x0[] = {"head", "-z", "/tmp/head_a.txt", NULL};
    char *x1[] = {"head", "-n", NULL};
    char *x2[] = {"head", "-n", "x", "/tmp/head_a.txt", NULL};
    char *x3[] = {"head", "-n", "", "/tmp/head_a.txt", NULL};
    char *x4[] = {"head", "-n", "0", "/tmp/head_a.txt", NULL};
    char *x5[] = {"head", "-c", "-1", "/tmp/head_a.txt", NULL};
    if (expect_err(x0, NULL, 1, k_usage, &r, "bad option") != 0 ||
        expect_err(x1, NULL, 1, k_usage, &r, "-n missing count") != 0 ||
        expect_err(x2, NULL, 1, k_usage, &r, "non-digit count") != 0 ||
        expect_err(x3, NULL, 1, k_usage, &r, "empty count") != 0 ||
        expect_err(x4, NULL, 1, k_usage, &r, "zero count") != 0 ||
        expect_err(x5, NULL, 1, k_usage, &r, "negative count") != 0) {
        return -1;
    }
    char *y1[] = {"head", "/tmp/head_missing.txt", NULL};
    (void)mkdir("/tmp/head_dir", 0755u);
    char *y2[] = {"head", "/tmp/head_dir", NULL};
    char *y3[] = {"head", "-n", "1", "/tmp/head_missing.txt", "/tmp/head_b.txt",
                  NULL};
    if (expect_err(y1, NULL, 1, NULL, &r, "missing file") != 0 ||
        expect_err(y2, NULL, 1, NULL, &r, "directory operand") != 0) {
        (void)rmdir("/tmp/head_dir");
        return -1;
    }
    (void)rmdir("/tmp/head_dir");
    if (run_head(y3, NULL, &r) != 0 || r.status != 1 ||
        strcmp(r.out, "==> /tmp/head_b.txt <==\nb1\n") != 0 ||
        r.err[0] == '\0') {
        printf("[FAIL] head missing-then-valid st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        return -1;
    }

    /* 6. The V1_chap08 variables keep the output byte transparent. */
    char *e1[] = {"head", "-n", "1", "/tmp/head_a.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_head(e1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "line1\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] head locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 7. A closed stdout gives status 1 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] head write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/head", f1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] head closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 8. An inherited SIG_IGN disposition does not change head runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] head test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_head(f1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "line1\nline2\nline3\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] head under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    (void)unlink("/tmp/head_a.txt");
    (void)unlink("/tmp/head_b.txt");
    (void)unlink("/tmp/head_one.txt");
    (void)unlink("/tmp/head_nn.txt");
    (void)unlink("/tmp/head_empty.txt");
    (void)unlink("/tmp/head_12.txt");
    (void)unlink("/tmp/head_bin.dat");

    printf("[OK] head environment, streams, and signal defaults verified\n");
    return 0;
}
