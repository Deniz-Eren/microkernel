/**
 * @file     test_cat.c
 * @brief    QEMU test for the POSIX.1-2024 XCU cat utility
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

/* need:: VER_LIBC_0041 */

static int run_cat(char *const argv[], const char *input,
                   struct util_run *res) {
    return util_run_capture("/bin/cat", argv, input, res);
}

int test_cat_utility(void) {
    struct util_run r = {0};
    char *argv_stdin[] = {"cat", NULL};
    char *argv_files[] = {"cat", "/tmp/cat_a.txt", "/tmp/cat_b.txt", NULL};
    char *argv_mid[] = {"cat", "/tmp/cat_a.txt", "-", "/tmp/cat_b.txt", NULL};
    char *argv_dash2[] = {"cat", "-", "-", NULL};

    if (util_write_text_file("/tmp/cat_a.txt", "alpha\n") != 0 ||
        util_write_text_file("/tmp/cat_b.txt", "beta\ngamma\n") != 0) {
        printf("[FAIL] cat fixture write failed\n");
        return -1;
    }

    /* 1. No operands read stdin and write only input bytes to stdout. */
    if (run_cat(argv_stdin, "from-stdin\n", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "from-stdin\n") != 0 || r.err[0] != '\0') {
        printf("[FAIL] cat stdin run st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }

    /* 2. File operands concatenate in sequence. */
    if (run_cat(argv_files, NULL, &r) != 0 || r.status != 0 ||
        strcmp(r.out, "alpha\nbeta\ngamma\n") != 0 || r.err[0] != '\0') {
        printf("[FAIL] cat file operands st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 3. '-' reads stdin in sequence and keeps one open stdin. */
    if (run_cat(argv_mid, "mid\n", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "alpha\nmid\nbeta\ngamma\n") != 0) {
        printf("[FAIL] cat mid-dash operand st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    if (run_cat(argv_dash2, "xy", &r) != 0 || r.status != 0 ||
        strcmp(r.out, "xy") != 0) {
        printf("[FAIL] cat repeated dash st=%d out='%s'\n", r.status, r.out);
        return -1;
    }

    /* 3b. Binary input including NUL bytes copies unchanged. */
    static const char bin_data[4] = {'a', '\0', 'b', '\n'};
    int bfd = open("/tmp/cat_bin.dat", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
                   0644u);
    if (bfd < 0 || write(bfd, bin_data, sizeof(bin_data)) != 4) {
        if (bfd >= 0) {
            (void)close(bfd);
        }
        printf("[FAIL] cat binary fixture write failed\n");
        return -1;
    }
    (void)close(bfd);
    char *argv_bin[] = {"cat", "/tmp/cat_bin.dat", NULL};
    if (run_cat(argv_bin, NULL, &r) != 0 || r.status != 0 ||
        r.out_len != sizeof(bin_data) ||
        memcmp(r.out, bin_data, sizeof(bin_data)) != 0) {
        printf("[FAIL] cat binary NUL copy st=%d len=%zu\n", r.status,
               r.out_len);
        (void)unlink("/tmp/cat_bin.dat");
        return -1;
    }
    (void)unlink("/tmp/cat_bin.dat");

    printf("[OK] cat utility operands, stdin, and exit status verified\n");

    /* 4. -u option and unbuffered FIFO writes without delay. */
    char *argv_u[] = {"cat", "-u", "/tmp/cat_a.txt", NULL};
    if (run_cat(argv_u, NULL, &r) != 0 || r.status != 0 ||
        strcmp(r.out, "alpha\n") != 0) {
        printf("[FAIL] cat -u operand run st=%d out='%s'\n", r.status, r.out);
        return -1;
    }
    (void)unlink("/tmp/cat_u.fifo");
    if (mkfifo("/tmp/cat_u.fifo", 0644u) != 0) {
        printf("[FAIL] cat FIFO mkfifo failed\n");
        return -1;
    }
    (void)unlink("/tmp/cat_u.out");
    pid_t cp = fork();
    if (cp < 0) {
        printf("[FAIL] cat FIFO fork failed\n");
        return -1;
    }
    if (cp == 0) {
        /* Let cat open the FIFO itself so the parent's blocking write-side open
         * synchronizes with cat's own open(). */
        int ofd = open("/tmp/cat_u.out", O_WRONLY | O_CREAT | O_TRUNC, 0644u);
        if (ofd < 0) {
            _exit(1);
        }
        (void)dup2(ofd, STDOUT_FILENO);
        (void)close(ofd);
        char *const cargv[] = {"cat", "-u", "/tmp/cat_u.fifo", NULL};
        (void)execv("/bin/cat", cargv);
        _exit(127);
    }
    int wfd = open("/tmp/cat_u.fifo", O_WRONLY | O_CLOEXEC);
    if (wfd < 0) {
        printf("[FAIL] cat FIFO writer open failed\n");
        (void)waitpid(cp, NULL, 0);
        return -1;
    }
    if (write(wfd, "one\n", 4) != 4) {
        printf("[FAIL] cat FIFO first write failed\n");
        (void)close(wfd);
        (void)waitpid(cp, NULL, 0);
        return -1;
    }
    util_nap_ms(150);
    char uout[64] = {0};
    int ufd = open("/tmp/cat_u.out", O_RDONLY | O_CLOEXEC);
    ssize_t un = (ufd >= 0) ? read(ufd, uout, sizeof(uout) - 1u) : -1;
    if (ufd >= 0) {
        (void)close(ufd);
    }
    if (un != 4 || strcmp(uout, "one\n") != 0) {
        printf("[FAIL] cat -u delayed FIFO write n=%ld out='%s'\n", (long)un,
               uout);
        (void)close(wfd);
        (void)waitpid(cp, NULL, 0);
        return -1;
    }
    (void)write(wfd, "two\n", 4);
    (void)close(wfd);
    int cst = 0;
    if (waitpid(cp, &cst, 0) != cp || !WIFEXITED(cst) ||
        WEXITSTATUS(cst) != 0) {
        printf("[FAIL] cat -u FIFO child st=0x%x\n", cst);
        return -1;
    }
    ufd = open("/tmp/cat_u.out", O_RDONLY | O_CLOEXEC);
    memset(uout, 0, sizeof(uout));
    un = (ufd >= 0) ? read(ufd, uout, sizeof(uout) - 1u) : -1;
    if (ufd >= 0) {
        (void)close(ufd);
    }
    if (un != 8 || strcmp(uout, "one\ntwo\n") != 0) {
        printf("[FAIL] cat -u FIFO full content n=%ld out='%s'\n", (long)un,
               uout);
        (void)unlink("/tmp/cat_u.fifo");
        (void)unlink("/tmp/cat_u.out");
        return -1;
    }
    (void)unlink("/tmp/cat_u.fifo");
    (void)unlink("/tmp/cat_u.out");

    /* 5. Missing file: stderr diagnostic, nonzero status, keep going. */
    char *argv_miss[] = {"cat", "/tmp/cat_a.txt", "/tmp/cat_no_such",
                         "/tmp/cat_b.txt", NULL};
    if (run_cat(argv_miss, NULL, &r) != 0 || r.status <= 0 ||
        strcmp(r.out, "alpha\nbeta\ngamma\n") != 0 ||
        !strstr(r.err, "cat_no_such")) {
        printf("[FAIL] cat missing file st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }

    /* 6. Unknown option: diagnostic on stderr and no operand output. */
    char *argv_z[] = {"cat", "-z", "/tmp/cat_a.txt", NULL};
    if (run_cat(argv_z, NULL, &r) != 0 || r.status <= 0 || r.out[0] != '\0' ||
        r.err[0] == '\0') {
        printf("[FAIL] cat unknown option st=%d out='%s' err='%s'\n", r.status,
               r.out, r.err);
        return -1;
    }

    /* 7. '--' ends options and turns the next '-u' into a file operand. */
    (void)mkdir("/tmp/cat_dd_dir", 0755u);
    if (util_write_text_file("/tmp/cat_dd_dir/-u", "dash-u\n") != 0) {
        printf("[FAIL] cat double-dash fixture write failed\n");
        return -1;
    }
    char saved_cwd[256] = {0};
    if (getcwd(saved_cwd, sizeof(saved_cwd)) == NULL ||
        chdir("/tmp/cat_dd_dir") != 0) {
        printf("[FAIL] cat double-dash chdir failed\n");
        (void)unlink("/tmp/cat_dd_dir/-u");
        (void)rmdir("/tmp/cat_dd_dir");
        return -1;
    }
    char *argv_dd[] = {"cat", "--", "-u", NULL};
    int dd_rc = run_cat(argv_dd, NULL, &r);
    (void)chdir(saved_cwd);
    (void)unlink("/tmp/cat_dd_dir/-u");
    (void)rmdir("/tmp/cat_dd_dir");
    if (dd_rc != 0 || r.status != 0 || strcmp(r.out, "dash-u\n") != 0 ||
        r.err[0] != '\0') {
        printf("[FAIL] cat double-dash operand st=%d out='%s' err='%s'\n",
               r.status, r.out, r.err);
        return -1;
    }

    /* 8. V1_chap08 environment variables: locale preserves byte output and
     * NLSPATH resolves catopen() diagnostic message catalogs. */
    if (util_write_text_file("/tmp/cat_loc.msg", "$set 1\n1 CATLOC %s: %s\n") !=
        0) {
        printf("[FAIL] cat NLSPATH catalog source write failed\n");
        return -1;
    }
    char gencat_out[128] = {0};
    if (util_run_cmd_capture("/bin/gencat /tmp/cat_loc.cat /tmp/cat_loc.msg",
                             gencat_out, sizeof(gencat_out)) != 0) {
        printf("[FAIL] cat gencat catalog build failed\n");
        (void)unlink("/tmp/cat_loc.msg");
        return -1;
    }
    (void)setenv("LANG", "C.UTF-8", 1);
    (void)setenv("LC_ALL", "C", 1);
    (void)setenv("LC_CTYPE", "UTF-8", 1);
    (void)setenv("LC_MESSAGES", "C", 1);
    (void)setenv("NLSPATH", "/tmp/%N_loc.cat", 1);
    int env_ok = (run_cat(argv_files, NULL, &r) == 0 && r.status == 0 &&
                  strcmp(r.out, "alpha\nbeta\ngamma\n") == 0);
    char *argv_nlsmiss[] = {"cat", "/tmp/cat_no_such", NULL};
    int nls_ok = (run_cat(argv_nlsmiss, NULL, &r) == 0 && r.status > 0 &&
                  strstr(r.err, "CATLOC /tmp/cat_no_such:") != NULL);
    (void)unsetenv("LANG");
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_CTYPE");
    (void)unsetenv("LC_MESSAGES");
    (void)unsetenv("NLSPATH");
    (void)unlink("/tmp/cat_loc.msg");
    (void)unlink("/tmp/cat_loc.cat");
    if (!env_ok || !nls_ok) {
        printf("[FAIL] cat with V1_chap08 environment env=%d nls=%d err='%s'\n",
               env_ok, nls_ok, r.err);
        return -1;
    }

    /* 9. Default SIGINT action terminates cat blocked on a FIFO. */
    (void)unlink("/tmp/cat_sig.fifo");
    if (mkfifo("/tmp/cat_sig.fifo", 0644u) != 0) {
        printf("[FAIL] cat signal FIFO mkfifo failed\n");
        return -1;
    }
    pid_t sp = fork();
    if (sp < 0) {
        printf("[FAIL] cat signal fork failed\n");
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    if (sp == 0) {
        int ffd = open("/tmp/cat_sig.fifo", O_RDONLY | O_CLOEXEC);
        if (ffd < 0) {
            _exit(1);
        }
        (void)dup2(ffd, STDIN_FILENO);
        (void)close(ffd);
        char *const sargv[] = {"cat", NULL};
        (void)execv("/bin/cat", sargv);
        _exit(127);
    }
    int swfd = open("/tmp/cat_sig.fifo", O_WRONLY | O_CLOEXEC);
    if (swfd < 0) {
        printf("[FAIL] cat signal writer open failed\n");
        (void)waitpid(sp, NULL, 0);
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    util_nap_ms(100);
    if (kill(sp, SIGINT) != 0) {
        printf("[FAIL] cat SIGINT delivery failed\n");
        (void)close(swfd);
        (void)waitpid(sp, NULL, 0);
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    int sst = 0;
    if (waitpid(sp, &sst, 0) != sp || !WIFSIGNALED(sst) ||
        WTERMSIG(sst) != SIGINT) {
        printf("[FAIL] cat SIGINT default action st=0x%x\n", sst);
        (void)close(swfd);
        (void)unlink("/tmp/cat_sig.fifo");
        return -1;
    }
    (void)close(swfd);
    (void)unlink("/tmp/cat_sig.fifo");

    /* 10. Inherited SIG_IGN disposition lets cat keep copying stdin. */
    struct sigaction ig = {0};
    ig.sa_handler = SIG_IGN;
    sigemptyset(&ig.sa_mask);
    if (sigaction(SIGUSR1, &ig, NULL) != 0) {
        printf("[FAIL] cat test SIGUSR1 ignore failed\n");
        return -1;
    }
    int in_p[2] = {-1, -1};
    int out_p[2] = {-1, -1};
    if (pipe2(in_p, O_CLOEXEC) != 0 || pipe2(out_p, O_CLOEXEC) != 0) {
        printf("[FAIL] cat ignore pipes failed\n");
        return -1;
    }
    pid_t ip = fork();
    if (ip < 0) {
        printf("[FAIL] cat ignore fork failed\n");
        return -1;
    }
    if (ip == 0) {
        (void)dup2(in_p[0], STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)close(in_p[0]);
        (void)close(in_p[1]);
        (void)close(out_p[0]);
        (void)close(out_p[1]);
        char *const iargv[] = {"cat", NULL};
        (void)execv("/bin/cat", iargv);
        _exit(127);
    }
    (void)close(in_p[0]);
    (void)close(out_p[1]);
    (void)write(in_p[1], "sig\n", 4);
    (void)kill(ip, SIGUSR1);
    util_nap_ms(100);
    (void)close(in_p[1]);
    char iout[32] = {0};
    ssize_t inn = read(out_p[0], iout, sizeof(iout) - 1u);
    (void)close(out_p[0]);
    int ist = 0;
    if (waitpid(ip, &ist, 0) != ip || !WIFEXITED(ist) ||
        WEXITSTATUS(ist) != 0 || inn != 4 || strcmp(iout, "sig\n") != 0) {
        printf("[FAIL] cat ignored SIGUSR1 st=0x%x out='%s'\n", ist, iout);
        return -1;
    }
    struct sigaction dfl = {0};
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    (void)sigaction(SIGUSR1, &dfl, NULL);

    (void)unlink("/tmp/cat_a.txt");
    (void)unlink("/tmp/cat_b.txt");
    printf("[OK] cat -u, diagnostics, environment, and signal defaults "
           "verified\n");
    return 0;
}
