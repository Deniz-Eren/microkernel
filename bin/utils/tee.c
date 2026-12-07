/**
 * @file     tee.c
 * @brief    Ring 3 tee utility targeting POSIX.1-2024 XCU (-a, -i)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* need:: COMP_LIBC_0020 */

#define TEE_BUFSZ 8192

/* usage() writes the usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr, "tee: usage: tee [-ai] [file ...]\n");
}

/*
 * write_all() writes the full buffer to fd with unbuffered write() calls. It
 * retries after EINTR and handles partial writes. It returns 0 on success and
 * -1 on a write error.
 */
static int write_all(int fd, const char *buf, size_t len) {
    size_t off = 0u;
    while (off < len) {
        ssize_t w = write(fd, buf + off, len - off);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (w == 0) {
            errno = EIO;
            return -1;
        }
        off += (size_t)w;
    }
    return 0;
}

/*
 * main() copies stdin to stdout and to each file operand with unbuffered I/O.
 * The -a option appends to the output files and the default truncates them. The
 * -i option ignores SIGINT. A leading -- ends option processing. A - operand is
 * a literal file name and never means stdout. An open, write, or close error on
 * one output file gives a perror() diagnostic, disables only that file, and
 * lets the copy continue. A write error on stdout disables stdout the same way.
 * A read error on stdin gives a perror("stdin") diagnostic and status 1.
 */
int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int append = 0;
    int ignore_int = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "ai")) != -1) {
        switch (opt) {
        case 'a':
            append = 1;
            break;
        case 'i':
            ignore_int = 1;
            break;
        default:
            usage();
            return 1;
        }
    }
    if (ignore_int) {
        struct sigaction sa = {0};
        sa.sa_handler = SIG_IGN;
        sigemptyset(&sa.sa_mask);
        if (sigaction(SIGINT, &sa, NULL) != 0) {
            perror("sigaction");
            return 1;
        }
    }

    int nfiles = argc - optind;
    int *fds = NULL;
    int rc = 0;
    int open_flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
    if (nfiles > 0) {
        fds = (int *)calloc((size_t)nfiles, sizeof(int));
        if (!fds) {
            return 1;
        }
        for (int i = 0; i < nfiles; i++) {
            fds[i] = open(argv[optind + i], open_flags, 0666u);
            if (fds[i] < 0) {
                perror(argv[optind + i]);
                rc = 1;
            }
        }
    }

    int out_ok = 1;
    char buf[TEE_BUFSZ];
    for (;;) {
        ssize_t got = read(STDIN_FILENO, buf, sizeof(buf));
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("stdin");
            rc = 1;
            break;
        }
        if (got == 0) {
            break;
        }
        size_t len = (size_t)got;
        if (out_ok) {
            if (write_all(STDOUT_FILENO, buf, len) != 0) {
                perror("stdout");
                out_ok = 0;
                rc = 1;
            }
        }
        for (int i = 0; i < nfiles; i++) {
            if (fds[i] >= 0) {
                if (write_all(fds[i], buf, len) != 0) {
                    perror(argv[optind + i]);
                    (void)close(fds[i]);
                    fds[i] = -1;
                    rc = 1;
                }
            }
        }
    }

    for (int i = 0; i < nfiles; i++) {
        if (fds[i] >= 0) {
            if (close(fds[i]) != 0) {
                perror(argv[optind + i]);
                rc = 1;
            }
        }
    }
    free(fds);
    return rc;
}
