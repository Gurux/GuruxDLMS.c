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

/** @file gxg3plc6lowpan.h
 * @brief COSEM gxG3Plc6LoWPAN declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXG3PLC6LOWPAN_H
#define GURUX_COSEM_GXG3PLC6LOWPAN_H

#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN

    /* The routing configuration element specifies all parameters linked to the routing mechanism described in ITU-T G.9903:2014. */
    typedef struct
    {
        /* Maximum time that a packet is expected to take to reach any node from any node in seconds.  */
        /* */
        /* PIB attribute: 0x11.      */
        unsigned char netTraversalTime;

        /* Maximum time-to-live of a routing table entry (in minutes).  */
        /* */
        /* PIB attribute: 0x12. */
        uint16_t routingTableEntryTtl;

        /* A weight factor for the Robust Mode to calculate link cost.  */
        /* */
        /* PIB attribute: 0x13. */
        unsigned char kr;

        /* A weight factor for modulation to calculate link cost. */
        /* */
        /* PIB attribute: 0x14.      */
        unsigned char km;

        /* A weight factor for number of active tones to calculate link cost.  */
        /* */
        /* PIB attribute: 0x15.  */
        unsigned char kc;

        /* A weight factor for LQI to calculate route cost. */
        /* */
        /* PIB attribute: 0x16.  */
        unsigned char kq;

        /*  A weight factor for hop to calculate link cost.  */
        /* */
        /* PIB attribute: 0x17. */
        unsigned char kh;

        /* A weight factor for the number of active routes in the routing table to calculate link cost.  */
        /* */
        /* PIB attribute: 0x1B.  */
        unsigned char krt;

        /* The number of RREQ retransmission in case of RREP reception time out.  */
        /* */
        /* PIB attribute: 0x18. */
        unsigned char rReqRetries;

        /* The number of seconds to wait between two consecutive RREQ - RERR generations. */
        /* */
        /* PIB attribute: 0x19.      */
        unsigned char rReqReqWait;

        /* Maximum time-to-live of a blacklisted neighbour entry (in minutes).  */
        /* */
        /* PIB attribute: 0x1F. */
        uint16_t blacklistTableEntryTtl;

        /*  If TRUE, the RREQ shall be generated with its 'unicast RREQ'. */
        /* */
        /* PIB attribute: 0x0D.      */
        unsigned char unicastRreqGenEnable;

        /* Enable the sending of RLCREQ frame by the device. */
        /* */
        /* PIB attribute: 0x09.      */
        unsigned char rlcEnabled;

        /* It represents an additional cost to take into account a possible asymmetry in the link. */
        /* */
        /* PIB attribute: 0x0A.      */
        unsigned char addRevLinkCost;
    } gxRoutingConfiguration;

    typedef struct
    {
        /* Address of the destination. */
        uint16_t destinationAddress;

        /* Address of the next hop on the route towards the destination. */
        uint16_t nextHopAddress;

        /* Cumulative link cost along the route towards the destination. */
        uint16_t routeCost;

        /* Number of hops of the selected route to the destination. */
        unsigned char hopCount;

        /* Number of weak links to destination. */
        unsigned char weakLinkCount;

        /* Remaining time in minutes until when this entry in the routing table is considered valid. */
        uint16_t validTime;
    } gxRoutingTable;

    typedef struct
    {

        /* Corresponds to the 4-bit context information used for source and destination addresses (SCI, DCI). */
        unsigned char cid;

        /*The length of the carried context */
        unsigned char contextLength;

        /* Context. */
        unsigned char context[16];

        /* Indicates if the context is valid for use in compression. */
        unsigned char compression;

        /* Remaining time in minutes during which the context information table is considered valid. It is updated upon reception of the advertised context.  */
        uint16_t validLifetime;
    } gxContextInformationTable;

    /*Contains the list of the blacklisted neighbours.*/
    typedef struct
    {
        /*Blacklisted neighbour address.*/
        uint16_t neighbourAddress;
        /*Remaining time in minutes until which this entry in
        the blacklisted neighbour table is considered valid.*/
        uint16_t validTime;
    } gxBlacklistTable;

    typedef struct
    {
        /*  Source address of a broadcast packet. */
        uint16_t sourceAddress;

        /*  The sequence number contained in the BC0 header */
        unsigned char sequenceNumber;

        /*  Remaining time in minutes until when this entry in the broadcast log table is considered valid. */
        uint16_t validTime;
    } gxBroadcastLogTable;

    /*
       ---------------------------------------------------------------------------
       Online help:
       http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3Plc6LoWPAN
       */
    /**
     * @brief G3-PLC 6LoWPAN setup.
     *
     * Controls how IPv6 traffic is carried and routed over a G3 power line network. It includes route
     * discovery, network membership and link security settings.
     *
     * Source: Gurux.Documenter/pages/G3-PLC.6LoWPAN.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MaxHops: Limits how many forwarding steps a packet may take before it is discarded.
     *
     * 3. WeakLqiValue: Sets the link quality level below which a neighbouring link is treated as weak
     * during routing.
     *
     * 4. SecurityLevel: Selects the protection applied to adaptation layer traffic, such as
     * authentication and encryption.
     *
     * 5. PrefixTable: Lists IPv6 prefixes that can be shortened when packet headers are compressed.
     *
     * 6. RoutingConfiguration: Sets route discovery and route maintenance parameters, including
     * timing, retries and route cost calculation.
     *
     * 7. BroadcastLogTableEntryTtl: Sets how long received broadcast identifiers remain in the
     * duplicate detection log.
     *
     * 8. RoutingTable: Lists known destinations, the next hop towards each one, route cost and
     * remaining route lifetime.
     *
     * 9. ContextInformationTable: Stores the IPv6 compression contexts used to shorten packet headers
     * and their remaining lifetimes.
     *
     * 10. BlacklistTable: Lists neighbours temporarily excluded from routing and how long each
     * exclusion lasts.
     *
     * 11. BroadcastLogTable: Records recently seen broadcast sources and sequence numbers so repeated
     * copies are discarded.
     *
     * 12. GroupTable: Lists the multicast groups to which the device belongs.
     *
     * 13. MaxJoinWaitTime: Limits how long a device waits for a response while joining the network.
     *
     * 14. PathDiscoveryTime: Sets the time allowed for discovering a route to a destination, in
     * seconds.
     *
     * 15. ActiveKeyIndex: Selects the group master key used to protect outgoing traffic.
     *
     * 16. MetricType: Selects the method used to calculate and compare route costs.
     *
     * 17. CoordShortAddress: Contains the short network address of the coordinator.
     *
     * 18. DisableDefaultRouting: Controls whether the normal LOADng route discovery mechanism is
     * disabled.
     *
     * 19. DeviceType: Identifies the device role, such as a network device or the network coordinator.
     *
     * 20. Default coord route enabled: Controls whether joining the network automatically creates a
     * default route to the coordinator.
     *
     * 21. Destination address: Lists destination addresses for devices whose connectivity is provided
     * by this router.
     *
     * 22. Low LQI: Sets the link quality boundary below which a link is regarded as unreliable when
     * calculating route cost.
     *
     * 23. High LQI: Sets the link quality boundary above which a link is regarded as reliable when
     * calculating route cost.
     *
     * @par Versions
     * Version 0 provides attributes 1-16. Version 1 provides attributes 1-19. Version 2 adds
     * attributes 20-21, and version 3 adds attributes 22-23.
     *
     * The installed component uses the version 1 field meanings for attributes 4, 5, 14, 15 and 16 in
     * version 0 as well. It does not implement the original version 0 tone mask, discovery wait,
     * millisecond path discovery timer or group master key transition timers at those indexes.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /* Defines the maximum number of hops to be used by the routing algorithm. */

        /* */
        /* PIB attribute 0x0F. */
        /**
         * Attribute 2: Limits how many forwarding steps a packet may take before it is discarded.
         */
        unsigned char maxHops;

        /* The weak link value defines the LQI value below which a link to a neighbour is considered as a weak link. */
        /* */
        /* PIB attribute 0x1A. */
        /**
         * Attribute 3: Sets the link quality level below which a neighbouring link is treated as weak
         * during routing.
         */
        unsigned char weakLqiValue;

        /* The minimum security level to be used for incoming and outgoing adaptation frames. */
        /* */
        /* PIB attribute 0x00. */
        /**
         * Attribute 4: Selects the protection applied to adaptation layer traffic, such as authentication
         * and encryption.
         */
        unsigned char securityLevel;

        /*  Contains the list of prefixes defined on this PAN */
        /* */
        /* PIB attribute 0x01. */
        /**
         * Attribute 5: Lists IPv6 prefixes that can be shortened when packet headers are compressed.
         */
        gxByteBuffer prefixTable;

        /* The routing configuration element specifies all parameters linked to the routing mechanism described in ITU-T G.9903:2014. */
        /**
         * Attribute 6: Sets route discovery and route maintenance parameters, including timing, retries
         * and route cost calculation.
         */
        gxArray routingConfiguration;

        /* Maximum time to live of an adpBroadcastLogTable entry (in minutes). */
        /* */
        /* PIB attribute 0x02. */
        /**
         * Attribute 7: Sets how long received broadcast identifiers remain in the duplicate detection log.
         */
        uint16_t broadcastLogTableEntryTtl;

        /* Routing table */
        /* PIB attribute 0x03. */
        /**
         * Attribute 8: Lists known destinations, the next hop towards each one, route cost and remaining
         * route lifetime.
         */
        gxArray routingTable;

        /*  Contains the context information associated to each CID extension field. */
        /* */
        /* PIB attribute 0x07. */
        /**
         * Attribute 9: Stores the IPv6 compression contexts used to shorten packet headers and their
         * remaining lifetimes.
         */
        gxArray contextInformationTable;

        /* Contains the list of the blacklisted neighbours.Key is 16-bit address of the blacklisted neighbour. */
        /* Value is Remaining time in minutes until which this entry in the blacklisted neighbour table is considered valid. */
        /* */
        /* PIB attribute 0x1E. */
        /**
         * Attribute 10: Lists neighbours temporarily excluded from routing and how long each exclusion
         * lasts.
         */
        gxArray blacklistTable;

        /*  Broadcast log table */
        /* */
        /* PIB attribute 0x0B. */
        /**
         * Attribute 11: Records recently seen broadcast sources and sequence numbers so repeated copies
         * are discarded.
         */
        gxArray broadcastLogTable;

        /* Contains the group addresses to which the device belongs. */
        /* */
        /* PIB attribute 0x0E. */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /**
         * Attribute 12: Lists the multicast groups to which the device belongs.
         */
        gxArray groupTable;
