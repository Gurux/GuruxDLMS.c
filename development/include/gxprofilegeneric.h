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

/** @file gxprofilegeneric.h
 * @brief COSEM gxProfileGeneric declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPROFILEGENERIC_H
#define GURUX_COSEM_GXPROFILEGENERIC_H

#ifndef DLMS_IGNORE_PROFILE_GENERIC
#ifndef DLMS_IGNORE_MALLOC
    /*Create capture object with given attribute and data indexes. */
    gxTarget *co_init(unsigned char attributeIndex, unsigned char dataIndex);
#endif /*DLMS_IGNORE_MALLOC */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSProfileGeneric */
    /**
     * @brief Profile generic.
     *
     * A profile stores rows of captured object values. Its capture list defines the columns, while
     * capture and sorting settings control how rows are collected and retained.
     *
     * Source: Gurux.Documenter/pages/Profile.generic.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Buffer: Contains the stored rows of captured values.
     *
     * Read Capture objects before decoding the buffer so the column definitions are available.
     *
     * 3. Capture objects: Defines the columns by listing each source object class, logical name,
     * attribute index and data index. The data index can select an element of a structured attribute;
     * zero selects the complete attribute.
     *
     * 4. Capture period: Sets the automatic capture interval in seconds. A value of zero disables
     * periodic capture.
     *
     * 5. Sort method: Selects the ordering and retention rule, such as first-in first-out or sorting
     * by a captured value.
     *
     * 6. Sort object: Identifies the sorting key by object class, logical name, attribute index and
     * data index.
     *
     * A captured Clock value can provide the time-based sorting key when the profile is configured
     * that way.
     *
     * 7. Entries in use: Shows the number of rows currently stored.
     *
     * 8. Profile entries: Defines the maximum number of rows the profile can hold.
     *
     * @par Versions
     * Versions 0 and 1 use the same attribute indexes and names. Use the object version and the
     * device-supported access selections when retrieving profile rows.
     *
     * @par COSEM actions
     * 1. Reset: Clears the buffer.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Capture: Captures values from the capture object list to the buffer.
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

#ifndef DLMS_IGNORE_MALLOC
        /*There is no buffer is malloc is not used. */
        /*Reason for this is that we don't know the structure of the data and where example octect string is saved. */
        /*User must do this manually! */
        /**
         * Attribute 2: Contains the stored rows of captured values.
         *
         * Read Capture objects before decoding the buffer so the column definitions are available.
         */
        gxArray buffer;
#endif /*DLMS_IGNORE_MALLOC */
        /**
         * Attribute 3: Defines the columns by listing each source object class, logical name, attribute
         * index and data index. The data index can select an element of a structured attribute; zero
         * selects the complete attribute.
         */
        gxArray captureObjects;
        /**
         * Attribute 4: Sets the automatic capture interval in seconds. A value of zero disables periodic
         * capture.
         */
        uint32_t capturePeriod;
        /**
         * Attribute 5: Selects the ordering and retention rule, such as first-in first-out or sorting by a
         * captured value.
         */
        DLMS_SORT_METHOD sortMethod;
        /**
         * Attribute 6: Identifies the sorting key by object class, logical name, attribute index and data
         * index.
         *
         * A captured Clock value can provide the time-based sorting key when the profile is configured
         * that way.
         */
        gxObject *sortObject;
        /**
         * Attribute 8: Defines the maximum number of rows the profile can hold.
         */
        uint32_t profileEntries;
        /**
         * Attribute 7: Shows the number of rows currently stored.
         */
        uint32_t entriesInUse;
        /**
         * Attribute 6: Identifies the sorting key by object class, logical name, attribute index and data
         * index.
         *
         * A captured Clock value can provide the time-based sorting key when the profile is configured
         * that way.
         */
        signed char sortObjectAttributeIndex;
        /**
         * Attribute 6: Identifies the sorting key by object class, logical name, attribute index and data
         * index.
         *
         * A captured Clock value can provide the time-based sorting key when the profile is configured
         * that way.
         */
        uint16_t sortObjectDataIndex;
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxProfileGeneric;
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

#endif /* GURUX_COSEM_GXPROFILEGENERIC_H */
