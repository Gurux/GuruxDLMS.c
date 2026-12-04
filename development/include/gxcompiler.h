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

#ifndef GXCOMPILER_H
#define GXCOMPILER_H

/**
 * @def GX_C90_EXTENSION
 * @brief Mark an existing public layout that requires a compiler extension.
 *
 * C90 cannot express anonymous union members, enum-typed bit-fields, or the
 * existing error enum's full unsigned range without changing the public API.
 * GCC and Clang accept these existing layouts using their documented
 * __extension__ prefix. Other supported compilers retain their native syntax.
 * This macro does not change sizes, alignment, names, storage or runtime work.
 * It is not a blanket suppression for C99 statements in implementation code.
 */
#ifndef GX_C90_EXTENSION
#if defined(__GNUC__)
#define GX_C90_EXTENSION __extension__
#else
#define GX_C90_EXTENSION
#endif
#endif

#endif /* GXCOMPILER_H */