#else
        /**
         * Attribute 12: Lists the multicast groups to which the device belongs.
         */
        variantArray groupTable;
#endif /*DLMS_IGNORE_MALLOC */

        /*  Network join timeout in seconds for LBD */
        /* */
        /* PIB attribute 0x20. */
        /**
         * Attribute 13: Limits how long a device waits for a response while joining the network.
         */
        uint16_t maxJoinWaitTime;

        /* Timeout for path discovery in seconds. */
        /* */
        /* PIB attribute 0x21. */
        /**
         * Attribute 14: Sets the time allowed for discovering a route to a destination, in seconds.
         */
        unsigned char pathDiscoveryTime;

        /* Index of the active GMK to be used for data transmission. */
        /* */
        /* PIB attribute 0x22. */
        /**
         * Attribute 15: Selects the group master key used to protect outgoing traffic.
         */
        unsigned char activeKeyIndex;

        /* Metric Type to be used for routing purposes. */
        /* */
        /* PIB attribute 0x3. */
        /**
         * Attribute 16: Selects the method used to calculate and compare route costs.
         */
        unsigned char metricType;

        /* Defines the short address of the coordinator. */
        /* */
        /* PIB attribute 0x8. */
        /**
         * Attribute 17: Contains the short network address of the coordinator.
         */
        uint16_t coordShortAddress;

        /* Is default routing (LOADng) disabled. */
        /* */
        /* PIB attribute 0xF0. */
        /**
         * Attribute 18: Controls whether the normal LOADng route discovery mechanism is disabled.
         */
        unsigned char disableDefaultRouting;

        /* Defines the type of the device connected to the modem. */
        /* */
        /* PIB attribute 0x10. */
        /**
         * Attribute 19: Identifies the device role, such as a network device or the network coordinator.
         */
        DLMS_PAN_DEVICE_TYPE deviceType;

        /* If true, the default route will be created. */
        /* */
        /* PIB attribute 0x24 */
        /**
         * Attribute 20: Controls whether joining the network automatically creates a default route to the
         * coordinator.
         */
        unsigned char defaultCoordRouteEnabled;

        /* List of the addresses of the devices for which this LOADng  */
        /* router is providing connectivity. */
        /* */
        /* PIB attribute 0x23. */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /**
         * Attribute 21: Lists destination addresses for devices whose connectivity is provided by this
         * router.
         */
        gxArray destinationAddress;
