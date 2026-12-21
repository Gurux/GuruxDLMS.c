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

/** @file gxlocalportsetup.h
 * @brief COSEM gxLocalPortSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXLOCALPORTSETUP_H
#define GURUX_COSEM_GXLOCALPORTSETUP_H

#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIECLocalPortSetup
    */
    /**
     * @brief IEC local port setup.
     *
     * This object configures the meter's local communication port, including its opening procedure,
     * negotiated speed and local access passwords.
     *
     * Source: Gurux.Documenter/pages/IEC.local.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Default mode: Selects the protocol behavior used when communication starts on the port.
     *
     * 3. Default baud rate: Sets the communication rate used for the initial opening exchange.
     *
     * 4. Proposed baud rate: Sets the communication rate proposed by the meter for the session after
     * the opening exchange.
     *
     * 5. Response time: Sets the minimum delay between receiving a request and beginning the response.
     *
     * 6. Device address: Holds the address used to select the meter during local communication.
     *
     * 7. Password 1: Holds the password for the local protocol's P1 password operation.
     *
     * 8. Password 2: Holds the password for the local protocol's P2 password operation.
     *
     * 9. Password 5: Holds the W5 password reserved for national applications.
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
         * Attribute 7: Holds the password for the local protocol's P1 password operation.
         */
        gxByteBuffer password1;
        /**
         * Attribute 8: Holds the password for the local protocol's P2 password operation.
         */
        gxByteBuffer password2;
        /**
         * Attribute 9: Holds the W5 password reserved for national applications.
         */
        gxByteBuffer password5;
        /**
         * Attribute 2: Selects the protocol behavior used when communication starts on the port.
         */
        DLMS_OPTICAL_PROTOCOL_MODE defaultMode;
        /**
         * Attribute 3: Sets the communication rate used for the initial opening exchange.
         */
        DLMS_BAUD_RATE defaultBaudrate;
        /**
         * Attribute 4: Sets the communication rate proposed by the meter for the session after the opening
         * exchange.
         */
        DLMS_BAUD_RATE proposedBaudrate;
        /**
         * Attribute 5: Sets the minimum delay between receiving a request and beginning the response.
         */
        DLMS_LOCAL_PORT_RESPONSE_TIME responseTime;
        /**
         * Attribute 6: Holds the address used to select the meter during local communication.
         */
        gxByteBuffer deviceAddress;
    } gxLocalPortSetup;
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */

#endif /* GURUX_COSEM_GXLOCALPORTSETUP_H */
