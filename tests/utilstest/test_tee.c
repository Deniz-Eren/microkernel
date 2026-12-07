/**
 * @file     test_tee.c
 * @brief    QEMU test for the POSIX.1-2024 XCU tee utility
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

/* need:: VER_LIBC_0056 */

static const char *k_usage = "tee: usage: tee [-ai] [file ...]\n";

/* run_tee() runs /bin/tee with captured stdin, stdout, and stderr. */
static int run_tee(char *const argv[], const char *input,
                   struct util_run *res) {
    return util_run_capture("/bin/tee", argv, input, res);
}

/*
 * run_tee_stdin_file() runs /bin/tee with stdin from a file. It captures stdout
 * and stderr as raw byte buffers so that NUL bytes stay transparent.
 */
static int run_tee_stdin_file(const char *in_path, char *const argv[],
                              struct util_run *res) {
    int in_fd = open(in_path, O_RDONLY | O_CLOEXEC);
    if (in_fd < 0) {
        return -1;
    }
    int out_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(out_p, O_CLOEXEC) != 0 || pipe2(err_p, O_CLOEXEC) != 0) {
        (void)close(in_fd);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    res->status = -1;
    res->out_len = 0u;
    res->out[0] = '\0';
    res->err[0] = '\0';
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(in_fd);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    if (pid == 0) {
        (void)dup2(in_fd, STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(in_fd);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/tee", argv);
        _exit(127);
    }
    (void)close(in_fd);
    (void)close(out_p[1]);
    (void)close(err_p[1]);
    size_t n = 0u;
    while (n < sizeof(res->out) - 1u) {
        ssize_t got = read(out_p[0], res->out + n, sizeof(res->out) - 1u - n);
        if (got <= 0) {
            break;
        }
        n += (size_t)got;
    }
    res->out_len = n;
    res->out[n] = '\0';
    size_t e = 0u;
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

/* read_tee_file() reads a whole output file into a byte buffer. */
static ssize_t read_tee_file(const char *path, unsigned char *buf, size_t sz) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    ssize_t n = read(fd, buf, sz);
    (void)close(fd);
    return n;
}

/* write_tee_binary() creates a test file with exact byte content. */
static int write_tee_binary(const char *path, const unsigned char *data,
                            size_t len) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    if (fd < 0) {
        return -1;
    }
    size_t off = 0u;
    while (off < len) {
        ssize_t w = write(fd, data + off, len - off);
        if (w <= 0) {
            (void)close(fd);
            return -1;
        }
        off += (size_t)w;
    }
    (void)close(fd);
    return 0;
}

/* write_tee_file() creates a test file with exact text content. */
static int write_tee_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] tee test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_tee(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] tee %s st=%d out='%s' err='%s' want st=%d "
               "out='%s' err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

