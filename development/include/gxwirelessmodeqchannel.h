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

/** @file gxwirelessmodeqchannel.h
 * @brief COSEM gxWirelessModeQChannel declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXWIRELESSMODEQCHANNEL_H
#define GURUX_COSEM_GXWIRELESSMODEQCHANNEL_H

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSWirelessModeQChannel
    */
    /**
     * @brief Wireless mode Q channel.
     *
     * Configures the device and group addressing used by a wireless mode Q communication channel.
     *
     * Source: Gurux.Documenter/pages/Wireless.mode.Q.channel.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Address State: Reports whether the device has been assigned an address since power up.
     *
     * 3. Device Address: Contains the current network address assigned to this device.
     *
     * 4. Address Mask: Defines the group address to which the device responds when short form
     * addressing is used.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-4; version 1: attributes 1-4). Use the version-specific descriptions above where
     * provided.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        gxObject base;
        unsigned char addressState;
        gxByteBuffer deviceAddress;
        gxByteBuffer addressMask;
    } gxWirelessModeQChannel;

#endif /*DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL */

#endif /* GURUX_COSEM_GXWIRELESSMODEQCHANNEL_H */
