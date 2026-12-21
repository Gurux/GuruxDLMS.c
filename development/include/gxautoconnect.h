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

/** @file gxautoconnect.h
 * @brief COSEM gxAutoConnect declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXAUTOCONNECT_H
#define GURUX_COSEM_GXAUTOCONNECT_H

#ifndef DLMS_IGNORE_AUTO_CONNECT
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAutoConnect
    */
    /**
     * @brief Auto Connect.
     *
     * This object controls outgoing connections or messages initiated by a meter. It defines
     * connection timing, retry behavior and destinations.
     *
     * Source: Gurux.Documenter/pages/Auto.Connect.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Mode (version 0): Selects whether automatic dialling is disabled, always allowed, limited to
     * the calling window, or allowed outside the window for alarms. Values 200-255 are manufacturer
     * specific.
     *
     * 2. Mode (version 1): Selects automatic dialling timing or delivery by SMS over the mobile or
     * telephone network, or by email. Values 200-255 are manufacturer specific.
     *
     * 2. Mode (version 2): Selects dialling and message delivery behavior, or packet network
     * connection modes 101-104. Packet modes keep the device connected permanently or during the
     * calling window, or connect when the connect method is invoked. Values 200-255 are manufacturer
     * specific.
     *
     * 3. Repetitions: Sets the maximum number of retries after unsuccessful connection attempts.
     *
     * 4. Repetition delay: Sets the wait in seconds before retrying a failed connection. Zero leaves
     * the delay unspecified.
     *
     * 5. Calling window: Lists the periods during which outgoing connection activity is allowed,
     * subject to the selected mode.
     *
     * 6. Phone list (version 0): Lists telephone numbers the modem calls for outgoing communication.
     *
     * 6. Destinations (versions 1-2): Lists remote destinations, such as telephone numbers or email
     * addresses, used for outgoing communication.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-6; version 1: attributes 1-6; version 2: attributes 1-6). Use the version-specific
     * descriptions above when an attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Connect: Requests a connection using the configured destinations and connection policy.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Communication is performed by the application action callback.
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
         * Attribute 2 (Mode (version 0)): Selects whether automatic dialling is disabled, always allowed,
         * limited to the calling window, or allowed outside the window for alarms. Values 200-255 are
         * manufacturer specific. Attribute 2 (Mode (version 1)): Selects automatic dialling timing or
         * delivery by SMS over the mobile or telephone network, or by email. Values 200-255 are
         * manufacturer specific. Attribute 2 (Mode (version 2)): Selects dialling and message delivery
         * behavior, or packet network connection modes 101-104. Packet modes keep the device connected
         * permanently or during the calling window, or connect when the connect method is invoked. Values
         * 200-255 are manufacturer specific.
         */
        DLMS_AUTO_CONNECT_MODE mode;
        /**
         * Attribute 5: Lists the periods during which outgoing connection activity is allowed, subject to
         * the selected mode.
         */
        gxArray callingWindow;
        /*Array of destination strings. */
        /**
         * Attribute 6: Lists remote destinations, such as telephone numbers or email addresses, used for
         * outgoing communication.
         */
        gxArray destinations;
        /**
         * Attribute 4: Sets the wait in seconds before retrying a failed connection. Zero leaves the delay
         * unspecified.
         */
        uint16_t repetitionDelay;
        /**
         * Attribute 3: Sets the maximum number of retries after unsuccessful connection attempts.
         */
        unsigned char repetitions;
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxAutoConnect;
#endif /*DLMS_IGNORE_AUTO_CONNECT */

#endif /* GURUX_COSEM_GXAUTOCONNECT_H */
