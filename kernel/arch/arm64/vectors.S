/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/*
 * arm64 EL1 exception vector table. Each vector entry must stay within its
 * 0x80-byte hardware slot. The IRQ entry from the current exception level
 * with SPx saves the caller-saved register file, calls the C dispatcher, and
 * resumes with ERET. The synchronous entry from the current exception level
 * with SPx dispatches to the C fault handler, which resolves copy-on-write
 * data aborts; ERET then retries the faulting instruction. Every other entry
 * reports a fatal kernel exception through the C fault handler and never
 * returns.
 *
 * need:: COMP_BOOT_0008 COMP_MEM_0006
 */

.section .vectors, "ax"
.balign 2048
.global arm64_vectors
.type arm64_vectors, %object
arm64_vectors:

/* \kind: 1 = IRQ from current EL with SPx, 2 = recoverable sync from current
 * EL with SPx, 0 = fatal. */
.macro ARM64_VEC kind
    .balign 128
.if \kind == 1
    sub     sp, sp, #160
    stp     x0, x1, [sp, #0]
    stp     x2, x3, [sp, #16]
    stp     x4, x5, [sp, #32]
    stp     x6, x7, [sp, #48]
    stp     x8, x9, [sp, #64]
    stp     x10, x11, [sp, #80]
    stp     x12, x13, [sp, #96]
    stp     x14, x15, [sp, #112]
    stp     x16, x17, [sp, #128]
    str     x18, [sp, #144]
    str     x30, [sp, #152]
    mov     x0, sp
    bl      arm64_irq_handler
    ldp     x0, x1, [sp, #0]
    ldp     x2, x3, [sp, #16]
    ldp     x4, x5, [sp, #32]
    ldp     x6, x7, [sp, #48]
    ldp     x8, x9, [sp, #64]
    ldp     x10, x11, [sp, #80]
    ldp     x12, x13, [sp, #96]
    ldp     x14, x15, [sp, #112]
    ldp     x16, x17, [sp, #128]
    ldr     x18, [sp, #144]
    ldr     x30, [sp, #152]
    add     sp, sp, #160
    eret
.elseif \kind == 2
    sub     sp, sp, #160
    stp     x0, x1, [sp, #0]
    stp     x2, x3, [sp, #16]
    stp     x4, x5, [sp, #32]
    stp     x6, x7, [sp, #48]
    stp     x8, x9, [sp, #64]
    stp     x10, x11, [sp, #80]
    stp     x12, x13, [sp, #96]
    stp     x14, x15, [sp, #112]
    stp     x16, x17, [sp, #128]
    str     x18, [sp, #144]
    str     x30, [sp, #152]
    mov     x0, sp
    bl      arm64_sync_handler   /* 0 = retry, 1 = skip, fatal = no return */
    cbz     x0, 5f
    mrs     x1, elr_el1
    add     x1, x1, #4           /* skip the faulting instruction */
    msr     elr_el1, x1
5:  ldp     x0, x1, [sp, #0]
    ldp     x2, x3, [sp, #16]
    ldp     x4, x5, [sp, #32]
    ldp     x6, x7, [sp, #48]
    ldp     x8, x9, [sp, #64]
    ldp     x10, x11, [sp, #80]
    ldp     x12, x13, [sp, #96]
    ldp     x14, x15, [sp, #112]
    ldp     x16, x17, [sp, #128]
    ldr     x18, [sp, #144]
    ldr     x30, [sp, #152]
    add     sp, sp, #160
    eret
.else
    mov     x0, xzr
    mrs     x1, esr_el1
    mrs     x2, elr_el1
    mrs     x3, far_el1
    mov     x4, sp
    bl      arm64_fatal
    7:  wfi
    b       7b
.endif
.endm

    ARM64_VEC 0                 /* 0x000: current EL, SP0, sync */
    ARM64_VEC 0                 /* 0x080: current EL, SP0, IRQ */
    ARM64_VEC 0                 /* 0x100: current EL, SP0, FIQ */
    ARM64_VEC 0                 /* 0x180: current EL, SP0, SError */
    ARM64_VEC 2                 /* 0x200: current EL, SPx, sync */
    ARM64_VEC 1                 /* 0x280: current EL, SPx, IRQ */
    ARM64_VEC 0                 /* 0x300: current EL, SPx, FIQ */
    ARM64_VEC 0                 /* 0x380: current EL, SPx, SError */
    ARM64_VEC 0                 /* 0x400: lower EL, AArch64, sync */
    ARM64_VEC 0                 /* 0x480: lower EL, AArch64, IRQ */
    ARM64_VEC 0                 /* 0x500: lower EL, AArch64, FIQ */
    ARM64_VEC 0                 /* 0x580: lower EL, AArch64, SError */
    ARM64_VEC 0                 /* 0x600: lower EL, AArch32, sync */
    ARM64_VEC 0                 /* 0x680: lower EL, AArch32, IRQ */
    ARM64_VEC 0                 /* 0x700: lower EL, AArch32, FIQ */
    ARM64_VEC 0                 /* 0x780: lower EL, AArch32, SError */

.size arm64_vectors, . - arm64_vectors

/* The MMU enable primitive lives in the identity-linked boot code
 * (.text.boot in boot.S); all vector entries execute in the higher half. */
