/**
 * @file     test_split.c
 * @brief    QEMU test for the POSIX.1-2024 XCU split utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

/* need:: VER_LIBC_0060 */

static const char *k_usage = "split: usage: split [-a suffix_length] "
                             "[-l line_count | -b n[k|m]] [file [name]]\n";
static const char *k_work = "/tmp/split_work";

static int run_split(char *const argv[], const char *input,
                     struct util_run *res) {
    return util_run_capture("/bin/split", argv, input, res);
}

/* write_split_bin_file() writes embedded NUL bytes that strlen() cannot. */
static int write_split_bin_file(const char *path, const char *data,
                                size_t len) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644u);
    if (fd < 0) {
        printf("[FAIL] split create %s failed\n", path);
        return -1;
    }
    ssize_t w = write(fd, data, len);
    (void)close(fd);
    if (w != (ssize_t)len) {
        printf("[FAIL] split write %s failed\n", path);
        return -1;
    }
    return 0;
}

static int write_split_file(const char *path, const char *text) {
    if (util_write_text_file(path, text) != 0) {
        printf("[FAIL] split test file write %s failed\n", path);
        return -1;
    }
    return 0;
}

/* read_split_file() reads at most cap bytes and stores the file length. */
static int read_split_file(const char *path, char *buf, size_t cap,
                           size_t *len) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    ssize_t n = read(fd, buf, cap);
    (void)close(fd);
    if (n < 0) {
        return -1;
    }
    *len = (size_t)n;
    return 0;
}

static int file_exists(const char *path) {
    return access(path, F_OK) == 0;
}

/*
 * sweep_split_work() removes files in the work directory. With keep_inputs set,
 * it keeps the in_* input files between checks so each check starts from a
 * clean directory. With keep_inputs clear, it removes every file.
 */
static int sweep_split_work(int keep_inputs) {
    DIR *d = opendir(k_work);
    if (!d) {
        printf("[FAIL] split work dir sweep failed\n");
        return -1;
    }
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (de->d_name[0] == '.') {
            continue;
        }
        if (keep_inputs != 0 && strncmp(de->d_name, "in_", 3) == 0) {
            continue;
        }
        (void)unlink(de->d_name);
    }
    (void)closedir(d);
    return 0;
}

