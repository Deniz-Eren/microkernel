##
# @file     CMakeLists.txt
# @brief    Arm64 kernel formal verification lifts and vector exports
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

formal_add_llvm_lift(
    NAME kernel_arch_arm64_watchdog
    ARCH arm64
    SOURCE kernel/arch/arm64/watchdog.c
    DEPENDS kernel/arch/arm64/arm64.h
    LEAN_MODULE Extracted.Kernel.Arch.Arm64.Watchdog
)

formal_add_vector_export(
    LEAN_MODULE Design.Kernel.Arch.Arm64.WatchdogExportVectors
    OUTPUT kernel/arch/arm64/watchdog_vectors.h
)
