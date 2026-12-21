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

/** @file gxsfskphymacsetup.h
 * @brief COSEM gxSFSKPhyMacSetUp declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSFSKPHYMACSETUP_H
#define GURUX_COSEM_GXSFSKPHYMACSETUP_H

#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.CGXDLMSSFSKPhyMacSetUp */
    /**
     * @brief S-FSK physical and MAC setup.
     *
     * Configures the radio frequency signalling used over the power line and the device's link layer
     * addressing and repeater behaviour.
     *
     * Source: Gurux.Documenter/pages/S-FSK.physical.and.MAC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. InitiatorElectricalPhase: Identifies the mains electrical phase used by the initiator.
     *
     * 3. DeltaElectricalPhase: Shows the electrical phase difference between this device and its
     * initiator.
     *
     * 4. MaxReceivingGain: Limits the amplification used when receiving power line signals.
     *
     * 5. MaxTransmittingGain: Limits the signal gain used when transmitting onto the power line.
     *
     * 6. SearchInitiatorThreshold: Sets the received signal level that allows a sufficiently strong
     * initiator to be selected promptly.
     *
     * 7. Frequency: Sets the two signalling frequencies used for mark and space symbols.
     *
     * 8. MacAddress: Contains the individual MAC address used to select this device.
     *
     * 9. MacGroupAddresses: Lists group MAC addresses for which this device accepts traffic.
     *
     * 10. Repeater: Controls whether the device may act as a repeater, including automatic repeater
     * selection where supported.
     *
     * 11. RepeaterStatus: Reports whether the device is currently acting as a repeater.
     *
     * 12. MinDeltaCredit: Records the smallest difference between initial and remaining forwarding
     * credit seen in valid addressed frames. It helps indicate the repetition distance from the
     * sender.
     *
     * 13. InitiatorMacAddress: Contains the MAC address of the initiator used for synchronisation.
     *
     * 14. SynchronizationLocked: Reports whether the device is locked to its initiator for
     * synchronisation.
     *
     * 15. TransmissionSpeed: Selects the bit rate used for S-FSK transmissions.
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
        * Initiator electrical phase.
        */
        /**
         * Attribute 2: Identifies the mains electrical phase used by the initiator.
         */
        DLMS_INITIATOR_ELECTRICAL_PHASE initiatorElectricalPhase;

        /**
        * Delta electrical phase.
        */
        /**
         * Attribute 3: Shows the electrical phase difference between this device and its initiator.
         */
        DLMS_DELTA_ELECTRICAL_PHASE deltaElectricalPhase;

        /**
        * Corresponds to the maximum allowed gain bound to be used by the server
        * system in the receiving mode. The default unit is dB.
        */
        /**
         * Attribute 4: Limits the amplification used when receiving power line signals.
         */
        unsigned char maxReceivingGain;
        /**
        * Corresponds to the maximum attenuation bound to be used by the server
        * system in the transmitting mode.The default unit is dB.
        */
        /**
         * Attribute 5: Limits the signal gain used when transmitting onto the power line.
         */
        unsigned char maxTransmittingGain;
        /**
        * Intelligent search initiator process. If the value of the initiator
        * signal is above the value of this attribute, a fast synchronization
        * process is possible.
        */
        /**
         * Attribute 6: Sets the received signal level that allows a sufficiently strong initiator to be
         * selected promptly.
         */
        unsigned char searchInitiatorThreshold;
        /**
        * Mark frequency required for S-FSK modulation.
        */
        uint32_t markFrequency;
        /**
        * Space frequency required for S-FSK modulation.
        */
        uint32_t spaceFrequency;
        /**
        * Mac Address.
        */
        /**
         * Attribute 8: Contains the individual MAC address used to select this device.
         */
        uint16_t macAddress;

        /**
        * MAC group addresses.
        */
        /**
         * Attribute 9: Lists group MAC addresses for which this device accepts traffic.
         */
        gxArray macGroupAddresses; /*List<uint16_t> */
        /**
        * Specifies are all frames repeated.
        */
        /**
         * Attribute 10: Controls whether the device may act as a repeater, including automatic repeater
         * selection where supported.
         */
        DLMS_REPEATER repeater;
        /**
        * Repeater status.
        */
        /**
         * Attribute 11: Reports whether the device is currently acting as a repeater.
         */
        unsigned char repeaterStatus;
        /**
        * Min delta credit.
        */
        /**
         * Attribute 12: Records the smallest difference between initial and remaining forwarding credit
         * seen in valid addressed frames. It helps indicate the repetition distance from the sender.
         */
        unsigned char minDeltaCredit;

        /**
        * Initiator MAC address.
        */
        /**
         * Attribute 13: Contains the MAC address of the initiator used for synchronisation.
         */
        uint16_t initiatorMacAddress;

        /**
        * Synchronization locked/unlocked state.
        */
        /**
         * Attribute 14: Reports whether the device is locked to its initiator for synchronisation.
         */
        unsigned char synchronizationLocked;
        /**
        * Transmission speed supported by the physical device.
        */
        /**
         * Attribute 15: Selects the bit rate used for S-FSK transmissions.
         */
        DLMS_BAUD_RATE transmissionSpeed;
    } gxSFSKPhyMacSetUp;
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */

#endif /* GURUX_COSEM_GXSFSKPHYMACSETUP_H */
