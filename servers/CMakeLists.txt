##
# @file     CMakeLists.txt
# @brief    Stage 3 Ring 3 system servers and hardware driver services
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

add_subdirectory(sysproc)
add_subdirectory(pipeserv)
add_subdirectory(vfsserv)
add_subdirectory(ttyserv)
add_subdirectory(sockserv)
add_subdirectory(ipcserv)
add_subdirectory(rtcdrv)
add_subdirectory(usbserv)
# netserv builds on both architectures: x86-64 uses the virtio-net PCI backend
# and arm64 uses the BCM2711 DWC2 usb-net backend. blkdrv builds on both
# architectures: x86-64 uses the virtio-blk PCI backend and arm64 uses the
# BCM2711 EMMC2/SDHCI backend.
add_subdirectory(netserv)
add_subdirectory(blkdrv)
