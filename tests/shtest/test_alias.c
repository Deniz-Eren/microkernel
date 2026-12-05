/**
 * @file     test_alias.c
 * @brief    QEMU test for the POSIX.1-2024 XCU alias regular built-in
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

/* need:: VER_LIBC_0044 */

int test_alias_posix_interface(void) {
    char out[1024];
    ssize_t len = 0;

    /* 1. Synopsis operands: define, invoke with expansion, name operand
     * output, redefine, and exit status. */
    int rc = run_sh_capture("alias ll='echo aliased'; ll one two; alias ll; "
                            "alias ll='echo redefined'; ll; echo rc=$?",
                            NULL, 0, out, sizeof(out), &len);
    if (rc != 0 ||
        strcmp(out, "aliased one two\nll='echo aliased'\nredefined\nrc=0\n") !=
            0) {
        printf("[FAIL] shtest alias operands rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 2. No operands: write every definition in a format that is suitable
     * for reinput to the shell, and source the captured list. */
    rc = run_sh_capture("alias b='echo beta'; alias a='echo alpha'; "
                        "alias > /tmp/al_list; /boot/cat /tmp/al_list; "
                        ". /tmp/al_list; b; a; /boot/rm /tmp/al_list",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strstr(out, "a='echo alpha'\n") == NULL ||
        strstr(out, "b='echo beta'\n") == NULL ||
        strstr(out, "beta\nalpha\n") == NULL) {
        printf("[FAIL] shtest alias listing rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 3. Unknown name operand: diagnostic on stderr only and status >0. */
    rc = run_sh_capture("alias nosuch 2>/tmp/al_err; rc=$?; "
                        "/boot/cat /tmp/al_err; echo rc=$rc; "
                        "/boot/rm /tmp/al_err",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "alias: nosuch: not found\nrc=1\n") != 0) {
        printf("[FAIL] shtest alias unknown-name rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 3b. A definition next to an unknown name still takes effect. */
    rc = run_sh_capture("alias keep='echo kept'; alias keep gone; echo rc=$?; "
                        "keep",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "keep='echo kept'\nrc=1\nkept\n") != 0) {
        printf("[FAIL] shtest alias mixed-names rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 4. No options exist, so -- ends the options and option-like words are
     * plain names (the Issue 8 xargs example). */
    rc = run_sh_capture("alias -- -0='-0 '; alias -0; alias -0=ok; alias -0; "
                        "echo rc=$?",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "-0='-0 '\n-0='ok'\nrc=0\n") != 0) {
        printf("[FAIL] shtest alias end-of-options rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 5. Empty value, and single-quote output quoting that is suitable for
     * reinput to the shell. */
    rc = run_sh_capture("alias e=; alias e; e; echo erc=$?; "
                        "alias odd='echo a'\\''b'; alias odd > /tmp/al_q; "
                        ". /tmp/al_q; alias odd; "
                        "/boot/rm /tmp/al_q; "
                        "alias dq='echo \"hi there\"'; dq; alias dq",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "e=''\nerc=0\nodd='echo a'\\''b'\nhi there\n"
                               "dq='echo \"hi there\"'\n") != 0) {
        printf("[FAIL] shtest alias quoting rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 6. A quoted command name is never alias-substituted. */
    rc = run_sh_capture("alias qa='echo bad'; 'qa' 2>/dev/null; echo rc=$?",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "rc=127\n") != 0) {
        printf("[FAIL] shtest alias quoted-name rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 7. The definition affects the current shell and its subshells but not
     * the environment of a utility or a parent shell. */
    rc = run_sh_capture("alias s='echo sub'; (s); s; s=/boot/false; s; "
                        "echo rc=$?",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "sub\nsub\nsub\nrc=0\n") != 0) {
        printf("[FAIL] shtest alias subshell rc=%d out='%s'\n", rc, out);
        return -1;
    }
    rc = run_sh_capture("(alias inner=x); alias inner 2>/dev/null; echo rc=$?",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "rc=1\n") != 0) {
        printf("[FAIL] shtest alias subshell-leak rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 8. The V1_chap08 internationalization environment variables. */
    rc = run_sh_capture("export LANG=C LC_ALL=C LC_CTYPE=C LC_MESSAGES=C; "
                        "alias en='echo env'; en ok",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "env ok\n") != 0) {
        printf("[FAIL] shtest alias env rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 9. stdin is not used, and stdout stays clean of diagnostics. */
    const char *in = "stream-line\n";
    rc = run_sh_capture("alias rd=ok; read r; echo got=$r; "
                        "alias rd 2>/tmp/al_e2; /boot/test ! -s /tmp/al_e2 && "
                        "echo stderr_empty; /boot/rm /tmp/al_e2",
                        in, strlen(in), out, sizeof(out), &len);
    if (rc != 0 ||
        strcmp(out, "got=stream-line\nrd='ok'\nstderr_empty\n") != 0) {
        printf("[FAIL] shtest alias streams rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 10. Alias substitution in a pipeline command position. */
    rc = run_sh_capture("alias p='echo piped'; echo x | p", NULL, 0, out,
                        sizeof(out), &len);
    if (rc != 0 || strcmp(out, "piped\n") != 0) {
        printf("[FAIL] shtest alias pipeline rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 11. Asynchronous events use the default dispositions. */
    rc = run_sh_kill("alias sl='sleep 5'; sl", SIGINT, 600, out, sizeof(out));
    if (rc != -1000 - SIGINT) {
        printf("[FAIL] shtest alias default INT rc=%d out='%s'\n", rc, out);
        return -1;
    }

    printf("[OK] sh alias builtin operands, options, quoting, environment, "
           "streams, signals, and statuses verified\n");
    return 0;
}
