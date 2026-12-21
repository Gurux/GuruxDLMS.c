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

/** @file gxextendedregister.h
 * @brief COSEM gxExtendedRegister declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXEXTENDEDREGISTER_H
#define GURUX_COSEM_GXEXTENDEDREGISTER_H

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSExtendedRegister */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
    /**
     * @brief Extended register.
     *
     * An extended register adds status and a capture timestamp to a scaled measurement. This helps a
     * reader interpret both the value and the circumstances of its capture.
     *
     * Source: Gurux.Documenter/pages/Extended.register.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Value: Contains the measured or captured value.
     *
     * 3. Scaler and unit: Defines the power-of-ten multiplier and physical unit applied to the value.
     *
     * 4. Status: Contains status information associated with the value.
     *
     * 5. Capture time: Records when the value was captured.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value. Note! There is no default value
     * and for this reason meter must handle this in preAction or postAction. This value is clear by
     * default.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Contains the measured or captured value.
         */
        dlmsVARIANT value;
        /**
         * Attribute 3: Defines the power-of-ten multiplier and physical unit applied to the value.
         */
        signed char scaler;
        /**
         * Attribute 3: Defines the power-of-ten multiplier and physical unit applied to the value.
         */
        unsigned char unit;
        /**
         * Attribute 5: Records when the value was captured.
         */
        gxtime captureTime;
        /**
         * Attribute 4: Contains status information associated with the value.
         */
        dlmsVARIANT status;
    } gxExtendedRegister;
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */

#endif /* GURUX_COSEM_GXEXTENDEDREGISTER_H */
