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

/** @file gxlimiter.h
 * @brief COSEM gxLimiter declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXLIMITER_H
#define GURUX_COSEM_GXLIMITER_H

#ifndef DLMS_IGNORE_LIMITER
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLimiter
    */
    typedef struct
    {
        uint16_t id;
        gxtime activationTime;
        uint32_t duration;
    } gxEmergencyProfile;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLimiter
    */
    /**
     * @brief Limiter.
     *
     * A limiter watches a measurement against a threshold and can trigger actions after a sustained
     * crossing. It supports normal and emergency operating limits.
     *
     * Source: Gurux.Documenter/pages/Limiter.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Monitored value: Identifies the source object, attribute and optional element being
     * monitored.
     *
     * 3. Active threshold: Shows the threshold currently in effect.
     *
     * 4. Normal threshold: Defines the threshold used during normal operation.
     *
     * 5. Emergency threshold: Defines the threshold used while an emergency profile is active.
     *
     * 6. Threshold duration min over: Sets how long the measurement must remain above the limit before
     * the over-limit action occurs.
     *
     * The duration is expressed in seconds.
     *
     * 7. Threshold duration min under: Sets how long the measurement must remain below the limit
     * before the under-limit action occurs.
     *
     * The duration is expressed in seconds.
     *
     * 8. Emergency profile: Defines an emergency profile identifier, start time and duration.
     *
     * 9. Emergency profile group: Lists the emergency profile identifiers applicable to this limiter.
     *
     * 10. Emergency profile active: Shows whether emergency limiting is currently active.
     *
     * 11. Actions: Defines the scripts to execute for sustained over-limit and under-limit conditions.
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

        /**
         * Attribute 2: Identifies the source object, attribute and optional element being monitored.
         */
        gxObject *monitoredValue;
        /*Selected attribute index of monitored value. */
        signed char selectedAttributeIndex;

        dlmsVARIANT thresholdActive;
        dlmsVARIANT thresholdNormal;
        dlmsVARIANT thresholdEmergency;
        uint32_t minOverThresholdDuration;
        uint32_t minUnderThresholdDuration;
        /**
         * Attribute 8: Defines an emergency profile identifier, start time and duration.
         */
        gxEmergencyProfile emergencyProfile;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxArray emergencyProfileGroupIDs;
#else
        variantArray emergencyProfileGroupIDs;
#endif /*DLMS_IGNORE_MALLOC */
        /**
         * Attribute 10: Shows whether emergency limiting is currently active.
         */
        unsigned char emergencyProfileActive;
        /**
         * Attribute 11: Defines the scripts to execute for sustained over-limit and under-limit
         * conditions.
         */
        gxActionItem actionOverThreshold;
        /**
         * Attribute 11: Defines the scripts to execute for sustained over-limit and under-limit
         * conditions.
         */
        gxActionItem actionUnderThreshold;
        /*Threshold activation time in seconds.
        This is internally used and it's not serialized.*/
        uint32_t activationTime;
        /*Is threshold over or under.
        This is internally used and it's not serialized.*/
        unsigned char overThreshold;
    } gxLimiter;
#endif /*DLMS_IGNORE_LIMITER */

#endif /* GURUX_COSEM_GXLIMITER_H */
