/**
 * @file     test_comm.c
 * @brief    QEMU test for the POSIX.1-2024 XCU comm utility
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

/* need:: VER_LIBC_0049 */

static const char *k_usage = "comm: usage: comm [-1 | -2 | -3] file1 file2\n";

static int run_comm(char *const argv[], const char *input,
                    struct util_run *res) {
    return util_run_capture("/bin/comm", argv, input, res);
}

static int write_comm_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] comm test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_comm(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] comm %s st=%d out='%s' err='%s' want st=%d "
               "out='%s' err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

int test_comm_utility(void) {
    struct util_run r = {0};

    if (write_comm_file("/tmp/comm_a.txt", "alpha\nbravo\ncharlie\n") != 0 ||
        write_comm_file("/tmp/comm_b.txt", "bravo\ncharlie\ndelta\n") != 0 ||
        write_comm_file("/tmp/comm_e.txt", "") != 0 ||
        write_comm_file("/tmp/comm_d1.txt", "x\nx\ny\n") != 0 ||
        write_comm_file("/tmp/comm_d2.txt", "x\n") != 0 ||
        write_comm_file("/tmp/comm_nn.txt", "alpha") != 0 ||
        write_comm_file("/tmp/comm_nl.txt", "alpha\nbeta\n") != 0) {
        return -1;
    }

    /* 1. The default mode writes the three columns with tab leads. */
    char *g1[] = {"comm", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    if (expect_run(g1, NULL, 0, "alpha\n\t\tbravo\n\t\tcharlie\n\tdelta\n", "",
                   &r, "three columns") != 0) {
        return -1;
    }

    /* 2. Each -1, -2, and -3 option suppresses one column. */
    char *o1[] = {"comm", "-1", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    char *o2[] = {"comm", "-2", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    char *o3[] = {"comm", "-3", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    char *o4[] = {"comm", "-12", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    char *o5[] = {"comm", "-13", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    char *o6[] = {"comm", "-23", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    char *o7[] = {"comm", "-123", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    if (expect_run(o1, NULL, 0, "\tbravo\n\tcharlie\ndelta\n", "", &r, "-1") !=
            0 ||
        expect_run(o2, NULL, 0, "alpha\n\tbravo\n\tcharlie\n", "", &r, "-2") !=
            0 ||
        expect_run(o3, NULL, 0, "alpha\n\tdelta\n", "", &r, "-3") != 0 ||
        expect_run(o4, NULL, 0, "bravo\ncharlie\n", "", &r, "-12") != 0 ||
        expect_run(o5, NULL, 0, "delta\n", "", &r, "-13") != 0 ||
        expect_run(o6, NULL, 0, "alpha\n", "", &r, "-23") != 0 ||
        expect_run(o7, NULL, 0, "", "", &r, "-123") != 0) {
        return -1;
    }

    /* 3. Duplicate, empty, and last lines without a newline compare as lines.
     */
    char *d1[] = {"comm", "/tmp/comm_d1.txt", "/tmp/comm_d2.txt", NULL};
    char *d2[] = {"comm", "/tmp/comm_nn.txt", "/tmp/comm_nl.txt", NULL};
    char *d3[] = {"comm", "/tmp/comm_e.txt", "/tmp/comm_a.txt", NULL};
    char *d4[] = {"comm", "/tmp/comm_a.txt", "/tmp/comm_e.txt", NULL};
    if (expect_run(d1, NULL, 0, "\t\tx\nx\ny\n", "", &r, "duplicates") != 0 ||
        expect_run(d2, NULL, 0, "\t\talpha\n\tbeta\n", "", &r,
                   "no final newline") != 0 ||
        expect_run(d3, NULL, 0, "\talpha\n\tbravo\n\tcharlie\n", "", &r,
                   "empty file1") != 0 ||
        expect_run(d4, NULL, 0, "alpha\nbravo\ncharlie\n", "", &r,
                   "empty file2") != 0) {
        return -1;
    }

    /* 4. A '-' operand selects stdin for one side of the comparison. */
    char *s1[] = {"comm", "-", "/tmp/comm_b.txt", NULL};
    char *s2[] = {"comm", "/tmp/comm_a.txt", "-", NULL};
    char *s3[] = {"comm", "-12", "-", "/tmp/comm_b.txt", NULL};
    if (expect_run(s1, "alpha\nbravo\n", 0,
                   "alpha\n\t\tbravo\n\tcharlie\n\tdelta\n", "", &r,
                   "stdin first") != 0 ||
        expect_run(s2, "bravo\ncharlie\nzulu\n", 0,
                   "alpha\n\t\tbravo\n\t\tcharlie\n\tzulu\n", "", &r,
                   "stdin second") != 0 ||
        expect_run(s3, "alpha\nbravo\nzulu\n", 0, "bravo\n", "", &r,
                   "stdin with -12") != 0) {
        return -1;
    }

    /* 5. A leading '--' ends options and later hyphen names are operands. */
    (void)mkdir("/tmp/comm_dd", 0755u);
    if (write_comm_file("/tmp/comm_dd/-1", "alpha\nbravo\n") != 0 ||
        write_comm_file("/tmp/comm_dd/-2", "alpha\ncharlie\n") != 0) {
        (void)unlink("/tmp/comm_dd/-1");
        (void)unlink("/tmp/comm_dd/-2");
        (void)rmdir("/tmp/comm_dd");
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/comm_dd") != 0) {
        printf("[FAIL] comm double-dash chdir failed\n");
        (void)unlink("/tmp/comm_dd/-1");
        (void)unlink("/tmp/comm_dd/-2");
        (void)rmdir("/tmp/comm_dd");
        return -1;
    }
    char *h1[] = {"comm", "--", "-1", "-2", NULL};
    int dd_ok = (expect_run(h1, NULL, 0, "\t\talpha\nbravo\n\tcharlie\n", "",
                            &r, "-- leading hyphen") == 0);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/comm_dd/-1");
    (void)unlink("/tmp/comm_dd/-2");
    (void)rmdir("/tmp/comm_dd");
    if (!dd_ok) {
        return -1;
    }

    /* 6. Operand and option errors write the usage or a diagnostic. */
    char *x0[] = {"comm", NULL};
    char *x1[] = {"comm", "/tmp/comm_a.txt", NULL};
    char *x2[] = {"comm", "/tmp/comm_a.txt", "/tmp/comm_b.txt",
                  "/tmp/comm_e.txt", NULL};
    char *x3[] = {"comm", "-9", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    char *x4[] = {"comm", "/tmp/comm_missing.txt", "/tmp/comm_b.txt", NULL};
    char *x5[] = {"comm", "/tmp/comm_a.txt", "/tmp/comm_missing.txt", NULL};
    (void)mkdir("/tmp/comm_dir", 0755u);
    char *x6[] = {"comm", "/tmp/comm_dir", "/tmp/comm_b.txt", NULL};
    if (expect_run(x0, NULL, 2, "", k_usage, &r, "no operands") != 0 ||
        expect_run(x1, NULL, 2, "", k_usage, &r, "one operand") != 0 ||
        expect_run(x2, NULL, 2, "", k_usage, &r, "three operands") != 0 ||
        expect_run(x3, NULL, 2, "", k_usage, &r, "bad option") != 0) {
        (void)rmdir("/tmp/comm_dir");
        return -1;
    }
    if (run_comm(x4, NULL, &r) != 0 || r.status != 2 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] comm missing file1 st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        (void)rmdir("/tmp/comm_dir");
        return -1;
    }
    if (run_comm(x5, NULL, &r) != 0 || r.status != 2 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] comm missing file2 st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        (void)rmdir("/tmp/comm_dir");
        return -1;
    }
    if (run_comm(x6, NULL, &r) != 0 || r.status != 2 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] comm directory operand st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        (void)rmdir("/tmp/comm_dir");
        return -1;
    }
    (void)rmdir("/tmp/comm_dir");

    printf("[OK] comm utility options, operands, and exit status verified\n");

    /* 7. The V1_chap08 variables keep the output byte transparent. */
    char *u1[] = {"comm", "/tmp/comm_a.txt", "/tmp/comm_b.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_COLLATE", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok =
        (run_comm(u1, NULL, &r) == 0 && r.status == 0 &&
         strcmp(r.out, "alpha\n\t\tbravo\n\t\tcharlie\n\tdelta\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_COLLATE");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] comm locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 8. A closed stdout gives status 2 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] comm write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/comm", g1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 2) {
        printf("[FAIL] comm closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 9. An inherited SIG_IGN disposition does not change comm runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] comm test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok =
        (run_comm(g1, NULL, &r) == 0 && r.status == 0 &&
         strcmp(r.out, "alpha\n\t\tbravo\n\t\tcharlie\n\tdelta\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] comm under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    (void)unlink("/tmp/comm_a.txt");
    (void)unlink("/tmp/comm_b.txt");
    (void)unlink("/tmp/comm_e.txt");
    (void)unlink("/tmp/comm_d1.txt");
    (void)unlink("/tmp/comm_d2.txt");
    (void)unlink("/tmp/comm_nn.txt");
    (void)unlink("/tmp/comm_nl.txt");

    printf("[OK] comm environment, streams, and signal defaults verified\n");
    return 0;
}
