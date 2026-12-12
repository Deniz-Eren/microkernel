/**
 * @file     test_realpath.c
 * @brief    QEMU test for the POSIX.1-2024 XCU realpath utility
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

/* need:: VER_LIBC_0069 */

#define RP_DIR "/tmp/rp_dir"
#define RP_IN RP_DIR "/rp_in"
#define RP_FILE "/tmp/rp_file"
#define RP_FLINK "/tmp/rp_flink"
#define RP_DIRLINK "/tmp/rp_dirlink"
#define RP_C1 "/tmp/rp_c1"
#define RP_CL1 "/tmp/rp_cl1"
#define RP_CL2 "/tmp/rp_cl2"
#define RP_CL3 "/tmp/rp_cl3"
#define RP_UP "/tmp/rp_up"
#define RP_TGT "/tmp/rp_tgt"
#define RP_DLINK "/tmp/rp_dlink"
#define RP_DLINK2 RP_UP "/rp_dlink"
#define RP_ALINK "/tmp/rp_alink"
#define RP_LOOP1 "/tmp/rp_loop1"
#define RP_LOOP2 "/tmp/rp_loop2"
#define RP_MISS RP_DIR "/rp_no_such"
#define RP_XLINK "/tmp/rp_xlink"
#define RP_DASH "/tmp/-f"
#define RP_DEEP RP_DIR "/deep"
#define RP_DEEPLINK "/tmp/rp_deeplink"
#define RP_SYMDOT "/tmp/rp_symdot"
#define RP_NODOTDOT "/tmp/rp_nodotdot"
#define RP_NODOT "/tmp/rp_nodot"
#define RP_USAGE "realpath: usage: realpath [-E|-e] file\n"

/* Create a seed file and report a clear failure on error. */
static int mk_file(const char *path) {
    if (util_write_text_file(path, "x\n") != 0) {
        printf("[FAIL] realpath seed file %s failed\n", path);
        return -1;
    }
    return 0;
}

/* Create one symlink and report a clear failure on error. */
static int mk_link(const char *link, const char *target) {
    if (symlink(target, link) != 0) {
        printf("[FAIL] realpath test symlink %s failed\n", link);
        return -1;
    }
    return 0;
}

/* Run /bin/realpath with captured stdout and stderr pipes. */
static int run_rp(char *const argv[], int in_tmp, int close_stdout,
                  struct util_run *res) {
    int out_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(out_p, O_CLOEXEC) != 0 || pipe2(err_p, O_CLOEXEC) != 0) {
        if (out_p[0] >= 0) {
            (void)close(out_p[0]);
            (void)close(out_p[1]);
        }
        if (err_p[0] >= 0) {
            (void)close(err_p[0]);
            (void)close(err_p[1]);
        }
        return -1;
    }
    res->status = -1;
    res->out_len = 0u;
    res->out[0] = '\0';
    res->err[0] = '\0';
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    if (pid == 0) {
        if (in_tmp != 0) {
            (void)chdir("/tmp");
        }
        (void)close(STDIN_FILENO);
        if (close_stdout != 0) {
            (void)close(STDOUT_FILENO);
        } else {
            (void)dup2(out_p[1], STDOUT_FILENO);
        }
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/realpath", argv);
        _exit(127);
    }
    (void)close(out_p[1]);
    (void)close(err_p[1]);
    size_t n = 0;
    while (n < sizeof(res->out) - 1u) {
        ssize_t got = read(out_p[0], res->out + n, sizeof(res->out) - 1u - n);
        if (got <= 0) {
            break;
        }
        n += (size_t)got;
    }
    res->out_len = n;
    res->out[n] = '\0';
    size_t e = 0;
    while (e < sizeof(res->err) - 1u) {
        ssize_t got = read(err_p[0], res->err + e, sizeof(res->err) - 1u - e);
        if (got <= 0) {
            break;
        }
        e += (size_t)got;
    }
    res->err[e] = '\0';
    (void)close(out_p[0]);
    (void)close(err_p[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) {
        return -1;
    }
    res->status = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    return 0;
}

