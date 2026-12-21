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

/** @file gxdisconnectcontrol.h
 * @brief COSEM gxDisconnectControl declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXDISCONNECTCONTROL_H
#define GURUX_COSEM_GXDISCONNECTCONTROL_H

#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDisconnectControl
    */
    /**
     * @brief Disconnect control.
     *
     * Disconnect control represents a supply switch and the rules governing disconnection and
     * reconnection. It distinguishes the physical output from the control state.
     *
     * Source: Gurux.Documenter/pages/Disconnect.control.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Output state: Shows whether the physical output is connected or disconnected.
     *
     * 3. Control state: Shows the control state, such as disconnected, connected or ready for
     * reconnection.
     *
     * 4. Control mode (version 0): Selects modes 0-6, defining the allowed disconnection and
     * reconnection transitions and the roles of remote, manual and local control.
     *
     * 4. Control mode (version 1): Selects modes 0-7, defining the allowed disconnection and
     * reconnection transitions. Mode 7 permits local or remote reconnection from ready for
     * reconnection to connected, as well as manual reconnection.
     *
     * @par Versions
     * Versions 0 and 1 have the same attribute indexes. Version 1 extends the available control modes;
     * interpret the mode value according to the object version.
     *
     * @par COSEM actions
     * 1. Remote disconnect: Remote disconnect.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Remote reconnect: Remote reconnect.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Manual disconnect (version 2): Applies the manual disconnect transition
     * when allowed by the selected control mode. Parameter is integer zero.
     *
     * 4. Manual reconnect (version 2): Applies the manual reconnect transition
     * from ready for reconnection. Parameter is integer zero.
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
         * Attribute 2: Shows whether the physical output is connected or disconnected.
         */
        unsigned char outputState;
        /**
         * Attribute 3: Shows the control state, such as disconnected, connected or ready for reconnection.
         */
        DLMS_CONTROL_STATE controlState;
        /**
         * Attribute 4 (Control mode (version 0)): Selects modes 0-6, defining the allowed disconnection
         * and reconnection transitions and the roles of remote, manual and local control. Attribute 4
         * (Control mode (version 1)): Selects modes 0-7, defining the allowed disconnection and
         * reconnection transitions. Mode 7 permits local or remote reconnection from ready for
         * reconnection to connected, as well as manual reconnection.
         */
        DLMS_CONTROL_MODE controlMode;
    } gxDisconnectControl;
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */

#endif /* GURUX_COSEM_GXDISCONNECTCONTROL_H */
