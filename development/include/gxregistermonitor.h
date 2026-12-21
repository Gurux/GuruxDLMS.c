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

/** @file gxregistermonitor.h
 * @brief COSEM gxRegisterMonitor declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXREGISTERMONITOR_H
#define GURUX_COSEM_GXREGISTERMONITOR_H

#ifndef DLMS_IGNORE_REGISTER_MONITOR
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterMonitor
    */
    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        uint16_t objectType;
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        signed char attributeIndex;
    } gxMonitoredValue;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterMonitor
    */
    typedef struct
    {
        gxActionItem actionUp;
        gxActionItem actionDown;
    } gxActionSet;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterMonitor
    */
    /**
     * @brief Register Monitor.
     *
     * A register monitor compares a selected measurement with one or more thresholds. It associates
     * upward and downward crossings with script actions.
     *
     * Source: Gurux.Documenter/pages/Register.Monitor.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Thresholds: Lists the threshold values against which the measurement is compared.
     *
     * 3. Monitored value: Identifies the object and attribute whose value is monitored.
     *
     * 4. Actions: Defines the upward-crossing and downward-crossing script actions for each threshold.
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
         * Attribute 4: Defines the upward-crossing and downward-crossing script actions for each
         * threshold.
         */
        gxArray actions; /*gxActionSet */
        /**
         * Attribute 3: Identifies the object and attribute whose value is monitored.
         */
        gxMonitoredValue monitoredValue;
        /*List of threshold values. */
        /**
         * Attribute 2: Lists the threshold values against which the measurement is compared.
         */
        variantArray thresholds; /*dlmsVARIANT */
        /*List of last values. This is needed so script is not invoked several times. */
        variantArray lastValues;
    } gxRegisterMonitor;

#endif /*DLMS_IGNORE_REGISTER_MONITOR */

#endif /* GURUX_COSEM_GXREGISTERMONITOR_H */
