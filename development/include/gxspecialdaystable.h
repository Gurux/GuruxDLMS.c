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

/** @file gxspecialdaystable.h
 * @brief COSEM gxSpecialDaysTable declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSPECIALDAYSTABLE_H
#define GURUX_COSEM_GXSPECIALDAYSTABLE_H

#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSpecialDaysTable
    */
    typedef struct
    {
        uint16_t index;
        gxtime date;
        unsigned char dayId;
    } gxSpecialDay;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSpecialDaysTable
    */
    /**
     * @brief Special days table.
     *
     * A special days table assigns day identifiers to calendar dates. Calendar and schedule objects
     * can use these identifiers to apply exceptions to the normal weekday program.
     *
     * Source: Gurux.Documenter/pages/Special.days.table.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Entries: Lists the indexed special dates and their day identifiers. The day identifier
     * selects the applicable special-day behavior in the associated scheduling objects.
     *
     * @par COSEM actions
     * 1. Insert: Insert new special day to the table.
     *
     * Parameter: structure { index: unsigned 16-bit entry identifier, date: date encoded as an
     * octet-string, day_id: unsigned 8-bit day profile identifier }.
     *
     * 2. Delete: Removed special day from the table.
     *
     * Parameter: index: unsigned 16-bit identifier of the special-day entry to remove.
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
         * Attribute 2: Lists the indexed special dates and their day identifiers. The day identifier
         * selects the applicable special-day behavior in the associated scheduling objects.
         */
        gxArray entries; /*gxSpecialDay[] */
    } gxSpecialDaysTable;
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */

#endif /* GURUX_COSEM_GXSPECIALDAYSTABLE_H */
