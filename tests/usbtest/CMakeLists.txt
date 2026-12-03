##
# @file     CMakeLists.txt
# @brief    Build configuration for the USB protocol state machine test
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

set(USBTEST_SRCS
    test_usb.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ch9.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/usb_cdc.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ring.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.c
)

if(MICROKERNEL_ARCH STREQUAL "arm64")
    # The arm64 build has no shared libc.so: link the USB protocol state machine
    # test statically against libc.a.
    microkernel_add_user_executable(usbtest ${USBTEST_SRCS})
else()
    microkernel_add_user_dynamic_executable(usbtest ${USBTEST_SRCS})
endif()
target_include_directories(usbtest SYSTEM PRIVATE
    ${CMAKE_SOURCE_DIR}/servers/usbserv
)
