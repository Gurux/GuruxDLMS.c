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

/** @file gxg3plcmaclayercounters.h
 * @brief COSEM gxG3PlcMacLayerCounters declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXG3PLCMACLAYERCOUNTERS_H
#define GURUX_COSEM_GXG3PLCMACLAYERCOUNTERS_H

#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3PlcMacLayerCounters
    */
    /**
     * @brief G3-PLC MAC layer counters.
     *
     * Records traffic and communication problems at the G3 power line link layer. Comparing readings
     * over time helps reveal congestion or poor links.
     *
     * Source: Gurux.Documenter/pages/G3-PLC.MAC.layer.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. TxDataPacketCount: Counts data packets successfully sent.
     *
     * 3. RxDataPacketCount: Counts data packets successfully received.
     *
     * 4. TxCmdPacketCount: Counts link management command packets successfully sent.
     *
     * 5. RxCmdPacketCount: Counts link management command packets successfully received.
     *
     * 6. CSMAFailCount: Counts attempts abandoned after reaching the channel access backoff limit.
     *
     * 7. CSMANoAckCount: Counts unicast data transmissions for which the expected acknowledgement did
     * not arrive.
     *
     * 8. BadCrcCount: Counts received frames that failed the CRC integrity check.
     *
     * 9. TxDataBroadcastCount: Counts broadcast data frames sent.
     *
     * 10. RxDataBroadcastCount: Counts broadcast data frames successfully received.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-10; version 1: attributes 1-10). Use the version-specific descriptions above where
     * provided.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note The generic action handler resets all nine counters.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*Successfully transmitted data packets.*/
        /**
         * Attribute 2: Counts data packets successfully sent.
         */
        uint32_t txDataPacketCount;
        /*Successfully received data packets.*/
        /**
         * Attribute 3: Counts data packets successfully received.
         */
        uint32_t rxDataPacketCount;
        /*Successfully transmitted command packets.*/
        /**
         * Attribute 4: Counts link management command packets successfully sent.
         */
        uint32_t txCmdPacketCount;
        /*Successfully received command packets.*/
        /**
         * Attribute 5: Counts link management command packets successfully received.
         */
        uint32_t rxCmdPacketCount;
        /*Counts the number of times when CSMA backoffs reach macMaxCSMABackoffs.*/
        /**
         * Attribute 6: Counts attempts abandoned after reaching the channel access backoff limit.
         */
        uint32_t cSMAFailCount;
        /*Counts the number of times when an ACK is not received while transmitting a unicast data frame.*/
        /**
         * Attribute 7: Counts unicast data transmissions for which the expected acknowledgement did not
         * arrive.
         */
        uint32_t cSMANoAckCount;
        /*Number of frames received with bad CRC.*/
        /**
         * Attribute 8: Counts received frames that failed the CRC integrity check.
         */
        uint32_t badCrcCount;
        /*The number of broadcast frames sent.*/
        /**
         * Attribute 9: Counts broadcast data frames sent.
         */
        uint32_t txDataBroadcastCount;
        /*Successfully received broadcast packets.*/
        /**
         * Attribute 10: Counts broadcast data frames successfully received.
         */
        uint32_t rxDataBroadcastCount;
    } gxG3PlcMacLayerCounters;
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */

#endif /* GURUX_COSEM_GXG3PLCMACLAYERCOUNTERS_H */
