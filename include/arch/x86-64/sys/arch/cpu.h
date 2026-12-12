/**
 * @file     cpu.h
 * @brief    x86-64 user-space TLS pointer read, pause, and port I/O primitives
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0002 */

#include <stdint.h>

#define ARCH_UTSNAME_MACHINE "x86_64"
#define ARCH_ELF_MACHINE_NAME "x86-64"

static inline void *arch_tls_self_ptr(void) {
    void *self;
    __asm__ volatile("movq %%fs:0, %0" : "=r"(self));
    return self;
}

static inline void arch_cpu_relax(void) {
    __asm__ volatile("pause" : : : "memory");
}

static inline void port_outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port) : "memory");
}

static inline uint8_t port_inb(uint16_t port) {
    uint8_t val;
    __asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port) : "memory");
    return val;
}

static inline void port_outw(uint16_t port, uint16_t val) {
    __asm__ volatile("outw %0, %1" : : "a"(val), "Nd"(port) : "memory");
}

static inline uint16_t port_inw(uint16_t port) {
    uint16_t val;
    __asm__ volatile("inw %1, %0" : "=a"(val) : "Nd"(port) : "memory");
    return val;
}

static inline void port_outl(uint16_t port, uint32_t val) {
    __asm__ volatile("outl %0, %1" : : "a"(val), "Nd"(port) : "memory");
}

static inline uint32_t port_inl(uint16_t port) {
    uint32_t val;
    __asm__ volatile("inl %1, %0" : "=a"(val) : "Nd"(port) : "memory");
    return val;
}
