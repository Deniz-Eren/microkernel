/**
 * @file     test_cksum.c
 * @brief    QEMU test for the POSIX.1-2024 XCU cksum utility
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

/* need:: VER_LIBC_0048 */

static int run_cksum(char *const argv[], const char *input,
                     struct util_run *res) {
    return util_run_capture("/bin/cksum", argv, input, res);
}

static int write_cksum_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] cksum test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int write_cksum_bin(const char *path, const unsigned char *data,
                           size_t len) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    if (fd < 0) {
        printf("[FAIL] cksum binary fixture open %s failed\n", path);
        return -1;
    }
    size_t off = 0u;
    while (off < len) {
        ssize_t w = write(fd, data + off, len - off);
        if (w <= 0) {
            (void)close(fd);
            printf("[FAIL] cksum binary fixture write %s failed\n", path);
            return -1;
        }
        off += (size_t)w;
    }
    (void)close(fd);
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_cksum(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] cksum %s st=%d out='%s' err='%s' want st=%d "
               "out='%s' err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

int test_cksum_utility(void) {
    struct util_run r = {0};

    if (write_cksum_file("/tmp/cksum_e.txt", "") != 0 ||
        write_cksum_file("/tmp/cksum_n.txt", "123456789") != 0 ||
        write_cksum_file("/tmp/cksum_a.txt", "alpha\nbeta\n") != 0 ||
        write_cksum_file("/tmp/cksum_b.txt", "hello\n") != 0 ||
        write_cksum_file("/tmp/cksum_u.txt", "caf\xC3\xA9") != 0) {
        return -1;
    }

    /* 1. Golden CRC-32 vectors with the pathname operand format. */
    char *g1[] = {"cksum", "/tmp/cksum_e.txt", NULL};
    char *g2[] = {"cksum", "/tmp/cksum_n.txt", NULL};
    if (expect_run(g1, NULL, 0, "4294967295 0 /tmp/cksum_e.txt\n", "", &r,
                   "empty golden") != 0 ||
        expect_run(g2, NULL, 0, "930766865 9 /tmp/cksum_n.txt\n", "", &r,
                   "123456789 golden") != 0) {
        return -1;
    }

    /* 2. Several file operands print one line per file in operand order. */
    char *m1[] = {"cksum", "/tmp/cksum_a.txt", "/tmp/cksum_b.txt", NULL};
    if (expect_run(m1, NULL, 0,
                   "1603717150 11 /tmp/cksum_a.txt\n"
                   "3015617425 6 /tmp/cksum_b.txt\n",
                   "", &r, "two files") != 0) {
        return -1;
    }

    /* 3. Stdin without operands omits the pathname. */
    char *s1[] = {"cksum", NULL};
    char *s2[] = {"cksum", "--", NULL};
    if (expect_run(s1, "alpha\nbeta\n", 0, "1603717150 11\n", "", &r,
                   "stdin data") != 0 ||
        expect_run(s1, "", 0, "4294967295 0\n", "", &r, "stdin empty") != 0 ||
        expect_run(s2, "hello\n", 0, "3015617425 6\n", "", &r,
                   "-- with stdin") != 0) {
        return -1;
    }

    /* 4. A '-' operand selects stdin and prints '-' as the pathname. */
    char *d1[] = {"cksum", "-", NULL};
    char *d2[] = {"cksum", "-", "/tmp/cksum_n.txt", NULL};
    if (expect_run(d1, "alpha\nbeta\n", 0, "1603717150 11 -\n", "", &r,
                   "dash only") != 0 ||
        expect_run(d2, "alpha\nbeta\n", 0,
                   "1603717150 11 -\n930766865 9 /tmp/cksum_n.txt\n", "", &r,
                   "dash and file") != 0) {
        return -1;
    }

    /* 5. A leading '--' ends option processing; later '--' is a file operand.
     */
    (void)mkdir("/tmp/cksum_dd", 0755u);
    if (write_cksum_file("/tmp/cksum_dd/-l", "alpha\nbeta\n") != 0 ||
        write_cksum_file("/tmp/cksum_dd/--", "hello\n") != 0) {
        (void)unlink("/tmp/cksum_dd/-l");
        (void)unlink("/tmp/cksum_dd/--");
        (void)rmdir("/tmp/cksum_dd");
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/cksum_dd") != 0) {
        printf("[FAIL] cksum double-dash chdir failed\n");
        (void)unlink("/tmp/cksum_dd/-l");
        (void)unlink("/tmp/cksum_dd/--");
        (void)rmdir("/tmp/cksum_dd");
        return -1;
    }
    char *h1[] = {"cksum", "--", "-l", NULL};
    char *h2[] = {"cksum", "--", "--", NULL};
    char *h3[] = {"cksum", "/tmp/cksum_a.txt", "--", NULL};
    int dd_ok = (expect_run(h1, NULL, 0, "1603717150 11 -l\n", "", &r,
                            "-- leading hyphen") == 0 &&
                 expect_run(h2, NULL, 0, "3015617425 6 --\n", "", &r,
                            "-- literal --") == 0 &&
                 expect_run(h3, NULL, 0,
                            "1603717150 11 /tmp/cksum_a.txt\n"
                            "3015617425 6 --\n",
                            "", &r, "file then literal --") == 0);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/cksum_dd/-l");
    (void)unlink("/tmp/cksum_dd/--");
    (void)rmdir("/tmp/cksum_dd");
    if (!dd_ok) {
        return -1;
    }

    /* 6. Binary NUL bytes and a file larger than one buffer count exactly. */
    static const unsigned char bin3[3] = {'x', '\0', 'z'};
    unsigned char big[2050];
    for (size_t i = 0u; i < sizeof(big); i++) {
        big[i] = (i < 2048u) ? (unsigned char)(i % 256u) : (unsigned char)'A';
    }
    if (write_cksum_bin("/tmp/cksum_b1.bin", bin3, sizeof(bin3)) != 0 ||
        write_cksum_bin("/tmp/cksum_big.bin", big, sizeof(big)) != 0) {
        (void)unlink("/tmp/cksum_b1.bin");
        (void)unlink("/tmp/cksum_big.bin");
        return -1;
    }
    char *b1[] = {"cksum", "/tmp/cksum_b1.bin", NULL};
    char *b2[] = {"cksum", "/tmp/cksum_big.bin", NULL};
    if (expect_run(b1, NULL, 0, "2629215759 3 /tmp/cksum_b1.bin\n", "", &r,
                   "binary NUL") != 0 ||
        expect_run(b2, NULL, 0, "3456283964 2050 /tmp/cksum_big.bin\n", "", &r,
                   "multi-buffer") != 0) {
        (void)unlink("/tmp/cksum_b1.bin");
        (void)unlink("/tmp/cksum_big.bin");
        return -1;
    }

    /* 7. Open, read, directory, and missing leading-hyphen file errors give
     * status >0. A leading-hyphen name is a file operand because cksum defines
     * no options. */
    char *x1[] = {"cksum", "/tmp/cksum_missing.bin", "/tmp/cksum_a.txt", NULL};
    char *x2[] = {"cksum", "-z", NULL};
    char *x3[] = {"cksum", "/tmp/cksum_missing.bin", NULL};
    (void)mkdir("/tmp/cksum_dir", 0755u);
    char *x4[] = {"cksum", "/tmp/cksum_dir", NULL};
    if (run_cksum(x1, NULL, &r) != 0 || r.status <= 0 || r.err[0] == '\0' ||
        strcmp(r.out, "1603717150 11 /tmp/cksum_a.txt\n") != 0) {
        printf("[FAIL] cksum missing file st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        (void)rmdir("/tmp/cksum_dir");
        return -1;
    }
    if (run_cksum(x2, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cksum missing hyphen file st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        (void)rmdir("/tmp/cksum_dir");
        return -1;
    }
    if (run_cksum(x3, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cksum only missing st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        (void)rmdir("/tmp/cksum_dir");
        return -1;
    }
    if (run_cksum(x4, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cksum directory error st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        (void)rmdir("/tmp/cksum_dir");
        return -1;
    }
    (void)rmdir("/tmp/cksum_dir");

    printf("[OK] cksum utility operands, stdin, and exit status verified\n");

    /* 8. The V1_chap08 variables keep output byte transparent. */
    char *u1[] = {"cksum", "/tmp/cksum_u.txt", NULL};
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_cksum(u1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "2824353162 5 /tmp/cksum_u.txt\n") == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] cksum locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 9. Closed stdout gives status 1; closed stdin writes a diagnostic. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] cksum write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/cksum", g1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] cksum closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    int ep[2];
    if (pipe(ep) != 0) {
        printf("[FAIL] cksum closed-stdin pipe failed\n");
        return -1;
    }
    pid_t rp = fork();
    if (rp < 0) {
        (void)close(ep[0]);
        (void)close(ep[1]);
        printf("[FAIL] cksum closed-stdin fork failed\n");
        return -1;
    }
    if (rp == 0) {
        (void)close(ep[0]);
        (void)dup2(ep[1], STDERR_FILENO);
        (void)close(ep[1]);
        (void)close(STDIN_FILENO);
        (void)execv("/bin/cksum", s1);
        _exit(127);
    }
    (void)close(ep[1]);
    char errbuf[128] = {0};
    ssize_t eg = read(ep[0], errbuf, sizeof(errbuf) - 1u);
    (void)close(ep[0]);
    int rst = 0;
    if (waitpid(rp, &rst, 0) != rp || !WIFEXITED(rst) ||
        WEXITSTATUS(rst) != 1 || eg <= 0) {
        printf("[FAIL] cksum closed-stdin st=0x%x err='%s'\n", rst, errbuf);
        return -1;
    }

    /* 10. An inherited SIG_IGN disposition does not change cksum runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] cksum test SIGUSR1 ignore failed\n");
        return -1;
    }
    int sig_ok = (run_cksum(g2, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "930766865 9 /tmp/cksum_n.txt\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] cksum under inherited SIG_IGN st=%d out='%s'\n",
               r.status, r.out);
        return -1;
    }

    (void)unlink("/tmp/cksum_e.txt");
    (void)unlink("/tmp/cksum_n.txt");
    (void)unlink("/tmp/cksum_a.txt");
    (void)unlink("/tmp/cksum_b.txt");
    (void)unlink("/tmp/cksum_u.txt");
    (void)unlink("/tmp/cksum_b1.bin");
    (void)unlink("/tmp/cksum_big.bin");

    printf("[OK] cksum environment, streams, and signal defaults verified\n");
    return 0;
}
