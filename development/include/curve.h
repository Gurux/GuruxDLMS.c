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

#ifndef CURVE_H
#define CURVE_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#include "enums.h"
#include "bigInteger.h"
#include "eccPoint.h"

    /**
     * Elliptic-curve domain parameters and generator, populated by curve_init.
     * The bigInteger data pointers refer to static curve constants after initialization.
     * Treat these domain parameters as read-only; do not modify their pointed-to words.
     */
    typedef struct
    {
        /**
        * ECC curve a value.
        */
        bigInteger a;
        /**
        * ECC curve p value.
        */
        bigInteger p;
        /**
        * ECC curve b parameter.
        */
        bigInteger b;
        /**
         x and y-coordinate of base point G
        */
        gxEccPoint g;
        /**
         Order of point G in ECC curve.
        */
        bigInteger n;
    } gxCurve;

    /*Initialize curve.*/
    /**
     * Select static elliptic-curve domain parameters without allocating.
     * @param curve Destination curve metadata.
     * @param scheme ECC_P256 or ECC_P384.
     * @return Zero on success or DLMS_ERROR_CODE_INVALID_PARAMETER for an unsupported scheme.
     * @note Referenced parameter words have static lifetime and must not be modified.
     */
    int curve_init(gxCurve *curve, ECC scheme);

#ifdef __cplusplus
}
#endif

#endif /*CURVE_H */
