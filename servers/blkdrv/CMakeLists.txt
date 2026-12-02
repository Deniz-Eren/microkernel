##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 block device driver server (/dev/blk)
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

file(GLOB BLKDRV_ARCH_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c"
)

microkernel_add_user_executable(blkdrv
    main.c
    ${BLKDRV_ARCH_SRCS}
)
target_include_directories(blkdrv PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
