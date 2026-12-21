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

/** @file gxmeasurementdatamonitoring.h
 * @brief COSEM gxMeasurementDataMonitoring declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMEASUREMENTDATAMONITORING_H
#define GURUX_COSEM_GXMEASUREMENTDATAMONITORING_H

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    typedef enum
    {
        DLMS_MEASUREMENT_TRIGGER_ORIGIN_REMOTE = 0,
        DLMS_MEASUREMENT_TRIGGER_ORIGIN_LOCAL_SCRIPT = 1
    } DLMS_MEASUREMENT_TRIGGER_ORIGIN;

    typedef struct
    {
        unsigned char origin;
        uint16_t cause;
    } gxMeasurementTriggerSource;
    /** COSEM class 66. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2: untagged, big-endian numeric samples. */
        gxByteBuffer waveformData;
        /* Attribute 3. */
        uint64_t triggerTime;
        /* Attribute 4. */
        gxMeasurementTriggerSource triggerSource;
        /* Attribute 5. */
        unsigned char status;
        /* Attribute 6. */
        uint32_t samplingRate;
        /* Attribute 7. */
        uint32_t numberOfSamplesBeforeTrigger;
        /* Attribute 8. */
        uint32_t numberOfSamplesAfterTrigger;
        /* Attribute 9. */
        signed char scaler;
        unsigned char unit;
        /* Compact-array sample type; defaults to signed 16-bit integers. */
        DLMS_DATA_TYPE waveformDataType;
    } gxMeasurementDataMonitoring;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */

#endif /* GURUX_COSEM_GXMEASUREMENTDATAMONITORING_H */
