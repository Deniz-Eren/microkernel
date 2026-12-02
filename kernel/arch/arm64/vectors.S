/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */

/*
 * arm64 EL1 exception vector table with full register save. VBAR_EL1 points
 * at 16 hardware slots of exactly 128 bytes each (ARM_ARM D1.10.2); every
 * slot holds one branch to an out-of-line stub below the table so no slot
 * overruns its 128-byte bound. The current-EL SPx synchronous and IRQ stubs
 * save the complete x0-x30 file plus sp, ELR_EL1, SPSR_EL1, ESR_EL1, and
 * FAR_EL1 into a trapframe_t (see arch_trapframe.h), call the C dispatcher,
 * and resume with ERET. The synchronous stub resolves copy-on-write data
 * aborts and retries or skips the faulting instruction. The lower-EL (EL0)
 * AArch64 slots save SP_EL0, dispatch svc #0 syscalls and copy-on-write data
 * aborts, and resume through the shared arm64_eret_user path. Every other
 * slot reports a fatal kernel exception and never returns.
 *
 * The NEON/FP file is not saved here: kernel C never touches it
 * (-mgeneral-regs-only), and switch_to saves it eagerly on every context
 * switch, so the vector stubs must not clobber q0..q31 either.
 *
 * need:: COMP_BOOT_0008 COMP_MEM_0006 COMP_PROC_0001
 */

/* trapframe_t layout (arch_trapframe.h): x0..x30, sp, elr, spsr, esr, far.
 * arch.c asserts the C size and alignment; keep these offsets in sync. */
.set TF_SIZE, 288
.set TF_X0, 0
.set TF_X30, 240
.set TF_SP, 248
.set TF_ELR, 256
.set TF_SPSR, 264
.set TF_ESR, 272
.set TF_FAR, 280

.section .vectors, "ax"
.balign 2048
.global arm64_vectors
.type arm64_vectors, %object
arm64_vectors:

/* One branch per hardware slot; .balign pads each slot to exactly 128
 * bytes. */
.macro ARM64_SLOT target
    b       \target
    .balign 128
.endm

    ARM64_SLOT arm64_vec_fatal          /* 0x000: current EL, SP0, sync */
    ARM64_SLOT arm64_vec_fatal          /* 0x080: current EL, SP0, IRQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x100: current EL, SP0, FIQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x180: current EL, SP0, SError */
    ARM64_SLOT arm64_vec_cur_spx_sync   /* 0x200: current EL, SPx, sync */
    ARM64_SLOT arm64_vec_cur_spx_irq    /* 0x280: current EL, SPx, IRQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x300: current EL, SPx, FIQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x380: current EL, SPx, SError */
    ARM64_SLOT arm64_vec_low_sync       /* 0x400: lower EL, AArch64, sync */
    ARM64_SLOT arm64_vec_low_irq        /* 0x480: lower EL, AArch64, IRQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x500: lower EL, AArch64, FIQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x580: lower EL, AArch64, SError */
    ARM64_SLOT arm64_vec_fatal          /* 0x600: lower EL, AArch32, sync */
    ARM64_SLOT arm64_vec_fatal          /* 0x680: lower EL, AArch32, IRQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x700: lower EL, AArch32, FIQ */
    ARM64_SLOT arm64_vec_fatal          /* 0x780: lower EL, AArch32, SError */

.size arm64_vectors, . - arm64_vectors

/* Save x0..x30 and the EL1 system registers into a trapframe_t at sp.
 * from_lower_el = 1 stores SP_EL0 as the interrupted sp (the CPU switched
 * to SP_EL1 on entry); otherwise the interrupted SPx value is the entry sp.
 * x16 and x17 are saved first and x16 then serves as scratch. */
