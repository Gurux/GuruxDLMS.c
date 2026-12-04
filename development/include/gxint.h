/*
 * --------------------------------------------------------------------------
 * Gurux Ltd
 *
 * Copyright (c) Gurux Ltd.
 *
 * This file is part of Gurux Device Framework.
 *
 * Commit: $Format:%H$
 * Date:   $Format:%cI$
 *
 * This software is available under either of the following licenses:
 *
 * 1. GNU General Public License, version 2 only (GPL-2.0-only).
 *    See the LICENSE file included with this distribution.
 *
 * 2. A commercial license granted by Gurux Ltd under a separate written
 *    agreement. Use under this option requires a valid commercial license
 *    and is governed by the terms of that agreement.
 *
 * If you have not obtained a commercial license from Gurux Ltd,
 * use of this software is governed by GPL-2.0-only.
 *
 * Commercial licensing: https://www.gurux.fi/
 *
 * SPDX-License-Identifier: GPL-2.0-only OR LicenseRef-Gurux-Commercial
 * --------------------------------------------------------------------------
 */

#ifndef GXINT_H
#define GXINT_H

#include "gxcompiler.h"

#include <stdint.h>
/**
 * @file gxint.h
 * @brief Fixed-width integer portability boundary.
 *
 * Supported GCC/Clang toolchains provide their fixed-width types in C90 mode
 * as well as C99 mode. Do not redefine those type names as macros: newlib
 * headers may declare the same typedefs after this header is included.
 * Existing non-GNU pre-C99 fallback spellings are retained for their target
 * compilers. Native 64-bit arithmetic remains a compiler requirement on
 * targets whose unsigned long is only 32 bits; this cannot be expressed by
 * ISO C90 without replacing the public types and arithmetic implementation.
 */
#if !defined(_WIN32) && !defined(_WIN64) && !defined(__linux__) && !defined(ARDUINO) && !defined(__GNUC__) && !defined(__clang__) && !(__STDC_VERSION__ >= 199901L)
#ifdef __cplusplus
extern "C"
{
#endif
#if !defined(uint16_t) && !defined(_UINT16_T_DECLARED)
#define uint16_t unsigned short
#endif /*!defined(uint16_t) && !defined(_UINT16_T_DECLARED) */
#if !defined(uint32_t) && !defined(_UINT32_T_DECLARED)
#define uint32_t unsigned int
#endif /*!defined(uint32_t) && !defined(_UINT32_T_DECLARED) */
#if !defined(uint64_t) && !defined(_UINT64_T_DECLARED)
/** @brief ABI-preserving unsigned 64-bit type for pre-C99 embedded compilers. */
GX_C90_EXTENSION typedef unsigned long long gx_uint64_c90;
#define uint64_t gx_uint64_c90
#endif /*#!defined(uint64_t) && !defined(_UINT64_T_DECLARED) */

#if !defined(int16_t) && !defined(_INT16_T_DECLARED)
#define int16_t short
#endif /*!defined(int16_t) && !defined(_INT16_T_DECLARED) */
#if !defined(int32_t) && !defined(_INT32_T_DECLARED)
#define int32_t int
#endif /*!defined(int32_t) && !defined(_INT32_T_DECLARED) */
#if !defined(int64_t) && !defined(_INT64_T_DECLARED)
/** @brief ABI-preserving signed 64-bit type for pre-C99 embedded compilers. */
GX_C90_EXTENSION typedef long long gx_int64_c90;
#define int64_t gx_int64_c90
#endif /*!defined(int64_t) && !defined(_INT64_T_DECLARED) */

#ifdef __cplusplus
}
#endif
#endif /*!defined(_WIN32) && !defined(_WIN64) && !defined(__linux__) && !defined(ARDUINO) */
#endif /*GXINT_H */
