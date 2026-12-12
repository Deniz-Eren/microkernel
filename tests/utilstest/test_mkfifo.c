/**
 * @file     test_mkfifo.c
 * @brief    QEMU test for the POSIX.1-2024 XCU mkfifo utility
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

/* need:: VER_LIBC_0072 */

#define MF_USAGE "mkfifo: usage: mkfifo [-m mode] file...\n"

/* Report whether a pathname names an existing FIFO special file. */
static int mf_is_fifo(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISFIFO(st.st_mode);
}

/* Return the permission bits of a pathname, or all ones on stat error. */
static mode_t mf_mode_of(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        return (mode_t)-1;
    }
    return st.st_mode & 07777u;
}

/* Expect exit status 0, empty stdout, and empty stderr. */
static int expect_ok(char *const argv[], const char *what, struct util_run *r) {
    if (util_run_capture("/bin/mkfifo", argv, NULL, r) != 0 || r->status != 0 ||
        r->out[0] != '\0' || r->err[0] != '\0') {
        printf("[FAIL] mkfifo %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect exit status 1, empty stdout, and a non-empty stderr diagnostic. */
static int expect_err(char *const argv[], const char *what,
                      struct util_run *r) {
    if (util_run_capture("/bin/mkfifo", argv, NULL, r) != 0 || r->status != 1 ||
        r->out[0] != '\0' || r->err[0] == '\0') {
        printf("[FAIL] mkfifo %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Expect the exact usage diagnostic on stderr with empty stdout and status 1.
 */
static int expect_usage(char *const argv[], const char *what,
                        struct util_run *r) {
    if (util_run_capture("/bin/mkfifo", argv, NULL, r) != 0 || r->status != 1 ||
        r->out[0] != '\0' || strcmp(r->err, MF_USAGE) != 0) {
        printf("[FAIL] mkfifo %s st=%d out='%s' err='%s'\n", what, r->status,
               r->out, r->err);
        return -1;
    }
    return 0;
}

/* Write and read one message through a created FIFO with a forked writer. */
static int mf_round_trip(const char *path) {
    pid_t pid = fork();
    if (pid < 0) {
        printf("[FAIL] mkfifo round-trip fork failed\n");
        return -1;
    }
    if (pid == 0) {
        int wf = open(path, O_WRONLY | O_CLOEXEC);
        if (wf < 0) {
            _exit(1);
        }
        (void)write(wf, "fifo_ok", 7u);
        (void)close(wf);
        _exit(0);
    }
    int rf = open(path, O_RDONLY | O_CLOEXEC);
    if (rf < 0) {
        (void)kill(pid, SIGKILL);
        (void)waitpid(pid, NULL, 0);
        printf("[FAIL] mkfifo round-trip reader open failed\n");
        return -1;
    }
    char fbuf[16] = {0};
    ssize_t fn = read(rf, fbuf, sizeof(fbuf) - 1u);
    (void)close(rf);
    int wst = 0;
    (void)waitpid(pid, &wst, 0);
    if (fn != 7 || strcmp(fbuf, "fifo_ok") != 0 || !WIFEXITED(wst) ||
        WEXITSTATUS(wst) != 0) {
        printf("[FAIL] mkfifo round-trip failed n=%ld '%s'\n", (long)fn, fbuf);
        return -1;
    }
    return 0;
}

int test_mkfifo_utility(void) {
    struct util_run r = {0};
    char saved_cwd[256];
    mode_t saved_umask;
    int rc = -1;

    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL) {
        printf("[FAIL] mkfifo test getcwd failed\n");
        return -1;
    }
    saved_umask = umask(0u);
    (void)umask(saved_umask);
    if (chdir("/tmp") != 0) {
        printf("[FAIL] mkfifo test chdir failed\n");
        return -1;
    }
    (void)umask(022u);

    /* 1. Single FIFO creation with the default 0666 mode masked by umask (022,
     *    077, and 0), plus a real open, write, and read round-trip. */
    char *a0[] = {"mkfifo", "mf1", NULL};
    if (expect_ok(a0, "single FIFO", &r) != 0 || !mf_is_fifo("mf1") ||
        mf_mode_of("mf1") != 0644u || mf_round_trip("mf1") != 0) {
        goto cleanup;
    }
    (void)umask(077u);
    char *au1[] = {"mkfifo", "mfum77", NULL};
    if (expect_ok(au1, "umask 077 default", &r) != 0 ||
        mf_mode_of("mfum77") != 0600u) {
        goto cleanup;
    }
    (void)umask(0u);
    char *au2[] = {"mkfifo", "mfum0", NULL};
    if (expect_ok(au2, "umask 0 default", &r) != 0 ||
        mf_mode_of("mfum0") != 0666u) {
        goto cleanup;
    }
    (void)umask(022u);

    /* 2. Multiple operands in one invocation, and error continuation over the
     *    remaining operands after a missing parent directory. */
    char *a1[] = {"mkfifo", "mf2", "mf3", NULL};
    if (expect_ok(a1, "multiple FIFOs", &r) != 0 || !mf_is_fifo("mf2") ||
        !mf_is_fifo("mf3")) {
        goto cleanup;
    }
    char *a2[] = {"mkfifo", "mf_np/bad", "mf4", NULL};
    if (expect_err(a2, "bad then good operand", &r) != 0 ||
        !mf_is_fifo("mf4") || mf_is_fifo("mf_np/bad") || mf_is_fifo("mf_np")) {
        goto cleanup;
    }

    /* 3. -m applies octal and symbolic modes exactly under umask 022, and a
     *    repeated -m replaces the earlier mode. */
    char *b0[] = {"mkfifo", "-m", "0600", "mf600", NULL};
    char *b1[] = {"mkfifo", "-m", "0666", "mf666", NULL};
    char *b2[] = {"mkfifo", "-m", "u=rw,go=r", "mf644", NULL};
    char *b3[] = {"mkfifo", "-m", "a-w", "mf444", NULL};
    char *b4[] = {"mkfifo", "-m", "go=", "mf600b", NULL};
    char *b5[] = {"mkfifo", "-m", "0600", "-m", "0755", "mfrep", NULL};
    char *b6[] = {"mkfifo", "-m", "-w", "mf_wno", NULL};
    char *b7[] = {"mkfifo", "-m", "=rw", "mf_eq", NULL};
    char *b8[] = {"mkfifo", "-m", "4600", "mfsetuid", NULL};
    char *b9[] = {"mkfifo", "-m0600", "mfatt", NULL};
    char *b10[] = {"mkfifo", "-m", "a+x", "mfx", NULL};
    char *b11[] = {"mkfifo", "-m", "a+X", "mfbigx0", NULL};
    char *b12[] = {"mkfifo", "-m", "u+x,a+X", "mfbigx1", NULL};
    char *b13[] = {"mkfifo", "-m", "u+s,g+s", "mfsug", NULL};
    char *b14[] = {"mkfifo", "-m", "+t,o=r", "mftkeep", NULL};
    char *b15[] = {"mkfifo", "-m", "u=rw,g=u-w,o=g", "mfpcopy", NULL};
    if (expect_ok(b0, "-m 0600", &r) != 0 || mf_mode_of("mf600") != 0600u ||
        expect_ok(b1, "-m 0666 unmasked", &r) != 0 ||
        mf_mode_of("mf666") != 0666u ||
        expect_ok(b2, "-m u=rw,go=r", &r) != 0 ||
        mf_mode_of("mf644") != 0644u || expect_ok(b3, "-m a-w", &r) != 0 ||
        mf_mode_of("mf444") != 0444u || expect_ok(b4, "-m go=", &r) != 0 ||
        mf_mode_of("mf600b") != 0600u ||
        expect_ok(b5, "repeated -m", &r) != 0 || mf_mode_of("mfrep") != 0755u ||
        expect_ok(b6, "-m -w who-omitted umask", &r) != 0 ||
        mf_mode_of("mf_wno") != 0466u ||
        expect_ok(b7, "-m =rw who-omitted umask", &r) != 0 ||
        mf_mode_of("mf_eq") != 0644u ||
        expect_ok(b8, "-m 4600 special bits", &r) != 0 ||
        mf_mode_of("mfsetuid") != 04600u ||
        expect_ok(b9, "-m0600 attached", &r) != 0 ||
        mf_mode_of("mfatt") != 0600u || expect_ok(b10, "-m a+x", &r) != 0 ||
        mf_mode_of("mfx") != 0777u || expect_ok(b11, "-m a+X noop", &r) != 0 ||
        mf_mode_of("mfbigx0") != 0666u ||
        expect_ok(b12, "-m u+x,a+X sets x", &r) != 0 ||
        mf_mode_of("mfbigx1") != 0777u ||
        expect_ok(b13, "-m u+s,g+s", &r) != 0 ||
        mf_mode_of("mfsug") != 06666u ||
        expect_ok(b14, "-m +t,o=r keeps sticky", &r) != 0 ||
        mf_mode_of("mftkeep") != 01664u ||
        expect_ok(b15, "-m permcopy", &r) != 0 ||
        mf_mode_of("mfpcopy") != 0644u) {
        goto cleanup;
    }

    /* 4. -- ends options, so a leading-hyphen name stays an operand. */
    char *c0[] = {"mkfifo", "--", "-fifo", NULL};
    char *c1[] = {"mkfifo", "-m", "0600", "--", "-fifo2", NULL};
    if (expect_ok(c0, "-- leading-hyphen operand", &r) != 0 ||
        !mf_is_fifo("-fifo") ||
        expect_ok(c1, "-m -- leading-hyphen operand", &r) != 0 ||
        !mf_is_fifo("-fifo2") || mf_mode_of("-fifo2") != 0600u) {
        goto cleanup;
    }

    printf("[OK] mkfifo utility operands, options, and exit status "
           "verified\n");

    /* 5. Usage, mode, operand, and filesystem errors give empty stdout, a
     *    stderr diagnostic, and status 1, and create no FIFOs. An invalid -m
     *    mode fails before any FIFO creation. */
    char *d0[] = {"mkfifo", "-z", NULL};
    char *d1[] = {"mkfifo", "-z", "mfz", NULL};
    char *d2[] = {"mkfifo", "-m", NULL};
    char *d3[] = {"mkfifo", NULL};
    if (expect_usage(d0, "unknown option", &r) != 0 ||
        expect_usage(d1, "unknown option with operand", &r) != 0 ||
        expect_usage(d2, "missing -m argument", &r) != 0 ||
        expect_usage(d3, "missing operand", &r) != 0 || mf_is_fifo("mfz")) {
        goto cleanup;
    }
    char *e0[] = {"mkfifo", "-m", "xyz", "mfbad1", NULL};
    char *e1[] = {"mkfifo", "-m", "0888", "mfbad2", NULL};
    char *e2[] = {"mkfifo", "-m", "", "mfbad3", NULL};
    char *e3[] = {"mkfifo", "-m", " 0644", "mfbad4", NULL};
    char *e4[] = {"mkfifo", "-m", "+0644", "mfbad5", NULL};
    char *e5[] = {"mkfifo", "-m", "xyz", "mfbad6", "mfgood", NULL};
    char *e6[] = {"mkfifo", "-m", "u=rw,", "mfbad7", NULL};
    char *e7[] = {"mkfifo", "-m", "g=ux", "mfbad8", NULL};
    if (expect_err(e0, "-m xyz", &r) != 0 || mf_is_fifo("mfbad1") ||
        expect_err(e1, "-m 0888", &r) != 0 || mf_is_fifo("mfbad2") ||
        expect_err(e2, "-m empty", &r) != 0 || mf_is_fifo("mfbad3") ||
        expect_err(e3, "-m leading space", &r) != 0 || mf_is_fifo("mfbad4") ||
        expect_err(e4, "-m leading plus", &r) != 0 || mf_is_fifo("mfbad5") ||
        expect_err(e5, "-m invalid before create", &r) != 0 ||
        mf_is_fifo("mfbad6") || mf_is_fifo("mfgood") ||
        expect_err(e6, "-m trailing comma", &r) != 0 || mf_is_fifo("mfbad7") ||
        expect_err(e7, "-m permcopy mix", &r) != 0 || mf_is_fifo("mfbad8")) {
        goto cleanup;
    }
    if (mkfifo("mf_ex", 0666u) != 0 ||
        util_write_text_file("mf_file", "x\n") != 0) {
        printf("[FAIL] mkfifo test seed files failed\n");
        goto cleanup;
    }
    char *f0[] = {"mkfifo", "mf_ex", NULL};
    char *f1[] = {"mkfifo", "mf_file", NULL};
    char *f2[] = {"mkfifo", "mf_np/x", NULL};
    char *f3[] = {"mkfifo", "", NULL};
    if (expect_err(f0, "existing FIFO", &r) != 0 ||
        expect_err(f1, "existing regular file", &r) != 0 ||
        expect_err(f2, "missing parent", &r) != 0 ||
        expect_err(f3, "empty operand", &r) != 0) {
        goto cleanup;
    }

    /* 6. The V1_chap08 variables and an inherited SIG_IGN disposition do not
     *    change the output or the status. */
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    char *g0[] = {"mkfifo", "mf_env", NULL};
    int env_ok = (expect_ok(g0, "locale env", &r) == 0 && mf_is_fifo("mf_env"));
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
        printf("[FAIL] mkfifo test SIGUSR1 ignore failed\n");
        goto cleanup;
    }
    char *g1[] = {"mkfifo", "mf_sig", NULL};
    int sig_ok =
        (expect_ok(g1, "inherited SIG_IGN", &r) == 0 && mf_is_fifo("mf_sig"));
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);
    if (!sig_ok) {
        goto cleanup;
    }

    printf("[OK] mkfifo environment, streams, and signal defaults "
           "verified\n");
    rc = 0;

cleanup:
    (void)unlink("-fifo2");
    (void)unlink("-fifo");
    (void)unlink("mf1");
    (void)unlink("mfum77");
    (void)unlink("mfum0");
    (void)unlink("mf2");
    (void)unlink("mf3");
    (void)unlink("mf4");
    (void)unlink("mf600");
    (void)unlink("mf666");
    (void)unlink("mf644");
    (void)unlink("mf444");
    (void)unlink("mf600b");
    (void)unlink("mfrep");
    (void)unlink("mf_wno");
    (void)unlink("mf_eq");
    (void)unlink("mfsetuid");
    (void)unlink("mfatt");
    (void)unlink("mfx");
    (void)unlink("mfbigx0");
    (void)unlink("mfbigx1");
    (void)unlink("mfsug");
    (void)unlink("mftkeep");
    (void)unlink("mfpcopy");
    (void)unlink("mfbad7");
    (void)unlink("mfbad8");
    (void)unlink("mf_env");
    (void)unlink("mf_sig");
    (void)unlink("mf_ex");
    (void)unlink("mf_file");
    (void)umask(saved_umask);
    (void)chdir(saved_cwd);
    return rc;
}
