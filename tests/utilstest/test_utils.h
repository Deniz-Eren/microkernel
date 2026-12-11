/**
 * @file     test_utils.h
 * @brief    Shared helpers and per-utility test declarations for utilstest
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <stddef.h>

/* need:: VER_LIBC_0008 VER_LIBC_0041 VER_LIBC_0045 VER_LIBC_0047 */
/* need:: VER_LIBC_0048 VER_LIBC_0049 VER_LIBC_0050 VER_LIBC_0051 */
/* need:: VER_LIBC_0052 VER_LIBC_0053 VER_LIBC_0054 VER_LIBC_0055 */
/* need:: VER_LIBC_0056 VER_LIBC_0057 VER_LIBC_0058 VER_LIBC_0059 */
/* need:: VER_LIBC_0060 */
/* need:: VER_LIBC_0061 VER_LIBC_0062 VER_LIBC_0063 */
/* need:: VER_LIBC_0064 */
/* need:: VER_LIBC_0065 VER_LIBC_0066 VER_LIBC_0067 VER_LIBC_0068 */
/* need:: VER_LIBC_0069 */
/* need:: VER_LIBC_0070 */
/* need:: VER_LIBC_0071 */
/* need:: VER_LIBC_0072 */
/* need:: VER_LIBC_0073 */
/* need:: VER_LIBC_0074 VER_LIBC_0075 */

struct util_run {
    int status;
    size_t out_len;
    char out[512];
    char err[256];
};

void util_nap_ms(long ms);
int util_run_capture(const char *exe, char *const argv[], const char *input,
                     struct util_run *res);
int util_write_text_file(const char *path, const char *text);
int util_run_cmd_capture(const char *cmd, char *buf, size_t sz);

int test_cat_utility(void);
int test_basename_utility(void);
int test_dirname_utility(void);
int test_cmp_utility(void);
int test_cksum_utility(void);
int test_comm_utility(void);
int test_cut_utility(void);
int test_paste_utility(void);
int test_tee_utility(void);
int test_uniq_utility(void);
int test_env_utility(void);
int test_expand_utility(void);
int test_false_utility(void);
int test_head_utility(void);
int test_unexpand_utility(void);
int test_wc_utility(void);
int test_split_utility(void);
int test_tail_utility(void);
int test_tr_utility(void);
int test_uname_utility(void);
int test_sleep_utility(void);
int test_tsort_utility(void);
int test_true_utility(void);
int test_tty_utility(void);
int test_readlink_utility(void);
int test_realpath_utility(void);
int test_rmdir_utility(void);
int test_mkdir_utility(void);
int test_mkfifo_utility(void);
int test_pathchk_utility(void);
int test_logname_utility(void);

#endif /* TEST_UTILS_H */
