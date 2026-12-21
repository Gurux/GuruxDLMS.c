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

/** @file gxllcsscssetup.h
 * @brief COSEM gxLlcSscsSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXLLCSSCSSETUP_H
#define GURUX_COSEM_GXLLCSSCSSETUP_H

#ifndef DLMS_IGNORE_LLC_SSCS_SETUP

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLlcSscsSetup
    */
    /**
     * @brief LLC SSCS setup.
     *
     * Shows the addresses assigned when a service node registers with a base node on a power line
     * network.
     *
     * Source: Gurux.Documenter/pages/LLC.SSCS.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. ServiceNodeAddress: Contains the service node address assigned during registration. After
     * deregistration it returns to the unassigned NEW address.
     *
     * 3. BaseNodeAddress: Contains the address of the base node with which this node is registered. A
     * zero value indicates that it is not registered.
     *
     * @par COSEM actions
     * 1. Reset: Resets the LLC SSCS addressing state.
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
        /*Address assigned to the service node during its registration by the base node.*/
        /**
         * Attribute 2: Contains the service node address assigned during registration. After
         * deregistration it returns to the unassigned NEW address.
         */
        uint16_t serviceNodeAddress;
        /* Base node address to which the service node is registered.*/
        /**
         * Attribute 3: Contains the address of the base node with which this node is registered. A zero
         * value indicates that it is not registered.
         */
        uint16_t baseNodeAddress;

    } gxLlcSscsSetup;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */

#endif /* GURUX_COSEM_GXLLCSSCSSETUP_H */
