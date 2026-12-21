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

/** @file gxregistertable.h
 * @brief COSEM gxRegisterTable declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXREGISTERTABLE_H
#define GURUX_COSEM_GXREGISTERTABLE_H

#ifndef DLMS_IGNORE_REGISTER_TABLE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterTable
    */
    /**
     * @brief Properties.
     *
     * Register table object is used to group homogeneous entries.
     *
     * # Properties
     *
     * - 1. Logical Name
     *
     * Logical name of the object. - 2. Table cell values
     *
     * Array of the captured attributes , - 3. Table cell definition
     *
     * Array of captured register object and attribute index pairs. - 4. Scaler and unit.
     *
     * Used unit and the scaler of the value.
     *
     * Source: Gurux.Documenter/pages/Register.table.md.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Capture: Copies the target values to the table cell values list
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note This class has no case in the generic cosem_invoke dispatcher.
     * The server application must provide the action processing.
     *
     * @note The help describes reset and capture, while obj_methodCount reports
     * one method for this class. Neither action has a generic dispatcher case.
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

        variantArray tableCellValues;
        /** Attribute 3: common class, wildcard logical name and group E cells. */
        struct
        {
            uint16_t classId;
            unsigned char logicalName[6];
            gxByteBuffer groupEValues;
            signed char attributeIndex;
        } tableCellDefinition;
        signed char scaler;
        unsigned char unit;
        unsigned char unitRead;
    } gxRegisterTable;
#endif /*DLMS_IGNORE_REGISTER_TABLE */

#endif /* GURUX_COSEM_GXREGISTERTABLE_H */
