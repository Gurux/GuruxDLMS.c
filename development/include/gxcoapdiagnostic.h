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

/** @file gxcoapdiagnostic.h
 * @brief COSEM gxCoAPDiagnostic declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXCOAPDIAGNOSTIC_H
#define GURUX_COSEM_GXCOAPDIAGNOSTIC_H

#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    /** COSEM CoAPDiagnostic (class 153), version 0. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: messagesCounter, in protocol field order. */
        struct
        {
            uint32_t tx;
            uint32_t rx;
            uint32_t txResend;
            uint32_t txReset;
            uint32_t rxReset;
            uint32_t txAck;
            uint32_t rxAck;
            uint32_t rxDrop;
            uint32_t txNonPiggybacked;
            uint32_t maxRtxExceeded;
        } messagesCounter;
        /** Attribute 3: requestResponseCounter, in protocol field order. */
        struct
        {
            uint32_t rxRequests;
            uint32_t txRequests;
            uint32_t rxResponse;
            uint32_t txResponse;
            uint32_t txClientError;
            uint32_t rxClientError;
            uint32_t txServerError;
            uint32_t rxServerError;
        } requestResponseCounter;
        /** Attribute 4: btCounter, in protocol field order. */
        struct
        {
            uint32_t blockWiseTransferStarted;
            uint32_t blockWiseTransferCompleted;
            uint32_t blockWiseTransferTimeout;
        } btCounter;
        /** Attribute 5: last counter capture identifier and timestamp. */
        struct
        {
            unsigned char attributeId;
            gxtime timeStamp;
        } captureTime;
    } gxCoAPDiagnostic;
#endif

#endif /* GURUX_COSEM_GXCOAPDIAGNOSTIC_H */
