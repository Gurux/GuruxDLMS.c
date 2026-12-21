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

/** @file gxactivitycalendar.h
 * @brief COSEM gxActivityCalendar declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXACTIVITYCALENDAR_H
#define GURUX_COSEM_GXACTIVITYCALENDAR_H

#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_SEASON_PROFILE_NAME_LENGTH];
        uint16_t size;
    } gxSeasonProfileName;
#endif /*DLMS_IGNORE_MALLOC */

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_SEASON_PROFILE_WEEK_NAME_LENGTH];
        uint16_t size;
    } gxSeasonProfileWeekName;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxSeasonProfileName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        gxtime start;
#ifdef DLMS_IGNORE_MALLOC
        gxSeasonProfileWeekName weekName;
#else
        gxByteBuffer weekName;
#endif /*DLMS_IGNORE_MALLOC */
    } gxSeasonProfile;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_SEASON_WEEK_PROFILE_NAME_LENGTH];
        uint16_t size;
    } gxWeekProfileName;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxWeekProfileName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        unsigned char monday;
        unsigned char tuesday;
        unsigned char wednesday;
        unsigned char thursday;
        unsigned char friday;
        unsigned char saturday;
        unsigned char sunday;
    } gxWeekProfile;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
        gxtime startTime;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *script;
#else
        unsigned char scriptLogicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        uint16_t scriptSelector;
    } gxDayProfileAction;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
        unsigned char dayId;
        gxArray daySchedules; /*gxDayProfileAction */
    } gxDayProfile;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    /**
     * @brief Activity calendar.
     *
     * An activity calendar chooses daily actions through season, week and day profiles. Separate
     * active and passive calendars allow a new timetable to be prepared before it takes effect.
     *
     * Source: Gurux.Documenter/pages/Activity.calendar.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Active calendar name: Names the calendar currently in operation.
     *
     * 3. Active season profile: Defines when each active season starts and which week profile it uses.
     *
     * 4. Active week profile table: Maps weekdays to day profiles for the active calendar.
     *
     * 5. Active day profile table: Defines the timed script actions in each active day profile.
     *
     * Prepare changes in the passive day profile table, then use the Activate passive calendar action
     * to make the new calendar active.
     *
     * 6. Passive calendar name: Names the calendar being prepared for later use.
     *
     * 7. Passive season profile: Defines the seasons and their week profiles in the passive calendar.
     *
     * 8. Passive week profile table: Maps weekdays to day profiles in the passive calendar.
     *
     * 9. Passive day profile table: Defines the timed script actions in the passive day profiles.
     *
     * 10. Time: Sets the date and time for activating the passive calendar.
     *
     * @par COSEM actions
     * 1. Activate passive calendar: Copy all passive calendar targets to active.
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

        gxByteBuffer calendarNameActive;
        gxByteBuffer calendarNamePassive;
        gxArray seasonProfileActive;     /* gxSeasonProfile */
        gxArray weekProfileTableActive;  /* gxWeekProfile */
        gxArray dayProfileTableActive;   /* gxDayProfile */
        gxArray seasonProfilePassive;    /* gxSeasonProfile */
        gxArray dayProfileTablePassive;  /* gxDayProfile */
        gxArray weekProfileTablePassive; /* gxWeekProfile */
        /*Activate passive calendar time. */
        /**
         * Attribute 10: Sets the date and time for activating the passive calendar.
         */
        gxtime time;
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxActivityCalendar;

#endif /* DLMS_IGNORE_ACTIVITY_CALENDAR */

#endif /* GURUX_COSEM_GXACTIVITYCALENDAR_H */