static int expect_ok(char *const argv[], const char *input,
                     struct util_run *res, const char *what) {
    if (run_split(argv, input, res) != 0 || res->status != 0 ||
        res->out[0] != '\0' || res->err[0] != '\0') {
        printf("[FAIL] split %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

/* expect_chunk() checks one output file against expected bytes and length. */
static int expect_chunk(const char *path, const char *want, size_t want_len) {
    char buf[4096];
    size_t len = 0;
    if (read_split_file(path, buf, sizeof(buf), &len) != 0 || len != want_len ||
        memcmp(buf, want, want_len) != 0) {
        printf("[FAIL] split chunk %s len=%zu want %zu\n", path, len, want_len);
        return -1;
    }
    return 0;
}

/* expect_absent() checks that a split run did not create a file. */
static int expect_absent(const char *path) {
    if (file_exists(path)) {
        printf("[FAIL] split unexpected file %s exists\n", path);
        return -1;
    }
    return 0;
}

static int expect_err_usage(char *const argv[], struct util_run *res,
                            const char *what) {
    if (run_split(argv, NULL, res) != 0 || res->status != 1 ||
        res->out[0] != '\0' || strcmp(res->err, k_usage) != 0) {
        printf("[FAIL] split %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

static int expect_err_diag(char *const argv[], const char *input,
                           struct util_run *res, const char *what) {
    if (run_split(argv, input, res) != 0 || res->status != 1 ||
        res->out[0] != '\0' || res->err[0] == '\0') {
        printf("[FAIL] split %s st=%d out='%s' err='%s'\n", what, res->status,
               res->out, res->err);
        return -1;
    }
    return 0;
}

int test_split_utility(void) {
    struct util_run r = {0};
    int rc = -1;
    char saved_cwd[256] = {0};
    int in_work = 0;
    int in_dd = 0;
    char bin27[27];
    char bin2k[2048];
    memset(bin27, 'q', sizeof(bin27));
    memset(bin2k, 'k', sizeof(bin2k));

    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        mkdir(k_work, 0755u) != 0 || chdir(k_work) != 0) {
        printf("[FAIL] split work dir setup failed\n");
        goto cleanup;
    }
    in_work = 1;
    if (write_split_file("in_a.txt", "a\nb\nc\n") != 0 ||
        write_split_file("in_5.txt", "1\n2\n3\n4\n5") != 0 ||
        write_split_file("in_abc.txt", "abcde") != 0 ||
        write_split_file("in_6.txt", "abcdef") != 0 ||
        write_split_file("in_empty.txt", "") != 0 ||
        write_split_bin_file("in_bin4.bin", "\0\1\2\3", 4u) != 0 ||
        write_split_bin_file("in_27.bin", bin27, sizeof(bin27)) != 0 ||
        write_split_bin_file("in_2k.bin", bin2k, sizeof(bin2k)) != 0) {
        goto cleanup;
    }

    /* 1. The default -l 1000 keeps a short input in one xaa file. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *d1[] = {"split", "in_a.txt", NULL};
    if (expect_ok(d1, NULL, &r, "default -l") != 0 ||
        expect_chunk("xaa", "a\nb\nc\n", 6u) != 0 ||
        expect_absent("xab") != 0) {
        goto cleanup;
    }

    /* 2. -l 2 splits across chunks and keeps a trailing partial line. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *l2[] = {"split", "-l", "2", "in_5.txt", "l2", NULL};
    if (expect_ok(l2, NULL, &r, "-l 2") != 0 ||
        expect_chunk("l2aa", "1\n2\n", 4u) != 0 ||
        expect_chunk("l2ab", "3\n4\n", 4u) != 0 ||
        expect_chunk("l2ac", "5", 1u) != 0 || expect_absent("l2ad") != 0) {
        goto cleanup;
    }

    /* 3. -b splits exact byte counts and supports the k multiplier. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *b2[] = {"split", "-b", "2", "in_abc.txt", "b2", NULL};
    char *b3[] = {"split", "-b", "3", "in_6.txt", "b3", NULL};
    char *k1[] = {"split", "-b", "1k", "in_2k.bin", "k1", NULL};
    if (expect_ok(b2, NULL, &r, "-b 2") != 0 ||
        expect_chunk("b2aa", "ab", 2u) != 0 ||
        expect_chunk("b2ab", "cd", 2u) != 0 ||
        expect_chunk("b2ac", "e", 1u) != 0 || expect_absent("b2ad") != 0 ||
        expect_ok(b3, NULL, &r, "-b 3 exact") != 0 ||
        expect_chunk("b3aa", "abc", 3u) != 0 ||
        expect_chunk("b3ab", "def", 3u) != 0 || expect_absent("b3ac") != 0 ||
        expect_ok(k1, NULL, &r, "-b 1k") != 0) {
        goto cleanup;
    }
    char kb[1024];
    size_t klen = 0;
    if (read_split_file("k1aa", kb, sizeof(kb), &klen) != 0 || klen != 1024u ||
        expect_absent("k1ac") != 0 ||
        expect_chunk("k1ab", bin2k + 1024, 1024u) != 0) {
        printf("[FAIL] split -b 1k chunk sizes len=%zu\n", klen);
        goto cleanup;
    }
    for (size_t i = 0; i < 1024u; i++) {
        if (kb[i] != 'k') {
            printf("[FAIL] split -b 1k chunk content\n");
            goto cleanup;
        }
    }

    /* 4. -b copies binary bytes with embedded NUL bytes intact. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *bn[] = {"split", "-b", "1", "in_bin4.bin", "n1", NULL};
    if (expect_ok(bn, NULL, &r, "-b 1 NUL") != 0 ||
        expect_chunk("n1aa", "\0", 1u) != 0 ||
        expect_chunk("n1ab", "\1", 1u) != 0 ||
        expect_chunk("n1ac", "\2", 1u) != 0 ||
        expect_chunk("n1ad", "\3", 1u) != 0 || expect_absent("n1ae") != 0) {
        goto cleanup;
    }

    /* 5. -a 1, -a 3, -a 17, -b 1m, and NAME_MAX prefix check work. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *w1[] = {"split", "-a", "1", "-l", "1", "in_a.txt", "w1", NULL};
    char *w3[] = {"split", "-a", "3", "-l", "1", "in_a.txt", "w3", NULL};
    char *w17[] = {"split", "-a", "17", "-l", "1", "in_a.txt", "p", NULL};
    char *m1[] = {"split", "-b", "1m", "in_2k.bin", "mb", NULL};
    char *nm[] = {"split", "-a", "255", "in_a.txt", "xx", NULL};
    if (expect_ok(w1, NULL, &r, "-a 1") != 0 ||
        expect_chunk("w1a", "a\n", 2u) != 0 ||
        expect_chunk("w1b", "b\n", 2u) != 0 ||
        expect_chunk("w1c", "c\n", 2u) != 0 || expect_absent("w1d") != 0 ||
        expect_ok(w3, NULL, &r, "-a 3") != 0 ||
        expect_chunk("w3aaa", "a\n", 2u) != 0 ||
        expect_chunk("w3aab", "b\n", 2u) != 0 ||
        expect_chunk("w3aac", "c\n", 2u) != 0 || expect_absent("w3aad") != 0 ||
        expect_ok(w17, NULL, &r, "-a 17") != 0 ||
        expect_chunk("paaaaaaaaaaaaaaaaa", "a\n", 2u) != 0 ||
        expect_ok(m1, NULL, &r, "-b 1m") != 0 ||
        expect_chunk("mbaa", bin2k, 2048u) != 0 || expect_absent("mbab") != 0 ||
        expect_err_diag(nm, NULL, &r, "NAME_MAX prefix overflow") != 0) {
        goto cleanup;
    }

    /* 6. Suffix exhaustion gives status 1 and keeps the valid files. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *e1[] = {"split", "-a", "1", "-b", "1", "in_27.bin", "e1", NULL};
    if (expect_err_diag(e1, NULL, &r, "suffix exhaustion") != 0 ||
        expect_chunk("e1a", "q", 1u) != 0 ||
        expect_chunk("e1z", "q", 1u) != 0) {
        goto cleanup;
    }

    /* 7. An empty input creates no output file and exits 0. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *m0[] = {"split", "in_empty.txt", "em", NULL};
    if (expect_ok(m0, NULL, &r, "empty input") != 0 ||
        expect_absent("emaa") != 0) {
        goto cleanup;
    }

    /* 8. No operand and the '-' operand both read stdin. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *s0[] = {"split", NULL};
    char *s1[] = {"split", "-", "sz", NULL};
    if (expect_ok(s0, "one\ntwo\n", &r, "stdin default") != 0 ||
        expect_chunk("xaa", "one\ntwo\n", 8u) != 0 ||
        expect_ok(s1, "z\n", &r, "'-' operand") != 0 ||
        expect_chunk("szaa", "z\n", 2u) != 0) {
        goto cleanup;
    }

    /* 9. The -- option ends option processing for a leading hyphen. */
    if (sweep_split_work(1) != 0 || mkdir("/tmp/split_dd", 0755u) != 0 ||
        write_split_file("/tmp/split_dd/-h", "hy\n") != 0 ||
        chdir("/tmp/split_dd") != 0) {
        printf("[FAIL] split double-dash setup failed\n");
        goto cleanup;
    }
    in_dd = 1;
    char *dd[] = {"split", "--", "-h", NULL};
    int dd_ok =
        (expect_ok(dd, NULL, &r, "-- leading hyphen") == 0 &&
         expect_chunk("xaa", "hy\n", 3u) == 0 && expect_absent("xab") == 0);
    (void)chdir(k_work);
    in_dd = 0;
    if (!dd_ok) {
        goto cleanup;
    }

    /* 10. Unknown options, -l with -b, and over two operands give usage. */
    char *x0[] = {"split", "-z", "in_a.txt", NULL};
    char *x1[] = {"split", "-l", "2", "-b", "1k", "in_a.txt", NULL};
    char *x2[] = {"split", "in_a.txt", "o1", "o2", NULL};
    if (expect_err_usage(x0, &r, "bad option") != 0 ||
        expect_err_usage(x1, &r, "-l -b together") != 0 ||
        expect_err_usage(x2, &r, "three operands") != 0) {
        goto cleanup;
    }

    /* 11. Invalid -a, -l, and -b option-arguments give the usage. */
    static const char *const bad_a[] = {
        "0", "-1", "2x", "", "99999999999999999999", NULL};
    static const char *const bad_l[] = {"0", "-1", "5x", "", NULL};
    static const char *const bad_b[] = {"0",
                                        "-1",
                                        "10z",
                                        "",
                                        "1k2",
                                        "99999999999999999999",
                                        "9223372036854775808k",
                                        NULL};
    for (int i = 0; bad_a[i] != NULL; i++) {
        char *av[] = {"split", "-a", (char *)bad_a[i], "in_a.txt", NULL};
        if (expect_err_usage(av, &r, "bad -a") != 0) {
            goto cleanup;
        }
    }
    for (int i = 0; bad_l[i] != NULL; i++) {
        char *av[] = {"split", "-l", (char *)bad_l[i], "in_a.txt", NULL};
        if (expect_err_usage(av, &r, "bad -l") != 0) {
            goto cleanup;
        }
    }
    for (int i = 0; bad_b[i] != NULL; i++) {
        char *av[] = {"split", "-b", (char *)bad_b[i], "in_a.txt", NULL};
        if (expect_err_usage(av, &r, "bad -b") != 0) {
            goto cleanup;
        }
    }

    /* 12. A missing file, a directory, and a bad prefix give diagnostics. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    char *y0[] = {"split", "/tmp/split_work/missing.txt", NULL};
    char *y1[] = {"split", "/tmp/split_work", NULL};
    char *y2[] = {"split", "in_a.txt", "in_a.txt/x", NULL};
    if (expect_err_diag(y0, NULL, &r, "missing file") != 0 ||
        expect_err_diag(y1, NULL, &r, "directory input") != 0 ||
        expect_absent("xaa") != 0 ||
        expect_err_diag(y2, NULL, &r, "unwritable prefix") != 0) {
        goto cleanup;
    }

    printf("[OK] split utility options, operands, and exit status "
           "verified\n");

    /* 13. The V1_chap08 variables keep the splitting behavior. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    char *ev[] = {"split", "-l", "1", "in_a.txt", "ev", NULL};
    int env_ok = (expect_ok(ev, NULL, &r, "locale env") == 0 &&
                  expect_chunk("evaa", "a\n", 2u) == 0);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        printf("[FAIL] split locale env st=%d err='%s'\n", r.status, r.err);
        goto cleanup;
    }

    /* 14. An inherited SIG_IGN disposition does not change split runs. */
    if (sweep_split_work(1) != 0) {
        goto cleanup;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] split test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    char *sg[] = {"split", "in_a.txt", "sg", NULL};
    int sig_ok = (expect_ok(sg, NULL, &r, "inherited SIG_IGN") == 0 &&
                  expect_chunk("sgaa", "a\nb\nc\n", 6u) == 0);
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        printf("[FAIL] split under inherited SIG_IGN st=%d err='%s'\n",
               r.status, r.err);
        goto cleanup;
    }

    printf("[OK] split environment, streams, and signal defaults verified\n");
    rc = 0;

cleanup:
    if (in_dd) {
        (void)chdir(saved_cwd);
    }
    (void)unlink("/tmp/split_dd/-h");
    (void)rmdir("/tmp/split_dd");
    if (in_work) {
        (void)chdir(k_work);
        (void)sweep_split_work(0);
        (void)chdir(saved_cwd);
        (void)rmdir(k_work);
    }
    return rc;
}
