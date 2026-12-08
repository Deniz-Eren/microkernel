/**
 * @file     test_tail.c
 * @brief    QEMU test for the POSIX.1-2024 XCU tail utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* need:: VER_LIBC_0061 */

static const char *k_usage =
    "tail: usage: tail [-f] [-c number | -n number] [file]\n";
static volatile pid_t g_kill_pid = -1;

static int run_tail(char *const argv[], const char *input,
                    struct util_run *res) {
    return util_run_capture("/bin/tail", argv, input, res);
}

static int write_tail_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] tail test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, struct util_run *res,
                      const char *what) {
    if (run_tail(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || res->err[0] != '\0') {
        printf("[FAIL] tail %s st=%d out='%s' err='%s' want st=%d out='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out);
        return -1;
    }
    return 0;
}

static int expect_err(char *const argv[], int want_err, struct util_run *res,
                      const char *what) {
    if (run_tail(argv, NULL, res) != 0 || res->status != 1 ||
        res->out[0] != '\0' || (want_err != 0 && res->err[0] == '\0') ||
        (want_err == 0 && (strcmp(res->err, k_usage) != 0))) {
        printf("[FAIL] tail %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

static void tail_watchdog(int sig) {
    (void)sig;
    if (g_kill_pid > 0) {
        (void)kill(g_kill_pid, SIGKILL);
    }
}

static void tail_nap_ms(long ms) {
    struct timespec ts = {.tv_sec = ms / 1000,
                          .tv_nsec = (ms % 1000) * 1000000L};
    (void)nanosleep(&ts, NULL);
}

/*
 * read_line() reads bytes from fd into buf until a newline or EOF. It gives the
 * byte count, or -1 when fd hits a read error.
 */
static ssize_t read_line(int fd, char *buf, size_t sz) {
    size_t n = 0u;
    while (n + 1u < sz) {
        char c;
        ssize_t got = read(fd, &c, 1u);
        if (got <= 0) {
            return (got < 0) ? -1 : (ssize_t)n;
        }
        buf[n++] = c;
        if (c == '\n') {
            break;
        }
    }
    buf[n] = '\0';
    return (ssize_t)n;
}

static int test_tail_defaults_and_counts(void) {
    struct util_run r = {0};
    const char *twelve = "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n";
    const char *last10 = "3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n";

    if (write_tail_file("/tmp/tail_a.txt", "line1\nline2\nline3\n") != 0 ||
        write_tail_file("/tmp/tail_12.txt", twelve) != 0 ||
        write_tail_file("/tmp/tail_empty.txt", "") != 0 ||
        write_tail_file("/tmp/tail_nn.txt", "a\nbb") != 0) {
        return -1;
    }
    int bfd = open("/tmp/tail_bin.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644u);
    if (bfd < 0 || write(bfd, "a\0b\0c\nd\n", 8u) != 8 || close(bfd) != 0) {
        if (bfd >= 0) {
            (void)close(bfd);
        }
        printf("[FAIL] tail binary fixture write failed\n");
        return -1;
    }

    /* 1. The default count gives the last 10 lines on files and stdin. */
    char *d1[] = {"tail", "/tmp/tail_12.txt", NULL};
    char *d2[] = {"tail", "/tmp/tail_a.txt", NULL};
    char *d3[] = {"tail", "/tmp/tail_empty.txt", NULL};
    char *d4[] = {"tail", "/tmp/tail_nn.txt", NULL};
    char *d5[] = {"tail", NULL};
    if (expect_run(d1, NULL, 0, last10, &r, "default 12-line file") != 0 ||
        expect_run(d2, NULL, 0, "line1\nline2\nline3\n", &r,
                   "default short file") != 0 ||
        expect_run(d3, NULL, 0, "", &r, "default empty file") != 0 ||
        expect_run(d4, NULL, 0, "a\nbb", &r, "default partial line") != 0 ||
        expect_run(d5, twelve, 0, last10, &r, "default stdin") != 0) {
        return -1;
    }

    /* 2. The -n option counts lines with +N, N, -N, zero, and NUL input. */
    char *n1[] = {"tail", "-n", "2", "/tmp/tail_a.txt", NULL};
    char *n2[] = {"tail", "-n", "-2", "/tmp/tail_a.txt", NULL};
    char *n3[] = {"tail", "-n", "+0", "/tmp/tail_a.txt", NULL};
    char *n4[] = {"tail", "-n", "+1", "/tmp/tail_a.txt", NULL};
    char *n5[] = {"tail", "-n", "+2", "/tmp/tail_a.txt", NULL};
    char *n6[] = {"tail", "-n", "+999", "/tmp/tail_a.txt", NULL};
    char *n7[] = {"tail", "-n", "0", "/tmp/tail_a.txt", NULL};
    char *n8[] = {"tail", "-n", "-0", "/tmp/tail_a.txt", NULL};
    if (expect_run(n1, NULL, 0, "line2\nline3\n", &r, "-n 2") != 0 ||
        expect_run(n2, NULL, 0, "line2\nline3\n", &r, "-n -2") != 0 ||
        expect_run(n3, NULL, 0, "line1\nline2\nline3\n", &r, "-n +0") != 0 ||
        expect_run(n4, NULL, 0, "line1\nline2\nline3\n", &r, "-n +1") != 0 ||
        expect_run(n5, NULL, 0, "line2\nline3\n", &r, "-n +2") != 0 ||
        expect_run(n6, NULL, 0, "", &r, "-n +999") != 0 ||
        expect_run(n7, NULL, 0, "", &r, "-n 0") != 0 ||
        expect_run(n8, NULL, 0, "", &r, "-n -0") != 0) {
        return -1;
    }
    char *nb[] = {"tail", "-n", "2", "/tmp/tail_bin.dat", NULL};
    if (run_tail(nb, NULL, &r) != 0 || r.status != 0 || r.out_len != 8u ||
        memcmp(r.out, "a\0b\0c\nd\n", 8u) != 0 || r.err[0] != '\0') {
        printf("[FAIL] tail -n binary st=%d len=%zu\n", r.status, r.out_len);
        return -1;
    }

    /* 3. The -c option counts bytes with +N, N, -N, zero, and NUL bytes. */
    char *c1[] = {"tail", "-c", "5", "/tmp/tail_a.txt", NULL};
    char *c2[] = {"tail", "-c", "-5", "/tmp/tail_a.txt", NULL};
    char *c3[] = {"tail", "-c", "+0", "/tmp/tail_a.txt", NULL};
    char *c4[] = {"tail", "-c", "+1", "/tmp/tail_a.txt", NULL};
    char *c5[] = {"tail", "-c", "+15", "/tmp/tail_a.txt", NULL};
    char *c6[] = {"tail", "-c", "+999", "/tmp/tail_a.txt", NULL};
    char *c7[] = {"tail", "-c", "0", "/tmp/tail_a.txt", NULL};
    char *c8[] = {"tail", "-c", "-0", "/tmp/tail_a.txt", NULL};
    if (expect_run(c1, NULL, 0, "ine3\n", &r, "-c 5") != 0 ||
        expect_run(c2, NULL, 0, "ine3\n", &r, "-c -5") != 0 ||
        expect_run(c3, NULL, 0, "line1\nline2\nline3\n", &r, "-c +0") != 0 ||
        expect_run(c4, NULL, 0, "line1\nline2\nline3\n", &r, "-c +1") != 0 ||
        expect_run(c5, NULL, 0, "ne3\n", &r, "-c +15") != 0 ||
        expect_run(c6, NULL, 0, "", &r, "-c +999") != 0 ||
        expect_run(c7, NULL, 0, "", &r, "-c 0") != 0 ||
        expect_run(c8, NULL, 0, "", &r, "-c -0") != 0) {
        return -1;
    }
    char *cb[] = {"tail", "-c", "5", "/tmp/tail_bin.dat", NULL};
    if (run_tail(cb, NULL, &r) != 0 || r.status != 0 || r.out_len != 5u ||
        memcmp(r.out, "\0c\nd\n", 5u) != 0 || r.err[0] != '\0') {
        printf("[FAIL] tail -c binary st=%d len=%zu\n", r.status, r.out_len);
        return -1;
    }

    /* Multi-chunk (>4096 B) -c +5 must not drop bytes from later chunks. */
    static char big_in[5000];
    for (size_t i = 0u; i < sizeof(big_in); i++) {
        big_in[i] = (char)('a' + (i % 26u));
    }
    int lfd = open("/tmp/tail_big.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644u);
    ssize_t lw = (lfd >= 0) ? write(lfd, big_in, sizeof(big_in)) : -1;
    int lrc = (lfd >= 0) ? close(lfd) : -1;
    if (lw != (ssize_t)sizeof(big_in) || lrc != 0) {
        printf("[FAIL] tail big fixture write failed\n");
        return -1;
    }
    int bp[2] = {-1, -1};
    if (pipe2(bp, O_CLOEXEC) != 0) {
        printf("[FAIL] tail big pipe2 failed\n");
        return -1;
    }
    pid_t bpid = fork();
    if (bpid < 0) {
        (void)close(bp[0]);
        (void)close(bp[1]);
        printf("[FAIL] tail big fork failed\n");
        return -1;
    }
    if (bpid == 0) {
        (void)dup2(bp[1], STDOUT_FILENO);
        (void)close(bp[0]);
        (void)close(bp[1]);
        char *const bargv[] = {"tail", "-c", "+5", "/tmp/tail_big.dat", NULL};
        (void)execv("/bin/tail", bargv);
        _exit(127);
    }
    (void)close(bp[1]);
    static char big_out[5120];
    size_t blen = 0u;
    while (blen < sizeof(big_out)) {
        ssize_t got = read(bp[0], big_out + blen, sizeof(big_out) - blen);
        if (got <= 0) {
            break;
        }
        blen += (size_t)got;
    }
    (void)close(bp[0]);
    int bst = 0;
    (void)waitpid(bpid, &bst, 0);
    if (!WIFEXITED(bst) || WEXITSTATUS(bst) != 0 || blen != 4996u ||
        memcmp(big_out, big_in + 4u, 4996u) != 0) {
        printf("[FAIL] tail -c +5 multi-chunk st=0x%x len=%zu\n", bst, blen);
        return -1;
    }

    printf("[OK] tail utility options, counts, and operands verified\n");
    return 0;
}

static int test_tail_options_and_errors(void) {
    struct util_run r = {0};

    if (write_tail_file("/tmp/tail_o.txt", "ab\nxyz\n") != 0) {
        return -1;
    }

    /* 4. The last -c or -n option wins and repeats take the last value. */
    char *o1[] = {"tail", "-c", "2", "-n", "1", "/tmp/tail_o.txt", NULL};
    char *o2[] = {"tail", "-n", "1", "-c", "2", "/tmp/tail_o.txt", NULL};
    char *o3[] = {"tail", "-n", "2", "-n", "1", "/tmp/tail_o.txt", NULL};
    if (expect_run(o1, NULL, 0, "xyz\n", &r, "-c then -n") != 0 ||
        expect_run(o2, NULL, 0, "z\n", &r, "-n then -c") != 0 ||
        expect_run(o3, NULL, 0, "xyz\n", &r, "repeated -n") != 0) {
        return -1;
    }

    /* 5. -- ends options, a "-" operand reads stdin, and file "-n" works. */
    if (mkdir("/tmp/tail_dd", 0755u) != 0 && errno != EEXIST) {
        printf("[FAIL] tail mkdir /tmp/tail_dd failed\n");
        return -1;
    }
    if (write_tail_file("/tmp/tail_dd/-n", "opt-n\nlast\n") != 0) {
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/tail_dd") != 0) {
        printf("[FAIL] tail chdir /tmp/tail_dd failed\n");
        return -1;
    }
    char *e1[] = {"tail", "--", "-n", NULL};
    char *e2[] = {"tail", "-", NULL};
    char *e3[] = {"tail", "--", "-", NULL};
    int opt_ok =
        (expect_run(e1, NULL, 0, "opt-n\nlast\n", &r, "-- file -n") == 0 &&
         expect_run(e2, "s1\ns2\n", 0, "s1\ns2\n", &r, "'-' stdin") == 0 &&
         expect_run(e3, "x\n", 0, "x\n", &r, "-- '-' stdin") == 0);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/tail_dd/-n");
    (void)rmdir("/tmp/tail_dd");
    if (!opt_ok) {
        return -1;
    }

    /* 6. Option, count, operand, file, directory, and stdout errors fail. */
    char *x0[] = {"tail", "-Z", "/tmp/tail_o.txt", NULL};
    char *x1[] = {"tail", "-n", NULL};
    char *x2[] = {"tail", "-c", NULL};
    if (expect_err(x0, 0, &r, "bad option") != 0 ||
        expect_err(x1, 0, &r, "missing -n count") != 0 ||
        expect_err(x2, 0, &r, "missing -c count") != 0) {
        return -1;
    }
    const char *bad_counts[] = {"",
                                "abc",
                                "+abc",
                                " 5",
                                "+-5",
                                "- 5",
                                "0x10",
                                "1_0",
                                "+",
                                "-",
                                "1 2",
                                "12abc",
                                "99999999999999999999999999999"};
    for (size_t i = 0u; i < sizeof(bad_counts) / sizeof(bad_counts[0]); i++) {
        char *bc[] = {"tail", "-n", (char *)bad_counts[i], "/tmp/tail_o.txt",
                      NULL};
        char *bc2[] = {"tail", "-c", (char *)bad_counts[i], "/tmp/tail_o.txt",
                       NULL};
        char what[64];
        (void)snprintf(what, sizeof(what), "bad count '%s'", bad_counts[i]);
        if (expect_err(bc, 0, &r, what) != 0 ||
            expect_err(bc2, 0, &r, what) != 0) {
            return -1;
        }
    }
    char *y0[] = {"tail", "/tmp/tail_a.txt", "/tmp/tail_o.txt", NULL};
    char *y1[] = {"tail", "/tmp/tail_missing.txt", NULL};
    (void)mkdir("/tmp/tail_dir", 0755u);
    char *y2[] = {"tail", "/tmp/tail_dir", NULL};
    if (expect_err(y0, 0, &r, "two operands") != 0 ||
        expect_err(y1, 1, &r, "missing file") != 0 ||
        expect_err(y2, 1, &r, "directory operand") != 0) {
        (void)rmdir("/tmp/tail_dir");
        return -1;
    }
    (void)rmdir("/tmp/tail_dir");

    /* 7. A closed stdout gives status 1 on the write error. */
    char *f1[] = {"tail", "/tmp/tail_a.txt", NULL};
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] tail write-error fork failed\n");
        return -1;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/tail", f1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] tail closed-stdout status st=0x%x\n", wst);
        return -1;
    }

    printf("[OK] tail options, overrides, and error paths verified\n");
    return 0;
}

static int test_tail_follow(void) {
    /* 8. -f on a regular file delivers appended lines and dies on signals. */
    static const int sigs[2] = {SIGTERM, SIGINT};
    for (int i = 0; i < 2; i++) {
        int sig = sigs[i];
        if (write_tail_file("/tmp/tail_f.txt", "one\n") != 0) {
            return -1;
        }
        int out_p[2] = {-1, -1};
        int err_p[2] = {-1, -1};
        if (pipe2(out_p, O_CLOEXEC) != 0 || pipe2(err_p, O_CLOEXEC) != 0) {
            if (out_p[0] >= 0) {
                (void)close(out_p[0]);
            }
            if (out_p[1] >= 0) {
                (void)close(out_p[1]);
            }
            if (err_p[0] >= 0) {
                (void)close(err_p[0]);
            }
            if (err_p[1] >= 0) {
                (void)close(err_p[1]);
            }
            printf("[FAIL] tail follow pipe2 failed\n");
            return -1;
        }
        pid_t pid = fork();
        if (pid < 0) {
            (void)close(out_p[0]);
            (void)close(out_p[1]);
            (void)close(err_p[0]);
            (void)close(err_p[1]);
            printf("[FAIL] tail follow fork failed\n");
            return -1;
        }
        if (pid == 0) {
            (void)dup2(out_p[1], STDOUT_FILENO);
            (void)dup2(err_p[1], STDERR_FILENO);
            (void)close(out_p[0]);
            (void)close(out_p[1]);
            (void)close(err_p[0]);
            (void)close(err_p[1]);
            char *const argv[] = {"tail", "-f", "-n", "1", "/tmp/tail_f.txt",
                                  NULL};
            (void)execv("/bin/tail", argv);
            _exit(127);
        }
        (void)close(out_p[1]);
        (void)close(err_p[1]);
        struct sigaction sa = {0};
        sa.sa_handler = tail_watchdog;
        sigemptyset(&sa.sa_mask);
        (void)sigaction(SIGALRM, &sa, NULL);
        g_kill_pid = pid;
        (void)alarm(10);
        char buf1[64] = {0};
        char buf2[64] = {0};
        ssize_t n1 = read_line(out_p[0], buf1, sizeof(buf1));
        int appfd = open("/tmp/tail_f.txt", O_WRONLY | O_APPEND | O_CLOEXEC);
        ssize_t n2 = -1;
        if (appfd >= 0) {
            (void)write(appfd, "two\n", 4u);
            (void)close(appfd);
            n2 = read_line(out_p[0], buf2, sizeof(buf2));
        }
        (void)kill(pid, sig);
        int st = 0;
        (void)waitpid(pid, &st, 0);
        (void)alarm(0);
        g_kill_pid = -1;
        (void)close(out_p[0]);
        (void)close(err_p[0]);
        int sig_ok = (n1 == 4 && strncmp(buf1, "one\n", 4) == 0 && n2 == 4 &&
                      strncmp(buf2, "two\n", 4) == 0 && WIFSIGNALED(st) &&
                      WTERMSIG(st) == sig);
        struct sigaction dfl = {0};
        dfl.sa_handler = SIG_DFL;
        sigemptyset(&dfl.sa_mask);
        (void)sigaction(SIGALRM, &dfl, NULL);
        if (!sig_ok) {
            printf("[FAIL] tail -f regfile sig=%d n1=%ld n2=%ld st=0x%x "
                   "b1='%s' b2='%s'\n",
                   sig, (long)n1, (long)n2, st, buf1, buf2);
            return -1;
        }
    }

    /* 9. -f with no operand on a pipe stdin is ignored and exits 0. */
    int in_p[2] = {-1, -1};
    int out_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0) {
        if (in_p[0] >= 0) {
            (void)close(in_p[0]);
        }
        if (in_p[1] >= 0) {
            (void)close(in_p[1]);
        }
        if (out_p[0] >= 0) {
            (void)close(out_p[0]);
        }
        if (out_p[1] >= 0) {
            (void)close(out_p[1]);
        }
        printf("[FAIL] tail pipe-stdin pipe2 failed\n");
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        printf("[FAIL] tail pipe-stdin fork failed\n");
        return -1;
    }
    if (pid == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        char *const argv[] = {"tail", "-f", NULL};
        (void)execv("/bin/tail", argv);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)close(out_p[1]);
    (void)write(in_p[1], "p1\n", 3u);
    (void)close(in_p[1]);
    struct sigaction sa_pipe = {0};
    sa_pipe.sa_handler = tail_watchdog;
    sigemptyset(&sa_pipe.sa_mask);
    (void)sigaction(SIGALRM, &sa_pipe, NULL);
    g_kill_pid = pid;
    (void)alarm(10);
    char pbuf[32] = {0};
    ssize_t pn = read_line(out_p[0], pbuf, sizeof(pbuf));
    int pst = 0;
    (void)waitpid(pid, &pst, 0);
    (void)alarm(0);
    g_kill_pid = -1;
    struct sigaction dfl_pipe = {0};
    dfl_pipe.sa_handler = SIG_DFL;
    sigemptyset(&dfl_pipe.sa_mask);
    (void)sigaction(SIGALRM, &dfl_pipe, NULL);
    (void)close(out_p[0]);
    if (pn != 3 || strncmp(pbuf, "p1\n", 3) != 0 || !WIFEXITED(pst) ||
        WEXITSTATUS(pst) != 0) {
        printf("[FAIL] tail -f pipe stdin pn=%ld st=0x%x buf='%s'\n", (long)pn,
               pst, pbuf);
        return -1;
    }

    /* 10. -f with a named FIFO delivers data across a writer reopen. */
    if (unlink("/tmp/tail_fifo") != 0 && errno != ENOENT) {
        printf("[FAIL] tail unlink old fifo failed\n");
        return -1;
    }
    if (mkfifo("/tmp/tail_fifo", 0660u) != 0) {
        printf("[FAIL] tail mkfifo failed\n");
        return -1;
    }
    int fout_p[2] = {-1, -1};
    if (pipe2(fout_p, O_CLOEXEC) != 0) {
        (void)unlink("/tmp/tail_fifo");
        printf("[FAIL] tail fifo out pipe2 failed\n");
        return -1;
    }
    pid_t wpid = fork();
    if (wpid < 0) {
        (void)close(fout_p[0]);
        (void)close(fout_p[1]);
        (void)unlink("/tmp/tail_fifo");
        printf("[FAIL] tail fifo writer fork failed\n");
        return -1;
    }
    if (wpid == 0) {
        (void)close(fout_p[0]);
        (void)close(fout_p[1]);
        int wf = open("/tmp/tail_fifo", O_WRONLY | O_CLOEXEC);
        if (wf < 0) {
            _exit(1);
        }
        (void)write(wf, "f1\n", 3u);
        (void)close(wf);
        tail_nap_ms(100);
        wf = open("/tmp/tail_fifo", O_WRONLY | O_CLOEXEC);
        if (wf >= 0) {
            (void)write(wf, "f2\n", 3u);
            (void)close(wf);
        }
        _exit(0);
    }
    pid_t fpid = fork();
    if (fpid < 0) {
        (void)kill(wpid, SIGKILL);
        (void)waitpid(wpid, NULL, 0);
        (void)close(fout_p[0]);
        (void)close(fout_p[1]);
        (void)unlink("/tmp/tail_fifo");
        printf("[FAIL] tail fifo reader fork failed\n");
        return -1;
    }
    if (fpid == 0) {
        (void)close(fout_p[0]);
        (void)dup2(fout_p[1], STDOUT_FILENO);
        (void)close(fout_p[1]);
        char *const argv[] = {"tail", "-f", "/tmp/tail_fifo", NULL};
        (void)execv("/bin/tail", argv);
        _exit(127);
    }
    (void)close(fout_p[1]);
    struct sigaction sa_fifo = {0};
    sa_fifo.sa_handler = tail_watchdog;
    sigemptyset(&sa_fifo.sa_mask);
    (void)sigaction(SIGALRM, &sa_fifo, NULL);
    g_kill_pid = fpid;
    (void)alarm(10);
    char fbuf1[32] = {0};
    char fbuf2[32] = {0};
    ssize_t g1 = read_line(fout_p[0], fbuf1, sizeof(fbuf1));
    ssize_t g2 = read_line(fout_p[0], fbuf2, sizeof(fbuf2));
    (void)kill(fpid, SIGTERM);
    int fst = 0;
    (void)waitpid(fpid, &fst, 0);
    int wst2 = 0;
    (void)waitpid(wpid, &wst2, 0);
    (void)alarm(0);
    g_kill_pid = -1;
    struct sigaction dfl_fifo = {0};
    dfl_fifo.sa_handler = SIG_DFL;
    sigemptyset(&dfl_fifo.sa_mask);
    (void)sigaction(SIGALRM, &dfl_fifo, NULL);
    (void)close(fout_p[0]);
    (void)unlink("/tmp/tail_fifo");
    int fifo_ok = (g1 == 3 && strncmp(fbuf1, "f1\n", 3) == 0 && g2 == 3 &&
                   strncmp(fbuf2, "f2\n", 3) == 0 && WIFSIGNALED(fst) &&
                   WTERMSIG(fst) == SIGTERM);
    if (!fifo_ok) {
        printf("[FAIL] tail -f fifo g1=%ld g2=%ld fst=0x%x b1='%s' b2='%s'\n",
               (long)g1, (long)g2, fst, fbuf1, fbuf2);
        return -1;
    }

    printf("[OK] tail follow mode on files, pipes, and FIFO verified\n");
    return 0;
}

static int test_tail_environment(void) {
    struct util_run r = {0};
    if (write_tail_file("/tmp/tail_e.txt", "e1\ne2\n") != 0) {
        return -1;
    }
    char *a1[] = {"tail", "-n", "1", "/tmp/tail_e.txt", NULL};
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LANG", "C", 1);
    (void)setenv("LC_CTYPE", "C", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = (run_tail(a1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "e2\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LANG");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] tail locale env st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    printf("[OK] tail environment, streams, and signal defaults verified\n");
    return 0;
}

int test_tail_utility(void) {
    int rc = -1;
    if (test_tail_defaults_and_counts() != 0) {
        goto cleanup;
    }
    if (test_tail_options_and_errors() != 0) {
        goto cleanup;
    }
    if (test_tail_follow() != 0) {
        goto cleanup;
    }
    if (test_tail_environment() != 0) {
        goto cleanup;
    }
    rc = 0;

cleanup:
    (void)unlink("/tmp/tail_a.txt");
    (void)unlink("/tmp/tail_12.txt");
    (void)unlink("/tmp/tail_empty.txt");
    (void)unlink("/tmp/tail_nn.txt");
    (void)unlink("/tmp/tail_bin.dat");
    (void)unlink("/tmp/tail_big.dat");
    (void)unlink("/tmp/tail_o.txt");
    (void)unlink("/tmp/tail_f.txt");
    (void)unlink("/tmp/tail_e.txt");
    (void)unlink("/tmp/tail_fifo");
    return rc;
}
