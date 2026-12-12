##
# @file     FormalHelpers.cmake
# @brief    Reusable CMake helpers for modular formal/ lift, vector, and audits
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

include_guard(GLOBAL)

function(formal_add_llvm_lift)
    cmake_parse_arguments(
        ARG "" "NAME;ARCH;SOURCE;LEAN_MODULE" "DEPENDS" ${ARGN}
    )
    if(NOT ARG_NAME OR NOT ARG_ARCH OR NOT ARG_SOURCE OR NOT ARG_LEAN_MODULE)
        message(FATAL_ERROR
            "formal_add_llvm_lift requires NAME, ARCH, SOURCE, LEAN_MODULE"
        )
    endif()

    set_property(GLOBAL APPEND PROPERTY FORMAL_LLVM_LIFTS "${ARG_NAME}")
    set_property(GLOBAL PROPERTY "FORMAL_LIFT_${ARG_NAME}_ARCH" "${ARG_ARCH}")
    set_property(GLOBAL PROPERTY "FORMAL_LIFT_${ARG_NAME}_SOURCE"
        "${ARG_SOURCE}"
    )
    set_property(GLOBAL PROPERTY "FORMAL_LIFT_${ARG_NAME}_LEAN_MODULE"
        "${ARG_LEAN_MODULE}"
    )
    set_property(GLOBAL PROPERTY "FORMAL_LIFT_${ARG_NAME}_DEPENDS"
        "${ARG_DEPENDS}"
    )
endfunction()

function(formal_add_vector_export)
    cmake_parse_arguments(ARG "" "LEAN_MODULE;OUTPUT" "" ${ARGN})
    if(NOT ARG_LEAN_MODULE OR NOT ARG_OUTPUT)
        message(FATAL_ERROR
            "formal_add_vector_export requires LEAN_MODULE and OUTPUT"
        )
    endif()

    set_property(GLOBAL APPEND PROPERTY FORMAL_EXPORTER_MODULES
        "${ARG_LEAN_MODULE}"
    )
    set_property(GLOBAL APPEND PROPERTY FORMAL_VECTOR_EXPORTS
        "${ARG_LEAN_MODULE}|${ARG_OUTPUT}"
    )
endfunction()

function(formal_add_manifest_audit)
    cmake_parse_arguments(ARG "" "NAME;SPEC_FILE;MANIFEST" "" ${ARGN})
    if(NOT ARG_NAME OR NOT ARG_SPEC_FILE OR NOT ARG_MANIFEST)
        message(FATAL_ERROR
            "formal_add_manifest_audit requires NAME, SPEC_FILE, MANIFEST"
        )
    endif()

    set(_test_name "formal.manifest_audit.${ARG_NAME}")
    add_test(
        NAME "${_test_name}"
        COMMAND
            "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
            manifest-audit
            "${FORMAL_SRC_DIR}/${ARG_SPEC_FILE}"
            "${FORMAL_REPO_ROOT}/${ARG_MANIFEST}"
        WORKING_DIRECTORY "${FORMAL_REPO_ROOT}"
    )
    set_tests_properties(
        "${_test_name}"
        PROPERTIES LABELS "formal;traceability"
    )
endfunction()

