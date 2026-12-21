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

/** @file gxfskmaccounters.h
 * @brief COSEM gxFSKMacCounters declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXFSKMACCOUNTERS_H
#define GURUX_COSEM_GXFSKMACCOUNTERS_H

#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    typedef struct
    {
        uint16_t first;
        uint32_t second;
    } gxUint16PairUint32;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKMacCounters */
    /**
     * @brief S-FSK MAC counters.
     *
     * Records synchronisation history, repeated traffic and frame integrity results on an S-FSK
     * network.
     *
     * Source: Gurux.Documenter/pages/S-FSK.MAC.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. SynchronizationRegister: Records how often the device has synchronised with each initiator.
     *
     * 3. Desynchronization listing: Counts losses of synchronisation according to their cause, helping
     * distinguish timeouts from other failures.
     *
     * 4. BroadcastFramesCounter: Counts received broadcast frames separately for each source MAC
     * address.
     *
     * 5. RepetitionsCounter: Counts repetition phases in which the device forwards a received frame as
     * a repeater. Several copies sent during one repetition phase count only once.
     *
     * 6. TransmissionsCounter: Counts transmission phases initiated by the device, including
     * repetitions of its own frame. Forwarding a received frame is counted separately as a repetition
     * phase.
     *
     * 7. CrcOkFramesCounter: Counts received frames that passed their CRC integrity check.
     *
     * 8. CrcNOkFramesCounter: Counts received frames that failed their CRC integrity check.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Hardware-dependent actions are supplied through the application action callback.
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
        * List of synchronization registers.
        */
        /**
         * Attribute 2: Records how often the device has synchronised with each initiator.
         */
        gxArray synchronizationRegister; /*List<gxUint16PairUint32> */

        uint32_t physicalLayerDesynchronization;
        uint32_t timeOutNotAddressedDesynchronization;

        uint32_t timeOutFrameNotOkDesynchronization;

        uint32_t writeRequestDesynchronization;
        uint32_t wrongInitiatorDesynchronization;
        /**
        * List of broadcast frames counter.
        */
        /**
         * Attribute 4: Counts received broadcast frames separately for each source MAC address.
         */
        gxArray broadcastFramesCounter; /*list<gxUint16PairUint32> */
        /**
        * Repetitions counter.
        */
        /**
         * Attribute 5: Counts repetition phases in which the device forwards a received frame as a
         * repeater. Several copies sent during one repetition phase count only once.
         */
        uint32_t repetitionsCounter;
        /**
        * Transmissions counter.
        */
        /**
         * Attribute 6: Counts transmission phases initiated by the device, including repetitions of its
         * own frame. Forwarding a received frame is counted separately as a repetition phase.
         */
        uint32_t transmissionsCounter;
        /**
        * CRC OK frames counter.
        */
        /**
         * Attribute 7: Counts received frames that passed their CRC integrity check.
         */
        uint32_t crcOkFramesCounter;
        /**
        * CRC NOK frames counter.
        */
        /**
         * Attribute 8: Counts received frames that failed their CRC integrity check.
         */
        uint32_t crcNOkFramesCounter;
    } gxFSKMacCounters;
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */

#endif /* GURUX_COSEM_GXFSKMACCOUNTERS_H */
