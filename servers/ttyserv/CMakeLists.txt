##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 serial TTY server (/dev/tty)
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

file(GLOB TTYSERV_ARCH_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c"
)

microkernel_add_user_executable(ttyserv
    main.c
    ${TTYSERV_ARCH_SRCS}
)
target_include_directories(ttyserv PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
