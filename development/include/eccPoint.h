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

#ifndef ECCPOINT_H
#define ECCPOINT_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#include "bigInteger.h"

    /*ECC x and y points in the curve.*/
    /**
     * Elliptic-curve affine coordinates, each backed by its bigInteger inline storage.
     * Initialize both coordinates with eccPoint_init before arithmetic.
     */
    typedef struct
    {
        /**
        * x point.
        */
        bigInteger x;
        /**
        * y point.
        */
        bigInteger y;
    } gxEccPoint;

    /*Initialize curve.*/
    /**
     * Initialize both coordinate big integers to their empty state.
     * @param point Point storage to initialize.
     * @return Zero.
     * @note The coordinates use the inline storage provided by bigInteger.
     */
    int eccPoint_init(gxEccPoint *point);

#ifdef __cplusplus
}
#endif

#endif /*ECCPOINT_H */
