/**
 * @file     test_cmp.c
 * @brief    QEMU test for the POSIX.1-2024 XCU cmp utility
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

/* need:: VER_LIBC_0047 */

static int run_cmp(char *const argv[], const char *input,
                   struct util_run *res) {
    return util_run_capture("/bin/cmp", argv, input, res);
}

static int write_cmp_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] cmp test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_cmp(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] cmp %s st=%d out='%s' err='%s' want st=%d "
               "out='%s' err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

int test_cmp_utility(void) {
    struct util_run r = {0};

    if (write_cmp_file("/tmp/cmp_a.txt", "alpha\nbeta\n") != 0 ||
        write_cmp_file("/tmp/cmp_b.txt", "alpha\nbeta\n") != 0 ||
        write_cmp_file("/tmp/cmp_c.txt", "alpha\nbetx\n") != 0 ||
        write_cmp_file("/tmp/cmp_d.txt", "Xlpha\nbeYx\n") != 0 ||
        write_cmp_file("/tmp/cmp_p.txt", "alpha\n") != 0) {
        return -1;
    }

    /* 1. Identical files give status 0 and no output. */
    char *s1[] = {"cmp", "/tmp/cmp_a.txt", "/tmp/cmp_b.txt", NULL};
    char *s2[] = {"cmp", "/tmp/cmp_a.txt", "/tmp/cmp_a.txt", NULL};
    if (expect_run(s1, NULL, 0, "", "", &r, "identical") != 0 ||
        expect_run(s2, NULL, 0, "", "", &r, "same file") != 0) {
        return -1;
    }

    /* 2. The default mode reports the first difference. */
    char *d1[] = {"cmp", "/tmp/cmp_a.txt", "/tmp/cmp_c.txt", NULL};
    char *d2[] = {"cmp", "/tmp/cmp_a.txt", "/tmp/cmp_d.txt", NULL};
    if (expect_run(d1, NULL, 1,
                   "/tmp/cmp_a.txt /tmp/cmp_c.txt differ: char 10, line 2\n",
                   "", &r, "default differ") != 0 ||
        expect_run(d2, NULL, 1,
                   "/tmp/cmp_a.txt /tmp/cmp_d.txt differ: char 1, line 1\n", "",
                   &r, "default differ head") != 0) {
        return -1;
    }

    /* 3. The -l mode reports every differing byte in octal. */
    char *l1[] = {"cmp", "-l", "/tmp/cmp_a.txt", "/tmp/cmp_c.txt", NULL};
    char *l2[] = {"cmp", "-l", "/tmp/cmp_a.txt", "/tmp/cmp_d.txt", NULL};
    if (expect_run(l1, NULL, 1, "10 141 170\n", "", &r, "-l single") != 0 ||
        expect_run(l2, NULL, 1, "1 141 130\n9 164 131\n10 141 170\n", "", &r,
                   "-l triple") != 0) {
        return -1;
    }

    /* 4. A file that ends early gives the EOF diagnostic and status 1. */
    char *e1[] = {"cmp", "/tmp/cmp_p.txt", "/tmp/cmp_a.txt", NULL};
    char *e2[] = {"cmp", "/tmp/cmp_a.txt", "/tmp/cmp_p.txt", NULL};
    char *e3[] = {"cmp", "-l", "/tmp/cmp_p.txt", "/tmp/cmp_a.txt", NULL};
    if (expect_run(e1, NULL, 1, "", "cmp: EOF on /tmp/cmp_p.txt\n", &r,
                   "EOF short first") != 0 ||
        expect_run(e2, NULL, 1, "", "cmp: EOF on /tmp/cmp_p.txt\n", &r,
                   "EOF short second") != 0 ||
        expect_run(e3, NULL, 1, "", "cmp: EOF on /tmp/cmp_p.txt\n", &r,
                   "-l EOF") != 0) {
        return -1;
    }

    /* 5. The -s mode reports differences through the exit status only. */
    char *q1[] = {"cmp", "-s", "/tmp/cmp_a.txt", "/tmp/cmp_b.txt", NULL};
    char *q2[] = {"cmp", "-s", "/tmp/cmp_a.txt", "/tmp/cmp_c.txt", NULL};
    char *q3[] = {"cmp", "-s", "/tmp/cmp_p.txt", "/tmp/cmp_a.txt", NULL};
    if (expect_run(q1, NULL, 0, "", "", &r, "-s same") != 0 ||
        expect_run(q2, NULL, 1, "", "", &r, "-s differ") != 0 ||
        expect_run(q3, NULL, 1, "", "", &r, "-s EOF") != 0) {
        return -1;
    }

    /* 6. A '-' operand reads stdin. */
    char *i1[] = {"cmp", "-", "/tmp/cmp_a.txt", NULL};
    char *i2[] = {"cmp", "/tmp/cmp_a.txt", "-", NULL};
    if (expect_run(i1, "alpha\nbeta\n", 0, "", "", &r, "stdin same") != 0 ||
        expect_run(i2, "alpha\nbetx\n", 1,
                   "/tmp/cmp_a.txt - differ: char 10, line 2\n", "", &r,
                   "stdin differ") != 0) {
        return -1;
    }

    /* 7. Open errors, directory read errors, invalid options, mutual
     * exclusion (-l -s), and wrong operand counts give status >1. */
    char *x1[] = {"cmp", "/tmp/cmp_missing.bin", "/tmp/cmp_a.txt", NULL};
    char *x2[] = {"cmp", "-s", "/tmp/cmp_missing.bin", "/tmp/cmp_a.txt", NULL};
    char *x3[] = {"cmp", NULL};
    char *x4[] = {"cmp", "/tmp/cmp_a.txt", NULL};
    char *x5[] = {"cmp", "/tmp/cmp_a.txt", "/tmp/cmp_b.txt", "/tmp/cmp_c.txt",
                  NULL};
    char *x6[] = {"cmp", "-z", "/tmp/cmp_a.txt", "/tmp/cmp_b.txt", NULL};
    char *x7[] = {"cmp", "-l", "-s", "/tmp/cmp_a.txt", "/tmp/cmp_b.txt", NULL};
    (void)mkdir("/tmp/cmp_dir", 0755u);
    char *x8[] = {"cmp", "/tmp/cmp_dir", "/tmp/cmp_a.txt", NULL};
    if (run_cmp(x1, NULL, &r) != 0 || r.status <= 1 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cmp missing file st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }
    if (run_cmp(x2, NULL, &r) != 0 || r.status <= 1 || r.out[0] != '\0') {
        printf("[FAIL] cmp -s missing file st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    if (run_cmp(x3, NULL, &r) != 0 || r.status <= 1 || r.err[0] == '\0') {
        printf("[FAIL] cmp no operands st=%d err='%s'\n", r.status, r.err);
        return -1;
    }
    if (run_cmp(x4, NULL, &r) != 0 || r.status <= 1 || r.err[0] == '\0') {
        printf("[FAIL] cmp one operand st=%d err='%s'\n", r.status, r.err);
        return -1;
    }
    if (run_cmp(x5, NULL, &r) != 0 || r.status <= 1 || r.err[0] == '\0') {
        printf("[FAIL] cmp three operands st=%d err='%s'\n", r.status, r.err);
        return -1;
    }
    if (run_cmp(x6, NULL, &r) != 0 || r.status <= 1 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cmp unknown option st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }
    if (run_cmp(x7, NULL, &r) != 0 || r.status <= 1 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cmp -l -s conflict st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }
    if (run_cmp(x8, NULL, &r) != 0 || r.status <= 1 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cmp directory error st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        (void)rmdir("/tmp/cmp_dir");
        return -1;
    }
    (void)rmdir("/tmp/cmp_dir");

    /* 7b. Binary NUL bytes compare accurately in default and -l modes. */
    static const char bin1[3] = {'x', '\0', 'z'};
    static const char bin2[3] = {'x', '\x01', 'z'};
    int bf1 = open("/tmp/cmp_b1.bin", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
                   0644u);
    int bf2 = open("/tmp/cmp_b2.bin", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
                   0644u);
    if (bf1 < 0 || bf2 < 0 || write(bf1, bin1, sizeof(bin1)) != 3 ||
        write(bf2, bin2, sizeof(bin2)) != 3) {
        if (bf1 >= 0) {
            (void)close(bf1);
        }
        if (bf2 >= 0) {
            (void)close(bf2);
        }
        printf("[FAIL] cmp binary fixture write failed\n");
        return -1;
    }
    (void)close(bf1);
    (void)close(bf2);
    char *b_def[] = {"cmp", "/tmp/cmp_b1.bin", "/tmp/cmp_b2.bin", NULL};
    char *b_lst[] = {"cmp", "-l", "/tmp/cmp_b1.bin", "/tmp/cmp_b2.bin", NULL};
    if (expect_run(b_def, NULL, 1,
                   "/tmp/cmp_b1.bin /tmp/cmp_b2.bin differ: char 2, line 1\n",
                   "", &r, "binary NUL default") != 0 ||
        expect_run(b_lst, NULL, 1, "2 0 1\n", "", &r, "binary NUL -l") != 0) {
        (void)unlink("/tmp/cmp_b1.bin");
        (void)unlink("/tmp/cmp_b2.bin");
        return -1;
    }
    (void)unlink("/tmp/cmp_b1.bin");
    (void)unlink("/tmp/cmp_b2.bin");

    /* 8. '--' ends options and lets leading-hyphen filenames work. */
    (void)mkdir("/tmp/cmp_dd_dir", 0755u);
    if (write_cmp_file("/tmp/cmp_dd_dir/-l", "aaa\n") != 0 ||
        write_cmp_file("/tmp/cmp_dd_dir/-s", "baa\n") != 0) {
        (void)unlink("/tmp/cmp_dd_dir/-l");
        (void)unlink("/tmp/cmp_dd_dir/-s");
        (void)rmdir("/tmp/cmp_dd_dir");
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/cmp_dd_dir") != 0) {
        printf("[FAIL] cmp double-dash chdir failed\n");
        (void)unlink("/tmp/cmp_dd_dir/-l");
        (void)unlink("/tmp/cmp_dd_dir/-s");
        (void)rmdir("/tmp/cmp_dd_dir");
        return -1;
    }
    char *h1[] = {"cmp", "--", "-l", "-l", NULL};
    char *h2[] = {"cmp", "--", "-l", "-s", NULL};
    int dd_ok = (expect_run(h1, NULL, 0, "", "", &r, "-- same") == 0 &&
                 expect_run(h2, NULL, 1, "-l -s differ: char 1, line 1\n", "",
                            &r, "-- differ") == 0);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/cmp_dd_dir/-l");
    (void)unlink("/tmp/cmp_dd_dir/-s");
    (void)rmdir("/tmp/cmp_dd_dir");
    if (!dd_ok) {
        return -1;
    }

    printf("[OK] cmp utility operands, options, and exit status "
           "verified\n");

    /* 9. The V1_chap08 variables keep output byte transparent. */
    if (write_cmp_file("/tmp/cmp_u1.txt", "caf\xC3\xA9") != 0 ||
        write_cmp_file("/tmp/cmp_u2.txt", "caf\xC3\xA8") != 0) {
        return -1;
    }
    char *u1[] = {"cmp", "/tmp/cmp_u1.txt", "/tmp/cmp_u2.txt", NULL};
    char *u2[] = {"cmp", "-l", "/tmp/cmp_u1.txt", "/tmp/cmp_u2.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_cmp(u1, NULL, &r) == 0 && r.status == 1 &&
                  strcmp(r.out, "/tmp/cmp_u1.txt /tmp/cmp_u2.txt differ: "
                                "char 5, line 1\n") == 0);
    int env_l_ok = (run_cmp(u2, NULL, &r) == 0 && r.status == 1 &&
                    strcmp(r.out, "5 251 250\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok || !env_l_ok) {
        printf("[FAIL] cmp locale env st=%d out='%s' l='%d'\n", r.status, r.out,
               env_l_ok);
        return -1;
    }

    /* 10. NLSPATH with %N and %L resolves the usage message catalog. */
    if (util_write_text_file("/tmp/cmp_loc.msg", "$set 1\n1 CMPLOC usage\n") !=
        0) {
        printf("[FAIL] cmp NLSPATH catalog source write failed\n");
        return -1;
    }
    char gencat_out[128] = {0};
    if (util_run_cmd_capture("/bin/gencat /tmp/cmp.cat /tmp/cmp_loc.msg",
                             gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] cmp gencat catalog build failed\n");
        (void)unlink("/tmp/cmp_loc.msg");
        return -1;
    }
    if (mkdir("/tmp/cmp_loc", 0755u) != 0 ||
        mkdir("/tmp/cmp_loc/C.UTF-8", 0755u) != 0) {
        printf("[FAIL] cmp NLSPATH locale dir mkdir failed\n");
        (void)unlink("/tmp/cmp_loc.msg");
        (void)unlink("/tmp/cmp.cat");
        (void)rmdir("/tmp/cmp_loc/C.UTF-8");
        (void)rmdir("/tmp/cmp_loc");
        return -1;
    }
    if (util_run_cmd_capture(
            "/bin/gencat /tmp/cmp_loc/C.UTF-8/cmp.cat /tmp/cmp_loc.msg",
            gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] cmp gencat locale catalog build failed\n");
        (void)unlink("/tmp/cmp_loc.msg");
        (void)unlink("/tmp/cmp.cat");
        (void)rmdir("/tmp/cmp_loc/C.UTF-8");
        (void)rmdir("/tmp/cmp_loc");
        return -1;
    }

    char *n1[] = {"cmp", NULL};
    (void)unsetenv("LC_ALL");
    (void)setenv("LANG", "C", 1);
    (void)setenv("LC_MESSAGES", "C.UTF-8", 1);
    (void)setenv("NLSPATH", "/tmp/%N.cat", 1);
    int nls_ok = (run_cmp(n1, NULL, &r) == 0 && r.status > 1 &&
                  strcmp(r.err, "CMPLOC usage\n") == 0);
    (void)setenv("NLSPATH", "/tmp/cmp_loc/%L/%N.cat", 1);
    int nls_l_ok = (run_cmp(n1, NULL, &r) == 0 && r.status > 1 &&
                    strcmp(r.err, "CMPLOC usage\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_MESSAGES");
    (void)unsetenv("NLSPATH");
    (void)unlink("/tmp/cmp_loc.msg");
    (void)unlink("/tmp/cmp.cat");
    (void)unlink("/tmp/cmp_loc/C.UTF-8/cmp.cat");
    (void)rmdir("/tmp/cmp_loc/C.UTF-8");
    (void)rmdir("/tmp/cmp_loc");
    if (!nls_ok || !nls_l_ok) {
        printf("[FAIL] cmp NLSPATH catalog nls=%d nlsL=%d err='%s'\n", nls_ok,
               nls_l_ok, r.err);
        return -1;
    }

    /* 11. A closed stdout causes a write error and non-zero exit status. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] cmp write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/cmp", d1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 2) {
        printf("[FAIL] cmp closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    /* 12. An inherited SIG_IGN disposition does not change cmp runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] cmp test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_cmp(s1, NULL, &r) == 0 && r.status == 0 &&
                  r.out[0] == '\0' && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] cmp under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        return -1;
    }

    (void)unlink("/tmp/cmp_a.txt");
    (void)unlink("/tmp/cmp_b.txt");
    (void)unlink("/tmp/cmp_c.txt");
    (void)unlink("/tmp/cmp_d.txt");
    (void)unlink("/tmp/cmp_p.txt");
    (void)unlink("/tmp/cmp_u1.txt");
    (void)unlink("/tmp/cmp_u2.txt");

    printf("[OK] cmp environment, streams, and signal defaults "
           "verified\n");
    return 0;
}
