/**
 * @file     uname.c
 * @brief    Ring 3 uname utility targeting POSIX.1-2024 XCU (-a/-s/-n/-r/-v/-m)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <locale.h>
#include <stdio.h>
#include <sys/utsname.h>
#include <unistd.h>

/* need:: COMP_PROC_0007 */

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fputs("uname: usage: uname [-amnrsv]\n", stderr);
}

int main(int argc, char **argv) {
    unsigned int mask = 0u;
    int opt;
    (void)setlocale(LC_ALL, "");
    opterr = 0;
    while ((opt = getopt(argc, argv, "amnrsv")) != -1) {
        switch (opt) {
        case 'a':
            mask = 0x1Fu;
            break;
        case 's':
            mask |= 0x01u;
            break;
        case 'n':
            mask |= 0x02u;
            break;
        case 'r':
            mask |= 0x04u;
            break;
        case 'v':
            mask |= 0x08u;
            break;
        case 'm':
            mask |= 0x10u;
            break;
        default:
            usage();
            return 1;
        }
    }
    if (optind < argc) {
        usage();
        return 1;
    }
    if (mask == 0u) {
        mask = 0x01u;
    }
    struct utsname u;
    if (uname(&u) < 0) {
        perror("uname");
        return 1;
    }
    const char *fields[5] = {u.sysname, u.nodename, u.release, u.version,
                             u.machine};
    int printed = 0;
    for (int i = 0; i < 5; i++) {
        if (mask & (1u << (unsigned int)i)) {
            if (printed) {
                (void)fputc(' ', stdout);
            }
            (void)fputs(fields[i], stdout);
            printed = 1;
        }
    }
    (void)fputc('\n', stdout);
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        perror("stdout");
        return 1;
    }
    return 0;
}
