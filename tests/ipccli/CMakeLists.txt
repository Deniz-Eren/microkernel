##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 ipccli IPC client test executable
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

microkernel_add_user_executable(ipccli main.c test_ipc_edge.c)