/* Expect exit status 0, one exact stdout string, and empty stderr. */
static int expect_ok(char *const argv[], const char *want, const char *what,
                     int in_tmp, struct util_run *r) {
    if (run_rp(argv, in_tmp, 0, r) != 0 || r->status != 0 ||
        strcmp(r->out, want) != 0 || r->err[0] != '\0') {
        printf("[FAIL] realpath %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect exit status 1 and empty stdout, with an optional exact stderr. */
static int expect_fail(char *const argv[], const char *want_err,
                       const char *what, struct util_run *r) {
    if (run_rp(argv, 0, 0, r) != 0 || r->status != 1 || r->out[0] != '\0' ||
        r->err[0] == '\0' ||
        (want_err != NULL && strcmp(r->err, want_err) != 0)) {
        printf("[FAIL] realpath %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

int test_realpath_utility(void) {
    struct util_run r = {0};
    int rc = -1;

    if (mk_file(RP_FILE) != 0 || mk_file(RP_C1) != 0 || mk_file(RP_DASH) != 0) {
        goto cleanup;
    }
    if (mkdir(RP_DIR, 0755u) != 0 || mkdir(RP_DEEP, 0755u) != 0 ||
        mkdir(RP_UP, 0755u) != 0 || mkdir(RP_TGT, 0755u) != 0 ||
        mk_file(RP_IN) != 0) {
        printf("[FAIL] realpath test mkdir or seed failed\n");
        goto cleanup;
    }
    if (mk_link(RP_FLINK, RP_FILE) != 0 || mk_link(RP_DIRLINK, RP_DIR) != 0 ||
        mk_link(RP_CL1, RP_C1) != 0 || mk_link(RP_CL2, RP_CL1) != 0 ||
        mk_link(RP_CL3, RP_DLINK) != 0 ||
        mk_link(RP_DLINK, "rp_no_such") != 0 ||
        mk_link(RP_DLINK2, "../rp_tgt/rp_no_such") != 0 ||
        mk_link(RP_XLINK, "rp_up/no_dir/x") != 0 ||
        mk_link(RP_ALINK, "/tmp/rp_abs_no_such") != 0 ||
        mk_link(RP_DEEPLINK, RP_DEEP) != 0 ||
        mk_link(RP_SYMDOT, "rp_deeplink/../rp_no_such") != 0 ||
        mk_link(RP_NODOTDOT, "no_such_dir/../foo") != 0 ||
        mk_link(RP_NODOT, "no_such_dir/.") != 0 ||
        mk_link(RP_LOOP1, RP_LOOP2) != 0 || mk_link(RP_LOOP2, RP_LOOP1) != 0) {
        goto cleanup;
    }

    /* 1. Existing files, directories, the root, dot paths, and symlinks print
     *    the canonical absolute path with status 0 and empty stderr. */
    char *a0[] = {"realpath", RP_FILE, NULL};
    char *a1[] = {"realpath", RP_DIR, NULL};
    char *a2[] = {"realpath", "/", NULL};
    char *a3[] = {"realpath", RP_FLINK, NULL};
    char *a4[] = {"realpath", RP_DIRLINK "/rp_in", NULL};
    char *a5[] = {"realpath", RP_CL2, NULL};
    char *a6[] = {"realpath", "rp_dir//./../rp_dir/rp_in", NULL};
    char *a7[] = {"realpath", ".", NULL};
    char *a8[] = {"realpath", "//", NULL};
    char *a9[] = {"realpath", "///", NULL};
    char *a10[] = {"realpath", "-e", RP_DIR "/", NULL};
    char *a11[] = {"realpath", "-e", RP_DIRLINK "/", NULL};
    if (expect_ok(a0, RP_FILE "\n", "regular file", 0, &r) != 0 ||
        expect_ok(a1, RP_DIR "\n", "directory", 0, &r) != 0 ||
        expect_ok(a2, "/\n", "root", 0, &r) != 0 ||
        expect_ok(a3, RP_FILE "\n", "file symlink", 0, &r) != 0 ||
        expect_ok(a4, RP_IN "\n", "dir symlink component", 0, &r) != 0 ||
        expect_ok(a5, RP_C1 "\n", "chained symlink", 0, &r) != 0 ||
        expect_ok(a6, RP_IN "\n", "dot and double slash", 1, &r) != 0 ||
        expect_ok(a7, "/tmp\n", "dot operand", 1, &r) != 0 ||
        expect_ok(a8, "/\n", "double root slash", 0, &r) != 0 ||
        expect_ok(a9, "/\n", "triple root slash", 0, &r) != 0 ||
        expect_ok(a10, RP_DIR "\n", "-e dir trailing slash", 0, &r) != 0 ||
        expect_ok(a11, RP_DIR "\n", "-e dirlink trailing slash", 0, &r) != 0) {
        goto cleanup;
    }

    /* 2. The default -E mode allows a missing final component, expands the
     *    final symbolic links of a dangling symlink, and ignores trailing
     *    slashes. */
    char *b0[] = {"realpath", RP_MISS, NULL};
    char *b1[] = {"realpath", RP_DLINK, NULL};
    char *b2[] = {"realpath", RP_DLINK2, NULL};
    char *b3[] = {"realpath", RP_ALINK, NULL};
    char *b4[] = {"realpath", RP_CL3, NULL};
    char *b5[] = {"realpath", "rp_cwd_missing", NULL};
    char *b6[] = {"realpath", RP_MISS "/", NULL};
    char *b7[] = {"realpath", RP_MISS "//", NULL};
    char *b8[] = {"realpath", RP_SYMDOT, NULL};
    if (expect_ok(b0, RP_MISS "\n", "-E missing final", 0, &r) != 0 ||
        expect_ok(b1, "/tmp/rp_no_such\n", "-E dangling link", 0, &r) != 0 ||
        expect_ok(b2, "/tmp/rp_tgt/rp_no_such\n", "-E dot-dot link", 0, &r) !=
            0 ||
        expect_ok(b3, "/tmp/rp_abs_no_such\n", "-E absolute dangling", 0, &r) !=
            0 ||
        expect_ok(b4, "/tmp/rp_no_such\n", "-E chained dangling", 0, &r) != 0 ||
        expect_ok(b5, "/tmp/rp_cwd_missing\n", "-E relative missing", 1, &r) !=
            0 ||
        expect_ok(b6, RP_MISS "\n", "-E trailing slash", 0, &r) != 0 ||
        expect_ok(b7, RP_MISS "\n", "-E double trailing slash", 0, &r) != 0 ||
        expect_ok(b8, RP_MISS "\n", "-E non-lexical symlink dot-dot", 0, &r) !=
            0) {
        goto cleanup;
    }

    /* 3. -e requires every component, so a missing final component and a
     *    dangling symlink fail with empty stdout and non-empty stderr. */
    char *c0[] = {"realpath", "-e", RP_MISS, NULL};
    char *c1[] = {"realpath", "-e", RP_DLINK, NULL};
    char *c2[] = {"realpath", "-e", "", NULL};
    if (expect_fail(c0, NULL, "-e missing final", &r) != 0 ||
        expect_fail(c1, NULL, "-e dangling link", &r) != 0 ||
        expect_fail(c2, NULL, "-e empty operand", &r) != 0) {
        goto cleanup;
    }

    /* 4. The last -E or -e option wins in every grouping and order. */
    char *d0[] = {"realpath", "-e", "-E", RP_MISS, NULL};
    char *d1[] = {"realpath", "-eE", RP_MISS, NULL};
    char *d2[] = {"realpath", "-E", "-e", RP_MISS, NULL};
    char *d3[] = {"realpath", "-Ee", RP_MISS, NULL};
    if (expect_ok(d0, RP_MISS "\n", "-e -E wins", 0, &r) != 0 ||
        expect_ok(d1, RP_MISS "\n", "-eE wins", 0, &r) != 0 ||
        expect_fail(d2, NULL, "-E -e wins", &r) != 0 ||
        expect_fail(d3, NULL, "-Ee wins", &r) != 0) {
        goto cleanup;
    }

    /* 5. -- ends options, so a leading-hyphen operand stays a file name. */
    char *e0[] = {"realpath", "--", "-f", NULL};
    char *e1[] = {"realpath", "-E", "--", "-missing", NULL};
    if (expect_ok(e0, RP_DASH "\n", "-- operand", 1, &r) != 0 ||
        expect_ok(e1, "/tmp/-missing\n", "-E -- missing", 1, &r) != 0) {
        goto cleanup;
    }

    printf("[OK] realpath utility resolution, options, and exit status "
           "verified\n");

    /* 6. -E and -e reject a missing intermediate directory, a non-directory
     *    parent, trailing slashes on non-directories, non-lexical dangling
     *    dot/dot-dot symlinks, a symlink loop, and an empty operand. */
    char *f0[] = {"realpath", "/tmp/rp_no_dir/rp_file", NULL};
    char *f1[] = {"realpath", RP_FILE "/child", NULL};
    char *f2[] = {"realpath", RP_XLINK, NULL};
    char *f3[] = {"realpath", RP_LOOP1, NULL};
    char *f4[] = {"realpath", "", NULL};
    char *f5[] = {"realpath", "-E", RP_FILE "/", NULL};
    char *f6[] = {"realpath", "-e", RP_FILE "/", NULL};
    char *f7[] = {"realpath", "-E", RP_FLINK "/", NULL};
    char *f8[] = {"realpath", "-e", RP_FLINK "/", NULL};
    char *f9[] = {"realpath", "-E", RP_NODOTDOT, NULL};
    char *f10[] = {"realpath", "-E", RP_NODOT, NULL};
    if (expect_fail(f0, NULL, "missing intermediate", &r) != 0 ||
        expect_fail(f1, NULL, "non-directory parent", &r) != 0 ||
        expect_fail(f2, NULL, "dangling expanded prefix", &r) != 0 ||
        expect_fail(f3, NULL, "symlink loop", &r) != 0 ||
        expect_fail(f4, NULL, "empty operand", &r) != 0 ||
        expect_fail(f5, NULL, "-E file trailing slash", &r) != 0 ||
        expect_fail(f6, NULL, "-e file trailing slash", &r) != 0 ||
        expect_fail(f7, NULL, "-E flink trailing slash", &r) != 0 ||
        expect_fail(f8, NULL, "-e flink trailing slash", &r) != 0 ||
        expect_fail(f9, NULL, "-E missing dir dot-dot", &r) != 0 ||
        expect_fail(f10, NULL, "-E missing dir dot", &r) != 0) {
        goto cleanup;
    }

    /* 7. Unknown options and wrong operand counts give the usage diagnostic,
     *    and a closed stdout gives a stdout diagnostic, all with status 1. */
    char *g0[] = {"realpath", "-z", NULL};
    char *g1[] = {"realpath", "-z", "/tmp", NULL};
    char *g2[] = {"realpath", NULL};
    char *g3[] = {"realpath", RP_FILE, RP_FILE, NULL};
    if (expect_fail(g0, RP_USAGE, "unknown option", &r) != 0 ||
        expect_fail(g1, RP_USAGE, "unknown option with operand", &r) != 0 ||
        expect_fail(g2, RP_USAGE, "missing operand", &r) != 0 ||
        expect_fail(g3, RP_USAGE, "extra operand", &r) != 0) {
        goto cleanup;
    }
    char *h0[] = {"realpath", RP_FILE, NULL};
    if (run_rp(h0, 0, 1, &r) != 0 || r.status != 1 || r.out[0] != '\0' ||
        strncmp(r.err, "stdout:", 7u) != 0) {
        printf("[FAIL] realpath closed stdout st=%d err='%s'\n", r.status,
               r.err);
        goto cleanup;
    }
    /* realpath leaves stdin unread. */
    {
        static const char keep[] = "rp-unread\n";
        int in_p[2] = {-1, -1};
        if (pipe2(in_p, O_CLOEXEC) != 0) {
            printf("[FAIL] realpath stdin pipe2 failed\n");
            goto cleanup;
        }
        ssize_t wn = write(in_p[1], keep, sizeof(keep) - 1u);
        pid_t upid = fork();
        if (upid < 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            printf("[FAIL] realpath stdin fork failed\n");
            goto cleanup;
        }
        if (upid == 0) {
            (void)dup2(in_p[0], STDIN_FILENO);
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            int nfd = open("/dev/null", O_WRONLY | O_CLOEXEC);
            if (nfd >= 0) {
                (void)dup2(nfd, STDOUT_FILENO);
                (void)close(nfd);
            }
            (void)execv("/bin/realpath", a0);
            _exit(127);
        }
        (void)close(in_p[1]);
        int ust = 0;
        if (waitpid(upid, &ust, 0) != upid) {
            (void)close(in_p[0]);
            printf("[FAIL] realpath stdin waitpid failed\n");
            goto cleanup;
        }
        char rest[32] = {0};
        ssize_t rn = read(in_p[0], rest, sizeof(rest) - 1u);
        (void)close(in_p[0]);
        if (wn != (ssize_t)(sizeof(keep) - 1u) || !WIFEXITED(ust) ||
            WEXITSTATUS(ust) != 0 || rn != (ssize_t)(sizeof(keep) - 1u) ||
            strcmp(rest, keep) != 0) {
            printf("[FAIL] realpath unread stdin check failed\n");
            goto cleanup;
        }
    }

    /* 8. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok =
        (util_run_capture("/bin/realpath", a0, NULL, &r) == 0 &&
         r.status == 0 && strcmp(r.out, RP_FILE "\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] realpath locale env st=%d out='%s'\n", r.status, r.out);
        goto cleanup;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] realpath test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    int sig_ok =
        (util_run_capture("/bin/realpath", a0, NULL, &r) == 0 &&
         r.status == 0 && strcmp(r.out, RP_FILE "\n") == 0 && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] realpath under inherited SIG_IGN st=%d\n", r.status);
        goto cleanup;
    }

    printf("[OK] realpath environment, streams, and signal defaults "
           "verified\n");
    rc = 0;

cleanup:
    (void)unlink(RP_FILE);
    (void)unlink(RP_FLINK);
    (void)unlink(RP_DIRLINK);
    (void)unlink(RP_C1);
    (void)unlink(RP_CL1);
    (void)unlink(RP_CL2);
    (void)unlink(RP_CL3);
    (void)unlink(RP_DLINK);
    (void)unlink(RP_DLINK2);
    (void)unlink(RP_ALINK);
    (void)unlink(RP_XLINK);
    (void)unlink(RP_LOOP1);
    (void)unlink(RP_LOOP2);
    (void)unlink(RP_DEEPLINK);
    (void)unlink(RP_SYMDOT);
    (void)unlink(RP_NODOTDOT);
    (void)unlink(RP_NODOT);
    (void)unlink(RP_DASH);
    (void)unlink(RP_IN);
    (void)rmdir(RP_DEEP);
    (void)rmdir(RP_DIR);
    (void)rmdir(RP_UP);
    (void)rmdir(RP_TGT);
    return rc;
}
