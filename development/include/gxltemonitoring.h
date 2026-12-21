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

/** @file gxltemonitoring.h
 * @brief COSEM gxLteMonitoring declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXLTEMONITORING_H
#define GURUX_COSEM_GXLTEMONITORING_H

#ifndef DLMS_IGNORE_LTE_MONITORING

    /*/ <summary> */
    /*/ Lte coverage enhancement. */
    /*/ </summary> */
    typedef enum
    {
        /* CE Mode A in LTE Cat M1 and CE Level 0 in NB-Iot. */
        DLMS_LTE_COVERAGE_ENHANCEMENT_LEVEL0 = 0,
        /* CE Mode B in LTE Cat M1 and CE Level 1 in NB-Iot. */
        DLMS_LTE_COVERAGE_ENHANCEMENT_LEVEL1,
        /* CE Level 2 in NB-Iot. */
        DLMS_LTE_COVERAGE_ENHANCEMENT_LEVEL2
    } DLMS_LTE_COVERAGE_ENHANCEMENT;

    /* Network parameters for the LTE network */
    typedef struct
    {
        /* T3402 timer in seconds. */
        uint16_t t3402;

        /* T3412 timer in seconds. */
        uint16_t t3412;

        /* T3412ext2 timer in seconds. */
        uint32_t t3412ext2;

        /* Power saving mode active timer timer in 0,01 seconds. */
        uint16_t t3324;

        /* Extended idle mode DRX cycle timer in 0,01 seconds. */
        uint32_t teDRX;

        /* DRX paging time window timer in seconds. */
        uint16_t tPTW;

        /* The minimum required Rx level in the cell in dBm. */
        signed char qRxlevMin;

        /* The minimum required Rx level in enhanced coverage CE Mode A. */
        signed char qRxlevMinCE;

        /* The minimum required Rx level in enhanced coverage CE Mode B. */
        signed char qRxLevMinCE1;
    } gxLteNetworkParameters;

    /* Quality of service of the LTE network. */
    typedef struct
    {
        /* Signal quality. */
        signed char signalQuality;

        /* Signal level. */
        signed char signalLevel;

        /* Signal to noise ratio. */
        signed char signalToNoiseRatio;

        /* Coverage enhancement. */
        DLMS_LTE_COVERAGE_ENHANCEMENT coverageEnhancement;
    } gxLteQualityOfService;

    /* Online help: */
    /* https://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLteMonitoring */
    /**
     * @brief LTE monitoring.
     *
     * This object reports LTE network timers and radio service quality.
     *
     * This object reports LTE network parameters and radio service quality, including LTE Cat M1 and
     * narrowband IoT operation.
     *
     * Source: Gurux.Documenter/pages/LTE.monitoring.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Quality of service (version 0): Reports network timers T3402 and T3412, received signal
     * quality RSRQ, received signal strength RSRP and the minimum required reception level qRxlevMin.
     *
     * 2. Network parameters (version 1): Reports network timers and parameters for power saving,
     * extended paging and coverage, including T3402, T3412 extended, T3324, extended DRX, paging time
     * window and qRxlevMin.
     *
     * 3. Quality of service (version 1): Reports radio quality RSRQ, received signal level RSRP,
     * signal-to-noise information and the coverage enhancement mode.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-2; version 1: attributes 1-3). Use the version-specific descriptions above where
     * provided.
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

        /* Network parameters for the LTE network. */
        /**
         * Attribute 2: Reports network timers and parameters for power saving, extended paging and
         * coverage, including T3402, T3412 extended, T3324, extended DRX, paging time window and
         * qRxlevMin.
         */
        gxLteNetworkParameters networkParameters;

        /* Quality of service of the LTE network. */
        /**
         * Attribute 2 (Quality of service (version 0)): Reports network timers T3402 and T3412, received
         * signal quality RSRQ, received signal strength RSRP and the minimum required reception level
         * qRxlevMin. Attribute 3 (Quality of service (version 1)): Reports radio quality RSRQ, received
         * signal level RSRP, signal-to-noise information and the coverage enhancement mode.
         */
        gxLteQualityOfService qualityOfService;
    } gxLteMonitoring;
#endif /*DLMS_IGNORE_LTE_MONITORING */

#endif /* GURUX_COSEM_GXLTEMONITORING_H */
