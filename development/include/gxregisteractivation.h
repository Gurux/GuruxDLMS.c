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

/** @file gxregisteractivation.h
 * @brief COSEM gxRegisterActivation declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXREGISTERACTIVATION_H
#define GURUX_COSEM_GXREGISTERACTIVATION_H

#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        /*Name length. */
        unsigned char length;
        /*Name of the mask. */
        unsigned char name[MAX_REGISTER_ACTIVATION_MASK_NAME_LENGTH];
        /*Index count */
        unsigned char count;
        /*Mask index list. */
        unsigned char indexes[9];
#else
        gxByteBuffer name;
        gxByteBuffer indexes;
#endif /*DLMS_IGNORE_MALLOC */
    } gxRegisterActivationMask;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterActivation */
    /**
     * @brief Register activation.
     *
     * Register activation selects which registers in an assigned group are active. Named masks allow
     * different subsets to be selected without rebuilding the group.
     *
     * Source: Gurux.Documenter/pages/Register.activation.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Register assignment: Lists the register objects managed by this activation object.
     *
     * 3. Mask list: Defines named masks, each containing the indexes of registers that belong to that
     * selection.
     *
     * 4. Active mask: Identifies the mask currently used to select active registers.
     *
     * @par COSEM actions
     * 1. Add register: Adds new register to assignment list.
     *
     * Parameter: structure { class_id: unsigned 16-bit class identifier, logical_name: six-octet
     * object identifier }.
     *
     * 2. Add mask: Adds new register to the mask list.
     *
     * Parameter: structure { mask_name: octet-string, index_list: array of unsigned 8-bit assignment
     * indices }; assignment indices are one-based.
     *
     * 3. Delete mask: Deletes register from the mask list.
     *
     * Parameter: mask_name: octet-string identifying the mask to remove.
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
#if !defined(DLMS_IGNORE_OBJECT_POINTERS) && !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /**
         * Attribute 2: Lists the register objects managed by this activation object.
         */
        objectArray registerAssignment;
#else
        /**
         * Attribute 2: Lists the register objects managed by this activation object.
         */
        gxArray registerAssignment;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Defines named masks, each containing the indexes of registers that belong to that
         * selection.
         */
        gxArray maskList;
        /**
         * Attribute 4: Identifies the mask currently used to select active registers.
         */
        gxByteBuffer activeMask;
    } gxRegisterActivation;
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */

#endif /* GURUX_COSEM_GXREGISTERACTIVATION_H */
