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

/** @file gxip4setup.h
 * @brief COSEM gxIp4Setup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIP4SETUP_H
#define GURUX_COSEM_GXIP4SETUP_H

#ifndef DLMS_IGNORE_IP4_SETUP
#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_IP4_SETUP_IP_OPTION_DATA_LENGTH];
        uint16_t size;
    } gxip4SetupIpOptionData;
#endif /*DLMS_IGNORE_MALLOC */
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSip4SetupIpOption
    */
    typedef struct
    {
        DLMS_IP_OPTION_TYPE type;
        unsigned char length;
#ifdef DLMS_IGNORE_MALLOC
        gxip4SetupIpOptionData data;
#else
        gxByteBuffer data;
#endif /*DLMS_IGNORE_MALLOC */
    } gxip4SetupIpOption;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIp4Setup
    */
    /**
     * @brief IPv4 setup.
     *
     * This object holds the IPv4 network settings for a meter interface. It connects IP addressing and
     * routing to the underlying communication link.
     *
     * Source: Gurux.Documenter/pages/IPv4.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Data link layer reference: Identifies the setup object for the link that carries IPv4
     * traffic.
     *
     * For an Ethernet interface, the reference can identify the MAC address setup object.
     *
     * 3. IP address: Holds the IPv4 address assigned to this interface.
     *
     * 4. Multicast IP addresses: Lists multicast group addresses used by the interface to receive
     * group traffic.
     *
     * 5. IP options: Holds optional IPv4 packet settings, with each option's type, length and data.
     *
     * 6. Subnet mask: Defines which part of an IPv4 address identifies the local network.
     *
     * 7. Gateway IP address: Sets the router address used to reach destinations outside the local
     * network.
     *
     * 8. Use DHCP: Selects whether the interface obtains IPv4 configuration automatically through
     * DHCP.
     *
     * 9. Primary DNS address: Sets the preferred DNS server used to resolve host names.
     *
     * 10. Secondary DNS address: Sets an additional DNS server for name resolution when the preferred
     * server is unavailable.
     *
     * @par COSEM actions
     * 1. Add multicast IP address: Adds an address to the multicast address list.
     *
     * Parameter: address: unsigned 32-bit IPv4 multicast address.
     *
     * 2. Delete multicast IP address: Removes an address from the multicast address list.
     *
     * Parameter: address: unsigned 32-bit IPv4 multicast address.
     *
     * 3. Get number of multicast IP addresses: Returns the number of multicast addresses.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Network-dependent actions are supplied through the application action callback.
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
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        /**
         * Attribute 2: Identifies the setup object for the link that carries IPv4 traffic.
         *
         * For an Ethernet interface, the reference can identify the MAC address setup object.
         */
        gxObject *dataLinkLayer;
#else
        /**
         * Attribute 2: Identifies the setup object for the link that carries IPv4 traffic.
         *
         * For an Ethernet interface, the reference can identify the MAC address setup object.
         */
        unsigned char dataLinkLayerReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Holds the IPv4 address assigned to this interface.
         */
        uint32_t ipAddress;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxArray multicastIPAddress;
#else
        variantArray multicastIPAddress;
#endif /*DLMS_IGNORE_MALLOC */
        /**
         * Attribute 5: Holds optional IPv4 packet settings, with each option's type, length and data.
         */
        gxArray ipOptions; /*gxip4SetupIpOption */
        /**
         * Attribute 6: Defines which part of an IPv4 address identifies the local network.
         */
        uint32_t subnetMask;
        /**
         * Attribute 7: Sets the router address used to reach destinations outside the local network.
         */
        uint32_t gatewayIPAddress;
        /**
         * Attribute 8: Selects whether the interface obtains IPv4 configuration automatically through
         * DHCP.
         */
        unsigned char useDHCP;
        /**
         * Attribute 9: Sets the preferred DNS server used to resolve host names.
         */
        uint32_t primaryDNSAddress;
        /**
         * Attribute 10: Sets an additional DNS server for name resolution when the preferred server is
         * unavailable.
         */
        uint32_t secondaryDNSAddress;
        dlmsVARIANT value;
    } gxIp4Setup;
#endif /*DLMS_IGNORE_IP4_SETUP */

#endif /* GURUX_COSEM_GXIP4SETUP_H */
