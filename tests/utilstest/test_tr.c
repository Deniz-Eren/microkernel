/**
 * @file     test_tr.c
 * @brief    QEMU test for the POSIX.1-2024 XCU tr utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* need:: VER_LIBC_0062 */

/*
 * run_tr() runs /bin/tr with binary-safe pipe capture of stdin, stdout, and
 * stderr. It stores the child output bytes, the stderr text, and the exit
 * status. It gives -1 when a pipe, fork, or wait step fails.
 */
static int run_tr(char *const argv[], const char *input, size_t in_len,
                  uint8_t *out, size_t out_sz, size_t *out_len, char *err,
                  size_t err_sz, int *status) {
    int in_p[2] = {-1, -1};
    int out_p[2] = {-1, -1};
    int err_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0 ||
        pipe2(err_p, O_CLOEXEC) != 0) {
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        return -1;
    }
    if (pid == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        (void)close(err_p[0]);
        (void)close(err_p[1]);
        (void)execv("/bin/tr", argv);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)close(out_p[1]);
    (void)close(err_p[1]);
    size_t left = in_len;
    const char *ip = input;
    while (left > 0u) {
        ssize_t w = write(in_p[1], ip, left);
        if (w <= 0) {
            break;
        }
        ip += w;
        left -= (size_t)w;
    }
    (void)close(in_p[1]);
    size_t n = 0u;
    while (n + 1u < out_sz) {
        ssize_t got = read(out_p[0], out + n, out_sz - 1u - n);
        if (got <= 0) {
            break;
        }
        n += (size_t)got;
    }
    *out_len = n;
    out[n] = '\0';
    size_t e = 0u;
    while (e + 1u < err_sz) {
        ssize_t got = read(err_p[0], err + e, err_sz - 1u - e);
        if (got <= 0) {
            break;
        }
        e += (size_t)got;
    }
    err[e] = '\0';
    (void)close(out_p[0]);
    (void)close(err_p[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) {
        return -1;
    }
    *status = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    return 0;
}

/*
 * expect_tr() checks the exit status, the stdout bytes, and whether stderr
 * carries a diagnostic. A NULL want_out skips the stdout comparison.
 */
static int expect_tr(char *const argv[], const char *input, int want_st,
                     const char *want_out, int want_err, const char *what) {
    static uint8_t out[1024];
    static char err[512];
    size_t out_len = 0u;
    int st = -1;
    if (run_tr(argv, input, input != NULL ? strlen(input) : 0u, out,
               sizeof(out), &out_len, err, sizeof(err), &st) != 0 ||
        st != want_st ||
        (want_out != NULL && (out_len != strlen(want_out) ||
                              memcmp(out, want_out, out_len) != 0)) ||
        ((want_err != 0) != (err[0] != '\0'))) {
        printf("[FAIL] tr %s st=%d out='%s' err='%s'\n", what, st,
               (const char *)out, err);
        return -1;
    }
    return 0;
}

/*
 * expect_bytes() checks binary stdout with exact length and byte content.
 */
static int expect_bytes(char *const argv[], const char *input, size_t in_len,
                        const uint8_t *want, size_t want_len,
                        const char *what) {
    static uint8_t out[1024];
    static char err[512];
    size_t out_len = 0u;
    int st = -1;
    if (run_tr(argv, input, in_len, out, sizeof(out), &out_len, err,
               sizeof(err), &st) != 0 ||
        st != 0 || out_len != want_len || memcmp(out, want, want_len) != 0 ||
        err[0] != '\0') {
        printf("[FAIL] tr %s st=%d len=%zu err='%s'\n", what, st, out_len, err);
        return -1;
    }
    return 0;
}

