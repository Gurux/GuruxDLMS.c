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

/** @file gxprimenbofdmplcmacfunctionalparameters.h
 * @brief COSEM gxPrimeNbOfdmPlcMacFunctionalParameters declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPRIMENBOFDMPLCMACFUNCTIONALPARAMETERS_H
#define GURUX_COSEM_GXPRIMENBOFDMPLCMACFUNCTIONALPARAMETERS_H

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    /*
   ---------------------------------------------------------------------------
   Online help:
   http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacFunctionalParameters
   */
    /**
     * @brief PRIME MAC functional parameters.
     *
     * Shows a PRIME node's assigned identities, network role and current beacon arrangement.
     *
     * Source: Gurux.Documenter/pages/PRIME.MAC.functional.parameters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. LnId: Contains the local node identifier assigned when this node registered.
     *
     * 3. LsId: Contains the local switch identifier assigned when the node became a switch. It is not
     * used while the node is a terminal.
     *
     * 4. SId: Identifies the switch through which this node joins the subnetwork. It does not apply to
     * a base node.
     *
     * 5. SNa: Contains the subnetwork address to which the node is registered.
     *
     * 6. State: Reports whether the node is disconnected, a terminal, a switch or a base node.
     *
     * 7. ScpLength: Shows the length, in symbols, of the shared contention period in the current
     * frame.
     *
     * 8. NodeHierarchyLevel: Shows how deep this node is in the subnetwork hierarchy.
     *
     * 9. BeaconSlotCount: Shows how many beacon slots are provided in the current frame.
     *
     * 10. BeaconRxSlot: Identifies the slot in which this node receives its parent switch's beacon.
     *
     * 11. BeaconTxSlot: Identifies the slot in which this node sends its own beacon, when its role
     * requires one.
     *
     * 12. BeaconRxFrequency: Shows the number of frames between received beacons. Zero means a beacon
     * is received in every frame.
     *
     * 13. BeaconTxFrequency: Shows the number of frames between transmitted beacons. Zero means a
     * beacon is sent in every frame.
     *
     * 14. Capabilities: Shows supported functions, such as switching, multicast, retransmission and
     * direct connections, as capability flags.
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

        /*LNID allocated to this node at time of its registration.*/
        /**
         * Attribute 2: Contains the local node identifier assigned when this node registered.
         */
        int16_t lnId;

        /*LSID allocated to this node at the time of its promotion.*/
        /**
         * Attribute 3: Contains the local switch identifier assigned when the node became a switch. It is
         * not used while the node is a terminal.
         */
        unsigned char lsId;

        /*SID of the switch node through which this node is connected to the subnetwork.*/
        /**
         * Attribute 4: Identifies the switch through which this node joins the subnetwork. It does not
         * apply to a base node.
         */
        unsigned char sId;

        /*Subnetwork address to which this node is registered.*/
        /**
         * Attribute 5: Contains the subnetwork address to which the node is registered.
         */
        gxByteBuffer sna;

        /*Present functional state of the node.*/

        /**
         * Attribute 6: Reports whether the node is disconnected, a terminal, a switch or a base node.
         */
        DLMS_MAC_STATE state;

        /*The SCP length, in symbols, in present frame.*/
        /**
         * Attribute 7: Shows the length, in symbols, of the shared contention period in the current frame.
         */
        int16_t scpLength;

        /*Level of this node in subnetwork hierarchy.*/
        /**
         * Attribute 8: Shows how deep this node is in the subnetwork hierarchy.
         */
        unsigned char nodeHierarchyLevel;

        /*Number of beacon slots provisioned in present frame structure.*/
        /**
         * Attribute 9: Shows how many beacon slots are provided in the current frame.
         */
        unsigned char beaconSlotCount;

        /*Beacon slot in which this device's switch node transmits its beacon.*/
        /**
         * Attribute 10: Identifies the slot in which this node receives its parent switch's beacon.
         */
        unsigned char beaconRxSlot;

        /*Beacon slot in which this device transmits its beacon.*/
        /**
         * Attribute 11: Identifies the slot in which this node sends its own beacon, when its role
         * requires one.
         */
        unsigned char beaconTxSlot;

        /*Number of frames between receptions of two successive beacons.*/
        /**
         * Attribute 12: Shows the number of frames between received beacons. Zero means a beacon is
         * received in every frame.
         */
        unsigned char beaconRxFrequency;

        /*Number of frames between transmissions of two successive beacons.*/
        /**
         * Attribute 13: Shows the number of frames between transmitted beacons. Zero means a beacon is
         * sent in every frame.
         */
        unsigned char beaconTxFrequency;

        /*This attribute defines the capabilities of the node.*/
        /**
         * Attribute 14: Shows supported functions, such as switching, multicast, retransmission and direct
         * connections, as capability flags.
         */
        DLMS_MAC_CAPABILITIES capabilities;
    } gxPrimeNbOfdmPlcMacFunctionalParameters;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */

#endif /* GURUX_COSEM_GXPRIMENBOFDMPLCMACFUNCTIONALPARAMETERS_H */
