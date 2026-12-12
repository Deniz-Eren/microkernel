##
# @file     CMakeLists.txt
# @brief    Top-level test orchestrator for Ring 0, Ring 3, host, and CTest
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# Ring 0 verification kernel (kernel-test.elf) linked from shared kernel_objs.
add_subdirectory(kernel)

if(MICROKERNEL_BUILD_USERLAND)
    add_subdirectory(ipccli)
    add_subdirectory(sigtest)
    add_subdirectory(proctest)
    add_subdirectory(drvtest)
    add_subdirectory(timetest)
    add_subdirectory(pthreadtest)
    add_subdirectory(forkpipetest)
    add_subdirectory(aiotest)
    add_subdirectory(canceltest)
    add_subdirectory(libctest)
    add_subdirectory(heaptest)
    add_subdirectory(vfstest)
    add_subdirectory(shmtest)
    add_subdirectory(ttytest)
    add_subdirectory(stdiotest)
    add_subdirectory(socktest)
    add_subdirectory(shtest)
    add_subdirectory(utilstest)
    add_subdirectory(jobtest)
    add_subdirectory(simdtest)
    add_subdirectory(mathtest)
    add_subdirectory(sshtest)
    add_subdirectory(dlsoctest)
    add_subdirectory(dynlibctest)
    add_subdirectory(lddtest)
    add_subdirectory(stresstest)
    # The zlib, OpenSSL, tzcode, and tar sysroot port tests run on both x86-64
    # and arm64.
    add_subdirectory(zlibtest)
    add_subdirectory(openssltest)
    add_subdirectory(tztest)
    add_subdirectory(tartest)
    # Network, storage, and SMP suites run on both architectures.
    add_subdirectory(nettest)
    add_subdirectory(blktest)
    add_subdirectory(ext2test)
    add_subdirectory(smptest)
    add_subdirectory(posix)
    add_subdirectory(sdk)
endif()

# usbtest owns both the Ring 3 usbtest binary (when userland is enabled) and the
# host-side usb.host CTest.
add_subdirectory(usbtest)

if(MICROKERNEL_BUILD_HOST_TESTS AND NOT MICROKERNEL_COVERAGE)
    add_subdirectory(coverage)
    add_subdirectory(arch)
    add_subdirectory(hil)
endif()

# Boot and integration CTests (plus arm64 freestanding el0test).
add_subdirectory(boot)
