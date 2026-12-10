##
# @file     CMakeLists.txt
# @brief    Stage 4 shared Ring 0 kernel_objs and production kernel.elf
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

file(GLOB KERNEL_CORE_SRCS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c
)
set(KERNEL_PROD_MAIN
    "${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/main.c")
list(REMOVE_ITEM KERNEL_CORE_SRCS "${KERNEL_PROD_MAIN}")

if(MICROKERNEL_BUILD_USERLAND)
    file(GLOB KERNEL_CORE_GLOB CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/core/*.c)
    list(APPEND KERNEL_CORE_SRCS ${KERNEL_CORE_GLOB})
else()
    # Kernel-only builds link the portable core modules listed in
    # cmake/arch/<arch>.cmake until the architecture userland port operates.
    list(APPEND KERNEL_CORE_SRCS ${MICROKERNEL_KERNEL_CORE_SRCS})
    if(MICROKERNEL_COVERAGE)
        list(APPEND KERNEL_CORE_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/core/cov.c)
    endif()
endif()

if(MICROKERNEL_COVERAGE)
    set(KERNEL_COV_SRCS ${KERNEL_CORE_SRCS} ${KERNEL_PROD_MAIN})
    foreach(src IN LISTS KERNEL_COV_SRCS)
        get_filename_component(fname "${src}" NAME)
        if(fname STREQUAL "cov.c")
            if(MICROKERNEL_BUILD_USERLAND)
                set_source_files_properties("${src}" PROPERTIES
                    COMPILE_OPTIONS "-DMICROKERNEL_COVERAGE=1")
            else()
                set_source_files_properties("${src}" PROPERTIES
                    COMPILE_OPTIONS
                    "-DMICROKERNEL_COVERAGE=1;-DMICROKERNEL_COV_KERNEL_ONLY=1")
            endif()
        else()
            set_source_files_properties("${src}" PROPERTIES
                COMPILE_OPTIONS "${COV_INSTR_FLAGS}")
        endif()
    endforeach()
endif()

# Shared unmodified Ring 0 object files linked identically into both production
# kernel.elf and verification kernel-test.elf (ADR_0066).
add_library(kernel_objs OBJECT
    ${KERNEL_CORE_SRCS}
    ${MICROKERNEL_KERNEL_ASM_SRCS}
)
target_compile_options(kernel_objs PRIVATE ${KERNEL_CFLAGS})
target_include_directories(kernel_objs PRIVATE ${KERNEL_COMMON_INCLUDES})
add_dependencies(kernel_objs install_headers)

add_executable(kernel.elf
    $<TARGET_OBJECTS:kernel_objs>
    ${KERNEL_PROD_MAIN}
)
target_compile_options(kernel.elf PRIVATE ${KERNEL_CFLAGS})
target_include_directories(kernel.elf PRIVATE ${KERNEL_COMMON_INCLUDES})
target_link_options(kernel.elf PRIVATE ${KERNEL_COMMON_LINK_OPTIONS})
set_target_properties(kernel.elf PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    LINK_DEPENDS "${MICROKERNEL_KERNEL_LINKER_SCRIPT}"
)
add_dependencies(kernel.elf install_headers)
