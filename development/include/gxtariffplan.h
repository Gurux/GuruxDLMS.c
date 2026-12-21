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

/** @file gxtariffplan.h
 * @brief COSEM gxTariffPlan declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXTARIFFPLAN_H
#define GURUX_COSEM_GXTARIFFPLAN_H

#ifdef DLMS_ITALIAN_STANDARD

    /** Recurring holiday masks for the Italian tariff plan (UNI/TS 11291-11-2:2017, Table I.4). */
    typedef enum
    {
        /** No holidays enabled. */
        DLMS_WEEKLY_ACTIVATION_NONE = 0,
        /** January 1. */
        DLMS_WEEKLY_ACTIVATION_JANUARY_1 = 1 << 0,
        /** January 6. */
        DLMS_WEEKLY_ACTIVATION_JANUARY_6 = 1 << 1,
        /** Easter Monday. */
        DLMS_WEEKLY_ACTIVATION_EASTER_MONDAY = 1 << 2,
        /** April 25. */
        DLMS_WEEKLY_ACTIVATION_APRIL_25 = 1 << 3,
        /** May 1. */
        DLMS_WEEKLY_ACTIVATION_MAY_1 = 1 << 4,
        /** June 2. */
        DLMS_WEEKLY_ACTIVATION_JUNE_2 = 1 << 5,
        /** August 15. */
        DLMS_WEEKLY_ACTIVATION_AUGUST_15 = 1 << 6,
        /** November 1. */
        DLMS_WEEKLY_ACTIVATION_NOVEMBER_1 = 1 << 7,
        /** December 8. */
        DLMS_WEEKLY_ACTIVATION_DECEMBER_8 = 1 << 8,
        /** December 25. */
        DLMS_WEEKLY_ACTIVATION_DECEMBER_25 = 1 << 9,
        /** December 26. */
        DLMS_WEEKLY_ACTIVATION_DECEMBER_26 = 1 << 10
    } DLMS_WEEKLY_ACTIVATION;

    /*
    The default tariff.
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef enum
    {
        /* Not active. */
        DLMS_DEFAULT_TARIFF_BAND_NONE = 0,
        /* Tariff band 1. */
        DLMS_DEFAULT_TARIFF_BAND_TARIFF_BAND_1,
        /* Tariff band 2. */
        DLMS_DEFAULT_TARIFF_BAND_TARIFF_BAND_2,
        /* Tariff band 3. */
        DLMS_DEFAULT_TARIFF_BAND_TARIFF_BAND_3
    } DLMS_DEFAULT_TARIFF_BAND;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef struct
    {
        /* Start hour of the interval. */
        unsigned char startHour;
        /* Tariff used in the current interval */
        DLMS_DEFAULT_TARIFF_BAND intervalTariff;
        /* Is interval used. */
        unsigned char useInterval;
    } gxInterval;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef struct
    {
        /* Day of month when the season will become active. */
        unsigned char dayOfMonth;
        /* Month of the year when the season will become active. */
        unsigned char month;
        /* Working day intervals. */
        gxInterval workingDayIntervals[5];
        /* Saturday intervals. */
        gxInterval saturdayIntervals[5];
        /* Saturday intervals. */
        gxInterval holidayIntervals[5];
    } gxBandDescriptor;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef struct
    {
        /* Is tariff plan enabled. */
        unsigned char defaultTariffBand;
        /* Winter season. */
        gxBandDescriptor winterSeason;
        /* Summer season. */
        gxBandDescriptor summerSeason;
        /** 16-bit recurring holiday string, B0 first. Empty selects no holidays. */
        bitArray weeklyActivation;
        /* Seasons. */
#ifdef DLMS_IGNORE_MALLOC
        gxArray specialDays; /*UInt16[] */
#else
        variantArray specialDays; /*UInt16[] */
#endif /*DLMS_IGNORE_MALLOC */
    } gxPlan;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    /**
     * @brief Tariff plan.
     *
     * A tariff plan holds a tariff-switching program with its activation settings. The plan describes
     * the periods and day rules used by the supported device tariff scheme.
     *
     * Source: Gurux.Documenter/pages/Tariff.plan.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Calendar name: Names the tariff calendar or program.
     *
     * 3. Enabled: Shows whether the tariff plan is enabled.
     *
     * 4. Plan: Contains the default tariff band, winter and summer season settings, weekly activation
     * rules and special days. Each season provides separate intervals for working days, Saturdays and
     * holidays.
     *
     * 5. Activation time: Sets the date and time at which the tariff plan is activated.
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

        /* Calendar Name. */
        /**
         * Attribute 2: Names the tariff calendar or program.
         */
        gxByteBuffer calendarName;
        /*Is tariff plan enabled. */
        /**
         * Attribute 3: Shows whether the tariff plan is enabled.
         */
        unsigned char enabled;
        /* Tariff plan. */
        /**
         * Attribute 4: Contains the default tariff band, winter and summer season settings, weekly
         * activation rules and special days. Each season provides separate intervals for working days,
         * Saturdays and holidays.
         */
        gxPlan plan;
        /* Activation date and time. */
        /**
         * Attribute 5: Sets the date and time at which the tariff plan is activated.
         */
        gxtime activationTime;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char activationOctets;
#endif
    } gxTariffPlan;

#endif /*DLMS_ITALIAN_STANDARD */

#endif /* GURUX_COSEM_GXTARIFFPLAN_H */
