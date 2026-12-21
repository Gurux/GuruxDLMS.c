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

/** @file gxzigbeenetworkcontrol.h
 * @brief COSEM gxZigBeeNetworkControl declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXZIGBEENETWORKCONTROL_H
#define GURUX_COSEM_GXZIGBEENETWORKCONTROL_H

#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeNetworkControl
    */
    typedef struct
    {
        gxByteBuffer macAddress;
        DLMS_ZIG_BEE_STATUS status;
        char maxRSSI;
        char averageRSSI;
        char minRSSI;
        unsigned char maxLQI;
        unsigned char averageLQI;
        unsigned char minLQI;
        gxtime lastCommunicationDateTime;
        unsigned char numberOfHops;
        unsigned char transmissionFailures;
        unsigned char transmissionSuccesses;
        unsigned char applicationVersion;
        unsigned char stackVersion;
        unsigned char macAddressStorage[8];
    } gxActiveDevice;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeNetworkControl
    */
    /**
     * @brief ZigBee network control.
     *
     * Controls device joining and maintains the list of active ZigBee devices.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. Enable disable joining: Controls whether new devices may join the network.
     *
     * 3. Join timeout: Time window for device joining.
     *
     * 4. Active devices: Registered device MAC addresses and status information.
     *
     * @par COSEM actions
     * 1. Register device: Registers a device in the active-device list.
     *
     * Parameter: structure containing the MAC address as an octet-string and device status as a
     * bit-string.
     *
     * 2. Unregister device: Removes a device from the active-device list.
     *
     * Parameter: mac_address: eight-octet device MAC address.
     *
     * 3. Unregister all devices: Clears the active-device list.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Backup PAN: Requests a PAN backup; backup storage is supplied by the server application.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 5. Restore PAN: Requests restoration of a PAN from server-managed backup information.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note The eleven network management actions are application callback responsibilities.
     * The built-in handler returns read/write denied, matching the .NET reference.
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
         * Attribute 2: Controls whether new devices may join the network.
         */
        unsigned char enableDisableJoining;
        /**
         * Attribute 3: Time window for device joining.
         */
        uint16_t joinTimeout;
        /**
         * Attribute 4: Registered device MAC addresses and status information.
         */
        gxArray activeDevices;
    } gxZigBeeNetworkControl;

#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */

#endif /* GURUX_COSEM_GXZIGBEENETWORKCONTROL_H */
