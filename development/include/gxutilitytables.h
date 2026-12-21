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

/** @file gxutilitytables.h
 * @brief COSEM gxUtilityTables declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXUTILITYTABLES_H
#define GURUX_COSEM_GXUTILITYTABLES_H

#ifndef DLMS_IGNORE_UTILITY_TABLES
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSUtilityTables
    */
    /**
     * @brief Utility tables.
     *
     * Utility tables exposes a table identified by a table number as a sequence of bytes. The meaning
     * of those bytes belongs to the table format used by the device.
     *
     * Source: Gurux.Documenter/pages/Utility.tables.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Table id: Identifies the table represented by this object.
     *
     * For an ANSI C12.19 mapping, this is the ANSI table number.
     *
     * 3. Length: Shows the table length in bytes.
     *
     * For an ANSI C12.19 mapping, this is the length of that table.
     *
     * 4. Buffer: Contains the table data as bytes.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     *
     * @note obj_methodCount reports one method slot, but no action description
     * or generic invoke handler is provided for that slot.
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
         * Attribute 2: Identifies the table represented by this object.
         *
         * For an ANSI C12.19 mapping, this is the ANSI table number.
         */
        uint16_t tableId;
        /**
         * Attribute 4: Contains the table data as bytes.
         */
        gxByteBuffer buffer;
    } gxUtilityTables;
#endif /*DLMS_IGNORE_UTILITY_TABLES */

#endif /* GURUX_COSEM_GXUTILITYTABLES_H */
