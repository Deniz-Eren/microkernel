/**
 * @file     basename.c
 * @brief    POSIX.1-2024 XCU basename utility (return non-directory portion)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <nl_types.h>
#include <stdio.h>
#include <string.h>

/* need:: COMP_IPC_0017 */

#define BN_MSG_SET 1
#define BN_MSG_USAGE 1

/* emit() writes one result line and reports stdout write failures. */
static int emit(const char *s) {
    (void)fputs(s, stdout);
    (void)fputc('\n', stdout);
    if (fflush(stdout) != 0 || ferror(stdout) != 0) {
        return 1;
    }
    return 0;
}

/*
 * main() applies the XCU basename steps to the string operand. It removes the
 * directory prefix and an optional matching suffix operand, then writes the
 * result with a newline.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    nl_catd catd = catopen("basename", NL_CAT_LOCALE);

    int idx = 1;
    if (idx < argc && strcmp(argv[idx], "--") == 0) {
        idx++;
    }
    int rem = argc - idx;
    if (rem < 1 || rem > 2) {
        const char *usage = catgets(catd, BN_MSG_SET, BN_MSG_USAGE,
                                    "basename: usage: basename string "
                                    "[suffix]");
        (void)fprintf(stderr, "%s\n", usage);
        if (catd != (nl_catd)-1) {
            (void)catclose(catd);
        }
        return 2;
    }

    char *s = argv[idx];
    const char *suf = (rem == 2) ? argv[idx + 1] : NULL;
    size_t len = strlen(s);
    if (len == 0u) {
        /* A null string result is unspecified as '.' or a null string. */
        int st = emit("");
        if (catd != (nl_catd)-1) {
            (void)catclose(catd);
        }
        return st;
    }

    int all_slash = 1;
    for (size_t i = 0; i < len; i++) {
        if (s[i] != '/') {
            all_slash = 0;
            break;
        }
    }
    if (all_slash) {
        int st = emit("/");
        if (catd != (nl_catd)-1) {
            (void)catclose(catd);
        }
        return st;
    }

    while (len > 0u && s[len - 1u] == '/') {
        len--;
    }
    s[len] = '\0';
    char *base = s;
    for (size_t i = 0; i < len; i++) {
        if (s[i] == '/') {
            base = s + i + 1u;
        }
    }

    if (suf != NULL && suf[0] != '\0') {
        size_t blen = strlen(base);
        size_t slen = strlen(suf);
        if (blen > slen && strcmp(base + blen - slen, suf) == 0) {
            base[blen - slen] = '\0';
        }
    }
    int status = emit(base);
    if (catd != (nl_catd)-1) {
        (void)catclose(catd);
    }
    return status;
}
