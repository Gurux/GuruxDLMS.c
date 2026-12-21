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

/** @file gxparametermonitor.h
 * @brief COSEM gxParameterMonitor declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPARAMETERMONITOR_H
#define GURUX_COSEM_GXPARAMETERMONITOR_H

#ifndef DLMS_IGNORE_PARAMETER_MONITOR

    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        DLMS_OBJECT_TYPE type;
        /*Logical name. */
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        signed char attributeIndex;
        dlmsVARIANT value;
    } gxChangedParameter;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSParameterMonitor
    */
    /**
     * @brief Parameter monitor.
     *
     * A parameter monitor records a change to one of a configured set of attributes. It provides the
     * changed parameter and the time of that change.
     *
     * Source: Gurux.Documenter/pages/Parameter.monitor.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Changed parameter: Identifies the most recently changed object and attribute, together with
     * its recorded value.
     *
     * 3. Capture time: Records when the monitored parameter change occurred.
     *
     * 4. Parameters: Lists the objects and attributes whose changes are monitored.
     *
     * @par COSEM actions
     * 1. Add parameter: Adds an attribute to the monitored parameter list.
     *
     * Parameter: structure { class_id: unsigned 16-bit class identifier, logical_name: six-octet
     * object identifier, attribute_index: signed 8-bit attribute index }.
     *
     * 2. Delete parameter: Removes an attribute from the monitored parameter list.
     *
     * Parameter: structure { class_id: unsigned 16-bit class identifier, logical_name: six-octet
     * object identifier, attribute_index: signed 8-bit attribute index }.
     *
     * @note The generic action handler inserts, replaces and removes monitored targets.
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

        /*Changed parameter. */
        /**
         * Attribute 2: Identifies the most recently changed object and attribute, together with its
         * recorded value.
         */
        gxChangedParameter changedParameter;

        /* Capture time. */
        /**
         * Attribute 3: Records when the monitored parameter change occurred.
         */
        gxtime captureTime;

        /* Changed Parameter */
        /**
         * Attribute 4: Lists the objects and attributes whose changes are monitored.
         */
        gxArray parameters;
#if DLMS_PARAMETER_MONITOR_VERSION >= 1
        /** COSEM attribute 5, version 1 and later. The object owns the value. With DLMS_IGNORE_MALLOC attach caller storage before decoding. */
        dlmsVARIANT parameterListName;
        /** COSEM attribute 6, version 1 and later. */
        unsigned char hashAlgorithmId;
        /** COSEM attribute 7, version 1 and later. The object owns the value. With DLMS_IGNORE_MALLOC attach caller storage before decoding. */
        dlmsVARIANT parameterValueDigest;
        /** COSEM attribute 8, version 1 and later. The object owns the value. With DLMS_IGNORE_MALLOC attach caller storage before decoding. */
        dlmsVARIANT parameterValues;
#endif
    } gxParameterMonitor;
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

#endif /* GURUX_COSEM_GXPARAMETERMONITOR_H */
