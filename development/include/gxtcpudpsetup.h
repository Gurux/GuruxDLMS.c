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

/** @file gxtcpudpsetup.h
 * @brief COSEM gxTcpUdpSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXTCPUDPSETUP_H
#define GURUX_COSEM_GXTCPUDPSETUP_H

#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTcpUdpSetup
    */
    /**
     * @brief Tcp Udp Setup.
     *
     * This object configures the transport endpoint used for meter communication over an IP network.
     * It links the listening port to IP settings and defines connection limits.
     *
     * Source: Gurux.Documenter/pages/Tcp.Udp.Setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Port: Sets the TCP or UDP listening port for meter communication, or the UDP endpoint used by
     * CoAP.
     *
     * 3. IP reference: Identifies the IPv4 or IPv6 setup object that supplies the underlying network
     * configuration.
     *
     * See IPv4 setup and IPv6 setup for the underlying interface settings.
     *
     * 4. Maximum segment size: Advertises the maximum TCP receive segment size to the other endpoint
     * during connection establishment.
     *
     * 5. Maximum simultaneous connections: Limits how many transport connections the meter can support
     * at once.
     *
     * 6. Inactivity timeout: Sets how many seconds without received traffic cause an idle TCP
     * connection to close. Zero disables this timeout.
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
         * Attribute 2: Sets the TCP or UDP listening port for meter communication, or the UDP endpoint
         * used by CoAP.
         */
        uint16_t port;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        /**
         * Attribute 3: Identifies the IPv4 or IPv6 setup object that supplies the underlying network
         * configuration.
         *
         * See IPv4 setup and IPv6 setup for the underlying interface settings.
         */
        gxObject *ipSetup;
#else
        /*Logical name. */
        /**
         * Attribute 3: Identifies the IPv4 or IPv6 setup object that supplies the underlying network
         * configuration.
         *
         * See IPv4 setup and IPv6 setup for the underlying interface settings.
         */
        unsigned char ipReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 5: Limits how many transport connections the meter can support at once.
         */
        unsigned char maximumSimultaneousConnections;
        /**
         * Attribute 6: Sets how many seconds without received traffic cause an idle TCP connection to
         * close. Zero disables this timeout.
         */
        uint16_t inactivityTimeout;
        /**
         * Attribute 4: Advertises the maximum TCP receive segment size to the other endpoint during
         * connection establishment.
         */
        uint16_t maximumSegmentSize;
    } gxTcpUdpSetup;

#endif /*DLMS_IGNORE_TCP_UDP_SETUP */

#endif /* GURUX_COSEM_GXTCPUDPSETUP_H */
