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

/** @file gxregister.h
 * @brief COSEM gxRegister declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXREGISTER_H
#define GURUX_COSEM_GXREGISTER_H

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegister */
#ifndef DLMS_IGNORE_REGISTER
    /**
     * @brief Register.
     *
     * A register holds a measurement together with its scale and physical unit. The scale tells a
     * reader how to convert the stored number into the displayed engineering value.
     *
     * Source: Gurux.Documenter/pages/Register.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Value: Contains the measurement value.
     *
     * Read Scaler and unit (attribute 3) before interpreting an unscaled measurement.
     *
     * 3. Scaler and unit: Defines the decimal exponent and unit. Multiply the stored value by 10
     * raised to the scaler to obtain the value in that unit.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value.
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
        /**
         * Attribute 2: Contains the measurement value.
         *
         * Read Scaler and unit (attribute 3) before interpreting an unscaled measurement.
         */
        dlmsVARIANT value;
        /**
         * Attribute 3: Defines the decimal exponent and unit. Multiply the stored value by 10 raised to
         * the scaler to obtain the value in that unit.
         */
        signed char scaler;
        /**
         * Attribute 3: Defines the decimal exponent and unit. Multiply the stored value by 10 raised to
         * the scaler to obtain the value in that unit.
         */
        unsigned char unit;
        unsigned char unitRead;
    } gxRegister;
#endif /* DLMS_IGNORE_REGISTER */

#endif /* GURUX_COSEM_GXREGISTER_H */
