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

/** @file gxntpsetup.h
 * @brief COSEM gxNtpSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXNTPSETUP_H
#define GURUX_COSEM_GXNTPSETUP_H

#ifndef DLMS_IGNORE_NTP_SETUP

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        /* Authentication id. */
        uint32_t id;
        /* The size of the authentication key. */
        uint16_t size;
        /* Authentication key. */
        unsigned char key[MAX_AUTHENTICATION_KEY_LENGTH];
    } gxNtpKey;
#endif /*DLMS_IGNORE_SERVER */

    /* Online help: */
    /* https://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSNtpSetup */
    /**
     * @brief Network time setup.
     *
     * This object configures time synchronization with an NTP server. It defines the server endpoint
     * and any authentication needed to trust its time responses.
     *
     * Source: Gurux.Documenter/pages/NTP.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Activated: Enables or disables NTP time synchronization.
     *
     * 3. Server address: Identifies the time server by a resolvable host name or a textual IPv4 or
     * IPv6 address.
     *
     * 4. Port: Sets the server's UDP port. The usual NTP port is 123.
     *
     * 5. Authentication: Selects no authentication, shared secret authentication or the supported
     * autokey mechanism.
     *
     * 6. Keys: Lists shared authentication keys and their identifiers for shared secret operation.
     *
     * 7. Client key: Holds the server public key used by the supported IFF autokey authentication
     * scheme.
     *
     * @par COSEM actions
     * 1. Synchronize: Requests time synchronization; the server application supplies the
     * synchronization operation.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Add authentication key: Adds a key to the NTP key list.
     *
     * Parameter: structure { id: unsigned 32-bit key identifier, key: octet-string key material }.
     *
     * 3. Delete authentication key: Deletes an NTP key by identifier.
     *
     * Parameter: id: unsigned 32-bit key identifier.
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

        /*Is NTP time synchronisation active.*/
        /**
         * Attribute 2: Enables or disables NTP time synchronization.
         */
        unsigned char activated;

        /*NTP server address.*/
        /**
         * Attribute 3: Identifies the time server by a resolvable host name or a textual IPv4 or IPv6
         * address.
         */
        gxByteBuffer serverAddress;

        /*UDP port related to this protocol.*/
        /**
         * Attribute 4: Sets the server's UDP port. The usual NTP port is 123.
         */
        uint16_t port;

        /*The authentication mode.*/
        /**
         * Attribute 5: Selects no authentication, shared secret authentication or the supported autokey
         * mechanism.
         */
        DLMS_NTP_AUTHENTICATION_METHOD authentication;

        /*Symmetric keys for authentication.*/
        /**
         * Attribute 6: Lists shared authentication keys and their identifiers for shared secret operation.
         */
        gxArray keys;

        /*Client key(NTP server public key).*/
        /**
         * Attribute 7: Holds the server public key used by the supported IFF autokey authentication
         * scheme.
         */
        gxByteBuffer clientKey;
    } gxNtpSetup;
#endif /*DLMS_IGNORE_NTP_SETUP */

#endif /* GURUX_COSEM_GXNTPSETUP_H */
