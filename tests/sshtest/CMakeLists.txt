##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 OpenSSH ssh-keygen bootfs test suite
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

if(MICROKERNEL_BUILD_OPENSSH)
    microkernel_add_user_executable(sshtest test_ssh.c)

    if(NOT MICROKERNEL_COVERAGE)
        add_test(
            NAME ipc.openssh_abi
            COMMAND
                "${Python3_EXECUTABLE}"
                "${CMAKE_SOURCE_DIR}/tests/boot/test_openssh.py"
                --sysroot "${SYSROOT_DIR}"
                --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
                --elf-machine "${MICROKERNEL_ELF_MACHINE_NAME}"
                --readelf llvm-readelf
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        )
        set_tests_properties(
            ipc.openssh_abi
            PROPERTIES LABELS "ipc;ssh"
        )
    endif()
endif()
