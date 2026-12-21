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

/** @file gxsapassignment.h
 * @brief COSEM gxSapAssignment declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSAPASSIGNMENT_H
#define GURUX_COSEM_GXSAPASSIGNMENT_H

#ifndef DLMS_IGNORE_SAP_ASSIGNMENT

    typedef struct
    {
        unsigned char value[MAX_SAP_ITEM_NAME_LENGTH];
        uint16_t size;
    } gxSapItemName;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSapAssignment
    */
    typedef struct
    {
        uint16_t id;
#ifdef DLMS_IGNORE_MALLOC
        gxSapItemName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
    } gxSapItem;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSapAssignment
    */
    /**
     * @brief SAP assignment.
     *
     * SAP assignment maps server service access points to logical device names. This helps a client
     * identify the logical devices available through a physical device.
     *
     * Source: Gurux.Documenter/pages/SAP.assignment.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Sap assignment list: Lists each assigned service access point identifier and its logical
     * device name.
     *
     * @par COSEM actions
     * 1. Connect logical device: Connects a logical device to a SAP.
     *
     * Parameter: structure { sap: unsigned 16-bit service access point, logical_device_name:
     * octet-string }; a zero SAP removes the assignment for that device name.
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
         * Attribute 2: Lists each assigned service access point identifier and its logical device name.
         */
        gxArray sapAssignmentList; /*List of gxSapItems. */
    } gxSapAssignment;

#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */

#endif /* GURUX_COSEM_GXSAPASSIGNMENT_H */
