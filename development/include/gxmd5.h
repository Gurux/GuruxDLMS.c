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

#ifndef GXMD5_H
#define GXMD5_H

#ifdef __cplusplus
extern "C"
{
#endif

/*If MD5 is not used. */
#include "gxignore.h"
#ifndef DLMS_IGNORE_HIGH_MD5

#include "bytebuffer.h"

    /* Constants . */
#define S11 7
#define S12 12
#define S13 17
#define S14 22
#define S21 5
#define S22 9
#define S23 14
#define S24 20
#define S31 4
#define S32 11
#define S33 16
#define S34 23
#define S41 6
#define S42 10
#define S43 15
#define S44 21

    /**
     * Calculate a 16-byte MD5 digest of the complete logical input buffer.
     * @param data Initialized input; position is ignored and unchanged.
     * @param crypted Initialized distinct output buffer; at least 16 bytes of writable capacity are needed.
     * @return Zero on success or a capacity/allocation error. Logical output size becomes 16.
     * @note Output storage remains owned according to its existing attachment mode.
     */
    int gxmd5_encrypt(gxByteBuffer *data, gxByteBuffer *crypted);

#endif /*DLMS_IGNORE_HIGH_MD5 */

#ifdef __cplusplus
}
#endif

#endif /*GXMD5_H */
