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

/** @file gxmbusslaveportsetup.h
 * @brief COSEM gxMbusSlavePortSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMBUSSLAVEPORTSETUP_H
#define GURUX_COSEM_GXMBUSSLAVEPORTSETUP_H

#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMbusSlavePortSetup
    */
    /**
     * @brief M-Bus slave port setup.
     *
     * Configures the speed and address of a device responding as an M-Bus slave.
     *
     * Source: Gurux.Documenter/pages/M-Bus.slave.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Default Baud Rate: Selects the baud rate used when the port starts or returns to its default
     * state.
     *
     * 3. Available Baud rate: Shows the communication speed available for operation on the port.
     *
     * 4. Address State: Reports whether an address has been assigned to the device since power up.
     *
     * 5. Bus Address: Contains the bus address used by the master to select this slave.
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
        DLMS_BAUD_RATE defaultBaud;
        DLMS_BAUD_RATE availableBaud;
        /**
         * Attribute 4: Reports whether an address has been assigned to the device since power up.
         */
        DLMS_ADDRESS_STATE addressState;
        /**
         * Attribute 5: Contains the bus address used by the master to select this slave.
         */
        unsigned char busAddress;
    } gxMbusSlavePortSetup;

#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */

#endif /* GURUX_COSEM_GXMBUSSLAVEPORTSETUP_H */
