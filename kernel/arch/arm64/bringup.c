/**
 * @file     bringup.c
 * @brief    arm64 bring-up hooks for the coverage port not yet compiled
 *
 * @details  The arm64 kernel links kernel/core/signal.c and kernel/core/shm.c
 * with the rest of the portable core. The hooks here keep the coverage build
 * switch linking and behave safely on the non-coverage boot build. The
 * coverage port task removes them one for one:
 *   sys_cov_write : -ENOSYS; the coverage build switch joins with the
 *                   userland build switch.
 *   cov_dump_proc : no-op; coverage dumps join with the same switch.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_MEM_0002 COMP_PROC_0002 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/cov.h>
#include <sys/errno.h>

long sys_cov_write(uint64_t op, uint64_t arg) {
    (void)op;
    (void)arg;
    return -ENOSYS;
}

void cov_dump_proc(struct pcb *p) {
    (void)p; /* coverage dumps join with the userland build switch */
}