int test_tee_utility(void) {
    struct util_run r = {0};
    int rc = 0;

    if (write_tee_file("/tmp/tee_a.txt", "") != 0 ||
        write_tee_file("/tmp/tee_t.txt", "OLD\n") != 0 ||
        write_tee_file("/tmp/tee_pok.txt", "") != 0 ||
        write_tee_file("/tmp/tee_sc.txt", "") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 1. Zero operands copy stdin to stdout with status 0. */
    char *z1[] = {"tee", NULL};
    if (expect_run(z1, "hello\n", 0, "hello\n", "", &r, "no operands") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 2. One file operand receives the full copy. */
    char *o1[] = {"tee", "/tmp/tee_a.txt", NULL};
    unsigned char fbuf[64] = {0};
    if (expect_run(o1, "one\n", 0, "one\n", "", &r, "one file") != 0 ||
        read_tee_file("/tmp/tee_a.txt", fbuf, sizeof(fbuf)) != 4 ||
        memcmp(fbuf, "one\n", 4u) != 0) {
        printf("[FAIL] tee one file copy failed\n");
        rc = -1;
        goto cleanup;
    }

    /* 3. Thirteen file operands copy at the same time. */
    char *m13[] = {"tee",          "/tmp/tee_m00", "/tmp/tee_m01",
                   "/tmp/tee_m02", "/tmp/tee_m03", "/tmp/tee_m04",
                   "/tmp/tee_m05", "/tmp/tee_m06", "/tmp/tee_m07",
                   "/tmp/tee_m08", "/tmp/tee_m09", "/tmp/tee_m10",
                   "/tmp/tee_m11", "/tmp/tee_m12", NULL};
    if (expect_run(m13, "x13\n", 0, "x13\n", "", &r, "13 files") != 0) {
        rc = -1;
        goto cleanup;
    }
    for (int i = 0; i < 13; i++) {
        char path[24];
        (void)snprintf(path, sizeof(path), "/tmp/tee_m%02d", i);
        if (read_tee_file(path, fbuf, sizeof(fbuf)) != 4 ||
            memcmp(fbuf, "x13\n", 4u) != 0) {
            printf("[FAIL] tee 13-file operand %d content wrong\n", i);
            rc = -1;
            goto cleanup;
        }
    }

    /* 4. The default mode truncates and -a appends. */
    if (expect_run(o1, "NEW\n", 0, "NEW\n", "", &r, "truncate") != 0 ||
        read_tee_file("/tmp/tee_a.txt", fbuf, sizeof(fbuf)) != 4 ||
        memcmp(fbuf, "NEW\n", 4u) != 0) {
        printf("[FAIL] tee default truncate failed\n");
        rc = -1;
        goto cleanup;
    }
    char *ap1[] = {"tee", "-a", "/tmp/tee_a.txt", NULL};
    if (expect_run(ap1, "APP\n", 0, "APP\n", "", &r, "append") != 0 ||
        read_tee_file("/tmp/tee_a.txt", fbuf, sizeof(fbuf)) != 8 ||
        memcmp(fbuf, "NEW\nAPP\n", 8u) != 0) {
        printf("[FAIL] tee -a append failed\n");
        rc = -1;
        goto cleanup;
    }

    /* 5. NUL bytes and high bytes stay byte transparent. */
    static const unsigned char k_bin[] = {'a', 0u, 'b', 0u, 0xFFu, '\n'};
    if (write_tee_binary("/tmp/tee_bin_in", k_bin, sizeof(k_bin)) != 0) {
        rc = -1;
        goto cleanup;
    }
    char *b1[] = {"tee", "/tmp/tee_bin_out", NULL};
    int bin_ok =
        (run_tee_stdin_file("/tmp/tee_bin_in", b1, &r) == 0 && r.status == 0 &&
         r.err[0] == '\0' && r.out_len == sizeof(k_bin) &&
         memcmp(r.out, k_bin, sizeof(k_bin)) == 0);
    if (bin_ok) {
        ssize_t fn = read_tee_file("/tmp/tee_bin_out", fbuf, sizeof(fbuf));
        bin_ok = (fn == (ssize_t)sizeof(k_bin) &&
                  memcmp(fbuf, k_bin, sizeof(k_bin)) == 0);
    }
    (void)unlink("/tmp/tee_bin_out");
    if (!bin_ok) {
        printf("[FAIL] tee binary transparency failed len=%zu\n", r.out_len);
        rc = -1;
        goto cleanup;
    }

    /* 6. Empty input gives an empty copy with status 0. */
    if (expect_run(o1, NULL, 0, "", "", &r, "empty input") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 7. -- ends option processing for a leading-hyphen file name. */
    (void)mkdir("/tmp/tee_dd", 0755u);
    if (write_tee_file("/tmp/tee_dd/-a", "keep\n") != 0) {
        (void)unlink("/tmp/tee_dd/-a");
        (void)rmdir("/tmp/tee_dd");
        rc = -1;
        goto cleanup;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/tee_dd") != 0) {
        printf("[FAIL] tee double-dash chdir failed\n");
        (void)unlink("/tmp/tee_dd/-a");
        (void)rmdir("/tmp/tee_dd");
        rc = -1;
        goto cleanup;
    }
    char *dd1[] = {"tee", "--", "-a", NULL};
    int dd_ok =
        (expect_run(dd1, "h\n", 0, "h\n", "", &r, "-- hyphen file") == 0 &&
         read_tee_file("-a", fbuf, sizeof(fbuf)) == 2 &&
         memcmp(fbuf, "h\n", 2u) == 0);
    if (chdir(saved_cwd) != 0) {
        printf("[FAIL] tee double-dash chdir back failed\n");
        dd_ok = 0;
    }
    (void)unlink("/tmp/tee_dd/-a");
    (void)rmdir("/tmp/tee_dd");
    if (!dd_ok) {
        printf("[FAIL] tee -- leading-hyphen file failed\n");
        rc = -1;
        goto cleanup;
    }

    /* 8. A - operand is a literal file name and not stdout. */
    (void)mkdir("/tmp/tee_dash", 0755u);
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/tee_dash") != 0) {
        printf("[FAIL] tee dash chdir failed\n");
        (void)rmdir("/tmp/tee_dash");
        rc = -1;
        goto cleanup;
    }
    char *d1[] = {"tee", "-", NULL};
    int d_ok =
        (expect_run(d1, "lit\n", 0, "lit\n", "", &r, "literal dash") == 0 &&
         read_tee_file("-", fbuf, sizeof(fbuf)) == 4 &&
         memcmp(fbuf, "lit\n", 4u) == 0);
    if (chdir(saved_cwd) != 0) {
        printf("[FAIL] tee dash chdir back failed\n");
        d_ok = 0;
    }
    (void)unlink("/tmp/tee_dash/-");
    (void)rmdir("/tmp/tee_dash");
    if (!d_ok) {
        printf("[FAIL] tee literal dash operand failed\n");
        rc = -1;
        goto cleanup;
    }

    /* 9. A bad operand does not stop the other copies. */
    (void)mkdir("/tmp/tee_pdir", 0755u);
    char *x1[] = {"tee", "/tmp/tee_pdir", "/tmp/tee_nodir/x.txt",
                  "/tmp/tee_pok.txt", NULL};
    int x_ok = (run_tee(x1, "cont\n", &r) == 0 && r.status == 1 &&
                strcmp(r.out, "cont\n") == 0 && r.err[0] != '\0');
    if (x_ok) {
        ssize_t fn = read_tee_file("/tmp/tee_pok.txt", fbuf, sizeof(fbuf));
        x_ok = (fn == 5 && memcmp(fbuf, "cont\n", 5u) == 0);
    }
    (void)rmdir("/tmp/tee_pdir");
    if (!x_ok) {
        printf("[FAIL] tee partial failure st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        rc = -1;
        goto cleanup;
    }

    printf("[OK] tee utility options, operands, and exit status verified\n");

    /* 10. The -i option survives a SIGINT during the stdin read. */
    (void)unlink("/tmp/tee_sig.txt");
    (void)unlink("/tmp/tee_sig2.txt");
    int in_p[2] = {-1, -1};
    int out_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0) {
        printf("[FAIL] tee -i pipes failed\n");
        if (in_p[0] >= 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
        }
        if (out_p[0] >= 0) {
            (void)close(out_p[0]);
            (void)close(out_p[1]);
        }
        rc = -1;
        goto cleanup;
    }
    char *sig1[] = {"tee", "-i", "/tmp/tee_sig.txt", NULL};
    pid_t sp = fork();
    if (sp < 0) {
        printf("[FAIL] tee -i fork failed\n");
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        rc = -1;
        goto cleanup;
    }
    if (sp == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)execv("/bin/tee", sig1);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)close(out_p[1]);
    int sig_seen = 0;
    for (int i = 0; i < 300; i++) {
        struct stat st = {0};
        if (stat("/tmp/tee_sig.txt", &st) == 0) {
            sig_seen = 1;
            break;
        }
        util_nap_ms(10L);
    }
    (void)kill(sp, SIGINT);
    if (write(in_p[1], "S\n", 2u) != 2) {
        printf("[FAIL] tee -i data write failed\n");
    }
    (void)close(in_p[1]);
    char sout[16] = {0};
    ssize_t sn = read(out_p[0], sout, sizeof(sout) - 1u);
    (void)close(out_p[0]);
    int sst = 0;
    int sig_ok =
        (sig_seen != 0 && sn == 2 && memcmp(sout, "S\n", 2u) == 0 &&
         waitpid(sp, &sst, 0) == sp && WIFEXITED(sst) && WEXITSTATUS(sst) == 0);
    if (sig_ok) {
        ssize_t fn = read_tee_file("/tmp/tee_sig.txt", fbuf, sizeof(fbuf));
        sig_ok = (fn == 2 && memcmp(fbuf, "S\n", 2u) == 0);
    }
    if (!sig_ok) {
        printf("[FAIL] tee -i SIGINT survival seen=%d sn=%ld\n", sig_seen,
               (long)sn);
        (void)kill(sp, SIGKILL);
        (void)waitpid(sp, &sst, 0);
        rc = -1;
        goto cleanup;
    }

    /* 11. Without -i, SIGINT terminates tee during the stdin read. */
    int in2_p[2] = {-1, -1};
    if (pipe2(in2_p, O_CLOEXEC) != 0) {
        printf("[FAIL] tee SIGINT pipes failed\n");
        rc = -1;
        goto cleanup;
    }
    char *sig2[] = {"tee", "/tmp/tee_sig2.txt", NULL};
    pid_t sp2 = fork();
    if (sp2 < 0) {
        printf("[FAIL] tee SIGINT fork failed\n");
        (void)close(in2_p[0]);
        (void)close(in2_p[1]);
        rc = -1;
        goto cleanup;
    }
    if (sp2 == 0) {
        (void)dup2(in2_p[0], STDIN_FILENO);
        (void)close(in2_p[0]);
        (void)close(in2_p[1]);
        (void)execv("/bin/tee", sig2);
        _exit(127);
    }
    (void)close(in2_p[0]);
    sig_seen = 0;
    for (int i = 0; i < 300; i++) {
        struct stat st = {0};
        if (stat("/tmp/tee_sig2.txt", &st) == 0) {
            sig_seen = 1;
            break;
        }
        util_nap_ms(10L);
    }
    (void)kill(sp2, SIGINT);
    int sst2 = 0;
    int die_ok = (sig_seen != 0 && waitpid(sp2, &sst2, 0) == sp2 &&
                  WIFSIGNALED(sst2) && WTERMSIG(sst2) == SIGINT);
    (void)close(in2_p[1]);
    if (!die_ok) {
        printf("[FAIL] tee default SIGINT seen=%d st=0x%x\n", sig_seen, sst2);
        (void)kill(sp2, SIGKILL);
        (void)waitpid(sp2, &sst2, 0);
        rc = -1;
        goto cleanup;
    }

    /* 12. A bad option gives the usage diagnostic and status 1. */
    char *bad1[] = {"tee", "-z", NULL};
    if (expect_run(bad1, NULL, 1, "", k_usage, &r, "bad option") != 0) {
        rc = -1;
        goto cleanup;
    }

    /* 13. A closed stdin gives a read error diagnostic and status 1. */
    int e_p[2] = {-1, -1};
    if (pipe2(e_p, O_CLOEXEC) != 0) {
        printf("[FAIL] tee stdin-err pipes failed\n");
        rc = -1;
        goto cleanup;
    }
    pid_t cp = fork();
    if (cp < 0) {
        printf("[FAIL] tee stdin-err fork failed\n");
        (void)close(e_p[0]);
        (void)close(e_p[1]);
        rc = -1;
        goto cleanup;
    }
    if (cp == 0) {
        (void)dup2(e_p[1], STDERR_FILENO);
        (void)close(STDIN_FILENO);
        (void)close(e_p[0]);
        (void)close(e_p[1]);
        (void)execv("/bin/tee", z1);
        _exit(127);
    }
    (void)close(e_p[1]);
    char ebuf[128] = {0};
    ssize_t en = read(e_p[0], ebuf, sizeof(ebuf) - 1u);
    (void)close(e_p[0]);
    int est = 0;
    if (waitpid(cp, &est, 0) != cp || !WIFEXITED(est) ||
        WEXITSTATUS(est) != 1 || en <= 0 || memcmp(ebuf, "stdin:", 6u) != 0) {
        printf("[FAIL] tee closed-stdin st=0x%x err='%s'\n", est, ebuf);
        rc = -1;
        goto cleanup;
    }

    /*
     * 14. A stdout that rejects writes still lets the valid file operand
     * receive the full copy. A read-only descriptor keeps the stdout slot
     * occupied, so the file operand open cannot reuse the stdout fd number.
     */
    if (write_tee_file("/tmp/tee_ro.txt", "") != 0 ||
        write_tee_file("/tmp/tee_sc.txt", "") != 0) {
        rc = -1;
        goto cleanup;
    }
    int sc_p[2] = {-1, -1};
    int sc_e[2] = {-1, -1};
    if (pipe2(sc_p, O_CLOEXEC) != 0 || pipe2(sc_e, O_CLOEXEC) != 0) {
        printf("[FAIL] tee stdout-err pipes failed\n");
        if (sc_p[0] >= 0) {
            (void)close(sc_p[0]);
            (void)close(sc_p[1]);
        }
        if (sc_e[0] >= 0) {
            (void)close(sc_e[0]);
            (void)close(sc_e[1]);
        }
        rc = -1;
        goto cleanup;
    }
    pid_t scp = fork();
    if (scp < 0) {
        printf("[FAIL] tee stdout-err fork failed\n");
        (void)close(sc_p[0]);
        (void)close(sc_p[1]);
        (void)close(sc_e[0]);
        (void)close(sc_e[1]);
        rc = -1;
        goto cleanup;
    }
    if (scp == 0) {
        (void)dup2(sc_p[0], STDIN_FILENO);
        (void)close(sc_p[0]);
        (void)close(sc_p[1]);
        int ro = open("/tmp/tee_ro.txt", O_RDONLY | O_CLOEXEC);
        if (ro >= 0) {
            (void)dup2(ro, STDOUT_FILENO);
            (void)close(ro);
        }
        (void)dup2(sc_e[1], STDERR_FILENO);
        (void)close(sc_e[0]);
        (void)close(sc_e[1]);
        char *sc1[] = {"tee", "/tmp/tee_sc.txt", NULL};
        (void)execv("/bin/tee", sc1);
        _exit(127);
    }
    (void)close(sc_e[1]);
    (void)write(sc_p[1], "sc\n", 3u);
    (void)close(sc_p[1]);
    (void)close(sc_p[0]);
    char serr[128] = {0};
    size_t sen = 0u;
    while (sen < sizeof(serr) - 1u) {
        ssize_t got = read(sc_e[0], serr + sen, sizeof(serr) - 1u - sen);
        if (got <= 0) {
            break;
        }
        sen += (size_t)got;
    }
    (void)close(sc_e[0]);
    int scst = 0;
    int wpr = waitpid(scp, &scst, 0);
    ssize_t scn = read_tee_file("/tmp/tee_sc.txt", fbuf, sizeof(fbuf));
    if (wpr != scp || !WIFEXITED(scst) || WEXITSTATUS(scst) != 1 || sen == 0u ||
        memcmp(serr, "stdout:", 7u) != 0 || scn != 3 ||
        memcmp(fbuf, "sc\n", 3u) != 0) {
        printf("[FAIL] tee bad-stdout wpr=%d st=0x%x sen=%zu scn=%ld "
               "serr='%s'\n",
               wpr, scst, sen, (long)scn, serr);
        rc = -1;
        goto cleanup;
    }

    /* 15. The V1_chap08 variables keep the copy byte transparent. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_tee(o1, "e\n", &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "e\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] tee locale env st=%d out='%s'\n", r.status, r.out);
        rc = -1;
        goto cleanup;
    }

    /* 16. An inherited SIG_IGN disposition does not change tee runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] tee test SIGUSR1 ignore failed\n");
        rc = -1;
        goto cleanup;
    }
    int ign_ok = (run_tee(o1, "i\n", &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "i\n") == 0 && r.err[0] == '\0');
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!ign_ok) {
        printf("[FAIL] tee under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        rc = -1;
        goto cleanup;
    }

    printf("[OK] tee environment, streams, and signal defaults verified\n");

cleanup:
    (void)unlink("/tmp/tee_a.txt");
    (void)unlink("/tmp/tee_t.txt");
    (void)unlink("/tmp/tee_ro.txt");
    (void)unlink("/tmp/tee_pok.txt");
    (void)unlink("/tmp/tee_sc.txt");
    (void)unlink("/tmp/tee_bin_in");
    (void)unlink("/tmp/tee_bin_out");
    (void)unlink("/tmp/tee_sig.txt");
    (void)unlink("/tmp/tee_sig2.txt");
    for (int i = 0; i < 13; i++) {
        char path[24];
        (void)snprintf(path, sizeof(path), "/tmp/tee_m%02d", i);
        (void)unlink(path);
    }
    return rc;
}
