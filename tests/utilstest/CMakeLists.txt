##
# @file     CMakeLists.txt
# @brief    Build configuration for Ring 3 POSIX Base headers and utilities test
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

microkernel_add_user_executable(utilstest test_utils.c test_cat.c
                                test_basename.c test_dirname.c test_cmp.c
                                test_cksum.c test_comm.c test_cut.c
                                test_paste.c test_tee.c test_uniq.c
                                test_env.c test_expand.c test_false.c
                                test_head.c test_unexpand.c test_wc.c
                                test_split.c test_tail.c test_tr.c
                                test_uname.c test_sleep.c test_tsort.c
                                test_true.c test_tty.c test_readlink.c
                                test_realpath.c test_rmdir.c test_mkdir.c
                                test_mkfifo.c test_pathchk.c test_logname.c)
microkernel_add_user_shared_library(dltest BOOT_NAME libdltest.so dlplugin.c)
