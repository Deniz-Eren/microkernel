/**
 * @file     fenv.c
 * @brief    AArch64 POSIX.1-2024 <fenv.h> FPCR and FPSR control implementation
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <fenv.h>
#include <stddef.h>

/* need:: COMP_LIBC_0007 */

#define FPCR_RMODE_MASK 0x00C00000u
#define FPCR_DEFAULT 0x00000000u
#define FPSR_DEFAULT 0x00000000u

static inline uint32_t read_fpcr(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, fpcr" : "=r"(v));
    return (uint32_t)v;
}

static inline void write_fpcr(uint32_t v) {
    __asm__ volatile("msr fpcr, %0" : : "r"((uint64_t)v) : "memory");
}

static inline uint32_t read_fpsr(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, fpsr" : "=r"(v));
    return (uint32_t)v;
}

static inline void write_fpsr(uint32_t v) {
    __asm__ volatile("msr fpsr, %0" : : "r"((uint64_t)v) : "memory");
}

int feclearexcept(int excepts) {
    uint32_t mask = (uint32_t)excepts & (uint32_t)FE_ALL_EXCEPT;
    write_fpsr(read_fpsr() & ~mask);
    return 0;
}

int fegetexceptflag(fexcept_t *flagp, int excepts) {
    if (!flagp) {
        return -1;
    }
    *flagp = read_fpsr() & ((uint32_t)excepts & (uint32_t)FE_ALL_EXCEPT);
    return 0;
}

int feraiseexcept(int excepts) {
    uint32_t mask = (uint32_t)excepts & (uint32_t)FE_ALL_EXCEPT;
    if (mask == 0u) {
        return 0;
    }
    write_fpsr(read_fpsr() | mask);
    return 0;
}

int fesetexceptflag(const fexcept_t *flagp, int excepts) {
    if (!flagp) {
        return -1;
    }
    uint32_t mask = (uint32_t)excepts & (uint32_t)FE_ALL_EXCEPT;
    uint32_t fpsr = read_fpsr();
    fpsr = (fpsr & ~mask) | (*flagp & mask);
    write_fpsr(fpsr);
    return 0;
}

int fetestexcept(int excepts) {
    uint32_t mask = (uint32_t)excepts & (uint32_t)FE_ALL_EXCEPT;
    return (int)(read_fpsr() & mask);
}

int fegetround(void) {
    return (int)(read_fpcr() & FPCR_RMODE_MASK);
}

int fesetround(int round) {
    if (round != (int)FE_TONEAREST && round != (int)FE_DOWNWARD &&
        round != (int)FE_UPWARD && round != (int)FE_TOWARDZERO) {
        return -1;
    }
    uint32_t fpcr = read_fpcr();
    fpcr = (fpcr & ~FPCR_RMODE_MASK) | (uint32_t)round;
    write_fpcr(fpcr);
    return 0;
}

int fegetenv(fenv_t *envp) {
    if (!envp) {
        return -1;
    }
    envp->__fpcr = read_fpcr();
    envp->__fpsr = read_fpsr();
    return 0;
}

int feholdexcept(fenv_t *envp) {
    if (!envp) {
        return -1;
    }
    if (fegetenv(envp) != 0) {
        return -1;
    }
    /* Non-stop mode: keep trap enables clear and clear the sticky flags. The
     * FPCR rounding mode stays preserved per POSIX.1-2024. */
    write_fpsr(envp->__fpsr & ~(uint32_t)FE_ALL_EXCEPT);
    return 0;
}

int fesetenv(const fenv_t *envp) {
    if (!envp) {
        return -1;
    }
    if (envp == FE_DFL_ENV) {
        write_fpcr(FPCR_DEFAULT);
        write_fpsr(FPSR_DEFAULT);
        return 0;
    }
    write_fpcr(envp->__fpcr);
    write_fpsr(envp->__fpsr);
    return 0;
}

int feupdateenv(const fenv_t *envp) {
    if (!envp) {
        return -1;
    }
    int saved_except = fetestexcept(FE_ALL_EXCEPT);
    if (fesetenv(envp) != 0) {
        return -1;
    }
    return feraiseexcept(saved_except);
}