function(formal_finalize)
    get_property(_llvm_lifts GLOBAL PROPERTY FORMAL_LLVM_LIFTS)
    get_property(_exporter_modules GLOBAL PROPERTY FORMAL_EXPORTER_MODULES)
    get_property(_vector_exports GLOBAL PROPERTY FORMAL_VECTOR_EXPORTS)

    set(_extracted_files "")
    set(_extracted_modules "")
    set(_clean_files "")

    # Emit IR and lifting rules in the top-level directory so Ninja tracks every
    # lifted .lean file as a normal file dependency of lake-build.stamp.
    foreach(_lift_name IN LISTS _llvm_lifts)
        get_property(_arch GLOBAL PROPERTY "FORMAL_LIFT_${_lift_name}_ARCH")
        get_property(_src_rel GLOBAL PROPERTY
            "FORMAL_LIFT_${_lift_name}_SOURCE"
        )
        get_property(_lean_mod GLOBAL PROPERTY
            "FORMAL_LIFT_${_lift_name}_LEAN_MODULE"
        )
        get_property(_extra_deps GLOBAL PROPERTY
            "FORMAL_LIFT_${_lift_name}_DEPENDS"
        )

        set(_src "${FORMAL_REPO_ROOT}/${_src_rel}")
        set(_deps "${_src}")
        foreach(_dep IN LISTS _extra_deps)
            list(APPEND _deps "${FORMAL_REPO_ROOT}/${_dep}")
        endforeach()

        if(_arch STREQUAL "arm64")
            set(_clang_flags
                -target aarch64-unknown-none-elf
                -O3 -DNDEBUG -ffreestanding -nostdlib -nostdinc
                -fno-builtin -fno-stack-protector -fno-pic -fno-pie
                -fno-asynchronous-unwind-tables
                -march=armv8-a -mgeneral-regs-only -std=c17
                "-I${FORMAL_REPO_ROOT}/kernel"
                "-I${FORMAL_REPO_ROOT}/kernel/include"
                "-I${FORMAL_REPO_ROOT}/kernel/arch/arm64"
                "-I${FORMAL_REPO_ROOT}/include"
                "-I${FORMAL_REPO_ROOT}/include/arch/arm64"
                "-I${FORMAL_REPO_ROOT}/libc/include"
                "-I${FORMAL_REPO_ROOT}/libc/arch/arm64/include"
                -isystem "${FORMAL_CLANG_RES_DIR}/include"
            )
        else()
            message(FATAL_ERROR
                "formal_add_llvm_lift: unsupported ARCH '${_arch}'"
            )
        endif()

        string(REGEX REPLACE "\\.c$" ".ll" _ir_rel "${_src_rel}")
        set(_ll_out "${CMAKE_BINARY_DIR}/ir/${_ir_rel}")
        get_filename_component(_ll_dir "${_ll_out}" DIRECTORY)

        string(REPLACE "." "/" _lean_rel "${_lean_mod}")
        set(_extracted_lean "${FORMAL_WS_DIR}/${_lean_rel}.lean")
        get_filename_component(_extracted_dir "${_extracted_lean}" DIRECTORY)

        add_custom_command(
            OUTPUT "${_ll_out}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${_ll_dir}"
            COMMAND
                "${CLANG_EXECUTABLE}" ${_clang_flags}
                -S -emit-llvm "${_src}" -o "${_ll_out}"
            DEPENDS ${_deps}
            COMMENT "Emitting ${_arch} LLVM IR for ${_src_rel}"
            VERBATIM
        )

        add_custom_command(
            OUTPUT "${_extracted_lean}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${_extracted_dir}"
            COMMAND
                "$<TARGET_FILE:llvm-lean>"
                --namespace "${_lean_mod}"
                "${_ll_out}"
                "${_extracted_lean}"
            DEPENDS llvm-lean "${_ll_out}"
            COMMENT "Lifting ${_ir_rel} into ${_lean_mod}"
            VERBATIM
        )

        list(APPEND _extracted_files "${_extracted_lean}")
        list(APPEND _extracted_modules "${_lean_mod}")
        list(APPEND _clean_files "${_ll_out}" "${_extracted_lean}")
    endforeach()

    add_custom_command(
        OUTPUT "${FORMAL_EXTRACTED_ROOT}"
        COMMAND
            "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
            write-extracted-root "${FORMAL_EXTRACTED_ROOT}"
            ${_extracted_modules}
        DEPENDS ${_extracted_files} "${FORMAL_CHECK_SCRIPT}"
        COMMENT "Generating build/formal/lake-ws/Extracted.lean"
        VERBATIM
    )

    file(GLOB_RECURSE _lean_sources
        CONFIGURE_DEPENDS
        "${FORMAL_SRC_DIR}/*.lean"
        "${FORMAL_SRC_DIR}/lakefile.toml"
        "${FORMAL_SRC_DIR}/lean-toolchain"
    )

    set(_lake_targets
        Common
        Canonical
        Extracted
        Design
        ExportNeeds
        ExportCoverage
        ${_exporter_modules}
    )

    add_custom_command(
        OUTPUT "${FORMAL_STAMP}"
        COMMAND "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" build
            ${_lake_targets}
        COMMAND "${CMAKE_COMMAND}" -E touch "${FORMAL_STAMP}"
        DEPENDS
            ${_lean_sources}
            "${FORMAL_EXTRACTED_ROOT}"
            ${_extracted_files}
        WORKING_DIRECTORY "${FORMAL_WS_DIR}"
        COMMENT "Building Lean 4 formal libraries and exporter modules"
        VERBATIM
    )

    set(_needs_tmp "${FORMAL_NEEDS_JSON}.tmp")
    set(_needs_stamp "${FORMAL_NEEDS_JSON}.stamp")
    add_custom_command(
        OUTPUT "${_needs_stamp}"
        BYPRODUCTS "${FORMAL_NEEDS_JSON}" "${_needs_tmp}"
        COMMAND
            "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" env
            lean --run ExportNeeds.lean "${_needs_tmp}"
        COMMAND
            "${CMAKE_COMMAND}" -E copy_if_different
            "${_needs_tmp}" "${FORMAL_NEEDS_JSON}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${_needs_stamp}"
        DEPENDS "${FORMAL_STAMP}"
        WORKING_DIRECTORY "${FORMAL_WS_DIR}"
        COMMENT "Exporting build/formal/needs.json"
        VERBATIM
    )
    list(APPEND _clean_files "${FORMAL_NEEDS_JSON}" "${_needs_tmp}"
        "${_needs_stamp}"
    )

    set(_cov_tmp "${FORMAL_COVERAGE_LEAN_JSON}.tmp")
    set(_cov_stamp "${FORMAL_COVERAGE_LEAN_JSON}.stamp")
    add_custom_command(
        OUTPUT "${_cov_stamp}"
        BYPRODUCTS "${FORMAL_COVERAGE_LEAN_JSON}" "${_cov_tmp}"
        COMMAND
            "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" env
            lean --run ExportCoverage.lean "${_cov_tmp}"
        COMMAND
            "${CMAKE_COMMAND}" -E copy_if_different
            "${_cov_tmp}" "${FORMAL_COVERAGE_LEAN_JSON}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${_cov_stamp}"
        DEPENDS "${FORMAL_STAMP}"
        WORKING_DIRECTORY "${FORMAL_WS_DIR}"
        COMMENT "Exporting build/formal/coverage-lean.json"
        VERBATIM
    )
    list(APPEND _clean_files "${FORMAL_COVERAGE_LEAN_JSON}" "${_cov_tmp}"
        "${_cov_stamp}"
    )

    # Record registered LLVM IR lifts and vector exports for formal.coverage.
    set(_lift_json_entries "")
    foreach(_name IN LISTS _llvm_lifts)
        get_property(_src GLOBAL PROPERTY "FORMAL_LIFT_${_name}_SOURCE")
        get_property(_mod GLOBAL PROPERTY "FORMAL_LIFT_${_name}_LEAN_MODULE")
        set(_row "    {\"name\": \"${_name}\", \"source\": \"${_src}\", ")
        string(APPEND _row "\"lean_module\": \"${_mod}\"}")
        list(APPEND _lift_json_entries "${_row}")
    endforeach()
    string(JOIN ",\n" _lifts_json ${_lift_json_entries})

    set(_vec_json_entries "")
    foreach(_entry IN LISTS _vector_exports)
        string(REPLACE "|" ";" _parts "${_entry}")
        list(GET _parts 0 _mod)
        list(GET _parts 1 _out_rel)
        set(_vrow "    {\"lean_module\": \"${_mod}\", ")
        string(APPEND _vrow "\"output\": \"${_out_rel}\"}")
        list(APPEND _vec_json_entries "${_vrow}")
    endforeach()
    string(JOIN ",\n" _vecs_json ${_vec_json_entries})

    set(_meta_body "{\n  \"llvm_lifts\": [\n${_lifts_json}\n  ],\n")
    string(APPEND _meta_body "  \"vector_exports\": [\n${_vecs_json}\n  ]\n}\n")
    file(WRITE "${FORMAL_META_JSON}" "${_meta_body}")
    list(APPEND _clean_files "${FORMAL_COVERAGE_REPORT}")

    set(_vector_stamps "")
    foreach(_entry IN LISTS _vector_exports)
        string(REPLACE "|" ";" _parts "${_entry}")
        list(GET _parts 0 _mod)
        list(GET _parts 1 _out_rel)
        string(REPLACE "." "/" _mod_path "${_mod}")
        set(_lean_file "${_mod_path}.lean")
        set(_out_h "${CMAKE_BINARY_DIR}/vectors/${_out_rel}")
        set(_out_tmp "${_out_h}.tmp")
        set(_out_stamp "${_out_h}.stamp")
        get_filename_component(_out_dir "${_out_h}" DIRECTORY)

        add_custom_command(
            OUTPUT "${_out_stamp}"
            BYPRODUCTS "${_out_h}" "${_out_tmp}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${_out_dir}"
            COMMAND
                "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" env
                lean --run "${_lean_file}" "${_out_tmp}"
            COMMAND
                "${CMAKE_COMMAND}" -E copy_if_different
                "${_out_tmp}" "${_out_h}"
            COMMAND "${CMAKE_COMMAND}" -E touch "${_out_stamp}"
            DEPENDS "${FORMAL_STAMP}"
            WORKING_DIRECTORY "${FORMAL_WS_DIR}"
            COMMENT "Exporting vectors/${_out_rel} from ${_mod}"
            VERBATIM
        )
        list(APPEND _vector_stamps "${_out_stamp}")
        list(APPEND _clean_files "${_out_h}" "${_out_tmp}" "${_out_stamp}")
    endforeach()

    add_custom_target(
        formal
        ALL
        DEPENDS "${FORMAL_STAMP}" "${_needs_stamp}" "${_cov_stamp}"
                ${_vector_stamps}
    )

    add_test(
        NAME formal.build
        COMMAND
            "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" build ${_lake_targets}
        WORKING_DIRECTORY "${FORMAL_WS_DIR}"
    )
    set_tests_properties(formal.build PROPERTIES LABELS "formal")

    set_property(
        DIRECTORY "${CMAKE_SOURCE_DIR}"
        APPEND
        PROPERTY ADDITIONAL_CLEAN_FILES
            "${FORMAL_WS_DIR}/.lake"
            "${FORMAL_WS_DIR}/lake-manifest.json"
            "${FORMAL_EXTRACTED_DIR}"
            "${FORMAL_EXTRACTED_ROOT}"
            "${FORMAL_STAMP}"
            ${_clean_files}
    )
endfunction()
