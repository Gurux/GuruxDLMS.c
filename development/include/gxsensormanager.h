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

/** @file gxsensormanager.h
 * @brief COSEM gxSensorManager declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSENSORMANAGER_H
#define GURUX_COSEM_GXSENSORMANAGER_H

#ifndef DLMS_IGNORE_SENSOR_MANAGER
    typedef enum
    {
        DLMS_SENSOR_OUTPUT_TYPE_NOT_SPECIFIED = 0,
        DLMS_SENSOR_OUTPUT_TYPE_CURRENT_4_TO_20_MA = 1,
        DLMS_SENSOR_OUTPUT_TYPE_CURRENT_0_TO_20_MA = 2,
        DLMS_SENSOR_OUTPUT_TYPE_VOLTAGE_0_TO_5_V = 3,
        DLMS_SENSOR_OUTPUT_TYPE_VOLTAGE_0_TO_10_V = 4,
        DLMS_SENSOR_OUTPUT_TYPE_PT100 = 5,
        DLMS_SENSOR_OUTPUT_TYPE_PT500 = 6,
        DLMS_SENSOR_OUTPUT_TYPE_PT1000 = 7,
        DLMS_SENSOR_OUTPUT_TYPE_HART = 8,
        DLMS_SENSOR_OUTPUT_TYPE_MANUFACTURER_SPECIFIC = 128
    } DLMS_SENSOR_OUTPUT_TYPE;

    typedef enum
    {
        DLMS_SENSOR_SEALING_METHOD_NONE = 0,
        DLMS_SENSOR_SEALING_METHOD_MECHANICAL = 1,
        DLMS_SENSOR_SEALING_METHOD_ELECTRONIC = 2,
        DLMS_SENSOR_SEALING_METHOD_SOFTWARE = 3
    } DLMS_SENSOR_SEALING_METHOD;

    typedef struct
    {
        unsigned char logicalName[6];
        uint16_t scriptSelector;
    } gxSensorActionItem;
    typedef struct
    {
        gxSensorActionItem actionUp;
        gxSensorActionItem actionDown;
    } gxSensorActionSet;
    typedef struct
    {
        uint16_t objectType;
        unsigned char logicalName[6];
        signed char attributeIndex;
    } gxSensorProcessedValue;
    /** COSEM class 67. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2. */
        gxByteBuffer serialNumber;
        /* Attribute 3. */
        gxByteBuffer metrologicalIdentification;
        /* Attribute 4. */
        unsigned char outputType;
        /* Attribute 5. */
        gxByteBuffer adjustmentMethod;
        /* Attribute 6. */
        unsigned char sealingMethod;
        /* Attribute 7. */
        dlmsVARIANT rawValue;
        /* Attribute 8. */
        signed char scaler;
        unsigned char unit;
        /* Attribute 9. */
        dlmsVARIANT status;
        /* Attribute 10. */
        gxtime captureTime;
        /* Attribute 11. */
        dlmsVARIANT rawValueThresholds;
        /* Attribute 12. */
        gxArray rawValueActions;
        /* Attribute 13. */
        gxSensorProcessedValue processedValue;
        /* Attribute 14. */
        dlmsVARIANT processedValueThresholds;
        /* Attribute 15. */
        gxArray processedValueActions;
        dlmsVARIANT defaultRawValue;
    } gxSensorManager;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */

#endif /* GURUX_COSEM_GXSENSORMANAGER_H */
