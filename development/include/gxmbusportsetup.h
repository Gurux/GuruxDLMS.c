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

/** @file gxmbusportsetup.h
 * @brief COSEM gxMBusPortSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMBUSPORTSETUP_H
#define GURUX_COSEM_GXMBUSPORTSETUP_H

#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMBusPortSetup
    */
    /**
     * @brief M-Bus port setup.
     *
     * Configures an M-Bus port through which a device provides its DLMS server. It includes
     * addressing, packet size and listening periods.
     *
     * Source: Gurux.Documenter/pages/M-Bus.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Profile selection: Selects the wired or wireless M-Bus communication profile used by the
     * port.
     *
     * 3. Port communication status: Reports whether the port is available for communication and its
     * current communication state.
     *
     * 4. Data header type: Selects the format of the M-Bus header carried before the application data.
     *
     * 5. Primary address: Sets the short M-Bus address used to address the device.
     *
     * 6. Identification number: Contains the device identification number used in its M-Bus identity.
     *
     * 7. Manufacturer Id: Contains the manufacturer code in the M-Bus identity.
     *
     * 8. MBus version: Contains the device revision used in the M-Bus identity.
     *
     * 9. Device type: Identifies the device category or measured medium in the M-Bus identity.
     *
     * 10. Max PDU size: Sets the largest protocol data unit that the port can handle.
     *
     * 11. Listening window: Lists the time periods during which the port listens for incoming
     * communication.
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
        /*References an M-Bus communication port setup object describing
        the physical capabilities for wired or wireless communication.*/
        /**
         * Attribute 2: Selects the wired or wireless M-Bus communication profile used by the port.
         */
        unsigned char profileSelection[6];
        /*Communication status of the M-Bus node.*/
        /**
         * Attribute 3: Reports whether the port is available for communication and its current
         * communication state.
         */
        DLMS_MBUS_PORT_COMMUNICATION_STATE portCommunicationStatus;
        /*M-Bus data header type.*/
        /**
         * Attribute 4: Selects the format of the M-Bus header carried before the application data.
         */
        DLMS_MBUS_DATA_HEADER_TYPE dataHeaderType;
        /*he primary address of the M-Bus slave device.*/
        /**
         * Attribute 5: Sets the short M-Bus address used to address the device.
         */
        unsigned char primaryAddress;
        /*Identification Number element of the data header.*/
        /**
         * Attribute 6: Contains the device identification number used in its M-Bus identity.
         */
        uint32_t identificationNumber;
        /*Manufacturer Identification element.*/
        /**
         * Attribute 7: Contains the manufacturer code in the M-Bus identity.
         */
        uint16_t manufacturerId;
        /*M-Bus version.*/
        /**
         * Attribute 8: Contains the device revision used in the M-Bus identity.
         */
        unsigned char mBusVersion;
        /*Device type.*/
        /**
         * Attribute 9: Identifies the device category or measured medium in the M-Bus identity.
         */
        DLMS_MBUS_METER_TYPE deviceType;
        /**
         * Attribute 10: Sets the largest protocol data unit that the port can handle.
         */
        uint16_t maxPduSize;
        /**
         * Attribute 11: Lists the time periods during which the port listens for incoming communication.
         */
        gxArray listeningWindow;
    } gxMBusPortSetup;
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */

#endif /* GURUX_COSEM_GXMBUSPORTSETUP_H */
