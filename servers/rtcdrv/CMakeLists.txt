##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 RTC user-space device driver
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

file(GLOB RTCDRV_ARCH_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c"
)

microkernel_add_user_executable(rtcdrv
    ${RTCDRV_ARCH_SRCS}
)
target_include_directories(rtcdrv PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
