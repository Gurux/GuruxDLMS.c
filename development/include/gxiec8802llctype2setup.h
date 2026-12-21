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

/** @file gxiec8802llctype2setup.h
 * @brief COSEM gxIec8802LlcType2Setup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIEC8802LLCTYPE2SETUP_H
#define GURUX_COSEM_GXIEC8802LLCTYPE2SETUP_H

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIec8802LlcType2Setup */
    /**
     * @brief IEC 8802 LLC type 2 setup.
     *
     * Configures LLC type 2 windows, PDU size, retransmissions and protocol timers.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. transmit Window Size K: Transmit Window Size K.
     *
     * 3. transmit Window Size RW: Transmit Window Size RW.
     *
     * 4. maximum Octets Pdu: Maximum octets in I Pdu N1.
     *
     * 5. maximum Number Transmissions: Maximum number of transmissions, N2.
     *
     * 6. acknowledgement Timer: Acknowledgement timer in seconds.
     *
     * 7. bit Timer: P-bit timer in seconds.
     *
     * 8. reject Timer: Reject timer.
     *
     * 9. busy State Timer: Busy state timer.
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
        * Transmit Window Size K.
        */
        /**
         * Attribute 2: Transmit Window Size K.
         */
        unsigned char transmitWindowSizeK;
        /**
        * Transmit Window Size RW.
        */
        /**
         * Attribute 3: Transmit Window Size RW.
         */
        unsigned char transmitWindowSizeRW;
        /**
        * Maximum octets in I Pdu N1.
        */
        /**
         * Attribute 4: Maximum octets in I Pdu N1.
         */
        uint16_t maximumOctetsPdu;
        /**
        * Maximum number of transmissions, N2.
        */
        /**
         * Attribute 5: Maximum number of transmissions, N2.
         */
        unsigned char maximumNumberTransmissions;
        /**
        * Acknowledgement timer in seconds.
        */
        /**
         * Attribute 6: Acknowledgement timer in seconds.
         */
        uint16_t acknowledgementTimer;
        /**
        * P-bit timer in seconds.
        */
        /**
         * Attribute 7: P-bit timer in seconds.
         */
        uint16_t bitTimer;
        /**
        * Reject timer.
        */
        /**
         * Attribute 8: Reject timer.
         */
        uint16_t rejectTimer;
        /**
        * Busy state timer.
        */
        /**
         * Attribute 9: Busy state timer.
         */
        uint16_t busyStateTimer;
    } gxIec8802LlcType2Setup;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */

#endif /* GURUX_COSEM_GXIEC8802LLCTYPE2SETUP_H */
