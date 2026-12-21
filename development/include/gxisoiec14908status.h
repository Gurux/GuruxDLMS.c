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

/** @file gxisoiec14908status.h
 * @brief COSEM gxIsoIec14908Status declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXISOIEC14908STATUS_H
#define GURUX_COSEM_GXISOIEC14908STATUS_H

#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    typedef struct
    {
        gxObject base;
        uint16_t transmissionErrors;
        uint16_t transmitTxFailure;
        uint16_t transmitTxRetries;
        uint16_t receiveTxFull;
        uint16_t lostMessages;
        uint16_t missedMessages;
        uint16_t layer2Received;
        uint16_t layer3Received;
        uint32_t messagesReceived;
        uint32_t messagesValidated;
        uint32_t resetDefaults[10];
    } gxIsoIec14908Status;
#endif

#endif /* GURUX_COSEM_GXISOIEC14908STATUS_H */
