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

#ifndef SHAMIR_H
#define SHAMIR_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "curve.h"
#include "publicKey.h"
#include "bytebuffer.h"
#include "bigInteger.h"

    /*/ <summary> */
    /*/ Count Shamir's trick. */
    /*/ </summary> */
    /*/ <param name="curve">Used curve.</param> */
    /*/ <param name="pub">Public key.</param> */
    /*/ <param name="ret">Result.</param> */
    /*/ <param name="u1"></param> */
    /*/ <param name="u2"></param> */
    int shamirs_trick(gxCurve *curve,
                      gxPublicKey *pub,
                      gxEccPoint *ret,
                      bigInteger *u1,
                      bigInteger *u2);

    /*/ <summary> */
    /*/ Add points. */
    /*/ </summary> */
    /*/ <param name="curve">Used curve.</param> */
    /*/ <param name="ret">Result.</param> */
    /*/ <param name="p1">Point 1.</param> */
    /*/ <param name="p2">Point 2.</param> */
    int shamirs_pointAdd(gxCurve *curve,
                         gxEccPoint *ret,
                         gxEccPoint *p1,
                         gxEccPoint *p2);

    /*/ <summary> */
    /*/ Double point. */
    /*/ </summary> */
    /*/ <param name="curve">Used curve.</param> */
    /*/ <param name="ret">Result value.</param> */
    /*/ <param name="p1">Point to double</param> */
    int shamirs_pointDouble(gxCurve *curve,
                            gxEccPoint *ret,
                            gxEccPoint *p1);

    /*/ <summary> */
    /*/ Multiply point with big integer value. */
    /*/ </summary> */
    /*/ <param name="curve">Used curve.</param> */
    /*/ <param name="value">Return value.</param> */
    /*/ <param name="point">Point.</param> */
    /*/ <param name="scalar">Scaler.</param> */
    int shamirs_pointMulti(gxCurve *curve,
                           gxEccPoint *value,
                           gxEccPoint *point,
                           bigInteger *scalar);

#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */

#ifdef __cplusplus
}
#endif

#endif /*SHAMIR_H */
