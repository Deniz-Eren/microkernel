/**
 * @file     test_rmdir.c
 * @brief    QEMU test for the POSIX.1-2024 XCU rmdir utility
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

/* need:: VER_LIBC_0070 */

#define RD_USAGE "rmdir: usage: rmdir [-p] dir...\n"

/* Report whether a pathname no longer exists in the current directory. */
static int rd_gone(const char *path) {
    struct stat st;
    return stat(path, &st) != 0;
}

/* Expect exit status 0, empty stdout, and empty stderr. */
static int expect_ok(char *const argv[], const char *what, struct util_run *r) {
    if (util_run_capture("/bin/rmdir", argv, NULL, r) != 0 || r->status != 0 ||
        r->out[0] != '\0' || r->err[0] != '\0') {
        printf("[FAIL] rmdir %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect exit status 1, empty stdout, and a non-empty stderr diagnostic. */
static int expect_err(char *const argv[], const char *what,
                      struct util_run *r) {
    if (util_run_capture("/bin/rmdir", argv, NULL, r) != 0 || r->status != 1 ||
        r->out[0] != '\0' || r->err[0] == '\0') {
        printf("[FAIL] rmdir %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect the exact usage diagnostic on stderr with empty stdout and status 1.
 */
static int expect_usage(char *const argv[], const char *what,
                        struct util_run *r) {
    if (util_run_capture("/bin/rmdir", argv, NULL, r) != 0 || r->status != 1 ||
        r->out[0] != '\0' || strcmp(r->err, RD_USAGE) != 0) {
        printf("[FAIL] rmdir %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

int test_rmdir_utility(void) {
    struct util_run r = {0};
    char saved_cwd[256];
    int rc = -1;

    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL) {
        printf("[FAIL] rmdir test getcwd failed\n");
        return -1;
    }
    if (chdir("/tmp") != 0) {
        printf("[FAIL] rmdir test chdir failed\n");
        return -1;
    }

    /* 1. One empty directory disappears with empty streams and status 0. */
    if (mkdir("rd1", 0755u) != 0) {
        printf("[FAIL] rmdir test mkdir rd1 failed\n");
        goto cleanup;
    }
    char *a0[] = {"rmdir", "rd1", NULL};
    if (expect_ok(a0, "single empty directory", &r) != 0 || !rd_gone("rd1")) {
        goto cleanup;
    }

    /* 2. Operands process left to right, so a child before its parent works. */
    if (mkdir("rd2", 0755u) != 0 || mkdir("rd2/a", 0755u) != 0 ||
        mkdir("rd2/a/b", 0755u) != 0) {
        printf("[FAIL] rmdir test mkdir rd2 tree failed\n");
        goto cleanup;
    }
    char *b0[] = {"rmdir", "rd2/a/b", "rd2/a", "rd2", NULL};
    if (expect_ok(b0, "child before parent", &r) != 0 || !rd_gone("rd2")) {
        goto cleanup;
    }
    if (mkdir("rd2bad", 0755u) != 0 || mkdir("rd2good", 0755u) != 0 ||
        util_write_text_file("rd2bad/f", "x\n") != 0) {
        printf("[FAIL] rmdir test seed rd2bad/rd2good failed\n");
        goto cleanup;
    }
    char *b1[] = {"rmdir", "rd2bad", "rd2good", NULL};
    if (expect_err(b1, "bad then good operand", &r) != 0 ||
        !rd_gone("rd2good") || rd_gone("rd2bad")) {
        goto cleanup;
    }
    /* The failed operand still exists and the diagnostic named it. */
    if (strstr(r.err, "rd2bad") == NULL) {
        printf("[FAIL] rmdir error diagnostic missing operand name\n");
        goto cleanup;
    }
    (void)unlink("rd2bad/f");
    (void)rmdir("rd2bad");

    /* 3. -p removes a nested chain, repeated slashes, and stops at a full
     *    parent while the empty lower directories still disappear. */
    if (mkdir("rd3", 0755u) != 0 || mkdir("rd3/a", 0755u) != 0 ||
        mkdir("rd3/a/b", 0755u) != 0 || mkdir("rd3/a/b/c", 0755u) != 0 ||
        mkdir("rd3s", 0755u) != 0 || mkdir("rd3s/a", 0755u) != 0 ||
        mkdir("rd3s/a/b", 0755u) != 0 || mkdir("rd3s/a/b/c", 0755u) != 0 ||
        mkdir("rd3p", 0755u) != 0 || mkdir("rd3p/a", 0755u) != 0 ||
        mkdir("rd3p/a/b", 0755u) != 0 || mkdir("rd3pp", 0755u) != 0 ||
        mkdir("rd3pp/a", 0755u) != 0 || mkdir("/rd_root_slash", 0755u) != 0 ||
        mkdir("rd_dot", 0755u) != 0 || mkdir("rd_dot/a", 0755u) != 0 ||
        mkdir("rd_dot/a/b", 0755u) != 0 || mkdir("rd_m1", 0755u) != 0 ||
        mkdir("rd_m1/a", 0755u) != 0 ||
        util_write_text_file("rd_m1/f", "x\n") != 0 ||
        mkdir("rd_m2", 0755u) != 0 || mkdir("rd_m2/b", 0755u) != 0 ||
        mkdir("rd4", 0755u) != 0 || mkdir("rd4/a", 0755u) != 0 ||
        mkdir("rd4/a/b", 0755u) != 0 ||
        util_write_text_file("rd4/a/f", "x\n") != 0) {
        printf("[FAIL] rmdir test -p seed trees failed\n");
        goto cleanup;
    }
    char *c0[] = {"rmdir", "-p", "rd3/a/b/c", NULL};
    char *c1[] = {"rmdir", "-p", "rd3s/a///b///c///", NULL};
    char *c2[] = {"rmdir", "-p", "-p", "rd3p/a/b", NULL};
    char *c2b[] = {"rmdir", "-pp", "rd3pp/a", NULL};
    char *c2r[] = {"rmdir", "-p", "///rd_root_slash", NULL};
    char *c2d[] = {"rmdir", "-p", "./rd_dot/a/b", NULL};
    char *c2m[] = {"rmdir", "-p", "rd_m1/a", "rd_m2/b", NULL};
    char *c3[] = {"rmdir", "-p", "rd4/a///b", NULL};
    if (expect_ok(c0, "-p chain", &r) != 0 || !rd_gone("rd3") ||
        expect_ok(c1, "-p repeated and trailing slashes", &r) != 0 ||
        !rd_gone("rd3s") || expect_ok(c2, "-p -p repeated", &r) != 0 ||
        !rd_gone("rd3p") || expect_ok(c2b, "-pp grouped", &r) != 0 ||
        !rd_gone("rd3pp") ||
        expect_ok(c2r, "-p ///dir stops at root", &r) != 0 ||
        !rd_gone("/rd_root_slash")) {
        goto cleanup;
    }
    if (expect_err(c2d, "-p ./a/b stops at dot", &r) != 0 ||
        !rd_gone("rd_dot")) {
        goto cleanup;
    }
    if (expect_err(c2m, "-p multi-operand continues", &r) != 0 ||
        !rd_gone("rd_m1/a") || rd_gone("rd_m1/f") || !rd_gone("rd_m2")) {
        goto cleanup;
    }
    (void)unlink("rd_m1/f");
    (void)rmdir("rd_m1");
    if (expect_err(c3, "-p non-empty parent", &r) != 0 || !rd_gone("rd4/a/b") ||
        rd_gone("rd4/a/f")) {
        goto cleanup;
    }
    /* The non-empty parent stays, and the diagnostic names the normalized
     * parent without trailing slashes. */
    if (strstr(r.err, "rd4/a:") == NULL) {
        printf("[FAIL] rmdir -p diagnostic missing clean parent name: '%s'\n",
               r.err);
        goto cleanup;
    }
    (void)unlink("rd4/a/f");
    (void)rmdir("rd4/a");
    (void)rmdir("rd4");

    /* 4. -p keeps exact rmdir() semantics for a trailing-slash operand on a
     *    regular file and on a symlink to a directory. */
    if (util_write_text_file("rd5f", "x\n") != 0 ||
        mkdir("rd6dir", 0755u) != 0 || symlink("rd6dir", "rd6link") != 0) {
        printf("[FAIL] rmdir test file/symlink seed failed\n");
        goto cleanup;
    }
    char *d0[] = {"rmdir", "-p", "rd5f/", NULL};
    char *d1[] = {"rmdir", "-p", "rd6link/", NULL};
    if (expect_err(d0, "-p file with trailing slash", &r) != 0 ||
        expect_err(d1, "-p symlink with trailing slash", &r) != 0) {
        goto cleanup;
    }
    struct stat st;
    if (stat("rd5f", &st) != 0 || lstat("rd6link", &st) != 0 ||
        stat("rd6dir", &st) != 0) {
        printf("[FAIL] rmdir trailing-slash operand removed the target\n");
        goto cleanup;
    }
    (void)unlink("rd5f");
    (void)unlink("rd6link");
    (void)rmdir("rd6dir");

    /* 5. -- ends options, so a leading-hyphen name stays an operand. */
    if (mkdir("-dir", 0755u) != 0 || mkdir("-a", 0755u) != 0 ||
        mkdir("-a/b", 0755u) != 0) {
        printf("[FAIL] rmdir test leading-hyphen seed failed\n");
        goto cleanup;
    }
    char *e0[] = {"rmdir", "--", "-dir", NULL};
    char *e1[] = {"rmdir", "-p", "--", "-a/b", NULL};
    if (expect_ok(e0, "-- leading-hyphen operand", &r) != 0 ||
        !rd_gone("-dir") ||
        expect_ok(e1, "-p -- leading-hyphen operand", &r) != 0 ||
        !rd_gone("-a")) {
        goto cleanup;
    }

    printf("[OK] rmdir utility operands, options, and exit status "
           "verified\n");

    /* 6. Usage, removal, and type errors give empty stdout, a stderr
     *    diagnostic, and status 1, and leave the filesystem unchanged. */
    if (mkdir("rd7", 0755u) != 0 || mkdir("rd7x", 0755u) != 0 ||
        util_write_text_file("rd7/f", "x\n") != 0 ||
        util_write_text_file("rd8f", "x\n") != 0 ||
        mkdir("rd9dir", 0755u) != 0 || symlink("rd9dir", "rd9link") != 0) {
        printf("[FAIL] rmdir test error seed failed\n");
        goto cleanup;
    }
    char *f0[] = {"rmdir", "-z", NULL};
    char *f1[] = {"rmdir", "-z", "rd7x", NULL};
    char *f2[] = {"rmdir", NULL};
    if (expect_usage(f0, "unknown option", &r) != 0 ||
        expect_usage(f1, "unknown option with operand", &r) != 0 ||
        expect_usage(f2, "missing operand", &r) != 0) {
        goto cleanup;
    }
    char *g0[] = {"rmdir", "rd7", NULL};
    char *g1[] = {"rmdir", "rd8f", NULL};
    char *g2[] = {"rmdir", "rd_missing_path", NULL};
    char *g3[] = {"rmdir", "rd9link", NULL};
    char *g4[] = {"rmdir", "", NULL};
    char *g5[] = {"rmdir", ".", NULL};
    char *g6[] = {"rmdir", "/", NULL};
    if (expect_err(g0, "non-empty directory", &r) != 0 ||
        expect_err(g1, "regular file", &r) != 0 ||
        expect_err(g2, "missing path", &r) != 0 ||
        expect_err(g3, "symlink not followed", &r) != 0 ||
        expect_err(g4, "empty operand", &r) != 0 ||
        expect_err(g5, "dot operand", &r) != 0 ||
        expect_err(g6, "root operand", &r) != 0) {
        goto cleanup;
    }
    if (rd_gone("rd7x") || rd_gone("rd7/f") || rd_gone("rd8f") ||
        lstat("rd9link", &st) != 0 || rd_gone("rd9dir")) {
        printf("[FAIL] rmdir error path changed the filesystem\n");
        goto cleanup;
    }

    /* 7. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    if (mkdir("rdenv", 0755u) != 0) {
        printf("[FAIL] rmdir test mkdir rdenv failed\n");
        goto cleanup;
    }
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    char *h0[] = {"rmdir", "rdenv", NULL};
    int env_ok = (expect_ok(h0, "locale env", &r) == 0 && rd_gone("rdenv"));
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        goto cleanup;
    }
    if (mkdir("rdsig", 0755u) != 0) {
        printf("[FAIL] rmdir test mkdir rdsig failed\n");
        goto cleanup;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] rmdir test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    char *h1[] = {"rmdir", "rdsig", NULL};
    int sig_ok =
        (expect_ok(h1, "inherited SIG_IGN", &r) == 0 && rd_gone("rdsig"));
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        goto cleanup;
    }

    /* 8. rmdir leaves stdin data unread while removing a directory. */
    if (mkdir("rdin", 0755u) != 0) {
        printf("[FAIL] rmdir test mkdir rdin failed\n");
        goto cleanup;
    }
    {
        static const char keep[] = "rd-unread\n";
        int in_p[2] = {-1, -1};
        if (pipe2(in_p, O_CLOEXEC) != 0) {
            printf("[FAIL] rmdir stdin pipe2 failed\n");
            goto cleanup;
        }
        ssize_t wn = write(in_p[1], keep, sizeof(keep) - 1u);
        pid_t upid = fork();
        if (upid < 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            printf("[FAIL] rmdir stdin fork failed\n");
            goto cleanup;
        }
        if (upid == 0) {
            (void)dup2(in_p[0], STDIN_FILENO);
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            char *uargv[] = {"rmdir", "rdin", NULL};
            (void)execv("/bin/rmdir", uargv);
            _exit(127);
        }
        (void)close(in_p[1]);
        int ust = 0;
        if (waitpid(upid, &ust, 0) != upid) {
            (void)close(in_p[0]);
            printf("[FAIL] rmdir stdin waitpid failed\n");
            goto cleanup;
        }
        char rest[32] = {0};
        ssize_t rn = read(in_p[0], rest, sizeof(rest) - 1u);
        (void)close(in_p[0]);
        if (wn != (ssize_t)(sizeof(keep) - 1u) || !WIFEXITED(ust) ||
            WEXITSTATUS(ust) != 0 || !rd_gone("rdin") ||
            rn != (ssize_t)(sizeof(keep) - 1u) || strcmp(rest, keep) != 0) {
            printf("[FAIL] rmdir unread stdin check failed\n");
            goto cleanup;
        }
    }

    printf("[OK] rmdir environment, streams, and signal defaults "
           "verified\n");
    rc = 0;

cleanup:
    (void)unlink("rd2bad/f");
    (void)rmdir("rd2bad");
    (void)rmdir("rd2good");
    (void)rmdir("rd2/a/b");
    (void)rmdir("rd2/a");
    (void)rmdir("rd2");
    (void)rmdir("rd3/a/b/c");
    (void)rmdir("rd3/a/b");
    (void)rmdir("rd3/a");
    (void)rmdir("rd3");
    (void)rmdir("rd3s/a/b/c");
    (void)rmdir("rd3s/a/b");
    (void)rmdir("rd3s/a");
    (void)rmdir("rd3s");
    (void)rmdir("rd3p/a/b");
    (void)rmdir("rd3p/a");
    (void)rmdir("rd3p");
    (void)rmdir("rd3pp/a");
    (void)rmdir("rd3pp");
    (void)rmdir("/rd_root_slash");
    (void)rmdir("rd_dot/a/b");
    (void)rmdir("rd_dot/a");
    (void)rmdir("rd_dot");
    (void)unlink("rd_m1/f");
    (void)rmdir("rd_m1/a");
    (void)rmdir("rd_m1");
    (void)rmdir("rd_m2/b");
    (void)rmdir("rd_m2");
    (void)unlink("rd4/a/f");
    (void)rmdir("rd4/a/b");
    (void)rmdir("rd4/a");
    (void)rmdir("rd4");
    (void)unlink("rd5f");
    (void)unlink("rd6link");
    (void)rmdir("rd6dir");
    (void)rmdir("-dir");
    (void)rmdir("-a/b");
    (void)rmdir("-a");
    (void)unlink("rd7/f");
    (void)rmdir("rd7");
    (void)rmdir("rd7x");
    (void)unlink("rd8f");
    (void)unlink("rd9link");
    (void)rmdir("rd9dir");
    (void)rmdir("rdenv");
    (void)rmdir("rdsig");
    (void)rmdir("rdin");
    (void)rmdir("rd1");
    (void)chdir(saved_cwd);
    return rc;
}
