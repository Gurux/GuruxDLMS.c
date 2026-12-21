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

/** @file gxip6setup.h
 * @brief COSEM gxIp6Setup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIP6SETUP_H
#define GURUX_COSEM_GXIP6SETUP_H

#ifndef DLMS_IGNORE_IP6_SETUP

    /* Enumerated Address config modes. */
    typedef enum
    {
        /* Auto Configuration. */
        DLMS_IP6_ADDRESS_CONFIG_MODE_AUTO,
        /* DHCP v6. */
        DLMS_IP6_ADDRESS_CONFIG_MODE_DHCP_V6,
        /* Manual */
        DLMS_IP6_ADDRESS_CONFIG_MODE_MANUAL,
        /* Neighbour Discovery. */
        DLMS_IP6_ADDRESS_CONFIG_MODE_NEIGHBOUR_DISCOVERY
    } DLMS_IP6_ADDRESS_CONFIG_MODE;

    typedef struct
    {
        /**
        * Gives the maximum number of router solicitation retries to be performed
        * by a node if the expected router advertisement has not been received.
        */
        unsigned char maxRetry;
        /**
        * Gives the waiting time in milliseconds between two successive router
        * solicitation retries.
        */
        uint16_t retryWaitTime;
        /**
        * Gives the router advertisement transmission period in seconds.
        */
        uint32_t sendPeriod;
    } gxNeighborDiscoverySetup;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIp6Setup
    */
    /**
     * @brief IPv6 setup.
     *
     * This object holds IPv6 addressing and network behavior for a meter interface. An interface can
     * have several addresses and gateway entries.
     *
     * Source: Gurux.Documenter/pages/IPv6.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Data link layer reference: Identifies the setup object for the link that carries IPv6
     * traffic.
     *
     * 3. Address configuration mode: Selects how IPv6 addresses are obtained, such as automatic
     * configuration, DHCPv6 or manual settings.
     *
     * 4. Unicast IP addresses: Lists the interface's individual IPv6 addresses, including local or
     * global addresses.
     *
     * 5. Multicast IP addresses: Lists the IPv6 multicast groups used by the interface.
     *
     * 6. Gateway IP addresses: Lists IPv6 router addresses used to reach other networks.
     *
     * 7. Primary DNS address: Sets the preferred IPv6 DNS server for resolving host names.
     *
     * 8. Secondary DNS address: Sets an additional IPv6 DNS server for name resolution.
     *
     * 9. Traffic class: Sets the IPv6 traffic class field used to identify traffic treatment or
     * priority.
     *
     * 10. Neighbor discovery setup: Sets the maximum router solicitation retries, the wait between
     * retries and the interval for sending router advertisements.
     *
     * @par COSEM actions
     * 1. Add IPv6 address: Add IPv6 address.
     *
     * Parameter: structure { type: enum selecting unicast, multicast or gateway, address: 16-octet
     * IPv6 address }.
     *
     * 2. Remove IPv6 address: Remove IPv6 address.
     *
     * Parameter: structure { type: enum selecting unicast, multicast or gateway, address: 16-octet
     * IPv6 address }.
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
         * Attribute 2: Identifies the setup object for the link that carries IPv6 traffic.
         */
        gxObject *dataLinkLayer;
#else
        /**
         * Attribute 2: Identifies the setup object for the link that carries IPv6 traffic.
         */
        unsigned char dataLinkLayerReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        DLMS_IP6_ADDRESS_CONFIG_MODE addressConfigMode;
        gxArray unicastIPAddress;   /*List<IN6_ADDR> */
        gxArray multicastIPAddress; /*List<IN6_ADDR> */
        gxArray gatewayIPAddress;   /*List<IN6_ADDR> */
        /**
         * Attribute 7: Sets the preferred IPv6 DNS server for resolving host names.
         */
        IN6_ADDR primaryDNSAddress;
        /**
         * Attribute 8: Sets an additional IPv6 DNS server for name resolution.
         */
        IN6_ADDR secondaryDNSAddress;
        /**
         * Attribute 9: Sets the IPv6 traffic class field used to identify traffic treatment or priority.
         */
        unsigned char trafficClass;
        /**
         * Attribute 10: Sets the maximum router solicitation retries, the wait between retries and the
         * interval for sending router advertisements.
         */
        gxArray neighborDiscoverySetup; /*List<gxNeighborDiscoverySetup> */
    } gxIp6Setup;
#endif /*DLMS_IGNORE_IP6_SETUP */

#endif /* GURUX_COSEM_GXIP6SETUP_H */
