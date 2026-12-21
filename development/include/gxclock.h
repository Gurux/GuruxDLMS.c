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

/** @file gxclock.h
 * @brief COSEM gxClock declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXCLOCK_H
#define GURUX_COSEM_GXCLOCK_H

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSClock */
#ifndef DLMS_IGNORE_CLOCK
    /**
     * @brief Clock.
     *
     * A clock exposes the device date and time together with time-zone, daylight-saving and
     * clock-quality settings. Other objects use this time for schedules and recorded timestamps.
     *
     * Source: Gurux.Documenter/pages/Clock.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Time: Shows the current device date and time, including the associated deviation and status
     * fields.
     *
     * 3. Time zone: Sets the minutes added to local normal time to obtain UTC, excluding daylight
     * saving. For a normal time zone of UTC+2, the value is -120.
     *
     * See Deviation in date time below for the relationship between the time zone and daylight-saving
     * adjustment, including the existing device-specific convention notes.
     *
     * 4. Status: Reports clock-quality flags, such as invalid or doubtful time and active daylight
     * saving.
     *
     * 5. Begin: Defines when the daylight-saving period begins.
     *
     * 6. End: Defines when the daylight-saving period ends.
     *
     * 7. Deviation: Defines the daylight-saving adjustment in minutes.
     *
     * This daylight-saving adjustment is distinct from the normal-time-zone deviation in attribute 3.
     *
     * 8. Enabled: Enables or disables the daylight-saving calculation.
     *
     * 9. Clock base: Identifies the source on which the device clock is based.
     *
     * @par COSEM actions
     * 1. Adjust to quarter: Sets the meter's time to the nearest (+/-) quarter of an hour value.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Adjust to measuring period: Sets the meter's time to the nearest (+/-) starting point of a
     * measuring period.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Adjust to minute: Sets the meter's time to the nearest minute.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Adjust to preset time: Adjust to preset time
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 5. Preset adjusting time.: Preset adjusting time.
     *
     * Parameter: structure { preset_time: date-time encoded as an octet-string,
     * validity_interval_start: date-time octet-string, validity_interval_end: date-time octet-string
     * }; the current handler stores preset_time only.
     *
     * 6. Shift time: Shifts the clock by the given number of seconds.
     *
     * Parameter: shift: signed integer number of seconds to add to the clock; a negative value moves
     * time backwards.
     *
     * @note The generic handler does not implement method 2 (adjust to measuring period).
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
         * Attribute 9: Identifies the source on which the device clock is based.
         */
        GX_C90_EXTENSION DLMS_CLOCK_BASE clockBase : 8;
        /**
         * Attribute 7: Defines the daylight-saving adjustment in minutes.
         *
         * This daylight-saving adjustment is distinct from the normal-time-zone deviation in attribute 3.
         */
        signed char deviation;
        /**
         * Attribute 8: Enables or disables the daylight-saving calculation.
         */
        unsigned char enabled;
        /**
         * Attribute 6: Defines when the daylight-saving period ends.
         */
        gxtime end;
        /**
         * Attribute 4: Reports clock-quality flags, such as invalid or doubtful time and active daylight
         * saving.
         */
        GX_C90_EXTENSION DLMS_CLOCK_STATUS status : 8;
        /**
         * Attribute 5: Defines when the daylight-saving period begins.
         */
        gxtime begin;
        /**
         * Attribute 3: Sets the minutes added to local normal time to obtain UTC, excluding daylight
         * saving. For a normal time zone of UTC+2, the value is -120.
         *
         * See Deviation in date time below for the relationship between the time zone and daylight-saving
         * adjustment, including the existing device-specific convention notes.
         */
        int16_t timeZone;
        /**
         * Attribute 2: Shows the current device date and time, including the associated deviation and
         * status fields.
         */
        gxtime time;
        gxtime presetTime;
    } gxClock;

#ifndef DLMS_IGNORE_CLOCK
    /*Update Daylight Saving time flag if DST is used. */
    void clock_updateDST(
        gxClock *object,
        gxtime *value);

    /*Convert UTC date time to meter date time. */
    int clock_utcToMeterTime(
        gxClock *object,
        gxtime *value);
#endif /* DLMS_IGNORE_CLOCK */

#endif /*DLMS_IGNORE_CLOCK */

#endif /* GURUX_COSEM_GXCLOCK_H */
