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

/** @file gxprimenbofdmplcmacnetworkadministrationdata.h
 * @brief COSEM gxPrimeNbOfdmPlcMacNetworkAdministrationData declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPRIMENBOFDMPLCMACNETWORKADMINISTRATIONDATA_H
#define GURUX_COSEM_GXPRIMENBOFDMPLCMACNETWORKADMINISTRATIONDATA_H

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    /*Multicast switching table.*/
    typedef struct
    {
        /*LCID of multicast group.*/
        signed char id;
        /*Number of child nodes.*/
        int16_t members;
    } gxMacMulticastEntry;

    /*MAC direct table element.*/
    typedef struct
    {
        /*SID of switch through which the source service node is connected.*/
        int16_t sourceSId;

        /*NID allocated to the source service node.*/
        int16_t sourceLnId;
        /*LCID allocated to this connection at the source.*/
        int16_t sourceLcId;

        /*SID of the switch through which the destination service node is connected.*/
        int16_t destinationSId;
        /*NID allocated to the destination service node.*/
        int16_t destinationLnId;

        /*LCID allocated to this connection at the destination.*/
        int16_t destinationLcId;
        /*Entry DID is the EUI-48 of the direct switch.*/
        unsigned char did[6];
    } gxMacDirectTable;

    /*MAC available switch.*/
    typedef struct
    {
        /*EUI-48 of the subnetwork.*/
        gxByteBuffer sna;

        /*SID of this switch.*/
        int16_t lsId;

        /*Level of this switch in subnetwork hierarchy.*/
        signed char level;

        /*The received signal level for this switch.*/
        signed char rxLevel;
        /*The signal to noise ratio for this switch.*/
        signed char rxSnr;
    } gxMacAvailableSwitch;

    /*MAC PHY communication parameters.*/
    typedef struct
    {
        /*EUI is the EUI-48 of the other device.*/
        unsigned char eui[6];

        /*The tx power of GPDU packets sent to the device.*/
        signed char txPower;

        /*The Tx coding of GPDU packets sent to the device.*/
        signed char txCoding;

        /*The Rx coding of GPDU packets received from the device.*/
        signed char rxCoding;

        /*The Rx power level of GPDU packets received from the device.*/
        signed char rxLvl;

        /*SNR of GPDU packets received from the device.*/
        signed char snr;

        /*The number of times the Tx power was modified.*/
        signed char txPowerModified;

        /*The number of times the Tx coding was modified.*/
        signed char txCodingModified;

        /*The number of times the Rx coding was modified.*/
        signed char rxCodingModified;
    } gxMacPhyCommunication;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacNetworkAdministrationData
    */
    /**
     * @brief PRIME network administration data.
     *
     * Shows the tables used to manage PRIME multicast, forwarding and active communications.
     *
     * Source: Gurux.Documenter/pages/PRIME.network.administration.data.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MulticastEntries: Lists multicast groups and the number of nodes associated with each group.
     *
     * 3. SwitchTable: Lists switch identifiers known to the node for forwarding within the subnetwork.
     *
     * 4. DirectTable: Lists direct connections, including source and destination identities and
     * connection identifiers.
     *
     * 5. AvailableSwitches: Lists candidate switches that the node can hear, with connection and
     * signal information.
     *
     * 6. Communications: Lists known communication peers and link performance information, such as
     * received signal levels and transmission settings.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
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

        /*List of entries in multicast switching table.*/
        /**
         * Attribute 2: Lists multicast groups and the number of nodes associated with each group.
         */
        gxArray multicastEntries; /*gxMacMulticastEntry[] */

        /*Switch table.*/
        /**
         * Attribute 3: Lists switch identifiers known to the node for forwarding within the subnetwork.
         */
        gxArray switchTable; /*uint16_t[] */

        /*List of entries in multicast switching table.*/
        /**
         * Attribute 4: Lists direct connections, including source and destination identities and
         * connection identifiers.
         */
        gxArray directTable; /*gxMacDirectTable[] */

        /*List of available switches.*/
        /**
         * Attribute 5: Lists candidate switches that the node can hear, with connection and signal
         * information.
         */
        gxArray availableSwitches; /*gxMacAvailableSwitch[] */

        /*List of PHY communication parameters.*/
        /**
         * Attribute 6: Lists known communication peers and link performance information, such as received
         * signal levels and transmission settings.
         */
        gxArray communications; /*gxMacPhyCommunication[] */

    } gxPrimeNbOfdmPlcMacNetworkAdministrationData;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */

#endif /* GURUX_COSEM_GXPRIMENBOFDMPLCMACNETWORKADMINISTRATIONDATA_H */
