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

/** @file gxiechdlcsetup.h
 * @brief COSEM gxIecHdlcSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIECHDLCSETUP_H
#define GURUX_COSEM_GXIECHDLCSETUP_H

#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIecHdlcSetup
    */
    /**
     * @brief IEC HDLC setup.
     *
     * This object configures the meter's HDLC communication port. It defines the line speed,
     * addressing, frame limits and timeouts used for a serial connection.
     *
     * Source: Gurux.Documenter/pages/IEC.HDLC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Communication speed: Sets the port's communication rate. Another protocol's entry procedure
     * may override this rate.
     *
     * 3. Window size transmit: Sets how many frames the meter may send before receiving an
     * acknowledgement. Connection setup can negotiate another value.
     *
     * 4. Window size receive: Sets how many frames the meter may receive before sending an
     * acknowledgement. Connection setup can negotiate another value.
     *
     * 5. Maximum information length transmit (version 0): Limits the information field in transmitted
     * frames to 32-128 bytes. A smaller size can be agreed during connection setup.
     *
     * 5. Maximum information length transmit (version 1): Limits the information field in transmitted
     * frames to 32-2030 bytes. A smaller size can be agreed during connection setup.
     *
     * 6. Maximum information length receive (version 0): Limits the information field in received
     * frames to 32-128 bytes. A smaller size can be agreed during connection setup.
     *
     * 6. Maximum information length receive (version 1): Limits the information field in received
     * frames to 32-2030 bytes. A smaller size can be agreed during connection setup.
     *
     * 7. Intercharacter timeout (version 0): Sets the gap in milliseconds after which received bytes
     * are treated as a complete frame. The configured range is 20-1000 milliseconds.
     *
     * 7. Intercharacter timeout (version 1): Sets the gap in milliseconds after which received bytes
     * are treated as a complete frame. The configured range is 20-6000 milliseconds.
     *
     * 8. Inactivity timeout: Sets how many seconds without a received frame cause disconnection. Zero
     * disables this timeout.
     *
     * 9. Device address: Holds the physical HDLC address used to reach the device.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-9; version 1: attributes 1-9). Use the version-specific descriptions above when an
     * attribute's meaning or representation differs.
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
         * Attribute 8: Sets how many seconds without a received frame cause disconnection. Zero disables
         * this timeout.
         */
        uint16_t inactivityTimeout;
        /**
         * Attribute 9: Holds the physical HDLC address used to reach the device.
         */
        uint16_t deviceAddress;
        uint16_t maximumInfoLengthTransmit;
        /**
         * Attribute 2: Sets the port's communication rate. Another protocol's entry procedure may override
         * this rate.
         */
        DLMS_BAUD_RATE communicationSpeed;
        /**
         * Attribute 3: Sets how many frames the meter may send before receiving an acknowledgement.
         * Connection setup can negotiate another value.
         */
        unsigned char windowSizeTransmit;
        /**
         * Attribute 4: Sets how many frames the meter may receive before sending an acknowledgement.
         * Connection setup can negotiate another value.
         */
        unsigned char windowSizeReceive;
        uint16_t interCharachterTimeout;
        uint16_t maximumInfoLengthReceive;
    } gxIecHdlcSetup;

#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */

#endif /* GURUX_COSEM_GXIECHDLCSETUP_H */
