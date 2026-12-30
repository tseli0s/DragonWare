/**********************************************************************
 * FILE: _stdint.h
 * PURPOSE: IA32-dependent integer types implementation
 * PROJECT: DragonWare C Library
 * DATE: 06-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later.html)
 ***********************************************************************/

#pragma once

#ifndef __DLIBC_STDINT_H__ /* Defined in libc/include/stdint.h */
#error Do not include machine-dependent _stdint.h directly!
#endif /* __DLIBC_STDINT_H__ */

typedef signed char        int8_t;
typedef unsigned char      uint8_t;
typedef signed short       int16_t;
typedef unsigned short     uint16_t;
typedef signed int         int32_t;
typedef unsigned int       uint32_t;
typedef signed long long   int64_t;
typedef unsigned long long uint64_t;

typedef int8_t   int_least8_t;
typedef uint8_t  uint_least8_t;
typedef int16_t  int_least16_t;
typedef uint16_t uint_least16_t;
typedef int32_t  int_least32_t;
typedef uint32_t uint_least32_t;
typedef int64_t  int_least64_t;
typedef uint64_t uint_least64_t;

typedef int32_t  int_fast8_t;
typedef int32_t  int_fast16_t;
typedef int32_t  int_fast32_t;
typedef int64_t  int_fast64_t;
typedef uint32_t uint_fast8_t;
typedef uint32_t uint_fast16_t;
typedef uint32_t uint_fast32_t;
typedef uint64_t uint_fast64_t;

typedef uint32_t uintptr_t;
typedef int32_t  intptr_t;

/* Normally these are defined in stddef.h however because they differ by architecture and this file
 * is specifically here for this purpose we'll define them here and include them in stddef.h */
typedef signed long ptrdiff_t;
typedef uint32_t    size_t;
typedef int32_t     ssize_t;

typedef int64_t  intmax_t;
typedef uint64_t uintmax_t;

#define INT8_MIN           ((int8_t)(-128))
#define INT8_MAX           ((int8_t)127)
#define UINT8_MIN          ((uint8_t)0x00)
#define UINT8_MAX          ((uint8_t)0xFF)
#define INT16_MIN          ((int16_t)(-32768))
#define INT16_MAX          ((int16_t)32767)
#define UINT16_MIN         ((uint16_t)0x0000)
#define UINT16_MAX         ((uint16_t)0xFFFF)
#define UINT32_MIN         ((uint32_t)0x00000000)
#define UINT32_MAX         ((uint32_t)0xFFFFFFFF)
#define INT32_MIN          ((int32_t)(-2147483648))
#define INT32_MAX          ((int32_t)2147483647)
#define UINT64_MIN         ((uint64_t)0x0000000000000000ULL)
#define UINT64_MAX         ((uint64_t)0xFFFFFFFFFFFFFFFFULL)
#define INT64_MIN          ((int64_t)(-9223372036854775807LL - 1))
#define INT64_MAX          ((int64_t)9223372036854775807LL)

#define INT_MIN            ((int)INT32_MIN)
#define INT_MAX            ((int)INT32_MAX)

#define LONG_MIN           ((long)INT_MIN)
#define LONG_MAX           ((long)INT_MAX)
#define LLONG_MIN          ((long long)INT64_MIN)
#define LLONG_MAX          ((long long)INT64_MAX)

#define INT_LEAST8_MIN     (INT8_MIN)
#define INT_LEAST8_MAX     (INT8_MAX)
#define UINT_LEAST8_MIN    (UINT8_MIN)
#define UINT_LEAST8_MAX    (UINT8_MAX)
#define INT_LEAST16_MIN    (INT16_MIN)
#define INT_LEAST16_MAX    (INT16_MAX)
#define UINT_LEAST16_MIN   (UINT16_MIN)
#define UINT_LEAST16_MAX   (UINT16_MAX)
#define INT_LEAST32_MIN    (INT32_MIN)
#define INT_LEAST32_MAX    (INT32_MAX)
#define UINT_LEAST32_MIN   (UINT32_MIN)
#define UINT_LEAST32_MAX   (UINT32_MAX)
#define INT_LEAST64_MIN    (INT64_MIN)
#define INT_LEAST64_MAX    (INT64_MAX)
#define UINT_LEAST64_MIN   (UINT64_MIN)
#define UINT_LEAST64_MAX   (UINT64_MAX)

#define INT8_WIDTH         (8)
#define UINT8_WIDTH        (8)
#define INT16_WIDTH        (16)
#define UINT16_WIDTH       (16)
#define INT32_WIDTH        (32)
#define UINT32_WIDTH       (32)
#define INT64_WIDTH        (64)
#define UINT64_WIDTH       (64)

#define INT_LEAST8_WIDTH   (8)
#define UINT_LEAST8_WIDTH  (8)
#define INT_LEAST16_WIDTH  (16)
#define UINT_LEAST16_WIDTH (16)
#define INT_LEAST32_WIDTH  (32)
#define UINT_LEAST32_WIDTH (32)
#define INT_LEAST64_WIDTH  (64)
#define UINT_LEAST64_WIDTH (64)

#define INT_FAST8_WIDTH    (32)
#define UINT_FAST8_WIDTH   (32)
#define INT_FAST16_WIDTH   (32)
#define UINT_FAST16_WIDTH  (32)
#define INT_FAST32_WIDTH   (32)
#define UINT_FAST32_WIDTH  (32)
#define INT_FAST64_WIDTH   (64)
#define UINT_FAST64_WIDTH  (64)

#define INTPTR_WIDTH       (32)
#define UINTPTR_WIDTH      (32)
#define PTRDIFF_WIDTH      (32)
#define SIZE_WIDTH         (32)
#define SSIZE_WIDTH        (32)
#define INTMAX_WIDTH       (64)
#define UINTMAX_WIDTH      (64)

#define INT_FAST8_MIN      (INT32_MIN)
#define INT_FAST8_MAX      (INT32_MAX)
#define UINT_FAST8_MIN     (UINT32_MIN)
#define UINT_FAST8_MAX     (UINT32_MAX)
#define INT_FAST16_MIN     (INT32_MIN)
#define INT_FAST16_MAX     (INT32_MAX)
#define UINT_FAST16_MIN    (UINT32_MIN)
#define UINT_FAST16_MAX    (UINT32_MAX)
#define INT_FAST32_MIN     (INT32_MIN)
#define INT_FAST32_MAX     (INT32_MAX)
#define UINT_FAST32_MIN    (UINT32_MIN)
#define UINT_FAST32_MAX    (UINT32_MAX)
#define INT_FAST64_MIN     (INT64_MIN)
#define INT_FAST64_MAX     (INT64_MAX)
#define UINT_FAST64_MIN    (UINT64_MIN)
#define UINT_FAST64_MAX    (UINT64_MAX)

#define INTPTR_MIN         (INT32_MIN)
#define INTPTR_MAX         (INT32_MAX)
#define UINTPTR_MAX        (UINT32_MAX)

#define PTRDIFF_MIN        ((ptrdiff_t)INT32_MIN)
#define PTRDIFF_MAX        ((ptrdiff_t)INT32_MAX)
#define SIZE_MAX           ((size_t)UINT32_MAX)

#define INTMAX_MIN         (INT64_MIN)
#define INTMAX_MAX         (INT64_MAX)
#define UINTMAX_MIN        (UINT64_MIN)
#define UINTMAX_MAX        (UINT64_MAX)
