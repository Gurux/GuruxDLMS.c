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

/** @file gxprimenbofdmplcmaccounters.h
 * @brief COSEM gxPrimeNbOfdmPlcMacCounters declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPRIMENBOFDMPLCMACCOUNTERS_H
#define GURUX_COSEM_GXPRIMENBOFDMPLCMACCOUNTERS_H

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacCounters
    */
    /**
     * @brief PRIME MAC counters.
     *
     * Records successful traffic and channel access problems in the PRIME link layer.
     *
     * Source: Gurux.Documenter/pages/PRIME.MAC.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. TxDataPktCount: Counts data packets successfully transmitted.
     *
     * 3. RxDataPktCount: Counts data packets successfully received.
     *
     * 4. TxCtrlPktCount: Counts link control packets successfully transmitted.
     *
     * 5. RxCtrlPktCount: Counts link control packets successfully received.
     *
     * 6. CsmaFailCount: Counts transmission requests that failed to gain channel access after the
     * permitted attempts.
     *
     * 7. CsmaChBusyCount: Counts channel access attempts that found the channel busy.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*Count of successfully transmitted MSDUs.*/
        /**
         * Attribute 2: Counts data packets successfully transmitted.
         */
        uint32_t txDataPktCount;

        /*Count of successfully received MSDUs whose destination address was this node.*/
        /**
         * Attribute 3: Counts data packets successfully received.
         */
        uint32_t rxDataPktCount;

        /*Count of successfully transmitted MAC control packets.*/
        /**
         * Attribute 4: Counts link control packets successfully transmitted.
         */
        uint32_t txCtrlPktCount;

        /*Count of successfully received MAC control packets whose destination was this node.*/
        /**
         * Attribute 5: Counts link control packets successfully received.
         */
        uint32_t rxCtrlPktCount;

        /*Count of failed CSMA transmit attempts.*/
        /**
         * Attribute 6: Counts transmission requests that failed to gain channel access after the permitted
         * attempts.
         */
        uint32_t csmaFailCount;

        /*Count of number of times this node has to back off SCP transmission due to channel busy state.*/
        /**
         * Attribute 7: Counts channel access attempts that found the channel busy.
         */
        uint32_t csmaChBusyCount;
    } gxPrimeNbOfdmPlcMacCounters;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */

#endif /* GURUX_COSEM_GXPRIMENBOFDMPLCMACCOUNTERS_H */
