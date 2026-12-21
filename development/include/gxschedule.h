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

/** @file gxschedule.h
 * @brief COSEM gxSchedule declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSCHEDULE_H
#define GURUX_COSEM_GXSCHEDULE_H

#ifndef DLMS_IGNORE_SCHEDULE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSchedule
    */
    typedef struct
    {
        /*
        * Schedule entry index.
        */
        uint16_t index;

        /*
        * Is Schedule entry enabled.
        */
        unsigned char enable;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxScriptTable *scriptTable;
#else
        /*
        * Logical name of the Script table object.
        */
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

        /*
        * Script identifier of the script to be executed.
        */
        uint16_t scriptSelector;

        /*
        *
        */
        gxtime switchTime;

        /*
        * Defines a period in minutes, in which an entry shall be processed after power fail.
        */
        uint16_t validityWindow;

        /*
        * BitArray days of the week on which the entry is valid.
        */
        GX_C90_EXTENSION DLMS_WEEKDAYS execWeekdays : 7;

        /*
        * Perform the link to the IC Special days table, day_id.
        */
        bitArray execSpecDays;

        /*
        * Date starting period in which the entry is valid.
        */
        gxtime beginDate;

        /*
        * Date starting period in which the entry is valid.
        */
        gxtime endDate;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char weekdayBits;
#endif
    } gxScheduleEntry;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSchedule
    */
    /**
     * @brief Schedule.
     *
     * A schedule contains individual entries that run scripts at specified times under weekday,
     * date-range and special-day conditions. Each entry can be enabled independently.
     *
     * Source: Gurux.Documenter/pages/Schedule.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Entries: Contains the schedule entries, including their identifiers, enable flags, script
     * references, switching times, validity windows and day or date conditions.
     *
     * @par COSEM actions
     * 1. Enable/disable: Changes the enabled state of schedule entries.
     *
     * Parameter: structure { first_disable: unsigned 16-bit, last_disable: unsigned 16-bit,
     * first_enable: unsigned 16-bit, last_enable: unsigned 16-bit }; each pair specifies an inclusive
     * index range, with zero used for an unused range.
     *
     * 2. Insert: Inserts or replaces a schedule entry.
     *
     * Parameter: entry: structure containing index, enable flag, script logical name and selector,
     * switch time, validity window, weekdays, special-day selection and date range.
     *
     * 3. Delete: Deletes schedule entries.
     *
     * Parameter: structure { first_index: unsigned 16-bit first entry index, last_index: unsigned
     * 16-bit last entry index }.
     *
     * @note The generic action handler enables, inserts and deletes schedule entries.
     * Referenced script objects must be configured before insertion.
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

        /*
        * Specifies the scripts to be executed at given times.
        */
        /**
         * Attribute 2: Contains the schedule entries, including their identifiers, enable flags, script
         * references, switching times, validity windows and day or date conditions.
         */
        gxArray entries; /*gxScheduleEntry */
    } gxSchedule;
#endif /*DLMS_IGNORE_SCHEDULE */

#endif /* GURUX_COSEM_GXSCHEDULE_H */
