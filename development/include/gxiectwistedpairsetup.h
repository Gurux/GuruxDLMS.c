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

/** @file gxiectwistedpairsetup.h
 * @brief COSEM gxIecTwistedPairSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIECTWISTEDPAIRSETUP_H
#define GURUX_COSEM_GXIECTWISTEDPAIRSETUP_H

#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIecTwistedPairSetup
    */
    /**
     * @brief Twisted pair setup.
     *
     * This object configures communication over a twisted pair line with carrier signalling. It
     * defines how the meter participates in the network and which addressing information it accepts.
     *
     * Source: Gurux.Documenter/pages/Twisted.pair.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Mode: Selects whether the interface is inactive, always active or uses a
     * manufacturer-specific operating mode.
     *
     * 3. Speed: Sets the communication rate supported by the port.
     *
     * 4. Primary addresses: Lists the primary station addresses assigned to the device's logical
     * devices.
     *
     * 5. TABi values: Lists the TAB(i) response values used when stations are discovered or called
     * without their normal address.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     *
     * @note obj_methodCount reports one method slot, but no action description
     * or generic invoke handler is provided for that slot.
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

        /*
         * Working mode.
         */
        /**
         * Attribute 2: Selects whether the interface is inactive, always active or uses a
         * manufacturer-specific operating mode.
         */
        DLMS_IEC_TWISTED_PAIR_SETUP_MODE mode;

        /*
         * Communication speed.
         */
        /**
         * Attribute 3: Sets the communication rate supported by the port.
         */
        DLMS_BAUD_RATE speed;

        /*
         * List of Primary Station Addresses.
         */
        /**
         * Attribute 4: Lists the primary station addresses assigned to the device's logical devices.
         */
        gxByteBuffer primaryAddresses;

        /*
         * List of the TAB(i) for which the real equipment has been programmed in
         * the case of forgotten station call.
         */
        gxByteBuffer tabis;
    } gxIecTwistedPairSetup;
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */

#endif /* GURUX_COSEM_GXIECTWISTEDPAIRSETUP_H */
