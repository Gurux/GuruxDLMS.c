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

/** @file gxmbusdiagnostic.h
 * @brief COSEM gxMbusDiagnostic declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMBUSDIAGNOSTIC_H
#define GURUX_COSEM_GXMBUSDIAGNOSTIC_H

#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
    /*Last changed value.*/
    typedef struct
    {
        /*Attribute ID.*/
        unsigned char attributeId;
        gxtime timeStamp;
    } gxCaptureTime;

    typedef struct
    {
        /*Client ID.*/
        unsigned char clientId;
        /*Counter.*/
        uint32_t counter;
        /*Time stamp.*/
        gxtime timeStamp;
    } gxBroadcastFrameCounter;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMbusDiagnostic
    */
    /**
     * @brief M-Bus diagnostics.
     *
     * Shows the health and traffic statistics of an M-Bus communication link.
     *
     * Source: Gurux.Documenter/pages/M-Bus.diagnostics.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Received signal strength: Shows the strength of the last received wireless M-Bus signal in
     * dBm. This applies to bidirectional wireless communication.
     *
     * 3. Channel Id: Identifies the channel on which communication is taking place.
     *
     * 4. Link status: Reports the current condition of the communication link.
     *
     * 5. Broadcast frames: Records broadcast reception counts separately for each client identifier,
     * together with the time of the last received frame.
     *
     * 6. Transmissions: Counts frames transmitted by the interface.
     *
     * 7. Received frames: Counts received frames that passed their checksum check.
     *
     * 8. Failed received frames: Counts received frames that failed their checksum check.
     *
     * 9. Capture time: Identifies the most recently changed diagnostic attribute and records when it
     * changed.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note The generic action handler resets diagnostic counters and capture time.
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
        /*Received signal strength in dBm.*/
        /**
         * Attribute 2: Shows the strength of the last received wireless M-Bus signal in dBm. This applies
         * to bidirectional wireless communication.
         */
        unsigned char receivedSignalStrength;
        /*Currently used channel ID.*/
        /**
         * Attribute 3: Identifies the channel on which communication is taking place.
         */
        unsigned char channelId;
        /*Link status.*/
        /**
         * Attribute 4: Reports the current condition of the communication link.
         */
        DLMS_MBUS_LINK_STATUS linkStatus;
        /*Broadcast frame counters*/
        /**
         * Attribute 5: Records broadcast reception counts separately for each client identifier, together
         * with the time of the last received frame.
         */
        gxArray broadcastFrames;
        /*Transmitted frames.*/
        /**
         * Attribute 6: Counts frames transmitted by the interface.
         */
        uint32_t transmissions;
        /*Received frames with a correct checksum.*/
        /**
         * Attribute 7: Counts received frames that passed their checksum check.
         */
        uint32_t receivedFrames;
        /*Received frames with a incorrect checksum.*/
        /**
         * Attribute 8: Counts received frames that failed their checksum check.
         */
        uint32_t failedReceivedFrames;
        /* Last time when receivedSignalStrength, linkStatus, transmissions,
        receivedFrames or failedReceivedFrames was changed.*/
        /**
         * Attribute 9: Identifies the most recently changed diagnostic attribute and records when it
         * changed.
         */
        gxCaptureTime captureTime;
    } gxMbusDiagnostic;
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */

#endif /* GURUX_COSEM_GXMBUSDIAGNOSTIC_H */
