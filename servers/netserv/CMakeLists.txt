##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 network driver and TCP/IP server (/dev/net)
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

file(GLOB NETSERV_ARCH_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c"
)

microkernel_add_user_executable(netserv
    main.c
    net_proto.c
    ${NETSERV_ARCH_SRCS}
)
target_include_directories(netserv PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
