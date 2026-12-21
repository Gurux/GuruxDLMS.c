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

/** @file gxprimenbofdmplcphysicallayercounters.h
 * @brief COSEM gxPrimeNbOfdmPlcPhysicalLayerCounters declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPRIMENBOFDMPLCPHYSICALLAYERCOUNTERS_H
#define GURUX_COSEM_GXPRIMENBOFDMPLCPHYSICALLAYERCOUNTERS_H

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcPhysicalLayerCounters
    */
    /**
     * @brief PRIME physical layer counters.
     *
     * Records corrupted bursts and queue overflows in the PRIME physical layer.
     *
     * Source: Gurux.Documenter/pages/PRIME.physical.layer.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. CrcIncorrectCount: Counts received bursts whose CRC integrity check failed.
     *
     * 3. CrcFailedCount: Counts bursts whose CRC passed but whose physical header contained an invalid
     * protocol value, revealing an error missed by the CRC.
     *
     * 4. TxDropCount: Counts occasions when the transmit queue was full and new or queued data had to
     * be discarded.
     *
     * 5. RxDropCount: Counts occasions when the receive queue was full and newly received or queued
     * data had to be discarded.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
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

        /*Number of bursts received on the physical layer for which the CRC was incorrect.*/
        /**
         * Attribute 2: Counts received bursts whose CRC integrity check failed.
         */
        uint16_t crcIncorrectCount;

        /* Number of bursts received on the physical layer for which the CRC was correct, but the Protocol field of PHY header had invalid value.*/
        /**
         * Attribute 3: Counts bursts whose CRC passed but whose physical header contained an invalid
         * protocol value, revealing an error missed by the CRC.
         */
        uint16_t crcFailedCount;

        /*Number of times when PHY layer received new data to transmit.*/
        /**
         * Attribute 4: Counts occasions when the transmit queue was full and new or queued data had to be
         * discarded.
         */
        uint16_t txDropCount;

        /*Number of times when the PHY layer received new data on the channel.*/
        /**
         * Attribute 5: Counts occasions when the receive queue was full and newly received or queued data
         * had to be discarded.
         */
        uint16_t rxDropCount;
    } gxPrimeNbOfdmPlcPhysicalLayerCounters;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */

#endif /* GURUX_COSEM_GXPRIMENBOFDMPLCPHYSICALLAYERCOUNTERS_H */
