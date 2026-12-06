/**
 * @file     dirname.c
 * @brief    POSIX.1-2024 XCU dirname utility (return directory portion)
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

#define DN_MSG_SET 1
#define DN_MSG_USAGE 1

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
 * main() applies the XCU dirname steps to the string operand. It removes the
 * trailing filename component, then writes the directory portion with a
 * newline. A string without '/' or only a trailing-slash component gives '.'.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    nl_catd catd = catopen("dirname", NL_CAT_LOCALE);

    int idx = 1;
    if (idx < argc && strcmp(argv[idx], "--") == 0) {
        idx++;
    }
    int rem = argc - idx;
    if (rem != 1) {
        const char *usage = catgets(catd, DN_MSG_SET, DN_MSG_USAGE,
                                    "dirname: usage: dirname string");
        (void)fprintf(stderr, "%s\n", usage);
        if (catd != (nl_catd)-1) {
            (void)catclose(catd);
        }
        return 2;
    }

    char *s = argv[idx];
    size_t len = strlen(s);
    char *slash = NULL;
    for (char *p = s; *p != '\0'; p++) {
        if (*p == '/') {
            slash = p;
        }
    }

    int status;
    if (slash == NULL) {
        /* The null string and strings without '/' give '.'. */
        status = emit(".");
    } else {
        int all_slash = 1;
        for (char *p = s; *p != '\0'; p++) {
            if (*p != '/') {
                all_slash = 0;
                break;
            }
        }
        if (all_slash) {
            /* Any run of only '/' characters gives '/'. */
            status = emit("/");
        } else {
            while (len > 0u && s[len - 1u] == '/') {
                s[--len] = '\0';
            }
            char *cut = NULL;
            for (char *p = s; *p != '\0'; p++) {
                if (*p == '/') {
                    cut = p;
                }
            }
            if (cut == NULL) {
                /* A trailing-slash-only component gives '.'. */
                status = emit(".");
            } else if (cut == s) {
                /* The parent of a top-level component is the root. */
                status = emit("/");
            } else {
                *cut = '\0';
                /* Trailing non-leading '/' do not count in the result. */
                size_t n = (size_t)(cut - s);
                while (n > 1u && s[n - 1u] == '/') {
                    s[--n] = '\0';
                }
                status = emit(s);
            }
        }
    }

    if (catd != (nl_catd)-1) {
        (void)catclose(catd);
    }
    return status;
}
