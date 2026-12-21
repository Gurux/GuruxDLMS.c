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

/** @file gxcompactdata.h
 * @brief COSEM gxCompactData declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXCOMPACTDATA_H
#define GURUX_COSEM_GXCOMPACTDATA_H

#ifndef DLMS_IGNORE_COMPACT_DATA

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCompactData
    */
    /**
     * @brief Compact data.
     *
     * Compact data stores captured values in a compact binary representation. A template describes the
     * data types so a reader can decode the buffer without repeated type information.
     *
     * Source: Gurux.Documenter/pages/Compact.data.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Buffer: Contains the compact encoded captured values.
     *
     * 3. Capture objects: Lists the source objects, attribute indexes and optional element indexes to
     * capture.
     *
     * 4. Template id: Identifies the template associated with the buffer.
     *
     * 5. Template description: Describes the structure and data types required to decode the buffer.
     *
     * 6. Capture method: Selects how captures are initiated, such as explicit capture or capture when
     * the buffer is read.
     *
     * In read-based capture, reading the buffer initiates capture. In action-based capture, the
     * Capture action initiates it.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-6; version 1: attributes 1-6). Use the version-specific descriptions above when an
     * attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Reset: Clears the buffer.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Capture: Saves objects defined in Capture Objects to the buffer.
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
         * Attribute 2: Contains the compact encoded captured values.
         */
        gxByteBuffer buffer;
        /**
         * Attribute 3: Lists the source objects, attribute indexes and optional element indexes to
         * capture.
         */
        gxArray captureObjects; /*gxkey<gxObject*, gxTarget*> */
        /**
         * Attribute 4: Identifies the template associated with the buffer.
         */
        unsigned char templateId;
        /**
         * Attribute 5: Describes the structure and data types required to decode the buffer.
         */
        gxByteBuffer templateDescription;
        /**
         * Attribute 6: Selects how captures are initiated, such as explicit capture or capture when the
         * buffer is read.
         *
         * In read-based capture, reading the buffer initiates capture. In action-based capture, the
         * Capture action initiates it.
         */
        DLMS_CAPTURE_METHOD captureMethod;
#if DLMS_COMPACT_DATA_VERSION >= 1
        /** Sparse encoded capture restrictions and columns. Attach writable storage
         * before SET on static targets. Each non-default descriptor needs four
         * bytes plus its AXDR restriction and optional columns. Owned by this object. */
        gxByteBuffer captureOptions;
#endif
    } gxCompactData;
#endif /*DLMS_IGNORE_COMPACT_DATA */

#endif /* GURUX_COSEM_GXCOMPACTDATA_H */
