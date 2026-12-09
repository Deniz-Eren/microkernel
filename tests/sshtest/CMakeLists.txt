##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 OpenSSH ssh-keygen bootfs test suite
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

microkernel_add_user_executable(sshtest test_ssh.c)
