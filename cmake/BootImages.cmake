##
# @file     BootImages.cmake
# @brief    Stage 3 boot.tar archive and Stage 4 x86-64 bootable ISO packaging
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

if(MICROKERNEL_BUILD_USERLAND)
    #--------------------------------------------------------------------------
    # Stage 3: boot.tar (ustar archive of Ring 3 servers, utilities, and tests)
    #--------------------------------------------------------------------------
    get_property(MICROKERNEL_BOOT_MODULES GLOBAL PROPERTY
        MICROKERNEL_BOOT_MODULES)
    get_property(MICROKERNEL_BOOT_DEPS GLOBAL PROPERTY MICROKERNEL_BOOT_DEPS)
    add_custom_command(
        OUTPUT ${CMAKE_BINARY_DIR}/boot.tar
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/mk_boot_tar.py
                --output ${CMAKE_BINARY_DIR}/boot.tar
                ${MICROKERNEL_BOOT_MODULES}
        DEPENDS ${CMAKE_SOURCE_DIR}/scripts/mk_boot_tar.py
                ${MICROKERNEL_BOOT_DEPS}
        COMMENT "Stage 3: packing boot.tar (ustar bootfs)"
        VERBATIM
    )
    add_custom_target(boot_tar ALL DEPENDS ${CMAKE_BINARY_DIR}/boot.tar)
endif()

if(MICROKERNEL_BUILD_USERLAND AND MICROKERNEL_ARCH STREQUAL "x86-64")
    #--------------------------------------------------------------------------
    # Stage 4: production and verification bootable ISOs via grub-mkrescue
    #--------------------------------------------------------------------------
    add_custom_target(iso ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory
                ${CMAKE_BINARY_DIR}/iso/boot/grub
        COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/iso/boot/grub/grub.cfg
                ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
        COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_BINARY_DIR}/kernel.elf
                ${CMAKE_BINARY_DIR}/iso/boot/kernel.elf
        COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_BINARY_DIR}/boot.tar
                ${CMAKE_BINARY_DIR}/iso/boot/boot.tar
        COMMAND grub-mkrescue -o ${CMAKE_BINARY_DIR}/microkernel.iso
                ${CMAKE_BINARY_DIR}/iso
        DEPENDS kernel.elf boot_tar
        COMMENT "Stage 4: building production bootable ISO"
        VERBATIM
    )
    add_custom_target(iso_test ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory
                ${CMAKE_BINARY_DIR}/iso-test/boot/grub
        COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/iso/boot/grub/grub.cfg
                ${CMAKE_BINARY_DIR}/iso-test/boot/grub/grub.cfg
        COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_BINARY_DIR}/kernel-test.elf
                ${CMAKE_BINARY_DIR}/iso-test/boot/kernel.elf
        COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_BINARY_DIR}/boot.tar
                ${CMAKE_BINARY_DIR}/iso-test/boot/boot.tar
        COMMAND grub-mkrescue -o ${CMAKE_BINARY_DIR}/microkernel-test.iso
                ${CMAKE_BINARY_DIR}/iso-test
        DEPENDS kernel-test.elf boot_tar
        COMMENT "Stage 4: building Ring 0 verification bootable ISO"
        VERBATIM
    )
endif()
