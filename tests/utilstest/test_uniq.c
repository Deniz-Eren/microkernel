/**
 * @file     test_uniq.c
 * @brief    QEMU test for the POSIX.1-2024 XCU uniq utility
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

/* need:: VER_LIBC_0057 */

static const char *k_usage =
    "uniq: usage: uniq [-c|-d|-u] [-f fields] [-i] [-s char] "
    "[input_file [output_file]]\n";

/* The UTF-8 e-acute character as two bytes. */
#define U_E_ACUTE "\xc3\xa9"

/* run_uniq() runs /bin/uniq with captured stdin, stdout, and stderr. */
static int run_uniq(char *const argv[], const char *input,
                    struct util_run *res) {
    return util_run_capture("/bin/uniq", argv, input, res);
}

/* expect_run() checks status, stdout, and stderr of one uniq run. */
static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_uniq(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] uniq %s st=%d out='%s' err='%s' want st=%d "
               "out='%s' err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

/* expect_usage() checks the usage diagnostic with status 1 and no output. */
static int expect_usage(char *const argv[], const char *what,
                        struct util_run *res) {
    return expect_run(argv, NULL, 1, "", k_usage, res, what);
}

/* read_uniq_file() reads a whole file into a NUL-terminated buffer. */
static ssize_t read_uniq_file(const char *path, char *buf, size_t sz) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    ssize_t n = read(fd, buf, sz - 1u);
    (void)close(fd);
    if (n >= 0) {
        buf[n] = '\0';
    }
    return n;
}

