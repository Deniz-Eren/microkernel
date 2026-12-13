/**
 * @file     blk_backend.h
 * @brief    Portable Ring 3 block device backend interface for blkdrv
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_IPC_0001 */

#include <stdint.h>

int blk_backend_init(void);
uint64_t blk_backend_capacity(void);
uint64_t blk_backend_irq_count(void);
uint32_t blk_backend_flush_count(void);
int blk_backend_io(int is_write, uint64_t lba, uint32_t count, void *buf);
int blk_backend_flush(void);
