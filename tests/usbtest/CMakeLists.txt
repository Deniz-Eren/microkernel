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

if(MICROKERNEL_BUILD_USERLAND)
    if(MICROKERNEL_ARCH STREQUAL "arm64")
        # Link the arm64 USB protocol state machine test statically.
        microkernel_add_user_executable(usbtest ${USBTEST_SRCS})
    else()
        microkernel_add_user_dynamic_executable(usbtest ${USBTEST_SRCS})
    endif()
    target_include_directories(usbtest SYSTEM PRIVATE
        ${CMAKE_SOURCE_DIR}/servers/usbserv
    )
endif()

if(MICROKERNEL_BUILD_HOST_TESTS AND NOT MICROKERNEL_COVERAGE)
    microkernel_add_host_test(usb_host_test
        TEST_NAME usb.host
        INCLUDES "${CMAKE_SOURCE_DIR}/servers/usbserv"
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/test_usb.c"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ch9.c"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_cdc.c"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ring.c"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.c"
        ARM64_SYNTAX_SRCS
            "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ch9.c"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_cdc.c"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ring.c"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.c"
        DEPENDS
            "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.h"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2_regs.h"
            "${CMAKE_SOURCE_DIR}/servers/usbserv/usb.h"
        LABELS "usb"
    )
endif()
