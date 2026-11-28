##
# @file     CMakeLists.txt
# @brief    Build configuration for the USB protocol state machine test
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

microkernel_add_user_dynamic_executable(usbtest test_usb.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ch9.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/usb_cdc.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ring.c
    ${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.c
)
target_include_directories(usbtest SYSTEM PRIVATE
    ${CMAKE_SOURCE_DIR}/servers/usbserv
)
