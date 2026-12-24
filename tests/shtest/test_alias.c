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

    /* 2. No operands: write every definition in a format suitable for reinput
     * to the shell, clear all aliases, and restore them from the output. */
    rc = run_sh_capture("alias b='echo beta'; alias a='echo alpha'; "
                        "alias > /tmp/al_list; /boot/cat /tmp/al_list; "
                        "unalias -a; "
                        "while read -r def; do eval \"alias -- $def\"; "
                        "done < /tmp/al_list; "
                        "b; a; /boot/rm /tmp/al_list",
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

    /* 4. No options exist, so -- ends options (with status 0 and empty stderr)
     * and non-identifier names such as -0 work as operands and commands; empty
     * alias names (=val) are rejected. */
    rc = run_sh_capture(
        "alias -- -0='echo dash0' 2>/tmp/al_dd.err; rc1=$?; "
        "alias -0; -0; alias -0=ok; alias -0; "
        "alias -- 2>>/tmp/al_dd.err >/tmp/al_dd.out; rc2=$?; "
        "/boot/test ! -s /tmp/al_dd.err && echo dd_err_empty; "
        "/boot/grep -q \"^-0='ok'\\$\" /tmp/al_dd.out && echo dd_listed; "
        "alias =bad 2>/tmp/al_bad.err; rc3=$?; "
        "/boot/test -s /tmp/al_bad.err && echo bad_diag; "
        "/boot/rm /tmp/al_dd.err /tmp/al_dd.out /tmp/al_bad.err; "
        "echo rcs=$rc1,$rc2,$rc3",
        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "-0='echo dash0'\ndash0\n-0='ok'\ndd_err_empty\n"
                               "dd_listed\nbad_diag\nrcs=0,0,1\n") != 0) {
        printf("[FAIL] shtest alias end-of-options rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 5. Empty value after a failing command still exits 0; single-quote
     * escaping survives unalias + eval reinput verbatim. */
    rc = run_sh_capture("alias e=; alias e; /boot/false; e; echo erc=$?; "
                        "alias odd='echo \"a'\\''b\"'; "
                        "saved=$(alias odd); unalias odd; "
                        "eval \"alias -- $saved\"; odd; alias odd; "
                        "alias dq='echo \"hi there\"'; dq; alias dq",
                        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "e=''\nerc=0\na'b\nodd='echo \"a'\\''b\"'\n"
                               "hi there\ndq='echo \"hi there\"'\n") != 0) {
        printf("[FAIL] shtest alias quoting rc=%d out='%s'\n", rc, out);
        return -1;
    }

    /* 5b. XCU 2.3.1: self-recursion stops after one expansion (both same-list
     * and lex-time eval), mutual recursion stops, trailing-blank and empty
     * aliases chain to the next word, and outer redirections + prefix
     * assignments remain attached to expanded and empty aliases. */
    rc = run_sh_capture(
        "alias echo='echo hi'; echo world; eval 'echo eval_ok'; unalias echo; "
        "alias ma='echo A; mb'; alias mb='echo B; ma'; ma 2>/dev/null; "
        "echo mrc=$?; "
        "unalias ma mb; "
        "alias ch1='echo '; alias ch2='chained'; ch1 ch2; "
        "alias chA='chB'; alias chB='echo '; alias chC='deep'; chA chC; "
        "alias emp=; alias nxt='echo after_emp'; emp nxt; "
        "E_VAR=set_on_emp emp; echo evar=$E_VAR; "
        "emp > /tmp/al_emp; /boot/test -f /tmp/al_emp && echo emp_redir; "
        "/boot/rm /tmp/al_emp; "
        "alias wr='echo redir_ok'; wr > /tmp/al_red; "
        "/boot/cat /tmp/al_red; /boot/rm /tmp/al_red; "
        "alias penv='/boot/sh -c \"echo \\$AL_X\"'; "
        "AL_X=42 penv",
        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 ||
        strcmp(out,
               "hi world\nhi eval_ok\nA\nB\nmrc=127\nchained\ndeep\n"
               "after_emp\nevar=set_on_emp\nemp_redir\nredir_ok\n42\n") != 0) {
        printf("[FAIL] shtest alias xcu231 rc=%d out='%s'\n", rc, out);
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

    /* 8. V1_chap08 environment variables + live NLSPATH (%L/%N) catalog. */
    FILE *mf = fopen("/tmp/al_loc.msg", "w");
    if (!mf) {
        printf("[FAIL] shtest alias NLSPATH msg open failed\n");
        return -1;
    }
    fputs("$set 1\n1 ALIASLOC %s\n", mf);
    (void)fclose(mf);
    rc = run_sh_capture(
        "/bin/gencat /tmp/al_C.UTF-8_alias.cat /tmp/al_loc.msg && "
        "export LANG=C LC_ALL= LC_CTYPE=UTF-8 LC_MESSAGES=C.UTF-8 "
        "NLSPATH=/tmp/al_%L_%N.cat; "
        "alias en='echo env'; en ok; "
        "alias no_such_loc 2>/tmp/al_loc.err; echo lrc=$?; "
        "/boot/cat /tmp/al_loc.err; "
        "/boot/rm /tmp/al_loc.msg /tmp/al_C.UTF-8_alias.cat /tmp/al_loc.err",
        NULL, 0, out, sizeof(out), &len);
    if (rc != 0 || strcmp(out, "env ok\nlrc=1\nALIASLOC no_such_loc\n") != 0) {
        printf("[FAIL] shtest alias env/NLSPATH rc=%d out='%s'\n", rc, out);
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
    rc = run_sh_kill("alias sl='sleep 5'; sl", SIGINT, 1500, out, sizeof(out));
    if (rc != -1000 - SIGINT) {
        printf("[FAIL] shtest alias default INT rc=%d out='%s'\n", rc, out);
        return -1;
    }

    printf("[OK] sh alias builtin operands, options, quoting, environment, "
           "streams, signals, and statuses verified\n");
    return 0;
}
