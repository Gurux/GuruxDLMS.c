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

/** @file gxactionschedule.h
 * @brief COSEM gxActionSchedule declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXACTIONSCHEDULE_H
#define GURUX_COSEM_GXACTIONSCHEDULE_H

#ifndef DLMS_IGNORE_ACTION_SCHEDULE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActionSchedule
    */
    /**
     * @brief Single action schedule.
     *
     * An action schedule runs a selected script at configured dates and times. It is useful for timed
     * operations that do not need a full tariff calendar.
     *
     * Source: Gurux.Documenter/pages/Single.action.schedule.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Executed script logical name: Identifies the Script table object and the script selector to
     * execute.
     *
     * See Script table for the script definition.
     *
     * 3. Type: Defines the scheduling pattern and which date or time fields can vary.
     *
     * 4. Execution time: Lists the dates and times at which the selected script should run.
     *
     * The execution time does not carry time-zone or daylight-saving fields. Follow the meter's
     * documented interpretation of the schedule time; do not assume every meter uses the same time
     * convention.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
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

#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxScriptTable *executedScript;
#else
        /**
         * Attribute 2: Identifies the Script table object and the script selector to execute.
         *
         * See Script table for the script definition.
         */
        unsigned char executedScriptLogicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        uint16_t executedScriptSelector;
        /**
         * Attribute 3: Defines the scheduling pattern and which date or time fields can vary.
         */
        DLMS_SINGLE_ACTION_SCHEDULE_TYPE type;
        /**
         * Attribute 4: Lists the dates and times at which the selected script should run.
         *
         * The execution time does not carry time-zone or daylight-saving fields. Follow the meter's
         * documented interpretation of the schedule time; do not assume every meter uses the same time
         * convention.
         */
        gxArray executionTime; /*gxTime */
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxActionSchedule;

#endif /*DLMS_IGNORE_ACTION_SCHEDULE */

#endif /* GURUX_COSEM_GXACTIONSCHEDULE_H */
