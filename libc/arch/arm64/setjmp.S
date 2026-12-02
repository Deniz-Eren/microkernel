/* Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com> */
/* SPDX-License-Identifier: MIT */
/* need:: COMP_LIBC_0006 */

/* AArch64 (AAPCS64) setjmp, longjmp, and sigsetjmp.
 * jmp_buf layout (22 x 8 bytes = 176 bytes, see sys/arch/setjmp.h):
 *   0:x19   8:x20  16:x21  24:x22  32:x23  40:x24  48:x25  56:x26
 *  64:x27  72:x28  80:x29  88:x30  96:sp  104:d8  112:d9  120:d10
 * 128:d11 136:d12 144:d13 152:d14 160:d15 168:pad
 * sigjmp_buf layout: 0..175 jmp_buf, 176 int savemask, 180 unsigned sigmask */

.section .text

.globl setjmp
.type setjmp, @function
setjmp:
    stp x19, x20, [x0, #0]
    stp x21, x22, [x0, #16]
    stp x23, x24, [x0, #32]
    stp x25, x26, [x0, #48]
    stp x27, x28, [x0, #64]
    stp x29, x30, [x0, #80]
    mov x2, sp
    str x2, [x0, #96]
    stp d8, d9, [x0, #104]
    stp d10, d11, [x0, #120]
    stp d12, d13, [x0, #136]
    stp d14, d15, [x0, #152]
    mov w0, wzr
    ret
.size setjmp, . - setjmp

.globl longjmp
.type longjmp, @function
longjmp:
    ldp x19, x20, [x0, #0]
    ldp x21, x22, [x0, #16]
    ldp x23, x24, [x0, #32]
    ldp x25, x26, [x0, #48]
    ldp x27, x28, [x0, #64]
    ldp x29, x30, [x0, #80]         /* x30 = saved return address */
    ldp d8, d9, [x0, #104]
    ldp d10, d11, [x0, #120]
    ldp d12, d13, [x0, #136]
    ldp d14, d15, [x0, #152]
    ldr x2, [x0, #96]
    mov sp, x2
    cmp w1, wzr
    b.ne 1f
    mov w1, #1
1:
    mov x0, x1
    br x30
.size longjmp, . - longjmp

.globl sigsetjmp
.type sigsetjmp, @function
sigsetjmp:
    str w1, [x0, #176]
    cbz w1, setjmp
    stp x0, x30, [sp, #-16]!
    add x2, x0, #180                /* oset = &env->__sigmask */
    mov x1, xzr                     /* set = NULL */
    mov w0, #2                      /* SIG_SETMASK */
    bl sigprocmask
    ldp x0, x30, [sp], #16
    b setjmp
.size sigsetjmp, . - sigsetjmp
