/**
 * @file     kheap.h
 * @brief    Kernel heap allocation interface
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once
#include <stddef.h>
#include <stdint.h>

/* Maximum kernel heap window size that grows from KERNEL_HEAP_BASE. */
#define KERNEL_HEAP_MAX_SIZE (64ULL * 1024 * 1024)

void kheap_init(void);
void *kmalloc(size_t n);
void *kzalloc(size_t n);
void kfree(void *p);