static int test_tr_translate_escapes_classes(void) {
    /* 1. Basic translation, extension, duplicates, dashes, and --. */
    char *b1[] = {"tr", "a-z", "A-Z", NULL};
    char *b2[] = {"tr", "a-c", "X", NULL};
    char *b3[] = {"tr", "aba", "123", NULL};
    char *b4[] = {"tr", "--", "-a", "A", NULL};
    char *b5[] = {"tr", "a-", "X", NULL};
    if (expect_tr(b1, "abc xyz", 0, "ABC XYZ", 0, "a-z to A-Z") != 0 ||
        expect_tr(b2, "abc", 0, "XXX", 0, "short string2") != 0 ||
        expect_tr(b3, "aba", 0, "323", 0, "duplicate last wins") != 0 ||
        expect_tr(b4, "a-a", 0, "AAA", 0, "-- with -a") != 0 ||
        expect_tr(b5, "a-", 0, "XX", 0, "trailing dash") != 0) {
        return -1;
    }

    /* 2. Backslash escapes and octal ranges. */
    char *e1[] = {"tr", "a", "\\101", NULL};
    char *e2[] = {"tr", "a", "\\n", NULL};
    char *e3[] = {"tr", "a", "\\t", NULL};
    char *e4[] = {"tr", "a", "\\r", NULL};
    char *e5[] = {"tr", "a", "\\a", NULL};
    char *e6[] = {"tr", "a", "\\b", NULL};
    char *e7[] = {"tr", "a", "\\f", NULL};
    char *e8[] = {"tr", "a", "\\v", NULL};
    char *e9[] = {"tr", "a", "\\\\", NULL};
    char *e10[] = {"tr", "\\101-\\103", "x", NULL};
    if (expect_tr(e1, "a", 0, "A", 0, "\\101") != 0 ||
        expect_tr(e2, "a", 0, "\n", 0, "\\n") != 0 ||
        expect_tr(e3, "a", 0, "\t", 0, "\\t") != 0 ||
        expect_tr(e4, "a", 0, "\r", 0, "\\r") != 0 ||
        expect_tr(e5, "a", 0, "\a", 0, "\\a") != 0 ||
        expect_tr(e6, "a", 0, "\b", 0, "\\b") != 0 ||
        expect_tr(e7, "a", 0, "\f", 0, "\\f") != 0 ||
        expect_tr(e8, "a", 0, "\v", 0, "\\v") != 0 ||
        expect_tr(e9, "a", 0, "\\", 0, "backslash") != 0 ||
        expect_tr(e10, "ABC", 0, "xxx", 0, "octal range") != 0) {
        return -1;
    }

    /* 3. Character classes and one equivalence class. */
    char *c1[] = {"tr", "[:lower:]", "[:upper:]", NULL};
    char *c2[] = {"tr", "[:digit:]", "#", NULL};
    char *c3[] = {"tr", "[:space:]", "_", NULL};
    char *c4[] = {"tr", "[:blank:]", ".", NULL};
    char *c5[] = {"tr", "[:punct:]", ".", NULL};
    char *c6[] = {"tr", "[:xdigit:]", "x", NULL};
    char *c7[] = {"tr", "[:alnum:]", "x", NULL};
    char *c8[] = {"tr", "[:alpha:]", "x", NULL};
    char *c9[] = {"tr", "[:cntrl:]", ".", NULL};
    char *c10[] = {"tr", "[:graph:]", "x", NULL};
    char *c11[] = {"tr", "[:print:]", "x", NULL};
    char *c12[] = {"tr", "[=a=]", "X", NULL};
    char *c13[] = {"tr", "[:lower:][:upper:]", "a-z[:lower:]", NULL};
    if (expect_tr(c1, "abc123", 0, "ABC123", 0, "lower to upper") != 0 ||
        expect_tr(c2, "a1b2", 0, "a#b#", 0, "digit") != 0 ||
        expect_tr(c3, " a\tb\n", 0, "_a_b_", 0, "space") != 0 ||
        expect_tr(c4, "a\tb", 0, "a.b", 0, "blank") != 0 ||
        expect_tr(c5, "a,b!", 0, "a.b.", 0, "punct") != 0 ||
        expect_tr(c6, "aZf0G", 0, "xZxxG", 0, "xdigit") != 0 ||
        expect_tr(c7, "a1-", 0, "xx-", 0, "alnum") != 0 ||
        expect_tr(c8, "a1-", 0, "x1-", 0, "alpha") != 0 ||
        expect_tr(c9, "a\n\tb", 0, "a..b", 0, "cntrl") != 0 ||
        expect_tr(c10, "a \n", 0, "x \n", 0, "graph") != 0 ||
        expect_tr(c11, "a\n ", 0, "x\nx", 0, "print") != 0 ||
        expect_tr(c12, "ab", 0, "Xb", 0, "equivalence") != 0 ||
        expect_tr(c13, "aB", 0, "ab", 0, "aligned second class") != 0) {
        return -1;
    }

    printf("[OK] tr translation, escapes, and classes verified\n");
    return 0;
}

