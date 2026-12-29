/**
 * @file     test_boot_servers.h
 * @brief    Shared boot-server process count and test wait limits
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef TEST_BOOT_SERVERS_H
#define TEST_BOOT_SERVERS_H

/* need:: VER_PROC_0006 VER_DOCS_0005 */

#define TEST_BOOT_SERVER_COUNT 9u
#define TEST_JOBTEST_LIVE_LIMIT (TEST_BOOT_SERVER_COUNT + 2u)
#define TEST_STRESSTEST_LIVE_LIMIT (TEST_BOOT_SERVER_COUNT + 1u)

#endif /* TEST_BOOT_SERVERS_H */
