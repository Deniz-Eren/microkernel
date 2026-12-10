##
# @file     UserTargets.cmake
# @brief    Shared Ring 3 C flags, executable/library helpers, and host tests
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

if(MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_STATIC_LIBC_SUPPORTED)
    set(USER_CFLAGS
        -ffreestanding
        -nostdlib
        -nostdinc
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
endif()

set(LIBC_SO_OUT "${CMAKE_BINARY_DIR}/libc.so")
set(LDSO_OUT "${CMAKE_BINARY_DIR}/ld.so")

#------------------------------------------------------------------------------
# Stage 3: static Ring 3 executable helper (used by x86-64 userland targets and
# by the arm64 static libc test executables)
#------------------------------------------------------------------------------
function(microkernel_add_user_executable name)
    set(boot_name "${name}")
    set(srcs ${ARGN})
    list(GET srcs 0 first_arg)
    if(first_arg STREQUAL "BOOT_NAME")
        list(GET srcs 1 boot_name)
        list(SUBLIST srcs 2 -1 srcs)
    endif()
    add_executable(${name} ${srcs})
    target_compile_options(${name} PRIVATE ${USER_CFLAGS})
    if(MICROKERNEL_COVERAGE)
        target_compile_options(${name} PRIVATE ${COV_INSTR_FLAGS})
    endif()
    target_include_directories(${name} SYSTEM PRIVATE
        ${SYSROOT_DIR}/usr/include
        ${CLANG_RESOURCE_DIR}/include
    )
    target_link_options(${name} PRIVATE
        -static
        --no-pie
        -T ${MICROKERNEL_USER_LINKER_SCRIPT}
        -z noseparate-code
        --build-id=none
        ${SYSROOT_DIR}/usr/lib/crt0.o
    )
    if(MICROKERNEL_USER_MAX_PAGE_SIZE)
        target_link_options(${name} PRIVATE
            -zmax-page-size=${MICROKERNEL_USER_MAX_PAGE_SIZE})
    endif()
    set_target_properties(${name} PROPERTIES LINK_DEPENDS
        ${MICROKERNEL_USER_LINKER_SCRIPT})
    target_link_libraries(${name} PRIVATE c)
    if(MICROKERNEL_USER_LINK_BUILTINS)
        target_link_libraries(${name} PRIVATE "${MICROKERNEL_BUILTINS_LIB}")
    endif()
    add_dependencies(${name} c)
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "${boot_name}=$<TARGET_FILE:${name}>")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS ${name})
endfunction()

#------------------------------------------------------------------------------
# Stage 3: shared Ring 3 library helper
#------------------------------------------------------------------------------
function(microkernel_add_user_shared_library name)
    set(boot_name "${name}")
    set(srcs ${ARGN})
    list(GET srcs 0 first_arg)
    if(first_arg STREQUAL "BOOT_NAME")
        list(GET srcs 1 boot_name)
        list(SUBLIST srcs 2 -1 srcs)
    endif()
    set(obj_target "${name}_obj")
    add_library(${obj_target} OBJECT ${srcs})
    set(pic_cflags ${USER_CFLAGS})
    list(REMOVE_ITEM pic_cflags -fno-pic -fno-pie)
    list(APPEND pic_cflags -fPIC)
    target_compile_options(${obj_target} PRIVATE ${pic_cflags})
    target_include_directories(${obj_target} SYSTEM PRIVATE
        ${SYSROOT_DIR}/usr/include
        ${CLANG_RESOURCE_DIR}/include
    )
    add_dependencies(${obj_target} install_headers)
    set(out_so "${CMAKE_CURRENT_BINARY_DIR}/${boot_name}")
    add_custom_command(
        OUTPUT "${out_so}"
        COMMAND ${CMAKE_LINKER}
                -shared
                -soname ${boot_name}
                -z separate-code
                --hash-style=both
                --build-id=none
                ${MICROKERNEL_USER_SO_LINK_FLAGS}
                $<TARGET_OBJECTS:${obj_target}>
                -o "${out_so}"
        DEPENDS ${obj_target} $<TARGET_OBJECTS:${obj_target}>
        COMMENT "Stage 3: linking Ring 3 shared object ${boot_name}"
        VERBATIM
        COMMAND_EXPAND_LISTS
    )
    add_custom_target(${name} ALL DEPENDS "${out_so}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "${boot_name}=${out_so}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS ${name})
