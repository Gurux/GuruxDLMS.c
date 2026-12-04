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

#ifndef GX_MEM
#define GX_MEM
#include "gxignore.h"
#if !defined(DLMS_USE_CUSTOM_MALLOC) && !defined(DLMS_IGNORE_MALLOC)

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdlib.h> /* malloc and free needs this or error is generated. */
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif

#ifndef gxfree
/**
 * Release library-owned heap storage using the default C allocator.
 * Custom allocation builds must provide matching allocation and release operations.
 */
#define gxfree(p) free(p)
#endif

#ifndef gxmalloc
/**
 * Allocate s bytes using malloc; returns NULL on allocation failure.
 * Release successful allocations using the matching gxfree operation.
 */
#define gxmalloc(s) malloc(s)
#endif

#ifndef gxcalloc
/**
 * Allocate p elements of s bytes each and zero their storage using calloc.
 * Returns NULL on allocation failure; release successful allocations using gxfree.
 */
#define gxcalloc(p, s) calloc(p, s)
#endif

#ifndef gxrealloc
/**
 * Resize a library-owned allocation to s bytes using realloc.
 * On failure the original allocation remains owned by the caller. A successful move invalidates
 * old pointers; use the returned pointer and eventually release it using gxfree.
 */
#define gxrealloc(p, s) realloc(p, s)
#endif

#ifdef __cplusplus
}
#endif
#endif /*!defined(DLMS_USE_CUSTOM_MALLOC) && !defined(DLMS_IGNORE_MALLOC) */
#endif /*GX_MEM */