static int test_tr_repeats_delete_squeeze(void) {
    /* 4. Repeat notations belong to string2 only. */
    char *r1[] = {"tr", "a-c", "[x*1]y", NULL};
    char *r2[] = {"tr", "a-k", "[x*010]q", NULL};
    char *r3[] = {"tr", "a-c", "[\\n*2]y", NULL};
    char *r4[] = {"tr", "a-e", "[x*]z", NULL};
    char *r5[] = {"tr", "a-e", "[x*0]z", NULL};
    char *r5b[] = {"tr", "a-e", "[x*00]z", NULL};
    char *r6[] = {"tr", "[a*3]", "x", NULL};
    if (expect_tr(r1, "abc", 0, "xyy", 0, "[x*1] repeat") != 0 ||
        expect_tr(r2, "abcdefghijk", 0, "xxxxxxxxqqq", 0, "octal [x*010]") !=
            0 ||
        expect_tr(r3, "abc", 0, "\n\ny", 0, "escaped [\\n*2]") != 0 ||
        expect_tr(r4, "abcde", 0, "xxxxz", 0, "[x*] with suffix") != 0 ||
        expect_tr(r5, "abcde", 0, "xxxxz", 0, "[x*0] with suffix") != 0 ||
        expect_tr(r5b, "abcde", 0, "xxxxz", 0, "[x*00] octal zero filler") !=
            0 ||
        expect_tr(r6, "*3", 0, "xx", 0, "string1 repeat literal") != 0) {
        return -1;
    }

    /* 5. -d, -s single, -s two-operand, and -ds modes. */
    char *d1[] = {"tr", "-d", "a", NULL};
    char *s1[] = {"tr", "-s", " ", NULL};
    char *s2[] = {"tr", "-s", "ab", "xx", NULL};
    char *ds1[] = {"tr", "-ds", "1", "a", NULL};
    char *ds2[] = {"tr", "-ds", "x", "[:digit:]", NULL};
    if (expect_tr(d1, "banana", 0, "bnn", 0, "-d delete") != 0 ||
        expect_tr(s1, "a   b  c", 0, "a b c", 0, "-s squeeze string1") != 0 ||
        expect_tr(s2, "aabb", 0, "x", 0, "-s two-operand") != 0 ||
        expect_tr(ds1, "a1a", 0, "a", 0, "-ds delete then squeeze") != 0 ||
        expect_tr(ds2, "11x2", 0, "12", 0, "-ds digit squeeze set") != 0) {
        return -1;
    }

    printf("[OK] tr repeats, delete, and squeeze modes verified\n");
    return 0;
}

static int test_tr_closed_stdout(void) {
    int in_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0) {
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        printf("[FAIL] tr closed-stdout pipe2 failed\n");
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        printf("[FAIL] tr closed-stdout fork failed\n");
        return -1;
    }
    if (pid == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(STDOUT_FILENO);
        char *const argv[] = {"tr", "a", "A", NULL};
        (void)execv("/bin/tr", argv);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)write(in_p[1], "abc", 3u);
    (void)close(in_p[1]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 1) {
        printf("[FAIL] tr closed-stdout status st=0x%x\n", st);
        return -1;
    }
    return 0;
}

static int test_tr_complement_errors(void) {
    /* 6. -c and -C complements with delete, squeeze, and translate. */
    char *k1[] = {"tr", "-cd", "a-z", NULL};
    char *k2[] = {"tr", "-Cd", "a-z", NULL};
    char *k3[] = {"tr", "-c", "a-z", "A-Z", NULL};
    char *k4[] = {"tr", "-s", "-c", "a", " ", NULL};
    if (expect_tr(k1, "a1B!", 0, "a", 0, "-cd keep set") != 0 ||
        expect_tr(k2, "a1B!", 0, "a", 0, "-Cd keep set") != 0 ||
        expect_tr(k3, "a1b", 0, "aZb", 0, "-c translate") != 0 ||
        expect_tr(k4, "aa 11", 0, "aa ", 0, "-s -c squeeze") != 0) {
        return -1;
    }

    /* 7. Binary input, NUL escapes, and the complemented [x*] sizing. */
    const char n1_in[] = {'a', '\0', 'b'};
    const uint8_t n1_out[] = {'\0', '\0', 'b'};
    char *n1[] = {"tr", "a", "\\0", NULL};
    const char n2_in[] = {'a', '\0', 'b', '\0'};
    const uint8_t n2_out[] = {'a', 'b'};
    char *n2[] = {"tr", "-d", "\\0", NULL};
    const char k5_in[] = {'1', (char)0xFF};
    const uint8_t k5_out[] = {'x', 'Y'};
    char *k5[] = {"tr", "-c", "a-z", "[x*]Y", NULL};
    if (expect_bytes(n1, n1_in, sizeof(n1_in), n1_out, sizeof(n1_out),
                     "NUL translate") != 0 ||
        expect_bytes(n2, n2_in, sizeof(n2_in), n2_out, sizeof(n2_out),
                     "NUL delete") != 0 ||
        expect_bytes(k5, k5_in, sizeof(k5_in), k5_out, sizeof(k5_out),
                     "complement [x*] sizing") != 0) {
        return -1;
    }

    /* 8. Option, operand, set, repeat, and stdout errors exit 1. */
    char *x1[] = {"tr", "-Z", "a", "b", NULL};
    char *x2[] = {"tr", NULL};
    char *x3[] = {"tr", "a", NULL};
    char *x4[] = {"tr", "a", "b", "c", NULL};
    char *x5[] = {"tr", "-d", "a", "b", NULL};
    char *x6[] = {"tr", "z-a", "x", NULL};
    char *x7[] = {"tr", "[:bogus:]", "x", NULL};
    char *x8[] = {"tr", "0-9", "[:digit:]", NULL};
    char *x9[] = {"tr", "[:upper:]", "[:upper:]", NULL};
    char *x10[] = {"tr", "[:lower:]", "[:upper:][:lower:]", NULL};
    char *x11[] = {"tr", "a", "[a*3x]", NULL};
    char *x12[] = {"tr", "a", "[a*][b*]", NULL};
    char *x13[] = {"tr", "a", "", NULL};
    char *x14[] = {"tr", "a", "\\400", NULL};
    char *x15[] = {"tr", "a", "[x*268435457]", NULL};
    char *x16[] = {"tr", "-ds", "a", NULL};
    char *x17[] = {"tr", "x[:lower:]", "[:upper:]", NULL};
    char *x18[] = {"tr", "-c", "[:lower:]", "[:upper:]", NULL};
    char *const *bad[] = {x1,  x2,  x3,  x4,  x5,  x6,  x7,  x8,  x9,
                          x10, x11, x12, x13, x14, x15, x16, x17, x18};
    static const char *bad_what[] = {"bad option",
                                     "no operands",
                                     "one operand",
                                     "three operands",
                                     "-d two operands",
                                     "descending range",
                                     "unknown class",
                                     "class in string2",
                                     "same case classes",
                                     "missing case pair",
                                     "bad repeat count",
                                     "duplicate filler",
                                     "empty string2",
                                     "octal out of range",
                                     "repeat count overflow",
                                     "-ds one operand",
                                     "misaligned case class offset",
                                     "-c with case class in string2"};
    for (size_t i = 0u; i < sizeof(bad) / sizeof(bad[0]); i++) {
        if (expect_tr((char *const *)bad[i], NULL, 1, "", 1, bad_what[i]) !=
            0) {
            return -1;
        }
    }
    if (test_tr_closed_stdout() != 0) {
        return -1;
    }

    printf("[OK] tr complement and error paths verified\n");
    return 0;
}

