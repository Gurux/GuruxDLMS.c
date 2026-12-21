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

/** @file gxarraymanager.h
 * @brief COSEM gxArrayManager declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXARRAYMANAGER_H
#define GURUX_COSEM_GXARRAYMANAGER_H

#ifndef DLMS_IGNORE_ARRAY_MANAGER
    typedef struct
    {
        /* Target object. */
        gxObject *target;
        /* Attribute Index of DLMS object. */
        signed char attributeIndex;
    } gxTargetObject;

    typedef struct
    {
        /*/ Array object ID. */
        unsigned char id;
        /*/ <summary> */
        /*/ Array objects. */
        /*/ </summary> */
        gxTargetObject element;
    } gxArrayManagerItem;

    /*
      ---------------------------------------------------------------------------
      Online help:
      http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSArrayManager
    */
    /**
     * @brief Array manager.
     *
     * An array manager provides a common way to access and maintain arrays stored in other objects.
     * Each managed array is assigned a small identifier.
     *
     * Source: Gurux.Documenter/pages/Array.manager.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Objects: Maps array identifiers to the objects and attributes containing the managed arrays.
     *
     * @par COSEM actions
     * 1. Retrieve number of entries: Returns the number of entries in a managed array.
     *
     * Parameter: id: unsigned 8-bit managed-array identifier.
     *
     * 2. Retrieve entries: Returns an inclusive range of entries.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, range: structure { from_entry:
     * unsigned 16-bit first entry, to_entry: unsigned 16-bit last entry } }; entry indices are
     * one-based.
     *
     * 3. Insert entry: Inserts an entry into the managed array.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, entry: structure { index: unsigned
     * 16-bit entry position, data: entry value } }; positions are one-based.
     *
     * 4. Update entry: Replaces an entry in the managed array.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, entry: structure { index: unsigned
     * 16-bit entry position, data: replacement value } }; positions are one-based.
     *
     * 5. Remove entries: Removes an inclusive range of entries.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, range: structure { from_entry:
     * unsigned 16-bit first entry, to_entry: unsigned 16-bit last entry } }; entry indices are
     * one-based.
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
         * Attribute 2: Maps array identifiers to the objects and attributes containing the managed arrays.
         */
        gxArray elements;
    } gxArrayManager;

#endif /*DLMS_IGNORE_ARRAY_MANAGER */

#endif /* GURUX_COSEM_GXARRAYMANAGER_H */