.macro ARM64_SAVE_FRAME from_lower_el
    sub     sp, sp, #TF_SIZE
    stp     x0, x1, [sp, #TF_X0]
    stp     x2, x3, [sp, #(TF_X0 + 16)]
    stp     x4, x5, [sp, #(TF_X0 + 32)]
    stp     x6, x7, [sp, #(TF_X0 + 48)]
    stp     x8, x9, [sp, #(TF_X0 + 64)]
    stp     x10, x11, [sp, #(TF_X0 + 80)]
    stp     x12, x13, [sp, #(TF_X0 + 96)]
    stp     x14, x15, [sp, #(TF_X0 + 112)]
    stp     x16, x17, [sp, #(TF_X0 + 128)]
    stp     x18, x19, [sp, #(TF_X0 + 144)]
    stp     x20, x21, [sp, #(TF_X0 + 160)]
    stp     x22, x23, [sp, #(TF_X0 + 176)]
    stp     x24, x25, [sp, #(TF_X0 + 192)]
    stp     x26, x27, [sp, #(TF_X0 + 208)]
    stp     x28, x29, [sp, #(TF_X0 + 224)]
    str     x30, [sp, #TF_X30]
.if \from_lower_el
    mrs     x16, sp_el0
.else
    add     x16, sp, #TF_SIZE
.endif
    str     x16, [sp, #TF_SP]
    mrs     x16, elr_el1
    str     x16, [sp, #TF_ELR]
    mrs     x16, spsr_el1
    str     x16, [sp, #TF_SPSR]
    mrs     x16, esr_el1
    str     x16, [sp, #TF_ESR]
    mrs     x16, far_el1
    str     x16, [sp, #TF_FAR]
.endm

/* Restore in place on the interrupted EL1 stack and ERET. System registers
 * load first through x16; every general register including x16 and x17
 * comes back from the frame afterwards. */
.macro ARM64_RESTORE_ELF1
    ldr     x16, [sp, #TF_ELR]
    msr     elr_el1, x16
    ldr     x16, [sp, #TF_SPSR]
    msr     spsr_el1, x16
    ldp     x0, x1, [sp, #TF_X0]
    ldp     x2, x3, [sp, #(TF_X0 + 16)]
    ldp     x4, x5, [sp, #(TF_X0 + 32)]
    ldp     x6, x7, [sp, #(TF_X0 + 48)]
    ldp     x8, x9, [sp, #(TF_X0 + 64)]
    ldp     x10, x11, [sp, #(TF_X0 + 80)]
    ldp     x12, x13, [sp, #(TF_X0 + 96)]
    ldp     x14, x15, [sp, #(TF_X0 + 112)]
    ldp     x16, x17, [sp, #(TF_X0 + 128)]
    ldp     x18, x19, [sp, #(TF_X0 + 144)]
    ldp     x20, x21, [sp, #(TF_X0 + 160)]
    ldp     x22, x23, [sp, #(TF_X0 + 176)]
    ldp     x24, x25, [sp, #(TF_X0 + 192)]
    ldp     x26, x27, [sp, #(TF_X0 + 208)]
    ldp     x28, x29, [sp, #(TF_X0 + 224)]
    ldr     x30, [sp, #TF_X30]
    add     sp, sp, #TF_SIZE
    eret
.endm

/* Out-of-line stubs (still inside the 2048-aligned VBAR region). */
.type arm64_vec_cur_spx_sync, %function
arm64_vec_cur_spx_sync:
    ARM64_SAVE_FRAME 0
    mov     x0, sp
    bl      arm64_sync_handler   /* 0 = retry, 1 = skip, fatal = no return */
    cbz     x0, 1f
    ldr     x16, [sp, #TF_ELR]
    add     x16, x16, #4         /* AArch64 instructions are 4 bytes wide */
    str     x16, [sp, #TF_ELR]
1:  ARM64_RESTORE_ELF1
.size arm64_vec_cur_spx_sync, . - arm64_vec_cur_spx_sync

.type arm64_vec_cur_spx_irq, %function
arm64_vec_cur_spx_irq:
    ARM64_SAVE_FRAME 0
    mov     x0, sp
    bl      arm64_irq_handler
    ARM64_RESTORE_ELF1
.size arm64_vec_cur_spx_irq, . - arm64_vec_cur_spx_irq

/* Lower-EL (EL0) entries: ARM64_SAVE_FRAME 1 stores SP_EL0 as the
 * interrupted sp. The sync handler dispatches svc #0 (ELR_EL1 already points
 * past the svc) and copy-on-write aborts; both stubs resume through the
 * shared arm64_eret_user path, which reloads SP_EL0 and repoints SP_EL1. */
.type arm64_vec_low_sync, %function
arm64_vec_low_sync:
    ARM64_SAVE_FRAME 1
    mov     x0, sp
    bl      arm64_lower_sync_handler
    b       arm64_eret_user
.size arm64_vec_low_sync, . - arm64_vec_low_sync

.type arm64_vec_low_irq, %function
arm64_vec_low_irq:
    ARM64_SAVE_FRAME 1
    mov     x0, sp
    bl      arm64_irq_handler
    b       arm64_eret_user
.size arm64_vec_low_irq, . - arm64_vec_low_irq

.type arm64_vec_fatal, %function
arm64_vec_fatal:
    mov     x0, xzr
    mrs     x1, esr_el1
    mrs     x2, elr_el1
    mrs     x3, far_el1
    mov     x4, sp
    bl      arm64_fatal
2:  wfi
    b       2b
.size arm64_vec_fatal, . - arm64_vec_fatal

/*
 * arm64_eret_user - shared resume path for threads entering Ring 3 (or the
 * EL0 port). sp points at the trapframe: restore the full register file,
 * load SP_EL0 and the exception-return state, and point SP_EL1 at the
 * current thread kernel stack so the next lower-EL exception builds its
 * frame on a fresh stack. The kernel stack top comes from
 * cpu_local.syscall_kstack through TPIDR_EL1 (offset 8, asserted in the
 * per-CPU code). x17 holds the frame base until the final restore.
 */
.global arm64_eret_user
.type arm64_eret_user, %function
arm64_eret_user:
    ldr     x16, [sp, #TF_SP]
    msr     sp_el0, x16
    ldr     x16, [sp, #TF_ELR]
    msr     elr_el1, x16
    ldr     x16, [sp, #TF_SPSR]
    msr     spsr_el1, x16
    mrs     x16, tpidr_el1
    ldr     x16, [x16, #8]           /* cpu_local.syscall_kstack */
    mov     x17, sp                  /* frame base */
    mov     sp, x16                  /* SP_EL1 ready for the next EL0 entry */
    ldp     x0, x1, [x17, #TF_X0]
    ldp     x2, x3, [x17, #(TF_X0 + 16)]
    ldp     x4, x5, [x17, #(TF_X0 + 32)]
    ldp     x6, x7, [x17, #(TF_X0 + 48)]
    ldp     x8, x9, [x17, #(TF_X0 + 64)]
    ldp     x10, x11, [x17, #(TF_X0 + 80)]
    ldp     x12, x13, [x17, #(TF_X0 + 96)]
    ldp     x14, x15, [x17, #(TF_X0 + 112)]
    ldr     x16, [x17, #(TF_X0 + 128)]
    ldp     x18, x19, [x17, #(TF_X0 + 144)]
    ldp     x20, x21, [x17, #(TF_X0 + 160)]
    ldp     x22, x23, [x17, #(TF_X0 + 176)]
    ldp     x24, x25, [x17, #(TF_X0 + 192)]
    ldp     x26, x27, [x17, #(TF_X0 + 208)]
    ldp     x28, x29, [x17, #(TF_X0 + 224)]
    ldr     x30, [x17, #TF_X30]
    ldr     x17, [x17, #(TF_X0 + 136)] /* user x17 last: x17 was the base */
    eret
.size arm64_eret_user, . - arm64_eret_user

/* The MMU enable primitive lives in the identity-linked boot code
 * (.text.boot in boot.S); all vector entries execute in the higher half. */
