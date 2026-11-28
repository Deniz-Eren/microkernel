##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 DWC2 USB device server
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

microkernel_add_user_executable(usbserv
    main.c
    dwc2.c
    board_bcm2711.c
    usb_ch9.c
    usb_cdc.c
    usb_ring.c
)
