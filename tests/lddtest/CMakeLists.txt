##
# @file     CMakeLists.txt
# @brief    Build configuration for the /boot/ld.so ldd and ldconfig test
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# Dynamic driver: forks children that exec /boot/ldd in ldd trace mode, execs a
# dynamic executable with LD_TRACE_LOADED_OBJECTS=1, and runs /boot/ldconfig.
# The x86-64 driver traces the Group A port images (zlibtest, openssltest, and
# sshd); the arm64 driver traces dlsoctest_dyn until the Group A ports land.
if(MICROKERNEL_ARCH STREQUAL "arm64")
    set(lddtest_src test_ldd_arm64.c)
else()
    set(lddtest_src test_ldd.c)
endif()
microkernel_add_user_dynamic_executable(lddtest ${lddtest_src})