#else
        /**
         * Attribute 21: Lists destination addresses for devices whose connectivity is provided by this
         * router.
         */
        variantArray destinationAddress;
#endif /*DLMS_IGNORE_MALLOC */
        /*  PIB attribute 0x04. */
        /**
         * Attribute 22: Sets the link quality boundary below which a link is regarded as unreliable when
         * calculating route cost.
         */
        unsigned char lowLQI;
        /*  PIB attribute 0x04. */
        /**
         * Attribute 23: Sets the link quality boundary above which a link is regarded as reliable when
         * calculating route cost.
         */
        unsigned char highLQI;
#if DLMS_G3_PLC_6LO_WPAN_VERSION >= 4
        /** COSEM attribute 24, version 4 and later. */
        uint16_t delayLowLqi;
        /** COSEM attribute 25, version 4 and later. */
        uint16_t delayHighLqi;
        /** COSEM attribute 26, version 4 and later. */
        unsigned char rreqJitterLowLqi;
        /** COSEM attribute 27, version 4 and later. */
        unsigned char rreqJitterHighLqi;
        /** COSEM attribute 28, version 4 and later. */
        unsigned char trickleDataEnabled;
        /** COSEM attribute 29, version 4 and later. */
        unsigned char trickleLqiThresholdLow;
        /** COSEM attribute 30, version 4 and later. */
        unsigned char trickleStep;
        /** COSEM attribute 31, version 4 and later. */
        uint16_t trickleImin;
        /** COSEM attribute 32, version 4 and later. */
        unsigned char trickleMaxKi;
        /** COSEM attribute 33, version 4 and later. */
        unsigned char trickleAdaptiveImin;
        /** COSEM attribute 34, version 4 and later. */
        unsigned char trickleAdaptiveKi;
        /** COSEM attribute 35, version 4 and later. */
        unsigned char clusterTrickleEnabled;
        /** COSEM attribute 36, version 4 and later. */
        unsigned char clusterMinLqi;
        /** COSEM attribute 37, version 4 and later. */
        unsigned char clusterTrickleK;
        /** COSEM attribute 38, version 4 and later. */
        unsigned char clusterRreqRouteCostDeviation;
        /** COSEM attribute 39, version 4 and later. */
        uint16_t clusterTrickleI;
        /** COSEM attribute 40, version 4 and later. */
        unsigned char trickleLqiThresholdHigh;
#endif
    } gxG3Plc6LoWPAN;

#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */

#endif /* GURUX_COSEM_GXG3PLC6LOWPAN_H */
