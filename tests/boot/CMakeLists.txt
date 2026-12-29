##
# @file     CMakeLists.txt
# @brief    Freestanding arm64 el0test target and QEMU boot/integration CTests
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

#------------------------------------------------------------------------------
# arm64 EL0 bring-up: freestanding svc #0 test binary packed into boot.tar. The
# explicit flags keep it uninstrumented in coverage builds, and the arm64 boot
# halts without it.
#------------------------------------------------------------------------------
if((MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_DYNLOADER_SUPPORTED)
   AND MICROKERNEL_ARCH STREQUAL "arm64")
    add_executable(el0test EXCLUDE_FROM_ALL
        ${CMAKE_CURRENT_SOURCE_DIR}/arch/arm64/test_el0.c
    )
    target_compile_options(el0test PRIVATE
        -ffreestanding
        -nostdlib
        -fno-builtin
        -fno-stack-protector
        -fno-pic
        -fno-pie
        -fno-asynchronous-unwind-tables
        ${MICROKERNEL_USER_ARCH_CFLAGS}
        -Wall
        -Wextra
        -Werror
    )
    target_link_options(el0test PRIVATE
        -nostdlib
        -static
        --no-pie
        --build-id=none
        -e _start
        --image-base=0x400000
        -zmax-page-size=4096
        -zseparate-loadable-segments
    )
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "el0test=$<TARGET_FILE:el0test>")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS el0test)
endif()

if(MICROKERNEL_BUILD_HOST_TESTS AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME boot.harness_unit
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_qemu_harness.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        boot.harness_unit
        PROPERTIES LABELS "boot;unit" TIMEOUT 60
    )
endif()

#------------------------------------------------------------------------------
# x86-64 QEMU boot, persistence, SMP, networking, and OpenSSH CTests
#------------------------------------------------------------------------------
if(MICROKERNEL_ARCH STREQUAL "x86-64" AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME boot.x86_64_v3
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_x86_64_v3.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
            --libc "${SYSROOT_DIR}/usr/lib/libc.a"
            --simdtest "$<TARGET_FILE:simdtest>"
            --objdump "${CMAKE_OBJDUMP}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        boot.x86_64_v3
        PROPERTIES LABELS "boot;arch"
    )
    add_test(
        NAME boot.x86_64
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/../test_runner.py"
            --arch x86-64
            --iso "${CMAKE_BINARY_DIR}/microkernel-test.iso"
            --timeout 300
            --expect-file "${CMAKE_SOURCE_DIR}/scripts/qemu-expects.txt"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        boot.x86_64
        PROPERTIES LABELS "boot;arch" TIMEOUT 600
    )
    add_test(
        NAME ipc.blk_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_blk_persist.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.blk_persist
        PROPERTIES LABELS "ipc;blk"
    )
    add_test(
        NAME ipc.vfs_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_ext2_persist.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.vfs_persist
        PROPERTIES LABELS "ipc;vfs"
    )
    add_test(
        NAME proc.smp_cores
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_smp_cores.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        proc.smp_cores
        PROPERTIES LABELS "proc;smp"
    )
    add_test(
        NAME ipc.net_hostfwd
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_net_hostfwd.py"
            --build-dir "${CMAKE_BINARY_DIR}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.net_hostfwd
        PROPERTIES LABELS "ipc;net"
    )
    if(MICROKERNEL_BUILD_OPENSSH)
        add_test(
            NAME ipc.sshd_e2e
            COMMAND
                "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/test_sshd_e2e.py"
                --build-dir "${CMAKE_BINARY_DIR}"
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        )
        set_tests_properties(
            ipc.sshd_e2e
            PROPERTIES LABELS "ipc;net;ssh"
        )
    endif()
endif()

#------------------------------------------------------------------------------
# arm64 QEMU boot, persistence, SMP, networking, and OpenSSH CTests
#------------------------------------------------------------------------------
if(MICROKERNEL_ARCH STREQUAL "arm64" AND MICROKERNEL_BUILD_USERLAND
   AND MICROKERNEL_BUILD_OPENSSH AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME ipc.sshd_e2e_arm64
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_sshd_e2e.py"
            --build-dir "${CMAKE_BINARY_DIR}"
            --arch arm64
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.sshd_e2e_arm64
        PROPERTIES LABELS "ipc;net;ssh" TIMEOUT 1800
    )
endif()

if(MICROKERNEL_ARCH STREQUAL "arm64" AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME ipc.net_hostfwd_arm64
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_net_hostfwd_arm64.py"
            --build-dir "${CMAKE_BINARY_DIR}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.net_hostfwd_arm64
        PROPERTIES LABELS "ipc;net" TIMEOUT 1200
    )
endif()

if(MICROKERNEL_ARCH STREQUAL "arm64" AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME boot.arm64
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/../test_runner.py"
            --arch arm64
            --kernel "${CMAKE_BINARY_DIR}/kernel-test.elf"
            --qemu qemu-system-aarch64
            --timeout 2400
            --expect-file "${CMAKE_SOURCE_DIR}/scripts/qemu-expects.txt"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        boot.arm64
        PROPERTIES LABELS "boot;arch" TIMEOUT 2700
    )
    add_test(
        NAME proc.smp_cores
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/../test_runner.py"
            --arch arm64
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
            --qemu qemu-system-aarch64
            --timeout 900
            --expect
            "\\[microkernel\\] Microkernel \\(arm64, ARM64\\) booting"
            --expect "\\[OK\\] arm64 PM watchdog armed"
            --expect
            "\\[sched\\] 256-level SMP bitmap scheduler ready \\(fpu=528"
            --expect "\\[OK\\] SMP online: 4 CPUs ready"
            --expect "\\[OK\\] SMP SysStats reports 4 online CPUs"
            --expect "\\[OK\\] SMP multi-core atomic ping-pong"
            --expect "\\[OK\\] SMP concurrent futex, mutex, condvar, and sem"
            --expect "\\[OK\\] SMP concurrent PMM, VMM, TLB shootdown, and COW"
            --expect "\\[OK\\] SMP concurrent IPC and XSAVE/FMA isolation"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        proc.smp_cores
        PROPERTIES LABELS "proc;smp" TIMEOUT 1200
    )
    add_test(
        NAME ipc.blk_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_blk_persist.py"
            --arch arm64
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.blk_persist
        PROPERTIES LABELS "ipc;blk" TIMEOUT 1800
    )
    add_test(
        NAME ipc.vfs_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_ext2_persist.py"
            --arch arm64
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.vfs_persist
        PROPERTIES LABELS "ipc;vfs" TIMEOUT 1800
    )
endif()
