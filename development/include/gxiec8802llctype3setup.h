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

/** @file gxiec8802llctype3setup.h
 * @brief COSEM gxIec8802LlcType3Setup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIEC8802LLCTYPE3SETUP_H
#define GURUX_COSEM_GXIEC8802LLCTYPE3SETUP_H

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIec8802LlcType3Setup */
    /**
     * @brief IEC 8802 LLC type 3 setup.
     *
     * Configures acknowledged connectionless LLC type 3 PDU size, retries and lifetimes.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. maximum Octets ACn Pdu: Maximum number of octets in an ACn command PDU, N3.
     *
     * 3. maximum Transmissions: Maximum number of times in transmissions N4.
     *
     * 4. acknowledgement Time: Acknowledgement time, T1.
     *
     * 5. receive Lifetime: Receive lifetime variable, T2.
     *
     * 6. transmit Lifetime: Transmit lifetime variable, T3.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Maximum number of octets in an ACn command PDU, N3.
        */
        /**
         * Attribute 2: Maximum number of octets in an ACn command PDU, N3.
         */
        uint16_t maximumOctetsACnPdu;
        /**
        * Maximum number of times in transmissions N4.
        */
        /**
         * Attribute 3: Maximum number of times in transmissions N4.
         */
        unsigned char maximumTransmissions;
        /**
        * Acknowledgement time, T1.
        */
        /**
         * Attribute 4: Acknowledgement time, T1.
         */
        uint16_t acknowledgementTime;
        /**
        * Receive lifetime variable, T2.
        */
        /**
         * Attribute 5: Receive lifetime variable, T2.
         */
        uint16_t receiveLifetime;
        /**
        * Transmit lifetime variable, T3.
        */
        /**
         * Attribute 6: Transmit lifetime variable, T3.
         */
        uint16_t transmitLifetime;
    } gxIec8802LlcType3Setup;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */

#endif /* GURUX_COSEM_GXIEC8802LLCTYPE3SETUP_H */