static int test_tr_signals_and_env(void) {
    /* 9. Default SIGTERM and SIGINT dispositions terminate tr. */
    static const int sigs[2] = {SIGTERM, SIGINT};
    for (int i = 0; i < 2; i++) {
        int sig = sigs[i];
        int in_p[2] = {-1, -1};
        int out_p[2] = {-1, -1};
        if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            (void)close(out_p[0]);
            (void)close(out_p[1]);
            printf("[FAIL] tr signal pipe2 failed\n");
            return -1;
        }
        pid_t pid = fork();
        if (pid < 0) {
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            (void)close(out_p[0]);
            (void)close(out_p[1]);
            printf("[FAIL] tr signal fork failed\n");
            return -1;
        }
        if (pid == 0) {
            (void)dup2(in_p[0], STDIN_FILENO);
            (void)dup2(out_p[1], STDOUT_FILENO);
            (void)close(in_p[0]);
            (void)close(in_p[1]);
            (void)close(out_p[0]);
            (void)close(out_p[1]);
            char *const argv[] = {"tr", "a-z", "A-Z", NULL};
            (void)execv("/bin/tr", argv);
            _exit(127);
        }
        (void)close(in_p[0]);
        (void)close(out_p[1]);
        struct timespec ts = {0, 50 * 1000 * 1000};
        (void)nanosleep(&ts, NULL);
        (void)kill(pid, sig);
        int st = 0;
        (void)waitpid(pid, &st, 0);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        if (!WIFSIGNALED(st) || WTERMSIG(st) != sig) {
            printf("[FAIL] tr signal sig=%d st=0x%x\n", sig, st);
            return -1;
        }
    }

    /* 10. The V1_chap08 locale variables run without an error. */
    char *v1[] = {"tr", "a-z", "A-Z", NULL};
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LANG", "C", 1);
    (void)setenv("LC_CTYPE", "C", 1);
    (void)setenv("LC_COLLATE", "C", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    int env_ok = expect_tr(v1, "ab", 0, "AB", 0, "LC_ALL=C");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LANG");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_COLLATE");
    (void)unsetenv("LC_MESSAGES");
    if (env_ok != 0) {
        return -1;
    }

    printf("[OK] tr environment, streams, and signal defaults verified\n");
    return 0;
}

int test_tr_utility(void) {
    if (test_tr_translate_escapes_classes() != 0) {
        return -1;
    }
    if (test_tr_repeats_delete_squeeze() != 0) {
        return -1;
    }
    if (test_tr_complement_errors() != 0) {
        return -1;
    }
    if (test_tr_signals_and_env() != 0) {
        return -1;
    }
    return 0;
}
