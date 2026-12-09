/**
 * @file     test_tsort.c
 * @brief    QEMU test for the POSIX.1-2024 XCU tsort utility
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

/* need:: VER_LIBC_0065 */

static const char *k_usage = "tsort: usage: tsort [-w] [file]\n";

/* run_tsort() runs /bin/tsort with captured stdin, stdout, and stderr. */
static int run_tsort(char *const argv[], const char *input,
                     struct util_run *res) {
    return util_run_capture("/bin/tsort", argv, input, res);
}

/* expect_run() checks status, stdout, and stderr of one tsort run. */
static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_tsort(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] tsort %s st=%d out='%s' err='%s' want st=%d "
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

int test_tsort_utility(void) {
    struct util_run r = {0};
    char saved_cwd[256] = {0};
    int rc = 0;

    if (util_write_text_file("/tmp/tsort_in.txt", "x y\ny z\n") != 0) {
        printf("[FAIL] tsort test file write failed\n");
        return -1;
    }

    /* 1. A valid DAG gives one valid topological order. */
    char *d0[] = {"tsort", NULL};
    if (expect_run(d0, "b c\nc d\na b\n", 0, "a\nb\nc\nd\n", "", &r,
                   "dag order") != 0) {
        return -1;
    }

    /* 2. Empty and whitespace-only inputs give empty output with status 0. */
    if (expect_run(d0, "", 0, "", "", &r, "empty input") != 0 ||
        expect_run(d0, "  \n\t\n", 0, "", "", &r, "blank input") != 0) {
        return -1;
    }

    /* 3. A self-pair records the node without a dependency edge. */
    if (expect_run(d0, "a a\n", 0, "a\n", "", &r, "self pair") != 0 ||
        expect_run(d0, "a a\na b\n", 0, "a\nb\n", "", &r, "self plus edge") !=
            0) {
        return -1;
    }

    /* 4. Duplicate edges count once and do not change the in-degree. */
    if (expect_run(d0, "a b\na b\n", 0, "a\nb\n", "", &r, "dup edge") != 0 ||
        expect_run(d0, "a b\nb c\na b\n", 0, "a\nb\nc\n", "", &r,
                   "dup edge chain") != 0) {
        return -1;
    }

    /* 5. A file operand reads pairs from the named file. */
    char *f1[] = {"tsort", "/tmp/tsort_in.txt", NULL};
    if (expect_run(f1, NULL, 0, "x\ny\nz\n", "", &r, "file operand") != 0) {
        return -1;
    }

    /* 6. The - operand reads standard input like the omitted form. */
    char *dash[] = {"tsort", "-", NULL};
    if (expect_run(dash, "p q\n", 0, "p\nq\n", "", &r, "dash stdin") != 0) {
        return -1;
    }

    /* 7. -- ends option processing for a leading-hyphen file name. */
    (void)mkdir("/tmp/tsort_dd", 0755u);
    if (util_write_text_file("/tmp/tsort_dd/-f", "m n\n") != 0) {
        printf("[FAIL] tsort dash-dir file write failed\n");
        return -1;
    }
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/tsort_dd") != 0) {
        printf("[FAIL] tsort double-dash chdir failed\n");
        return -1;
    }
    char *ddash[] = {"tsort", "--", "-f", NULL};
    int dd_ok =
        (expect_run(ddash, NULL, 0, "m\nn\n", "", &r, "-- hyphen file") == 0);
    if (chdir(saved_cwd) != 0) {
        printf("[FAIL] tsort double-dash chdir back failed\n");
        dd_ok = -1;
    }
    if (dd_ok != 1) {
        return -1;
    }

    /* 8. An odd token count gives empty stdout and a stderr diagnostic. */
    char *odd[] = {"tsort", NULL};
    if (expect_run(odd, "a b\nc\n", 1, "", "tsort: odd number of tokens\n", &r,
                   "odd tokens") != 0) {
        return -1;
    }

    /*
     * 9. A cycle gives a diagnostic that names a cycle node, breaks the
     * cycle deterministically, emits every node once, and exits with 1.
     */
    if (expect_run(odd, "a b\nb c\nc a\nd d\n", 1, "d\na\nb\nc\n",
                   "tsort: cycle in data at a\n", &r, "cycle") != 0) {
        return -1;
    }

    /*
     * 10. The cycle diagnostic names a node inside the real cycle, not a
     * tail node that leads into it.
     */
    if (expect_run(odd, "r s\np q\nq p\nz1 p\nz2 q\nq r\n", 1,
                   "z1\nz2\np\nq\nr\ns\n", "tsort: cycle in data at p\n", &r,
                   "tail cycle") != 0) {
        return -1;
    }

    /* 11. With -w, the exit status is the number of cycles found. */
    char *w1[] = {"tsort", "-w", NULL};
    if (expect_run(w1, "a b\n", 0, "a\nb\n", "", &r, "-w dag") != 0 ||
        expect_run(w1, "a b\nb a\n", 1, "a\nb\n", "tsort: cycle in data at a\n",
                   &r, "-w one cycle") != 0 ||
        expect_run(w1, "a b\nb a\nc d\nd c\n", 2, "a\nb\nc\nd\n",
                   "tsort: cycle in data at a\ntsort: cycle in data at c\n", &r,
                   "-w two cycles") != 0) {
        return -1;
    }

    /* 12. -w works with a file operand. */
    if (util_write_text_file("/tmp/tsort_cyc.txt", "a b\nb a\n") != 0) {
        printf("[FAIL] tsort cycle file write failed\n");
        return -1;
    }
    char *w2[] = {"tsort", "-w", "/tmp/tsort_cyc.txt", NULL};
    if (run_tsort(w2, NULL, &r) != 0 || r.status != 1 || r.err[0] == '\0') {
        printf("[FAIL] tsort -w file st=%d err='%s'\n", r.status, r.err);
        return -1;
    }

    /*
     * 13. The -w cycle count stops at the implementation-defined maximum.
     * The 260 output lines exceed the capture buffer, so this run sends stdout
     * to a file and reads only the exit status and stderr.
     */
    char big[2300];
    size_t off = 0;
    for (int i = 0; i < 130; i++) {
        int n = snprintf(big + off, sizeof(big) - off, "a%d b%d\nb%d a%d\n", i,
                         i, i, i);
        if (n < 0 || (size_t)n >= sizeof(big) - off) {
            printf("[FAIL] tsort big input build failed\n");
            return -1;
        }
        off += (size_t)n;
    }
    if (util_write_text_file("/tmp/tsort_big.txt", big) != 0) {
        printf("[FAIL] tsort big input write failed\n");
        return -1;
    }
    int cin_p[2] = {-1, -1};
    int cerr_p[2] = {-1, -1};
    int drop_fd = -1;
    if (pipe2(cin_p, O_CLOEXEC) != 0 || pipe2(cerr_p, O_CLOEXEC) != 0) {
        printf("[FAIL] tsort cap pipes failed\n");
        return -1;
    }
    drop_fd = open("/tmp/tsort_drop", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
                   0644u);
    if (drop_fd < 0) {
        printf("[FAIL] tsort cap drop file failed\n");
        (void)close(cin_p[0]);
        (void)close(cin_p[1]);
        (void)close(cerr_p[0]);
        (void)close(cerr_p[1]);
        return -1;
    }
    char *wbig[] = {"tsort", "-w", "/tmp/tsort_big.txt", NULL};
    pid_t cap_pid = fork();
    if (cap_pid < 0) {
        printf("[FAIL] tsort cap fork failed\n");
        (void)close(cin_p[0]);
        (void)close(cin_p[1]);
        (void)close(cerr_p[0]);
        (void)close(cerr_p[1]);
        (void)close(drop_fd);
        return -1;
    }
    if (cap_pid == 0) {
        (void)dup2(cin_p[0], STDIN_FILENO);
        (void)dup2(drop_fd, STDOUT_FILENO);
        (void)dup2(cerr_p[1], STDERR_FILENO);
        (void)close(cin_p[0]);
        (void)close(cin_p[1]);
        (void)close(cerr_p[0]);
        (void)close(cerr_p[1]);
        (void)close(drop_fd);
        (void)execv("/bin/tsort", wbig);
        _exit(127);
    }
    (void)close(cin_p[0]);
    (void)close(cin_p[1]);
    (void)close(cerr_p[1]);
    (void)close(drop_fd);
    char cap_ebuf[128];
    ssize_t cap_en = 1;
    while (cap_en > 0) {
        cap_en = read(cerr_p[0], cap_ebuf, sizeof(cap_ebuf));
    }
    (void)close(cerr_p[0]);
    int cap_st = 0;
    int cap_ok = (waitpid(cap_pid, &cap_st, 0) == cap_pid &&
                  WIFEXITED(cap_st) && WEXITSTATUS(cap_st) == 124);
    if (cap_en < 0) {
        printf("[FAIL] tsort cap stderr read failed\n");
        return -1;
    }
    if (!cap_ok) {
        printf("[FAIL] tsort -w cap st=0x%x\n", cap_st);
        return -1;
    }

    printf("[OK] tsort utility options, operands, and graph semantics "
           "verified\n");

    /* 14. An unknown option and extra operands give the usage line. */
    char *bad_z[] = {"tsort", "-z", NULL};
    char *bad_2[] = {"tsort", "/tmp/tsort_in.txt", "/tmp/tsort_in.txt", NULL};
    char *bad_3[] = {"tsort", "/tmp/tsort_in.txt", "-", "extra", NULL};
    if (expect_usage(bad_z, "unknown option", &r) != 0 ||
        expect_usage(bad_2, "two operands", &r) != 0 ||
        expect_usage(bad_3, "three operands", &r) != 0) {
        return -1;
    }

    /* 15. A missing file and a directory operand give a diagnostic. */
    (void)mkdir("/tmp/tsort_dir", 0755u);
    char *miss[] = {"tsort", "/tmp/tsort_nofile", NULL};
    char *dir1[] = {"tsort", "/tmp/tsort_dir", NULL};
    if (run_tsort(miss, NULL, &r) != 0 || r.status != 1 || r.out[0] != '\0' ||
        r.err[0] == '\0' || run_tsort(dir1, NULL, &r) != 0 || r.status != 1 ||
        r.out[0] != '\0' || r.err[0] == '\0') {
        printf("[FAIL] tsort file errors st=%d err='%s'\n", r.status, r.err);
        return -1;
    }

    /* 16. The V1_chap08 variables keep the runs working. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    (void)setenv("LC_CTYPE", "C.UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C.UTF-8", 1);
    int env_ok =
        expect_run(d0, "b c\nc d\n", 0, "b\nc\nd\n", "", &r, "V1_chap08 env");
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (env_ok != 0) {
        return -1;
    }

    /* 17. A closed stdout gives a write diagnostic and status 1. */
    int in_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(err_p, O_CLOEXEC) != 0) {
        printf("[FAIL] tsort stdout-err pipes failed\n");
        if (in_p[0] >= 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
        }
        if (err_p[0] >= 0) {
            (void)close(err_p[0]);
            (void)close(err_p[1]);
        }
        return -1;
    }
    pid_t cp = fork();
    if (cp < 0) {
        printf("[FAIL] tsort stdout-err fork failed\n");
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    if (cp == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/tsort", d0);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)write(in_p[1], "x y\n", 4u);
    (void)close(in_p[1]);
    (void)close(err_p[1]);
    char ebuf[128] = {0};
    ssize_t en = read(err_p[0], ebuf, sizeof(ebuf) - 1u);
    (void)close(err_p[0]);
    int cst = 0;
    int cerr_ok =
        (waitpid(cp, &cst, 0) == cp && WIFEXITED(cst) &&
         WEXITSTATUS(cst) == 1 && en > 0 && memcmp(ebuf, "stdout:", 7u) == 0);
    if (!cerr_ok) {
        printf("[FAIL] tsort closed-stdout st=0x%x en=%ld err='%s'\n", cst,
               (long)en, ebuf);
        return -1;
    }

    /* 18. An inherited SIG_IGN disposition does not change tsort runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] tsort test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok =
        expect_run(d0, "a b\n", 0, "a\nb\n", "", &r, "inherited SIG_IGN");
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (sig_ok != 0) {
        printf("[FAIL] tsort under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        return -1;
    }

    printf("[OK] tsort environment, streams, and signal defaults verified\n");

    (void)unlink("/tmp/tsort_in.txt");
    (void)unlink("/tmp/tsort_cyc.txt");
    (void)unlink("/tmp/tsort_big.txt");
    (void)unlink("/tmp/tsort_drop");
    (void)unlink("/tmp/tsort_dd/-f");
    (void)rmdir("/tmp/tsort_dd");
    (void)rmdir("/tmp/tsort_dir");
    return rc;
}
