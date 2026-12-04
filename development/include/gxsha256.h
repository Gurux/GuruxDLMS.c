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

#ifndef GXSHA_256
#define GXSHA_256

#include "gxignore.h"
#ifndef DLMS_IGNORE_HIGH_SHA256
#ifdef __cplusplus
extern "C"
{
#endif

#include "bytebuffer.h"

    /**
     * Calculate a 32-byte SHA-256 digest.
     * @param data Initialized input; set position to zero to hash its full logical size.
     * @param digest Initialized distinct output buffer with 32 writable bytes available.
     * @return Zero on success or a capacity/allocation error.
     * @note Input position is restored before return. Output storage ownership is unchanged;
     * logical output contents are replaced on success.
     */
    int gxsha256_hash(gxByteBuffer *data, gxByteBuffer *digest);

#ifdef __cplusplus
}
#endif
#endif /*DLMS_IGNORE_HIGH_SHA256 */

#endif /*GXSHA_256 */
