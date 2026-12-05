/**
 * @file     test_sh.h
 * @brief    Shared helpers and per-built-in test declarations for shtest
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef TEST_SH_H
#define TEST_SH_H

#include <stddef.h>
#include <sys/types.h>

/* need:: VER_LIBC_0007 VER_LIBC_0042 VER_LIBC_0043 VER_LIBC_0044 */

int run_sh_capture(const char *script, const void *stdin_data, size_t stdin_len,
                   char *out, size_t out_cap, ssize_t *out_len);
int run_sh_kill(const char *script, int sig, int delay_ms, char *out,
                size_t out_cap);

int test_dot_posix_interface(void);
int test_colon_posix_interface(void);
int test_alias_posix_interface(void);

#endif /* TEST_SH_H */
