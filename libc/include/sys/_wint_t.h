/**
 * @file     _wint_t.h
 * @brief    Freestanding wint_t definition for wide character APIs
 *
 * @details  The freestanding compiler stddef.h derives wint_t from the
 * target-specific __WINT_TYPE__, which differs in signedness between
 * targets. POSIX.1-2024 requires wint_t to be an unsigned type that can
 * hold WEOF, so libc defines it here for every target. The _WINT_T guard
 * also stops the compiler header from typedef-ing a conflicting wint_t.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef _WINT_T
#define _WINT_T

/* need:: ICD_LIBC_0012 */

typedef unsigned int wint_t;

#endif /* _WINT_T */
