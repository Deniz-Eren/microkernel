/**
 * @file     sleep.c
 * @brief    POSIX.1-2024 XCU sleep utility (suspend for a given duration)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* need:: COMP_LIBC_0008 */

static volatile sig_atomic_t g_got_alrm;

static void alrm_handler(int sig) {
    (void)sig;
    g_got_alrm = 1;
}

static void usage(void) {
    (void)fprintf(stderr, "sleep: usage: sleep time\n");
}

/* Accept only a non-negative decimal integer of ASCII digits. */
static int parse_time(const char *s, long *out) {
    if (s == NULL || s[0] == '\0') {
        return 0;
    }
    long acc = 0;
    for (const char *p = s; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            return 0;
        }
        long digit = *p - '0';
        if (acc > (LONG_MAX - digit) / 10) {
            return 0;
        }
        acc = acc * 10 + digit;
    }
    *out = acc;
    return 1;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    opterr = 0;
    int opt = 0;
    while ((opt = getopt(argc, argv, "")) != -1) {
        (void)opt;
        usage();
        return 1;
    }
    if (argc - optind != 1) {
        usage();
        return 1;
    }
    long seconds = 0;
    if (!parse_time(argv[optind], &seconds)) {
        (void)fprintf(stderr, "sleep: invalid time: %s\n", argv[optind]);
        return 1;
    }
    if (seconds == 0) {
        return 0;
    }
    struct sigaction old_alrm = {0};
    if (sigaction(SIGALRM, NULL, &old_alrm) != 0) {
        (void)perror("sleep");
        return 1;
    }
    if (old_alrm.sa_handler != SIG_IGN) {
        struct sigaction act = {0};
        act.sa_handler = alrm_handler;
        sigemptyset(&act.sa_mask);
        act.sa_flags = 0; /* No SA_RESTART: SIGALRM must interrupt nanosleep. */
        if (sigaction(SIGALRM, &act, NULL) != 0) {
            (void)perror("sleep");
            return 1;
        }
    }
    struct timespec req = {.tv_sec = (time_t)seconds, .tv_nsec = 0};
    for (;;) {
        if (g_got_alrm) {
            return 0;
        }
        struct timespec rem = {0};
        if (nanosleep(&req, &rem) == 0) {
            return 0;
        }
        if (errno != EINTR) {
            (void)perror("sleep");
            return 1;
        }
        if (g_got_alrm) {
            return 0;
        }
        req = rem;
    }
}
