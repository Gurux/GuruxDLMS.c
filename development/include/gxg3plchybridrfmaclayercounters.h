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

/** @file gxg3plchybridrfmaclayercounters.h
 * @brief COSEM gxG3PlcHybridRfMacLayerCounters declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXG3PLCHYBRIDRFMACLAYERCOUNTERS_H
#define GURUX_COSEM_GXG3PLCHYBRIDRFMACLAYERCOUNTERS_H

#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    typedef struct
    {
        gxObject base;
        uint32_t macRetryCountRf;
        uint32_t macMultipleRetryCountRf;
        uint32_t macTxFailCountRf;
        uint32_t macTxSuccessCountRf;
        uint32_t macFcsErrorCountRf;
        uint32_t macSecurityFailureCountRf;
        uint32_t macDuplicateFrameCountRf;
        uint32_t macRxSuccessCountRf;
    } gxG3PlcHybridRfMacLayerCounters;
#endif

#endif /* GURUX_COSEM_GXG3PLCHYBRIDRFMACLAYERCOUNTERS_H */
