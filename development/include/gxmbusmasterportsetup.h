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

/** @file gxmbusmasterportsetup.h
 * @brief COSEM gxMBusMasterPortSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMBUSMASTERPORTSETUP_H
#define GURUX_COSEM_GXMBUSMASTERPORTSETUP_H

#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMBusMasterPortSetup
    */
    /**
     * @brief M-Bus master port setup.
     *
     * Sets the communication speed of a wired M-Bus port acting as the master.
     *
     * Source: Gurux.Documenter/pages/M-Bus.master.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Comm Speed: Selects the baud rate used by the master port to communicate with attached M-Bus
     * devices.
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
         * Attribute 2: Selects the baud rate used by the master port to communicate with attached M-Bus
         * devices.
         */
        DLMS_BAUD_RATE commSpeed;
    } gxMBusMasterPortSetup;

#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */

#endif /* GURUX_COSEM_GXMBUSMASTERPORTSETUP_H */