endfunction()

#------------------------------------------------------------------------------
# Stage 3: dynamic Ring 3 executable helper (ET_DYN PIE with /boot/ld.so).
# Dynamic executables never carry coverage instrumentation: the profile runtime
# lives in static libc.a only.
#------------------------------------------------------------------------------
function(microkernel_add_user_dynamic_executable name)
    set(boot_name "${name}")
    set(srcs ${ARGN})
    list(GET srcs 0 first_arg)
    if(first_arg STREQUAL "BOOT_NAME")
        list(GET srcs 1 boot_name)
        list(SUBLIST srcs 2 -1 srcs)
    endif()
    add_executable(${name} ${srcs})
    set(dyn_cflags ${USER_CFLAGS})
    list(REMOVE_ITEM dyn_cflags -fno-pic -fno-pie)
    list(APPEND dyn_cflags -fPIC)
    target_compile_options(${name} PRIVATE ${dyn_cflags})
    target_include_directories(${name} SYSTEM PRIVATE
        ${SYSROOT_DIR}/usr/include
        ${CLANG_RESOURCE_DIR}/include
    )
    target_link_options(${name} PRIVATE
        -pie
        --dynamic-linker=/boot/ld.so
        --export-dynamic
        -T ${MICROKERNEL_USER_DYN_LINKER_SCRIPT}
        --build-id=none
        ${SYSROOT_DIR}/usr/lib/crt0.o
    )
    if(MICROKERNEL_USER_MAX_PAGE_SIZE)
        target_link_options(${name} PRIVATE
            -zmax-page-size=${MICROKERNEL_USER_MAX_PAGE_SIZE})
    endif()
    set_target_properties(${name} PROPERTIES LINK_DEPENDS
        ${MICROKERNEL_USER_DYN_LINKER_SCRIPT})
    target_link_libraries(${name} PRIVATE ${LIBC_SO_OUT})
    add_dependencies(${name} libcso crt0)
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "${boot_name}=$<TARGET_FILE:${name}>")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS ${name})
endfunction()

#------------------------------------------------------------------------------
# Helper for host-side C unit tests. Because the top-level toolchain targets
# freestanding ELF with a bare ld.lld rule, host tests invoke clang directly for
# x86_64-pc-linux-gnu and can also run an arm64 freestanding syntax check.
#------------------------------------------------------------------------------
function(microkernel_add_host_test name)
    cmake_parse_arguments(HT "" "TEST_NAME"
        "SOURCES;INCLUDES;DEPENDS;ARM64_SYNTAX_SRCS;LABELS" ${ARGN})
    set(out_bin "${CMAKE_BINARY_DIR}/${name}.bin")
    set(inc_flags "")
    foreach(inc IN LISTS HT_INCLUDES)
        list(APPEND inc_flags "-I${inc}")
    endforeach()
    set(syntax_cmd "")
    if(HT_ARM64_SYNTAX_SRCS)
        set(syntax_cmd
            COMMAND ${CMAKE_C_COMPILER} -target aarch64-unknown-none-elf
                    -ffreestanding -nostdinc
                    -isystem ${CLANG_RESOURCE_DIR}/include
                    -Wall -Wextra -Werror -fsyntax-only
                    ${inc_flags} ${HT_ARM64_SYNTAX_SRCS})
    endif()
    add_custom_command(
        OUTPUT "${out_bin}"
        ${syntax_cmd}
        COMMAND ${CMAKE_C_COMPILER} -target x86_64-pc-linux-gnu -O2
                -Wall -Wextra -Werror ${inc_flags} ${HT_SOURCES} -o "${out_bin}"
        DEPENDS ${HT_SOURCES} ${HT_ARM64_SYNTAX_SRCS} ${HT_DEPENDS}
        COMMENT "Building host-side unit test ${name}"
        VERBATIM
    )
    add_custom_target(${name} ALL DEPENDS "${out_bin}")
    if(NOT HT_TEST_NAME)
        set(HT_TEST_NAME "${name}")
    endif()
    add_test(NAME "${HT_TEST_NAME}" COMMAND "${out_bin}")
    if(HT_LABELS)
        set_tests_properties("${HT_TEST_NAME}" PROPERTIES LABELS "${HT_LABELS}")
    endif()
endfunction()
