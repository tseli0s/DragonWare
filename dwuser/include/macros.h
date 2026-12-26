/**********************************************************************
 * FILE: macros.h
 * PURPOSE: Macro helpers for DragonWare userland applications
 * PROJECT: DragonWare User Library
 * DATE: 08-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#include <kerneltypes.h>

#ifndef arraysize
/**
 * @brief Returns the size of an array in elements
 * @warning @p arr must not be a pointer, but a regular C-style array
 * @since v0.0.2
 */
#define arraysize(__arr) ((Size)(sizeof((__arr))) / sizeof(*__arr))
#endif /* arraysize */

#ifndef min
/**
 * @brief Returns the minimum of two elements given
 * @param __a First element
 * @param __b Second element
 * @since v0.0.2
 */
#define min(__a, __b) (((__a) > (__b)) ? (__b) : (__a))
#endif /* min */

#ifndef max
/**
 * @brief Returns the maximum of two elements given
 * @param __a First element
 * @param __b Second element
 * @since v0.0.2
 */
#define max(__a, __b) (((__a) > (__b)) ? (__a) : (__b))
#endif /* max */

#ifndef likely
#if defined(__GNUC__) || defined(__clang__)
/**
 * @brief Hints to the compiler that this condition is likely to be true. Useful for hot path optimization and branch prediction hits.
 * @note Using this incorrectly actually worsens performance. Userland should avoid it.
 * @warning This macro is only defined for @b gcc and @b clang compilers. Other compilers are presently unsupported.
 * @since v0.0.2
 */
#define likely(cond) (__builtin_expect(!!(cond), 1))
#else
#define likely(cond) (cond)
#endif /* __GNUC__ || __clang__  */
#endif /* likely */

#ifndef unlikely
#if defined(__GNUC__) || defined(__clang__)
/**
 * @brief Hints to the compiler that this condition is likely to be false. Useful for hot path optimization and branch prediction hits.
 * @note Using this incorrectly actually worsens performance. Userland should avoid it without proper profiling data.
 * @warning This macro is only defined for @b gcc and @b clang compilers. Other compilers are presently unsupported.
 * @since v0.0.2
 */
#define unlikely(cond) (__builtin_expect(!!(cond), 0))
#else
#define unlikely(cond) (cond)
#endif /* __GNUC__ || __clang__  */
#endif /* unlikely */
