/**
 * @file     test_dot.c
 * @brief    QEMU test for the POSIX.1-2024 XCU dot special built-in
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "test_sh.h"

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* need:: VER_LIBC_0042 */

int test_dot_posix_interface(void) {
    char out[1024];
    ssize_t len = 0;

    /* Sourced files for operand, status, stdin, and output checks. */
    static const char *const files[][2] = {
        {"/tmp/sh_dot1.sh", "V1=alpha\n"},
        {"/tmp/sh_dot2.sh", "/boot/false\n"},
        {"/tmp/sh_dot3.sh", "return 7\nDOT_UNREACH=1\n"},
        {"/tmp/sh_dot4.sh", ""},
        {"/tmp/sh_dot5.sh", "read ln\necho got=$ln\n"},
        {"/tmp/sh_dot6.sh", "echo wrote-dot > /tmp/sh_dot6.out\n"},
        {"/tmp/sh_dotbad.sh", "if then else\n"},
        {"/tmp/sh_dotnest.sh", ". /tmp/sh_dot_missing 2>/dev/null\n"
                               "echo NEST_AFTER\n"},
        {"/tmp/sh_dotdir/dotsrc.sh", "PW=found_via_path\nDOTEXP=exported\n"},
        {"/tmp/sh_dotunr/dotsrc.sh", "PW=wrong_unreadable\n"},
        {"/tmp/sh_dotsig.sh", "sleep 2\necho sig_done\n"},
    };
    (void)mkdir("/tmp/sh_dotdir", 0755u);
    (void)mkdir("/tmp/sh_dotunr", 0755u);
    for (size_t i = 0u; i < sizeof(files) / sizeof(files[0]); i++) {
        FILE *f = fopen(files[i][0], "w");
        if (!f) {
            printf("[FAIL] shtest dot create %s failed\n", files[i][0]);
            return -1;
        }
        fputs(files[i][1], f);
        (void)fclose(f);
    }
    if (chmod("/tmp/sh_dotunr/dotsrc.sh", 0000u) != 0) {
        printf("[FAIL] shtest dot chmod 0000 failed\n");
        return -1;
    }

    /* 1. Synopsis, -- marker, statuses, PATH (including unreadable skip and
     * trailing colon), non-regular readable file, XCU 2.9.5 prefix assignment,
     * and set -a environment. */
    int rc = run_sh_capture(
        ". /tmp/sh_dot1.sh; echo v=$V1; "
        "/boot/false; . /tmp/sh_dot4.sh; echo empty=$?; "
        ". /tmp/sh_dot2.sh; echo last=$?; "
        ". /tmp/sh_dot3.sh; echo ret=$?; echo unreach=$DOT_UNREACH; "
        "V1=; . -- /tmp/sh_dot1.sh; echo dd=$V1; "
        "DOTPRE=kept . /tmp/sh_dot1.sh; echo pre=$DOTPRE; "
        "/boot/false; . /dev/null; echo dn=$?; "
        "PATH=/tmp/sh_dotdir:$PATH; . dotsrc.sh; echo pw=$PW; "
        "PATH=/tmp/sh_dotunr:/tmp/sh_dotdir; PW=; . dotsrc.sh; echo skip=$PW; "
        "(cd /tmp/sh_dotdir; PW=; PATH=/no_such_dir:; . dotsrc.sh; "
        "echo trail=$PW); "
        "set -a; DOTX=on; . /tmp/sh_dotdir/dotsrc.sh; "
        "/boot/sh -c 'echo child=$DOTEXP'",
        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "v=alpha\n"
                               "empty=0\n"
                               "last=1\n"
                               "ret=7\n"
                               "unreach=\n"
                               "dd=alpha\n"
                               "pre=kept\n"
                               "dn=0\n"
                               "pw=found_via_path\n"
                               "skip=found_via_path\n"
                               "trail=found_via_path\n"
                               "child=exported\n") != 0) {
        printf("[FAIL] shtest dot statuses/env rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 2. stdin passthrough and output file from the sourced commands. */
    const char *in = "hello-dot\n";
    rc = run_sh_capture(". /tmp/sh_dot5.sh; . /tmp/sh_dot6.sh; "
                        "/boot/cat /tmp/sh_dot6.out; "
                        "/boot/rm /tmp/sh_dot6.out",
                        in, strlen(in), out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "got=hello-dot\nwrote-dot\n") != 0) {
        printf("[FAIL] shtest dot stdin/out-file rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 3. Each direct dot error aborts the non-interactive shell (2.8.1). */
    rc = run_sh_capture(". /tmp/sh_dot_missing 2>/tmp/sh_dot_e1; "
                        "echo AFTER=1",
                        NULL, 0, out, sizeof(out), &len);
    FILE *ef = fopen("/tmp/sh_dot_e1", "r");
    char ebuf[128] = {0};
    size_t en = ef ? fread(ebuf, 1u, sizeof(ebuf) - 1u, ef) : 0u;
    if (ef) {
        (void)fclose(ef);
    }
    ebuf[en] = '\0';
    if (rc != 1 || out[0] != '\0' || !strstr(ebuf, "not found")) {
        printf("[FAIL] shtest dot missing rc=%d out='%s' err='%s'\n", rc, out,
               ebuf);
        return -1;
    }
    rc = run_sh_capture(". 2>/dev/null; echo AFTER", NULL, 0, out, sizeof(out),
                        &len);
    if (rc != 2 || out[0] != '\0') {
        printf("[FAIL] shtest dot no-operand rc=%d out='%s'\n", rc, out);
        return -1;
    }
    rc = run_sh_capture(". /tmp/sh_dot1.sh extra 2>/dev/null; echo AFTER", NULL,
                        0, out, sizeof(out), &len);
    if (rc != 2 || out[0] != '\0') {
        printf("[FAIL] shtest dot extra-operand rc=%d out='%s'\n", rc, out);
        return -1;
    }
    rc = run_sh_capture(". /tmp/sh_dotbad.sh 2>/dev/null; echo AFTER", NULL, 0,
                        out, sizeof(out), &len);
    if (rc != 2 || out[0] != '\0') {
        printf("[FAIL] shtest dot parse-error rc=%d out='%s'\n", rc, out);
        return -1;
    }
    rc = run_sh_capture("PATH=; . dotsrc.sh 2>/dev/null; echo AFTER", NULL, 0,
                        out, sizeof(out), &len);
    if (rc != 1 || out[0] != '\0') {
        printf("[FAIL] shtest dot empty-PATH rc=%d out='%s'\n", rc, out);
        return -1;
    }
    rc = run_sh_capture(". /tmp/sh_dotdir 2>/dev/null; echo AFTER", NULL, 0,
                        out, sizeof(out), &len);
    if (rc != 1 || out[0] != '\0') {
        printf("[FAIL] shtest dot directory rc=%d out='%s'\n", rc, out);
        return -1;
    }
    rc = run_sh_capture(". /tmp/sh_dot1.sh > /no_such_dir_zz/o 2>/dev/null; "
                        "echo AFTER",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 1 || out[0] != '\0') {
        printf("[FAIL] shtest dot redir-error rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 4. command . suppresses the abort on the outer dot, not inside the
     * sourced script. */
    rc = run_sh_capture("command . /tmp/sh_dot_missing 2>/dev/null; "
                        "echo aft=$?",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "aft=1\n") != 0) {
        printf("[FAIL] shtest dot via command rc=%d out='%s'\n", rc, out);
        return -1;
    }
    rc = run_sh_capture("command . /tmp/sh_dotnest.sh; echo TOP_AFTER", NULL, 0,
                        out, sizeof(out), &len);
    if (rc != 1 || out[0] != '\0') {
        printf("[FAIL] shtest dot nested abort rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 5. Async SIGINT: a trap action runs and sourcing continues. */
    rc = run_sh_kill("trap 'echo int_caught' INT; . /tmp/sh_dotsig.sh", SIGINT,
                     1500, out, sizeof(out));
    if (rc != 0 || !strstr(out, "int_caught\n") || !strstr(out, "sig_done\n")) {
        printf("[FAIL] shtest dot trap INT rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 6. Async SIGINT: the default disposition kills the shell. */
    rc = run_sh_kill(". /tmp/sh_dotsig.sh", SIGINT, 1500, out, sizeof(out));
    if (rc != -1000 - SIGINT) {
        printf("[FAIL] shtest dot default INT rc=%d out='%s'\n", rc, out);
        return -1;
    }

    (void)unlink("/tmp/sh_dot1.sh");
    (void)unlink("/tmp/sh_dot2.sh");
    (void)unlink("/tmp/sh_dot3.sh");
    (void)unlink("/tmp/sh_dot4.sh");
    (void)unlink("/tmp/sh_dot5.sh");
    (void)unlink("/tmp/sh_dot6.sh");
    (void)unlink("/tmp/sh_dot6.out");
    (void)unlink("/tmp/sh_dotbad.sh");
    (void)unlink("/tmp/sh_dotnest.sh");
    (void)unlink("/tmp/sh_dot_e1");
    (void)unlink("/tmp/sh_dotdir/dotsrc.sh");
    (void)rmdir("/tmp/sh_dotdir");
    (void)unlink("/tmp/sh_dotunr/dotsrc.sh");
    (void)rmdir("/tmp/sh_dotunr");
    (void)unlink("/tmp/sh_dotsig.sh");

    printf("[OK] sh dot special builtin synopsis, operands, environment, "
           "signals, and statuses verified\n");
    return 0;
}
