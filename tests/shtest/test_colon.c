/**
 * @file     test_colon.c
 * @brief    QEMU test for the POSIX.1-2024 XCU colon special built-in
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
#include <unistd.h>

/* need:: VER_LIBC_0043 */

int test_colon_posix_interface(void) {
    char out[1024];
    ssize_t len = 0;

    /* 1. Status, no-op operands, expansions, set -e, and assignment
     * persistence (special built-in). */
    int rc = run_sh_capture(": ; echo rc=$?; "
                            ": alpha beta; "
                            ": /boot/false; echo rc2=$?; "
                            ": ${COLON_SET:=via_colon}; echo set=$COLON_SET; "
                            ": $COLON_UNSET; echo rc3=$?; "
                            ": -- alpha; echo dd=$?; "
                            "FOO=bar :; echo foo=$FOO; "
                            "BAZ=qux /boot/true; echo baz=[$BAZ]; "
                            "set -e; : ; echo cont=$?",
                            NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "rc=0\nrc2=0\nset=via_colon\nrc3=0\ndd=0\n"
                               "foo=bar\nbaz=[]\ncont=0\n") != 0) {
        printf("[FAIL] shtest colon statuses rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 1b. A redirection error aborts the non-interactive shell (2.8.1). */
    rc = run_sh_capture(": > /no_such_dir_zz/o 2>/dev/null; echo AFTER", NULL,
                        0, out, sizeof(out), &len);
    if (rc != 1 || out[0] != '\0') {
        printf("[FAIL] shtest colon redir-error rc=%d out='%s'\n", rc, out);
        return -1;
    }
    (void)unlink("/tmp/sh_colon.out");
    rc = run_sh_capture(": > /tmp/sh_colon.out; echo rc5=$?; "
                        "/boot/ls -l /tmp/sh_colon.out > /dev/null; "
                        "echo done=$?",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "rc5=0\ndone=0\n") != 0) {
        printf("[FAIL] shtest colon valid-redir rc=%d out='%s'\n", rc, out);
        return -1;
    }
    (void)unlink("/tmp/sh_colon.out");

    /* 2. Silent output and no stdin consumption. */
    const char *in = "after-colon\n";
    rc = run_sh_capture(": silent_arg; : ; read r; echo got=$r", in, strlen(in),
                        out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "got=after-colon\n") != 0) {
        printf("[FAIL] shtest colon streams rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 3. EXIT trap still runs after the null command. */
    rc = run_sh_capture("trap 'echo colon_exit_trap' EXIT; :", NULL, 0, out,
                        sizeof(out), &len);
    if (rc != 0 || strcmp(out, "colon_exit_trap\n") != 0) {
        printf("[FAIL] shtest colon exit trap rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 4. Async SIGINT: the default disposition kills the shell. */
    rc = run_sh_kill(": ; sleep 2", SIGINT, 1500, out, sizeof(out));
    if (rc != -1000 - SIGINT) {
        printf("[FAIL] shtest colon default INT rc=%d out='%s'\n", rc, out);
        return -1;
    }

    printf("[OK] sh colon null builtin synopsis, expansion, streams, "
           "signals, and status verified\n");
    return 0;
}
