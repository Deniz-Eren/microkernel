/**
 * @file     test_wc.c
 * @brief    QEMU test for the POSIX.1-2024 XCU wc utility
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

/* need:: VER_LIBC_0059 */

static const char *k_usage = "wc: usage: wc [-c|-m] [-lw] [file ...]\n";

static int run_wc(char *const argv[], const char *input, struct util_run *res) {
    return util_run_capture("/bin/wc", argv, input, res);
}

static int write_wc_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] wc test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

/* write_wc_bin_file() writes embedded NUL bytes that strlen() cannot carry. */
static int write_wc_bin_file(const char *path, const char *data, size_t len) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    if (fd < 0) {
        printf("[FAIL] wc create %s failed\n", path);
        return -1;
    }
    ssize_t w = write(fd, data, len);
    (void)close(fd);
    if (w != (ssize_t)len) {
        printf("[FAIL] wc write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int expect_run(char *const argv[], const char *input, int want_st,
                      const char *want_out, const char *want_err,
                      struct util_run *res, const char *what) {
    if (run_wc(argv, input, res) != 0 || res->status != want_st ||
        strcmp(res->out, want_out) != 0 || strcmp(res->err, want_err) != 0) {
        printf("[FAIL] wc %s st=%d out='%s' err='%s' want st=%d out='%s' "
               "err='%s'\n",
               what, res->status, res->out, res->err, want_st, want_out,
               want_err);
        return -1;
    }
    return 0;
}

static int expect_err(char *const argv[], const char *input, int want_st,
                      const char *want_err, struct util_run *res,
                      const char *what) {
    if (run_wc(argv, input, res) != 0 || res->status != want_st ||
        res->out[0] != '\0' ||
        (want_err != NULL && strcmp(res->err, want_err) != 0) ||
        (want_err == NULL && res->err[0] == '\0')) {
        printf("[FAIL] wc %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_wc_utility(void) {
    struct util_run r = {0};
    int rc = -1;
    char saved_cwd[256] = {0};
    int in_dd = 0;

    if (write_wc_file("/tmp/wc_a.txt", "a b\nc\n") != 0 ||
        write_wc_file("/tmp/wc_b.txt", "one two three\n") != 0 ||
        write_wc_file("/tmp/wc_empty.txt", "") != 0 ||
        write_wc_file("/tmp/wc_ws.txt", "a \t b\r\nc\v\fd\n") != 0 ||
        write_wc_file("/tmp/wc_nonl.txt", "a b") != 0 ||
        write_wc_file("/tmp/wc_utf8.txt", "caf\xC3\xA9\n") != 0 ||
        write_wc_file("/tmp/wc_u8m.txt", "caf\xC3\xA9 \xE4\xB8\xAD\n") != 0 ||
        write_wc_bin_file("/tmp/wc_nul.bin", "x\0y z\n", 6u) != 0) {
        goto cleanup;
    }
    char chunk[514];
    memset(chunk, 'a', 511u);
    chunk[511] = '\xC3';
    chunk[512] = '\xA9';
    chunk[513] = '\n';
    char bad_chunk[515];
    memset(bad_chunk, 'a', 511u);
    bad_chunk[511] = '\xE4';
    bad_chunk[512] = '\n';
    bad_chunk[513] = 'b';
    bad_chunk[514] = '\n';
    if (write_wc_bin_file("/tmp/wc_chunk.txt", chunk, sizeof(chunk)) != 0 ||
        write_wc_bin_file("/tmp/wc_badchunk.txt", bad_chunk,
                          sizeof(bad_chunk)) != 0 ||
        write_wc_bin_file("/tmp/wc_trunceof.txt", "\xC3", 1u) != 0) {
        goto cleanup;
    }

    /* 1. The default reports lines, words, and bytes on a file and stdin. */
    char *d1[] = {"wc", "/tmp/wc_a.txt", NULL};
    char *s0[] = {"wc", NULL};
    if (expect_run(d1, NULL, 0, "2 3 6 /tmp/wc_a.txt\n", "", &r,
                   "default file") != 0 ||
        expect_run(s0, "x y\n", 0, "1 2 4\n", "", &r, "default stdin") != 0) {
        goto cleanup;
    }

    /* 2. Each single option prints only its own field. */
    char *ol[] = {"wc", "-l", "/tmp/wc_a.txt", NULL};
    char *ow[] = {"wc", "-w", "/tmp/wc_a.txt", NULL};
    char *oc[] = {"wc", "-c", "/tmp/wc_a.txt", NULL};
    char *om[] = {"wc", "-m", "/tmp/wc_a.txt", NULL};
    if (expect_run(ol, NULL, 0, "2 /tmp/wc_a.txt\n", "", &r, "-l") != 0 ||
        expect_run(ow, NULL, 0, "3 /tmp/wc_a.txt\n", "", &r, "-w") != 0 ||
        expect_run(oc, NULL, 0, "6 /tmp/wc_a.txt\n", "", &r, "-c") != 0 ||
        expect_run(om, NULL, 0, "6 /tmp/wc_a.txt\n", "", &r, "-m") != 0) {
        goto cleanup;
    }

    /* 3. Combined -lw, -lc, and -wm options keep the POSIX field order. */
    char *lw[] = {"wc", "-lw", "/tmp/wc_a.txt", NULL};
    char *lc[] = {"wc", "-lc", "/tmp/wc_a.txt", NULL};
    char *wm[] = {"wc", "-wm", "/tmp/wc_a.txt", NULL};
    if (expect_run(lw, NULL, 0, "2 3 /tmp/wc_a.txt\n", "", &r, "-lw") != 0 ||
        expect_run(lc, NULL, 0, "2 6 /tmp/wc_a.txt\n", "", &r, "-lc") != 0 ||
        expect_run(wm, NULL, 0, "3 6 /tmp/wc_a.txt\n", "", &r, "-wm") != 0) {
        goto cleanup;
    }

    /* 4. An empty file and a final line without a newline count correctly. */
    char *e1[] = {"wc", "/tmp/wc_empty.txt", NULL};
    char *n1[] = {"wc", "/tmp/wc_nonl.txt", NULL};
    if (expect_run(e1, NULL, 0, "0 0 0 /tmp/wc_empty.txt\n", "", &r,
                   "empty file") != 0 ||
        expect_run(n1, NULL, 0, "0 2 3 /tmp/wc_nonl.txt\n", "", &r,
                   "final line without newline") != 0) {
        goto cleanup;
    }

    /* 5. Spaces, tabs, newlines, carriage returns, and vertical and form
     * feeds all delimit words. */
    char *w1[] = {"wc", "/tmp/wc_ws.txt", NULL};
    if (expect_run(w1, NULL, 0, "2 4 12 /tmp/wc_ws.txt\n", "", &r,
                   "whitespace types") != 0) {
        goto cleanup;
    }

    /* 6. A binary file with an embedded NUL counts bytes and characters. */
    char *b0[] = {"wc", "/tmp/wc_nul.bin", NULL};
    char *bc[] = {"wc", "-c", "/tmp/wc_nul.bin", NULL};
    char *bm[] = {"wc", "-m", "/tmp/wc_nul.bin", NULL};
    if (expect_run(b0, NULL, 0, "1 2 6 /tmp/wc_nul.bin\n", "", &r,
                   "NUL default") != 0 ||
        expect_run(bc, NULL, 0, "6 /tmp/wc_nul.bin\n", "", &r, "NUL -c") != 0 ||
        expect_run(bm, NULL, 0, "6 /tmp/wc_nul.bin\n", "", &r, "NUL -m") != 0) {
        goto cleanup;
    }

    /* 7. UTF-8 characters count as one character each with -m. */
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    char *u1[] = {"wc", "-c", "/tmp/wc_utf8.txt", NULL};
    char *u2[] = {"wc", "-m", "/tmp/wc_utf8.txt", NULL};
    char *u3[] = {"wc", "-w", "/tmp/wc_utf8.txt", NULL};
    char *u4[] = {"wc", "-l", "/tmp/wc_utf8.txt", NULL};
    char *s1[] = {"wc", "-m", NULL};
    char *u5[] = {"wc", "/tmp/wc_u8m.txt", NULL};
    char *u6[] = {"wc", "-m", "/tmp/wc_u8m.txt", NULL};
    int utf8_ok = 1;
    utf8_ok &= expect_run(u1, NULL, 0, "6 /tmp/wc_utf8.txt\n", "", &r,
                          "UTF-8 -c") == 0;
    utf8_ok &= expect_run(u2, NULL, 0, "5 /tmp/wc_utf8.txt\n", "", &r,
                          "UTF-8 -m") == 0;
    utf8_ok &= expect_run(u3, NULL, 0, "1 /tmp/wc_utf8.txt\n", "", &r,
                          "UTF-8 -w") == 0;
    utf8_ok &= expect_run(u4, NULL, 0, "1 /tmp/wc_utf8.txt\n", "", &r,
                          "UTF-8 -l") == 0;
    utf8_ok &= expect_run(s1, "caf\xC3\xA9\n", 0, "5\n", "", &r,
                          "UTF-8 -m stdin") == 0;
    utf8_ok &= expect_run(u5, NULL, 0, "1 2 10 /tmp/wc_u8m.txt\n", "", &r,
                          "UTF-8 multi-word") == 0;
    utf8_ok &= expect_run(u6, NULL, 0, "7 /tmp/wc_u8m.txt\n", "", &r,
                          "UTF-8 -m multi") == 0;
    (void)unsetenv("LC_ALL");
    if (!utf8_ok) {
        goto cleanup;
    }

    /* 8. Chunk-boundary valid, invalid, and EOF-truncated UTF-8 decode. */
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    char *k1[] = {"wc", "/tmp/wc_chunk.txt", NULL};
    char *k2[] = {"wc", "-m", "/tmp/wc_chunk.txt", NULL};
    char *k3[] = {"wc", "-lwm", "/tmp/wc_badchunk.txt", NULL};
    char *k4[] = {"wc", "-lwm", "/tmp/wc_trunceof.txt", NULL};
    int chunk_ok =
        (expect_run(k1, NULL, 0, "1 1 514 /tmp/wc_chunk.txt\n", "", &r,
                    "chunk default") == 0 &&
         expect_run(k2, NULL, 0, "513 /tmp/wc_chunk.txt\n", "", &r,
                    "chunk -m") == 0 &&
         expect_run(k3, NULL, 0, "2 2 515 /tmp/wc_badchunk.txt\n", "", &r,
                    "bad lead before newline across chunk") == 0 &&
         expect_run(k4, NULL, 0, "0 1 1 /tmp/wc_trunceof.txt\n", "", &r,
                    "truncated UTF-8 at EOF") == 0);
    (void)unsetenv("LC_ALL");
    if (!chunk_ok) {
        goto cleanup;
    }

    /* 9. The - operand selects stdin and prints '-' as the file name. */
    char *m1[] = {"wc", "-", NULL};
    char *m2[] = {"wc", "/tmp/wc_a.txt", "-", NULL};
    if (expect_run(m1, "a b\n", 0, "1 2 4 -\n", "", &r, "'-' operand") != 0 ||
        expect_run(m2, "q r\n", 0,
                   "2 3 6 /tmp/wc_a.txt\n1 2 4 -\n3 5 10 total\n", "", &r,
                   "'-' operand with file") != 0) {
        goto cleanup;
    }

    /* 10. Multiple files give a trailing total line. */
    char *f2[] = {"wc", "/tmp/wc_a.txt", "/tmp/wc_b.txt", NULL};
    if (expect_run(f2, NULL, 0,
                   "2 3 6 /tmp/wc_a.txt\n1 3 14 /tmp/wc_b.txt\n"
                   "3 6 20 total\n",
                   "", &r, "multiple files total") != 0) {
        goto cleanup;
    }

    /* 11. The -- option ends option processing for a leading hyphen. */
    if (mkdir("/tmp/wc_dd", 0755u) != 0 ||
        write_wc_file("/tmp/wc_dd/-h", "hy\n") != 0) {
        goto cleanup;
    }
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/wc_dd") != 0) {
        printf("[FAIL] wc double-dash chdir failed\n");
        goto cleanup;
    }
    in_dd = 1;
    char *dd[] = {"wc", "--", "-h", NULL};
    int dd_ok = (expect_run(dd, NULL, 0, "1 1 3 -h\n", "", &r,
                            "-- leading hyphen") == 0);
    (void)chdir(saved_cwd);
    in_dd = 0;
    if (!dd_ok) {
        goto cleanup;
    }

    /* 12. Unknown options and -c with -m give the usage and status 1. */
    char *x0[] = {"wc", "-z", "/tmp/wc_a.txt", NULL};
    char *x1[] = {"wc", "-c", "-m", "/tmp/wc_a.txt", NULL};
    if (expect_err(x0, NULL, 1, k_usage, &r, "bad option") != 0 ||
        expect_err(x1, NULL, 1, k_usage, &r, "-c -m together") != 0) {
        goto cleanup;
    }

    /* 13. A missing file gives status 1 and continues with the other files. */
    char *y0[] = {"wc", "/tmp/wc_missing.txt", NULL};
    char *y1[] = {"wc", "/tmp/wc_missing.txt", "/tmp/wc_a.txt", NULL};
    if (run_wc(y0, NULL, &r) != 0 || r.status != 1 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] wc missing file st=%d out='%s'\n", r.status, r.out);
        goto cleanup;
    }
    if (run_wc(y1, NULL, &r) != 0 || r.status != 1 || r.err[0] == '\0' ||
        strcmp(r.out, "2 3 6 /tmp/wc_a.txt\n2 3 6 total\n") != 0) {
        printf("[FAIL] wc missing-then-valid st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        goto cleanup;
    }

    /* 14. A directory operand gives no bogus count line. */
    char *y2[] = {"wc", "/tmp/wc_dd", NULL};
    if (run_wc(y2, NULL, &r) != 0 || r.status != 1 || r.err[0] == '\0' ||
        strstr(r.out, "0 0 0") != NULL) {
        printf("[FAIL] wc directory operand st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        goto cleanup;
    }

    printf("[OK] wc utility options, operands, and exit status "
           "verified\n");

    /* 15. The V1_chap08 variables keep the counting behavior. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok =
        (run_wc(d1, NULL, &r) == 0 && r.status == 0 &&
         strcmp(r.out, "2 3 6 /tmp/wc_a.txt\n") == 0 && r.err[0] == '\0');
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] wc locale env st=%d out='%s'\n", r.status, r.out);
        goto cleanup;
    }

    /* 16. A closed stdout gives status 1 on the write error. */
    pid_t wp = fork();
    if (wp < 0) {
        printf("[FAIL] wc write-error fork failed\n");
        goto cleanup;
    }
    if (wp == 0) {
        (void)close(STDOUT_FILENO);
        (void)execv("/bin/wc", d1);
        _exit(127);
    }
    int wst = 0;
    if (waitpid(wp, &wst, 0) != wp || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 1) {
        printf("[FAIL] wc closed-stdout status st=0x%x\n", wst);
        goto cleanup;
    }

    /* 17. An inherited SIG_IGN disposition does not change wc runs. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] wc test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    int sig_ok = (run_wc(d1, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "2 3 6 /tmp/wc_a.txt\n") == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] wc under inherited SIG_IGN st=%d out='%s'\n", r.status,
               r.out);
        goto cleanup;
    }

    printf("[OK] wc environment, streams, and signal defaults verified\n");
    rc = 0;

cleanup:
    (void)unlink("/tmp/wc_a.txt");
    (void)unlink("/tmp/wc_b.txt");
    (void)unlink("/tmp/wc_empty.txt");
    (void)unlink("/tmp/wc_ws.txt");
    (void)unlink("/tmp/wc_nonl.txt");
    (void)unlink("/tmp/wc_utf8.txt");
    (void)unlink("/tmp/wc_u8m.txt");
    (void)unlink("/tmp/wc_nul.bin");
    (void)unlink("/tmp/wc_chunk.txt");
    (void)unlink("/tmp/wc_badchunk.txt");
    (void)unlink("/tmp/wc_trunceof.txt");
    if (in_dd) {
        (void)chdir(saved_cwd);
    }
    (void)unlink("/tmp/wc_dd/-h");
    (void)rmdir("/tmp/wc_dd");
    return rc;
}
