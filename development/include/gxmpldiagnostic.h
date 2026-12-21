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

/** @file gxmpldiagnostic.h
 * @brief COSEM gxMplDiagnostic declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMPLDIAGNOSTIC_H
#define GURUX_COSEM_GXMPLDIAGNOSTIC_H

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        unsigned char proactiveForwarding;
        unsigned char z;
        unsigned char timeUnit;
        uint16_t seedEntryLifetime;
        unsigned char dataMessageK;
        uint16_t dataMessageMinimumInterval;
        unsigned char dataMessageMaximumInterval;
        uint16_t dataMessageTimerExpirations;
        unsigned char controlMessageK;
        uint16_t controlMessageMinimumInterval;
        unsigned char controlMessageMaximumInterval;
        uint16_t controlMessageTimerExpirations;
    } gxMplDiagnostic;
    void gxnet_initMplDiagnostic(gxMplDiagnostic *object);
    void gxnet_clearMplDiagnostic(gxMplDiagnostic *object);
#endif

#endif /* GURUX_COSEM_GXMPLDIAGNOSTIC_H */
