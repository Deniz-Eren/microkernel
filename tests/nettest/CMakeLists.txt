##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 NIC and TCP/IP/loopback test suite
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

microkernel_add_user_executable(nettest test_net.c)
if(MICROKERNEL_ARCH STREQUAL "x86-64")
    target_compile_definitions(nettest PRIVATE NETTEST_NIC_NAME="virtio-net")
else()
    target_compile_definitions(nettest PRIVATE NETTEST_NIC_NAME="usb-net")
endif()
