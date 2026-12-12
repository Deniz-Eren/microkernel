##
# @file     CMakeLists.txt
# @brief    Standalone out-of-tree Ring 3 server example using microkernel-dev
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

cmake_minimum_required(VERSION 3.20)
project(example_echo_server VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(Microkernel REQUIRED)

microkernel_add_server(example_echo_server SOURCES main.c)
microkernel_add_executable(example_echo_dyn SOURCES main.c)
