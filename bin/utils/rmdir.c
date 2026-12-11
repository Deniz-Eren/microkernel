/**
 * @file     rmdir.c
 * @brief    POSIX.1-2024 XCU rmdir utility (remove empty directories)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_IPC_0017 */

/* Remove path and then each empty parent component with -p semantics. */
static int remove_parents(const char *path) {
    char *work = strdup(path);
    if (work == NULL) {
        perror("rmdir");
        return 1;
    }
    /* Apply rmdir() to the exact operand before any slash stripping. */
    if (rmdir(path) != 0) {
        perror(path);
        free(work);
        return 1;
    }
    int rc = 0;
    for (;;) {
        size_t len = strlen(work);
        while (len > 0u && work[len - 1u] == '/') {
            work[--len] = '\0';
        }
        char *slash = strrchr(work, '/');
        if (slash == NULL) {
            break;
        }
        *slash = '\0';
        int only_slashes = (work[0] == '\0');
        for (size_t i = 0; work[i] != '\0'; i++) {
            if (work[i] != '/') {
                only_slashes = 0;
                break;
            }
        }
        if (only_slashes) {
            break; /* Stop before the root directory. */
        }
        if (rmdir(work) != 0) {
            perror(work);
            rc = 1;
            break;
        }
    }
    free(work);
    return rc;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int parents = 0;
    opterr = 0;
    int c;
    while ((c = getopt(argc, argv, "p")) != -1) {
        if (c == 'p') {
            parents = 1;
        } else {
            (void)fprintf(stderr, "rmdir: usage: rmdir [-p] dir...\n");
            return 1;
        }
    }
    if (optind >= argc) {
        (void)fprintf(stderr, "rmdir: usage: rmdir [-p] dir...\n");
        return 1;
    }

    int rc = 0;
    for (int i = optind; i < argc; i++) {
        if (parents) {
            if (remove_parents(argv[i]) != 0) {
                rc = 1;
            }
        } else if (rmdir(argv[i]) != 0) {
            perror(argv[i]);
            rc = 1;
        }
    }
    return rc;
}