int test_uniq_utility(void) {
    struct util_run r = {0};
    char fbuf[128] = {0};
    char saved_cwd[256] = {0};
    int rc = 0;

    if (util_write_text_file("/tmp/uniq_in.txt", "a\na\nb\n") != 0 ||
        util_write_text_file("/tmp/uniq_out.txt", "") != 0) {
        printf("[FAIL] uniq test file write failed\n");
        rc = -1;
        goto cleanup;
    }

    /* 1. The default mode removes adjacent duplicates only. */
    char *d0[] = {"uniq", NULL};
    if (expect_run(d0, "a\na\nb\nb\nb\nc\na\n", 0, "a\nb\nc\na\n", "", &r,
                   "default dedup") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 2. Empty input gives empty output with status 0. */
    if (expect_run(d0, "", 0, "", "", &r, "empty input") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 3. A single line passes through. */
    if (expect_run(d0, "x\n", 0, "x\n", "", &r, "single line") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 4. A missing trailing newline still counts the last line. */
    if (expect_run(d0, "x\nx", 0, "x\n", "", &r, "no trailing newline") != 0 ||
        expect_run(d0, "solo", 0, "solo\n", "", &r, "one short line") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 5. -c prefixes each line with its occurrence count. */
    char *c1[] = {"uniq", "-c", NULL};
    if (expect_run(c1, "a\na\nb\n", 0, "2 a\n1 b\n", "", &r, "-c count") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 6. -d keeps repeated lines only. */
    char *dd1[] = {"uniq", "-d", NULL};
    if (expect_run(dd1, "a\na\nb\n", 0, "a\n", "", &r, "-d repeats") != 0 ||
        expect_run(dd1, "a\nb\n", 0, "", "", &r, "-d none") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 7. -u keeps non-repeated lines only. */
    char *u1[] = {"uniq", "-u", NULL};
    if (expect_run(u1, "a\na\nb\n", 0, "b\n", "", &r, "-u singles") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 8. -cd and -cu filter with the count. -du suppresses all output. */
    char *cd1[] = {"uniq", "-cd", NULL};
    char *cu1[] = {"uniq", "-cu", NULL};
    char *du1[] = {"uniq", "-du", NULL};
    if (expect_run(cd1, "a\na\nb\n", 0, "2 a\n", "", &r, "-cd") != 0 ||
        expect_run(cu1, "a\na\nb\n", 0, "1 b\n", "", &r, "-cu") != 0 ||
        expect_run(du1, "a\na\nb\n", 0, "", "", &r, "-du empty") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 9. -i folds letter case during comparison. */
    char *i1[] = {"uniq", "-i", NULL};
    if (expect_run(i1, "Ab\nAB\n", 0, "Ab\n", "", &r, "-i fold") != 0 ||
        expect_run(d0, "Ab\nAB\n", 0, "Ab\nAB\n", "", &r, "case kept") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 10. -f 0 skips nothing and behaves like the default mode. */
    char *f0[] = {"uniq", "-f", "0", NULL};
    if (expect_run(f0, "a\nb\n", 0, "a\nb\n", "", &r, "-f 0") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 11. -f 1 skips the first field, including leading blanks. */
    char *f1[] = {"uniq", "-f", "1", NULL};
    if (expect_run(f1, "a x\nb x\n", 0, "a x\n", "", &r, "-f 1") != 0 ||
        expect_run(f1, " lead1 y\nlead2 y\n", 0, " lead1 y\n", "", &r,
                   "-f blanks") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 12. -f beyond the line field count gives a null key string. */
    char *f5[] = {"uniq", "-f", "5", NULL};
    if (expect_run(f5, "solo\ntwo\n", 0, "solo\n", "", &r, "-f over") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 13. -s 0 skips nothing; -s 2 collapses shared suffixes and keeps diffs.
     */
    char *s0[] = {"uniq", "-s", "0", NULL};
    char *s1[] = {"uniq", "-s", "1", NULL};
    char *s2[] = {"uniq", "-s", "2", NULL};
    if (expect_run(s0, "ab\ncd\n", 0, "ab\ncd\n", "", &r, "-s 0") != 0 ||
        expect_run(s2, "axz\nbyz\n", 0, "axz\n", "", &r, "-s 2 collapse") !=
            0 ||
        expect_run(s2, "abc\nabd\n", 0, "abc\nabd\n", "", &r, "-s 2 diff") !=
            0 ||
        expect_run(s1,
                   "\xFF"
                   "a\n\xFE"
                   "a\n",
                   0,
                   "\xFF"
                   "a\n",
                   "", &r, "-s 1 raw high byte") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 14. -f keeps trailing blanks; -f 1 -s 1 skips the differing blank. */
    char *fs[] = {"uniq", "-f", "1", "-s", "1", NULL};
    char *s5[] = {"uniq", "-s", "5", NULL};
    if (expect_run(f1, "1 x\n2\tx\n", 0, "1 x\n2\tx\n", "", &r,
                   "-f 1 keeps post-field blank") != 0 ||
        expect_run(fs, "1 x\n2\tx\n", 0, "1 x\n", "", &r,
                   "-f 1 -s 1 skips blank") != 0 ||
        expect_run(s5, "ab\ncd\n", 0, "ab\n", "", &r, "-s over") != 0) {
        rc = -1;
        goto cleanup;
    }

    /*
     * 15. Under LC_ALL=C.UTF-8, -s counts characters, not bytes. Each
     * line starts with one two-byte character, so -s 2 gives two null keys and
     * keeps only the first line.
     */
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    int utf8_ok = expect_run(s2, U_E_ACUTE "1\n" U_E_ACUTE "2\n", 0,
                             U_E_ACUTE "1\n", "", &r, "-s UTF-8");
    (void)unsetenv("LC_ALL");
    if (utf8_ok != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 16. A - input operand reads standard input. */
    char *dash[] = {"uniq", "-", NULL};
    if (expect_run(dash, "a\na\n", 0, "a\n", "", &r, "dash stdin") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 17. The output_file operand writes a file, and - writes stdout. */
    char *of1[] = {"uniq", "/tmp/uniq_in.txt", "/tmp/uniq_out.txt", NULL};
    char *of2[] = {"uniq", "/tmp/uniq_in.txt", "-", NULL};
    if (run_uniq(of1, NULL, &r) != 0 || r.status != 0 || r.out[0] != '\0' ||
        r.err[0] != '\0' ||
        read_uniq_file("/tmp/uniq_out.txt", fbuf, sizeof(fbuf)) < 0 ||
        strcmp(fbuf, "a\nb\n") != 0 ||
        expect_run(of2, NULL, 0, "a\nb\n", "", &r, "dash stdout") != 0) {
        printf("[FAIL] uniq output file st=%d out='%s' err='%s' file='%s'\n",
               r.status, r.out, r.err, fbuf);
        rc = -1;
        goto cleanup;
    }

    /* 18. -- ends option processing for a leading-hyphen file name. */
    (void)mkdir("/tmp/uniq_dd", 0755u);
    if (util_write_text_file("/tmp/uniq_dd/-q", "h\nh\n") != 0) {
        printf("[FAIL] uniq dash-dir file write failed\n");
        rc = -1;
        goto cleanup;
    }
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/uniq_dd") != 0) {
        printf("[FAIL] uniq double-dash chdir failed\n");
        rc = -1;
        goto cleanup;
    }
    char *ddash[] = {"uniq", "--", "-q", NULL};
    int dd_ok =
        (expect_run(ddash, NULL, 0, "h\n", "", &r, "-- hyphen file") == 0);
    if (chdir(saved_cwd) != 0) {
        printf("[FAIL] uniq double-dash chdir back failed\n");
        dd_ok = -1;
    }
    if (dd_ok != 1) {
        rc = -1;
        goto cleanup;
    }

    printf("[OK] uniq utility options, operands, and exit status verified\n");

    /* 19. Unknown options and bad arguments give the usage line. */
    char *bad_z[] = {"uniq", "-z", NULL};
    char *bad_f[] = {"uniq", "-f", NULL};
    char *bad_s[] = {"uniq", "-s", NULL};
    char *bad_fn[] = {"uniq", "-f", "-1", NULL};
    char *bad_fx[] = {"uniq", "-f", "1x", NULL};
    char *bad_fe[] = {"uniq", "-f", "", NULL};
    char *bad_fo[] = {"uniq", "-f", "9223372036854775808", NULL};
    char *bad_sx[] = {"uniq", "-s", "2a", NULL};
    char *bad_3[] = {"uniq", "/tmp/uniq_in.txt", "/tmp/uniq_out.txt",
                     "/tmp/uniq_extra.txt", NULL};
    if (expect_usage(bad_z, "unknown option", &r) != 0 ||
        expect_usage(bad_f, "-f without argument", &r) != 0 ||
        expect_usage(bad_s, "-s without argument", &r) != 0 ||
        expect_usage(bad_fn, "-f negative", &r) != 0 ||
        expect_usage(bad_fx, "-f non-digit", &r) != 0 ||
        expect_usage(bad_fe, "-f empty", &r) != 0 ||
        expect_usage(bad_fo, "-f overflow", &r) != 0 ||
        expect_usage(bad_sx, "-s non-digit", &r) != 0 ||
        expect_usage(bad_3, "three operands", &r) != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 20. File errors give a diagnostic and status 1. */
    (void)mkdir("/tmp/uniq_dir", 0755u);
    char *miss[] = {"uniq", "/tmp/uniq_nofile", NULL};
    char *dir1[] = {"uniq", "/tmp/uniq_dir", NULL};
    char *nwr[] = {"uniq", "/tmp/uniq_in.txt", "/tmp/uniq_nodir/out", NULL};
    int file_err =
        (run_uniq(miss, NULL, &r) == 0 && r.status == 1 && r.err[0] != '\0' &&
         run_uniq(dir1, NULL, &r) == 0 && r.status == 1 && r.err[0] != '\0' &&
         run_uniq(nwr, NULL, &r) == 0 && r.status == 1 && r.err[0] != '\0');
    if (!file_err) {
        printf("[FAIL] uniq file errors st=%d err='%s'\n", r.status, r.err);
        rc = -1;
        goto cleanup;
    }

    /* 21. The V1_chap08 variables keep the runs working. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    (void)setenv("LC_COLLATE", "C.UTF-8", 1);
    (void)setenv("LC_CTYPE", "C.UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C.UTF-8", 1);
    int env_ok =
        expect_run(d0, "a\na\nb\n", 0, "a\nb\n", "", &r, "V1_chap08 env");
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_COLLATE");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (env_ok != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 22. A closed stdout gives a write diagnostic and status 1. */
    int in_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(err_p, O_CLOEXEC) != 0) {
        printf("[FAIL] uniq stdout-err pipes failed\n");
        if (in_p[0] >= 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
        }
        if (err_p[0] >= 0) {
            (void)close(err_p[0]);
            (void)close(err_p[1]);
        }
        rc = -1;
        goto cleanup;
    }
    pid_t cp = fork();
    if (cp < 0) {
        printf("[FAIL] uniq stdout-err fork failed\n");
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        rc = -1;
        goto cleanup;
    }
    if (cp == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/uniq", d0);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)write(in_p[1], "x\n", 2u);
    (void)close(in_p[1]);
    (void)close(err_p[1]);
    char ebuf[128] = {0};
    ssize_t en = read(err_p[0], ebuf, sizeof(ebuf) - 1u);
    (void)close(err_p[0]);
    int cst = 0;
    int cerr_ok =
        (waitpid(cp, &cst, 0) == cp && WIFEXITED(cst) &&
         WEXITSTATUS(cst) == 1 && en > 0 && memcmp(ebuf, "uniq:", 5u) == 0);
    if (!cerr_ok) {
        printf("[FAIL] uniq closed-stdout st=0x%x en=%ld err='%s'\n", cst,
               (long)en, ebuf);
        rc = -1;
        goto cleanup;
    }

    /* 23. An inherited SIG_IGN disposition does not change uniq runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] uniq test SIGUSR1 ignore failed\n");
        rc = -1;
        goto cleanup;
    }
    int sig_ok =
        expect_run(d0, "a\na\nb\n", 0, "a\nb\n", "", &r, "inherited SIG_IGN");
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (sig_ok != 0) {
        printf("[FAIL] uniq under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        rc = -1;
        goto cleanup;
    }

    printf("[OK] uniq environment, streams, and signal defaults verified\n");

cleanup:
    (void)unlink("/tmp/uniq_in.txt");
    (void)unlink("/tmp/uniq_out.txt");
    (void)unlink("/tmp/uniq_extra.txt");
    (void)unlink("/tmp/uniq_dd/-q");
    (void)rmdir("/tmp/uniq_dd");
    (void)rmdir("/tmp/uniq_dir");
    return rc;
}
