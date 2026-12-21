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

/** @file gxsfskactiveinitiator.h
 * @brief COSEM gxSFSKActiveInitiator declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSFSKACTIVEINITIATOR_H
#define GURUX_COSEM_GXSFSKACTIVEINITIATOR_H

#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKActiveInitiator */
    /**
     * @brief S-FSK active initiator.
     *
     * Identifies the initiator currently responsible for an S-FSK server on a power line network.
     *
     * Source: Gurux.Documenter/pages/S-FSK.active.initiator.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Active Initiator: Contains the active initiator's MAC address, service access point selector
     * and system title. These values identify the initiator at both link and application level.
     *
     * @par COSEM actions
     * 1. Reset NEW not synchronized: Resets the new-not-synchronized state of the active initiator.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Hardware-dependent actions are supplied through the application action callback.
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
        * System title of active initiator.
        */
        gxByteBuffer systemTitle;
        /**
        * MAC address of active initiator.
        */
        uint16_t macAddress;
        /**
        * L SAP selector of active initiator.
        */
        unsigned char lSapSelector;
    } gxSFSKActiveInitiator;
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */

#endif /* GURUX_COSEM_GXSFSKACTIVEINITIATOR_H */
