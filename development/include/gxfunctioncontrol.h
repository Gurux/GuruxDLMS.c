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

/** @file gxfunctioncontrol.h
 * @brief COSEM gxFunctionControl declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXFUNCTIONCONTROL_H
#define GURUX_COSEM_GXFUNCTIONCONTROL_H

#ifndef DLMS_IGNORE_FUNCTION_CONTROL

    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        /* Function name. */
        unsigned char name[MAX_FUNCTION_NAME_LENGTH];
        /* Function name size. */
        uint16_t size;
#else
        /*function name. */
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        /*Function status.*/
        uint8_t status;
    } functionStatus;

    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        /* Function name. */
        unsigned char name[MAX_FUNCTION_NAME_LENGTH];
        /* Function name size. */
        uint16_t nameSize;
#else
        /*function name. */
        gxByteBuffer name;
#endif  /*DLMS_IGNORE_MALLOC */
        /*Target objects.*/

#if !defined(DLMS_IGNORE_OBJECT_POINTERS) && !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        objectArray functionSpecifications;
#else
        gxObject *functionSpecifications[MAX_FUNCTION_TARGET_LENGTH];
        /* Function specifications size. */
        uint16_t functionSpecificationsSize;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    } functionalBlock;
    /*
       ---------------------------------------------------------------------------
       Online help:
       http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3Plc6LoWPAN
    */
    /**
     * @brief Function control.
     *
     * Function control groups device features into named functional blocks that can be enabled or
     * disabled together. A block can refer to several objects.
     *
     * Source: Gurux.Documenter/pages/Function.control.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Activation status: Lists each functional block and whether it is enabled.
     *
     * 3. Function list: Defines the named blocks and the objects participating in each block.
     *
     * @par COSEM actions
     * 1. Set activation status: Enables or disables named functions.
     *
     * Parameter: array of structures { name: octet-string function name, status: boolean activation
     * state }.
     *
     * 2. Add function: Adds or replaces a named function block.
     *
     * Parameter: structure { name: octet-string, specifications: array of structures { class_id:
     * unsigned 16-bit class identifier, logical_name: six-octet object identifier } }.
     *
     * 3. Remove function: Removes a function and its activation status.
     *
     * Parameter: name: octet-string identifying the function to remove.
     */
    typedef struct
    {
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*The current status of each functional block.*/
        /**
         * Attribute 2: Lists each functional block and whether it is enabled.
         */
        gxArray activationStatus;
        /*Function list.*/
        gxArray functions;
    } gxFunctionControl;

    /*Clear activation status of the function control. */
    int obj_clearActivationStatus(gxArray *list);

    /*Clear function list of the function control. */
    int obj_clearFunctionList(gxArray *list);

#endif /*DLMS_IGNORE_FUNCTION_CONTROL */

#endif /* GURUX_COSEM_GXFUNCTIONCONTROL_H */
