/**********************************************************************
 * FILE: stdckdint.h
 * PURPOSE: C23 stdckdint header file implementation
 * PROJECT: DragonWare C Library
 * DATE: 12-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#define __STDC_VERSION_STDCKDINT_H__ 202311L

#if defined(__GNUC__) || defined(__clang__)

static_assert(__has_builtin(__builtin_add_overflow));
static_assert(__has_builtin(__builtin_sub_overflow));
static_assert(__has_builtin(__builtin_mul_overflow));

#define ckd_add(target, a, b) __builtin_add_overflow(a, b, target)
#define ckd_sub(target, a, b) __builtin_sub_overflow(a, b, target)
#define ckd_mul(target, a, b) __builtin_mul_overflow(a, b, target)

#else /* __GNUC__ */

/* FIXME Temporary until I can write a portable implementation that works purely on the C standard,
 * which I find extremely hard to do in one shot tonight */
#warning Compiler doesn't support the required intrinsics to implement ckd_add/sub/mul, do not use <stdckdint.h> !

#define ckd_add(target, a, b) *(target) = (a) + (b)
#define ckd_sub(target, a, b) *(target) = (a) - (b)
#define ckd_mul(target, a, b) *(target) = (a) * (b)

#endif /* __GNUC__ */
