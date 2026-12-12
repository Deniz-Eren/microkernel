/**
 * @file     test_mkdir.c
 * @brief    QEMU test for the POSIX.1-2024 XCU mkdir utility
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_utils.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* need:: VER_LIBC_0071 */

#define MK_USAGE "mkdir: usage: mkdir [-p] [-m mode] dir...\n"

/* Report whether a pathname names an existing directory. */
static int mk_is_dir(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* Return the permission bits of a pathname, or all ones on stat error. */
static mode_t mk_mode_of(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        return (mode_t)-1;
    }
    return st.st_mode & 07777u;
}

/* Expect exit status 0, empty stdout, and empty stderr. */
static int expect_ok(char *const argv[], const char *what, struct util_run *r) {
    if (util_run_capture("/bin/mkdir", argv, NULL, r) != 0 || r->status != 0 ||
        r->out[0] != '\0' || r->err[0] != '\0') {
        printf("[FAIL] mkdir %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect exit status 1, empty stdout, and a non-empty stderr diagnostic. */
static int expect_err(char *const argv[], const char *what,
                      struct util_run *r) {
    if (util_run_capture("/bin/mkdir", argv, NULL, r) != 0 || r->status != 1 ||
        r->out[0] != '\0' || r->err[0] == '\0') {
        printf("[FAIL] mkdir %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect the exact usage diagnostic on stderr with empty stdout and status 1.
 */
static int expect_usage(char *const argv[], const char *what,
                        struct util_run *r) {
    if (util_run_capture("/bin/mkdir", argv, NULL, r) != 0 || r->status != 1 ||
        r->out[0] != '\0' || strcmp(r->err, MK_USAGE) != 0) {
        printf("[FAIL] mkdir %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

int test_mkdir_utility(void) {
    struct util_run r = {0};
    char saved_cwd[256];
    mode_t saved_umask;
    int rc = -1;

    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL) {
        printf("[FAIL] mkdir test getcwd failed\n");
        return -1;
    }
    saved_umask = umask(0u);
    (void)umask(saved_umask);
    if (chdir("/tmp") != 0) {
        printf("[FAIL] mkdir test chdir failed\n");
        return -1;
    }
    (void)umask(022u);

    /* 1. Single and multiple creation, left to right, with error continuation
     *    over the remaining operands. */
    char *a0[] = {"mkdir", "mk1", NULL};
    if (expect_ok(a0, "single directory", &r) != 0 || !mk_is_dir("mk1")) {
        goto cleanup;
    }
    char *a1[] = {"mkdir", "mk2", "mk3", NULL};
    if (expect_ok(a1, "multiple directories", &r) != 0 || !mk_is_dir("mk2") ||
        !mk_is_dir("mk3")) {
        goto cleanup;
    }
    char *a2[] = {"mkdir", "mka", "mka/b", NULL};
    if (expect_ok(a2, "parent before child", &r) != 0 || !mk_is_dir("mka") ||
        !mk_is_dir("mka/b")) {
        goto cleanup;
    }
    char *a3[] = {"mkdir", "mk_no_parent/x", "mk_good", NULL};
    if (expect_err(a3, "bad then good operand", &r) != 0 ||
        !mk_is_dir("mk_good") || mk_is_dir("mk_no_parent")) {
        goto cleanup;
    }

    /* 2. Without -m the mode equals 0777 masked by the process umask. */
    char *b0[] = {"mkdir", "mkum1", NULL};
    if (expect_ok(b0, "umask 022 default mode", &r) != 0 ||
        mk_mode_of("mkum1") != 0755u) {
        goto cleanup;
    }
    (void)umask(077u);
    char *b1[] = {"mkdir", "mkum2", NULL};
    if (expect_ok(b1, "umask 077 default mode", &r) != 0 ||
        mk_mode_of("mkum2") != 0700u) {
        goto cleanup;
    }
    (void)umask(0u);
    char *b2[] = {"mkdir", "mkum3", NULL};
    if (expect_ok(b2, "umask 0 default mode", &r) != 0 ||
        mk_mode_of("mkum3") != 0777u) {
        goto cleanup;
    }
    (void)umask(022u);

    /* 3. -m applies octal and symbolic modes exactly under umask 022, and a
     *    repeated -m replaces the earlier mode. */
    char *c0[] = {"mkdir", "-m", "0700", "mk700", NULL};
    char *c1[] = {"mkdir", "-m", "0777", "mk777", NULL};
    char *c2[] = {"mkdir", "-m", "u=rwx,go=rx", "mk555", NULL};
    char *c3[] = {"mkdir", "-m", "a-w", "mk555b", NULL};
    char *c4[] = {"mkdir", "-m", "go=", "mk700b", NULL};
    char *c5[] = {"mkdir", "-m", "0700", "-m", "0755", "mkrep", NULL};
    char *c6[] = {"mkdir", "-pm0750", "mkgrp", NULL};
    char *c7[] = {"mkdir", "-m", "4700", "mksetuid", NULL};
    char *c8[] = {"mkdir", "-m", "-w", "mk_wno", NULL};
    char *c9[] = {"mkdir", "-m", "=rw", "mk_eq", NULL};
    char *c10[] = {"mkdir", "-m", "u=rwx,g=u-w,o=g", "mk_pcopy", NULL};
    char *c11[] = {"mkdir", "-m", "a-x,a+X", "mk_bigx", NULL};
    char *c12[] = {"mkdir", "-m", "u+s,g+s", "mk_sug", NULL};
    char *c13[] = {"mkdir", "-m", "+t,o=rx", "mk_tkeep", NULL};
    char *c14[] = {"mkdir", "-m", "+t,a=rx", "mk_tclr", NULL};
    if (expect_ok(c0, "-m 0700", &r) != 0 || mk_mode_of("mk700") != 0700u ||
        expect_ok(c1, "-m 0777 unmasked", &r) != 0 ||
        mk_mode_of("mk777") != 0777u ||
        expect_ok(c2, "-m u=rwx,go=rx", &r) != 0 ||
        mk_mode_of("mk555") != 0755u || expect_ok(c3, "-m a-w", &r) != 0 ||
        mk_mode_of("mk555b") != 0555u || expect_ok(c4, "-m go=", &r) != 0 ||
        mk_mode_of("mk700b") != 0700u ||
        expect_ok(c5, "repeated -m", &r) != 0 || mk_mode_of("mkrep") != 0755u ||
        expect_ok(c6, "-pm grouped", &r) != 0 || mk_mode_of("mkgrp") != 0750u ||
        expect_ok(c7, "-m 4700 special bits", &r) != 0 ||
        mk_mode_of("mksetuid") != 04700u ||
        expect_ok(c8, "-m -w who-omitted umask", &r) != 0 ||
        mk_mode_of("mk_wno") != 0577u ||
        expect_ok(c9, "-m =rw who-omitted umask", &r) != 0 ||
        mk_mode_of("mk_eq") != 0644u ||
        expect_ok(c10, "-m permcopy", &r) != 0 ||
        mk_mode_of("mk_pcopy") != 0755u ||
        expect_ok(c11, "-m a-x,a+X", &r) != 0 ||
        mk_mode_of("mk_bigx") != 0777u ||
        expect_ok(c12, "-m u+s,g+s", &r) != 0 ||
        mk_mode_of("mk_sug") != 06777u ||
        expect_ok(c13, "-m +t,o=rx keeps sticky", &r) != 0 ||
        mk_mode_of("mk_tkeep") != 01775u ||
        expect_ok(c14, "-m +t,a=rx clears sticky", &r) != 0 ||
        mk_mode_of("mk_tclr") != 0555u) {
        goto cleanup;
    }

    /* 4. -p creates nested chains, tolerates repeated and trailing slashes,
     *    ignores existing directories without changing their mode, and keeps
     *    working under a restrictive umask. */
    char *d0[] = {"mkdir", "-p", "mkp/a/b/c", NULL};
    char *d1[] = {"mkdir", "-p", "mks///b///", NULL};
    if (expect_ok(d0, "-p nested chain", &r) != 0 || !mk_is_dir("mkp") ||
        !mk_is_dir("mkp/a") || !mk_is_dir("mkp/a/b") ||
        !mk_is_dir("mkp/a/b/c") ||
        expect_ok(d1, "-p repeated slashes", &r) != 0 || !mk_is_dir("mks") ||
        !mk_is_dir("mks/b")) {
        goto cleanup;
    }
    if (mk_mode_of("mkp") != 0755u || mk_mode_of("mkp/a/b/c") != 0755u) {
        printf("[FAIL] mkdir -p default modes wrong\n");
        goto cleanup;
    }
    if (mkdir("mkex", 0755u) != 0) {
        printf("[FAIL] mkdir test mkdir mkex failed\n");
        goto cleanup;
    }
    char *d2[] = {"mkdir", "-p", "-m", "0700", "mkex", NULL};
    if (expect_ok(d2, "-p -m on existing directory", &r) != 0 ||
        !mk_is_dir("mkex") || mk_mode_of("mkex") != 0755u) {
        goto cleanup;
    }
    char *d3[] = {"mkdir", "-p", "-m", "0700", "mkpm/x/y", NULL};
    if (expect_ok(d3, "-p -m nested modes", &r) != 0 ||
        mk_mode_of("mkpm") != 0755u || mk_mode_of("mkpm/x") != 0755u ||
        mk_mode_of("mkpm/x/y") != 0700u) {
        goto cleanup;
    }
    (void)umask(0222u);
    char *d4[] = {"mkdir", "-p", "mkr/a/b/c", NULL};
    if (expect_ok(d4, "-p restrictive umask", &r) != 0 || !mk_is_dir("mkr") ||
        !mk_is_dir("mkr/a") || !mk_is_dir("mkr/a/b") ||
        !mk_is_dir("mkr/a/b/c")) {
        goto cleanup;
    }
    if (mk_mode_of("mkr/a") != 0755u || mk_mode_of("mkr/a/b/c") != 0555u) {
        printf("[FAIL] mkdir -p restrictive umask modes wrong\n");
        goto cleanup;
    }
    (void)umask(022u);

    /* 5. -p on an existing regular file or file intermediate fails. */
    if (util_write_text_file("mk_file", "x\n") != 0) {
        printf("[FAIL] mkdir test seed mk_file failed\n");
        goto cleanup;
    }
    char *e0[] = {"mkdir", "-p", "mk_file", NULL};
    char *e1[] = {"mkdir", "-p", "mk_file/sub", NULL};
    if (expect_err(e0, "-p on regular file", &r) != 0 ||
        expect_err(e1, "-p through regular file", &r) != 0) {
        goto cleanup;
    }

    /* 6. -- ends options, so a leading-hyphen name stays an operand. */
    char *f0[] = {"mkdir", "--", "-dir", NULL};
    char *f1[] = {"mkdir", "-p", "--", "-a/b", NULL};
    if (expect_ok(f0, "-- leading-hyphen operand", &r) != 0 ||
        !mk_is_dir("-dir") ||
        expect_ok(f1, "-p -- leading-hyphen operand", &r) != 0 ||
        !mk_is_dir("-a") || !mk_is_dir("-a/b")) {
        goto cleanup;
    }

    printf("[OK] mkdir utility operands, options, and exit status "
           "verified\n");

    /* 7. Usage, mode, operand, and filesystem errors give empty stdout, a
     *    stderr diagnostic, and status 1, and create no directories. */
    char *g0[] = {"mkdir", "-z", NULL};
    char *g1[] = {"mkdir", "-z", "mkz", NULL};
    char *g2[] = {"mkdir", "-m", NULL};
    char *g3[] = {"mkdir", NULL};
    if (expect_usage(g0, "unknown option", &r) != 0 ||
        expect_usage(g1, "unknown option with operand", &r) != 0 ||
        expect_usage(g2, "missing -m argument", &r) != 0 ||
        expect_usage(g3, "missing operand", &r) != 0 || mk_is_dir("mkz")) {
        goto cleanup;
    }
    char *h0[] = {"mkdir", "-m", "xyz", "mkbad1", NULL};
    char *h1[] = {"mkdir", "-m", "0888", "mkbad2", NULL};
    char *h2[] = {"mkdir", "-m", "", "mkbad3", NULL};
    char *h2a[] = {"mkdir", "-m", "u=rwx,", "mkbad4", NULL};
    char *h2b[] = {"mkdir", "-m", "g=ux", "mkbad5", NULL};
    char *h3[] = {"mkdir", "", NULL};
    char *h4[] = {"mkdir", "-p", "", NULL};
    char *h5[] = {"mkdir", "mkex2", NULL};
    char *h6[] = {"mkdir", "mk_np/x", NULL};
    if (mkdir("mkex2", 0755u) != 0) {
        printf("[FAIL] mkdir test mkdir mkex2 failed\n");
        goto cleanup;
    }
    if (expect_err(h0, "-m xyz", &r) != 0 || mk_is_dir("mkbad1") ||
        expect_err(h1, "-m 0888", &r) != 0 || mk_is_dir("mkbad2") ||
        expect_err(h2, "-m empty", &r) != 0 || mk_is_dir("mkbad3") ||
        expect_err(h2a, "-m trailing comma", &r) != 0 || mk_is_dir("mkbad4") ||
        expect_err(h2b, "-m permcopy mix", &r) != 0 || mk_is_dir("mkbad5") ||
        expect_err(h3, "empty operand", &r) != 0 ||
        expect_err(h4, "-p empty operand", &r) != 0 ||
        expect_err(h5, "existing directory without -p", &r) != 0 ||
        expect_err(h6, "missing parent without -p", &r) != 0 ||
        mk_is_dir("mk_np")) {
        goto cleanup;
    }

    /* 8. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    char *i0[] = {"mkdir", "mk_env", NULL};
    int env_ok = (expect_ok(i0, "locale env", &r) == 0 && mk_is_dir("mk_env"));
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    if (!env_ok) {
        goto cleanup;
    }
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] mkdir test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    char *i1[] = {"mkdir", "mk_sig", NULL};
    int sig_ok =
        (expect_ok(i1, "inherited SIG_IGN", &r) == 0 && mk_is_dir("mk_sig"));
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        goto cleanup;
    }

    printf("[OK] mkdir environment, streams, and signal defaults "
           "verified\n");
    rc = 0;

cleanup:
    (void)rmdir("mka/b");
    (void)rmdir("mka");
    (void)rmdir("mkp/a/b/c");
    (void)rmdir("mkp/a/b");
    (void)rmdir("mkp/a");
    (void)rmdir("mkp");
    (void)rmdir("mks/b");
    (void)rmdir("mks");
    (void)rmdir("mkpm/x/y");
    (void)rmdir("mkpm/x");
    (void)rmdir("mkpm");
    (void)rmdir("mkr/a/b/c");
    (void)rmdir("mkr/a/b");
    (void)rmdir("mkr/a");
    (void)rmdir("mkr");
    (void)rmdir("-a/b");
    (void)rmdir("-a");
    (void)rmdir("-dir");
    (void)rmdir("mk1");
    (void)rmdir("mk2");
    (void)rmdir("mk3");
    (void)rmdir("mk_good");
    (void)rmdir("mkum1");
    (void)rmdir("mkum2");
    (void)rmdir("mkum3");
    (void)rmdir("mk700");
    (void)rmdir("mk777");
    (void)rmdir("mk555");
    (void)rmdir("mk555b");
    (void)rmdir("mk700b");
    (void)rmdir("mkrep");
    (void)rmdir("mkgrp");
    (void)rmdir("mksetuid");
    (void)rmdir("mk_wno");
    (void)rmdir("mk_eq");
    (void)rmdir("mk_pcopy");
    (void)rmdir("mk_bigx");
    (void)rmdir("mk_sug");
    (void)rmdir("mk_tkeep");
    (void)rmdir("mk_tclr");
    (void)rmdir("mkz");
    (void)rmdir("mkbad4");
    (void)rmdir("mkbad5");
    (void)rmdir("mkex");
    (void)rmdir("mkex2");
    (void)rmdir("mk_env");
    (void)rmdir("mk_sig");
    (void)unlink("mk_file");
    (void)umask(saved_umask);
    (void)chdir(saved_cwd);
    return rc;
}
