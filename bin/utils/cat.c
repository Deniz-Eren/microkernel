/**
 * @file     cat.c
 * @brief    POSIX.1-2024 XCU cat utility concatenating files to stdout
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <nl_types.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_LIBC_0005 */

#define CAT_MSG_SET 1
#define CAT_MSG_IO_ERR 1
#define CAT_MSG_WRITE_ERR 2
#define CAT_MSG_USAGE 3

/*
 * copy_fd() copies one input descriptor to stdout. It writes each chunk as soon
 * as the read returns, which gives the -u "without delay" behavior.
 */
static int copy_fd(int fd, const char *label, nl_catd catd) {
    char buf[512];
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n == 0) {
            return 0;
        }
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            int err = errno;
            const char *fmt =
                catgets(catd, CAT_MSG_SET, CAT_MSG_IO_ERR, "cat: %s: %s\n");
            fprintf(stderr, fmt, label, strerror(err));
            return 1;
        }
        ssize_t off = 0;
        while (off < n) {
            ssize_t w = write(STDOUT_FILENO, buf + off, (size_t)(n - off));
            if (w <= 0) {
                if (w < 0 && errno == EINTR) {
                    continue;
                }
                int err = (w < 0) ? errno : EIO;
                const char *fmt = catgets(catd, CAT_MSG_SET, CAT_MSG_WRITE_ERR,
                                          "cat: write error: %s\n");
                fprintf(stderr, fmt, strerror(err));
                return 1;
            }
            off += w;
        }
    }
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    nl_catd catd = catopen("cat", NL_CAT_LOCALE);

    int opt;
    while ((opt = getopt(argc, argv, "u")) != -1) {
        if (opt != 'u') {
            const char *usage = catgets(catd, CAT_MSG_SET, CAT_MSG_USAGE,
                                        "cat: usage: cat [-u] [file...]\n");
            fputs(usage, stderr);
            if (catd != (nl_catd)-1) {
                (void)catclose(catd);
            }
            return 2;
        }
        /* copy_fd() already writes each read chunk without delay. */
    }

    int status = 0;
    if (optind >= argc) {
        status = copy_fd(STDIN_FILENO, "-", catd);
        if (catd != (nl_catd)-1) {
            (void)catclose(catd);
        }
        return status;
    }

    for (int i = optind; i < argc; i++) {
        if (strcmp(argv[i], "-") == 0) {
            /* Reuse the open stdin at each '-' operand, no reopen. */
            if (copy_fd(STDIN_FILENO, "-", catd) != 0) {
                status = 1;
            }
            continue;
        }
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) {
            int err = errno;
            const char *fmt =
                catgets(catd, CAT_MSG_SET, CAT_MSG_IO_ERR, "cat: %s: %s\n");
            fprintf(stderr, fmt, argv[i], strerror(err));
            status = 1;
            continue;
        }
        if (copy_fd(fd, argv[i], catd) != 0) {
            status = 1;
        }
        (void)close(fd);
    }
    if (catd != (nl_catd)-1) {
        (void)catclose(catd);
    }
    return status;
}
