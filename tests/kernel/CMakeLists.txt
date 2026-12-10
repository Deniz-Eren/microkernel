##
# @file     CMakeLists.txt
# @brief    Ring 0 verification kernel (kernel-test.elf) build configuration
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

file(GLOB KERNEL_TEST_SRCS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c
)

if(MICROKERNEL_COVERAGE)
    foreach(src IN LISTS KERNEL_TEST_SRCS)
        set_source_files_properties("${src}" PROPERTIES
            COMPILE_OPTIONS "${COV_INSTR_FLAGS}")
    endforeach()
endif()

# Ring 0 verification kernel linked from the exact same unmodified kernel_objs
# as production kernel.elf (ADR_0066).
add_executable(kernel-test.elf
    $<TARGET_OBJECTS:kernel_objs>
    ${KERNEL_TEST_SRCS}
)
target_compile_options(kernel-test.elf PRIVATE ${KERNEL_CFLAGS})
target_include_directories(kernel-test.elf PRIVATE
    ${KERNEL_COMMON_INCLUDES}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${MICROKERNEL_FORMAL_BUILD_DIR}/vectors
)
target_link_options(kernel-test.elf PRIVATE ${KERNEL_COMMON_LINK_OPTIONS})
set_target_properties(kernel-test.elf PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    LINK_DEPENDS "${MICROKERNEL_KERNEL_LINKER_SCRIPT}"
)
add_dependencies(kernel-test.elf install_headers)
