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

/** @file gxmacaddresssetup.h
 * @brief COSEM gxMacAddressSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMACADDRESSSETUP_H
#define GURUX_COSEM_GXMACADDRESSSETUP_H

#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMacAddressSetup
    */
    /**
     * @brief MAC address setup.
     *
     * This object holds the hardware address used by a network interface. The MAC address identifies
     * the interface on its local link.
     *
     * Source: Gurux.Documenter/pages/MAC.address.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. MAC address: Holds the interface's link layer address, commonly shown as six hexadecimal byte
     * pairs for Ethernet.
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
         * Attribute 2: Holds the interface's link layer address, commonly shown as six hexadecimal byte
         * pairs for Ethernet.
         */
        gxByteBuffer macAddress;
    } gxMacAddressSetup;
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */

#endif /* GURUX_COSEM_GXMACADDRESSSETUP_H */
