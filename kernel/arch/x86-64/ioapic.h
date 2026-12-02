/**
 * @file     ioapic.h
 * @brief    x86-64 IOAPIC controller initialization interface
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_IPC_0002 */

void ioapic_init(void);
