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

/** @file gxcoapsetup.h
 * @brief COSEM gxCoAPSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXCOAPSETUP_H
#define GURUX_COSEM_GXCOAPSETUP_H

#ifndef DLMS_IGNORE_COAP_SETUP
    typedef enum
    {
        DLMS_COAP_TRANSPORT_MODE_RELIABLE = 1,
        DLMS_COAP_TRANSPORT_MODE_UNRELIABLE = 2,
        DLMS_COAP_TRANSPORT_MODE_RELIABLE_UNRELIABLE = 3
    } DLMS_COAP_TRANSPORT_MODE;

    /** COSEM CoAPSetup (class 152), version 0. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: udpReference. */
        unsigned char udpReference[6];
        /** Attribute 3: ackTimeout. */
        uint16_t ackTimeout;
        /** Attribute 4: ackRandomFactor. */
        uint16_t ackRandomFactor;
        /** Attribute 5: maxRetransmit. */
        uint16_t maxRetransmit;
        /** Attribute 6: nStart. */
        uint16_t nStart;
        /** Attribute 7: delayAckTimeout. */
        uint16_t delayAckTimeout;
        /** Attribute 8: exponentialBackOff. */
        uint16_t exponentialBackOff;
        /** Attribute 9: probingRate. */
        uint16_t probingRate;
        /** Attribute 10: coAPUriPath. */
        gxByteBuffer coAPUriPath;
        /** Attribute 11: transportMode. */
        unsigned char transportMode;
        /** Attribute 12: wrapperVersion. */
        dlmsVARIANT wrapperVersion;
        /** Attribute 13: tokenLength. */
        unsigned char tokenLength;
    } gxCoAPSetup;
#endif

#endif /* GURUX_COSEM_GXCOAPSETUP_H */
