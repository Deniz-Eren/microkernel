/**
 * @file     utsname.c
 * @brief    POSIX.1-2024 uname() system identification implementation
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <string.h>
#include <sys/arch/cpu.h>
#include <sys/utsname.h>

/* need:: COMP_LIBC_0006 */

#ifndef MICROKERNEL_VERSION
#define MICROKERNEL_VERSION "0.1.0"
#endif

int uname(struct utsname *name) {
    if (!name) {
        errno = EFAULT;
        return -1;
    }
    memset(name, 0, sizeof(*name));
    (void)strlcpy(name->sysname, "Microkernel", sizeof(name->sysname));
    (void)strlcpy(name->nodename, "microkernel", sizeof(name->nodename));
    (void)strlcpy(name->release, MICROKERNEL_VERSION, sizeof(name->release));
    (void)strlcpy(name->version, "Freestanding C17 (POSIX.1-2024 target)",
                  sizeof(name->version));
    (void)strlcpy(name->machine, ARCH_UTSNAME_MACHINE, sizeof(name->machine));
    return 0;
}
