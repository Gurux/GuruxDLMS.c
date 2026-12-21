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

/** @file gxsfskreportingsystemlist.h
 * @brief COSEM gxSFSKReportingSystemList declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSFSKREPORTINGSYSTEMLIST_H
#define GURUX_COSEM_GXSFSKREPORTINGSYSTEMLIST_H

#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        /*Reporting system list */
        unsigned char name[MAX_REPORTING_SYSTEM_ITEM_LENGTH];
        uint16_t size;
    } gxReportingSystemItem;
#endif /*DLMS_IGNORE_MALLOC */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKReportingSystemList */
    /**
     * @brief S-FSK reporting system list.
     *
     * Lists S-FSK systems that have reported their presence and are still waiting to be registered.
     *
     * Source: Gurux.Documenter/pages/S-FSK.reporting.system.list.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. ReportingSystemList: Contains the system titles of devices that have sent discovery reports
     * but have not yet been registered. New reports appear first, and registration removes the
     * corresponding device from the list.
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
        * Contains the system titles of the server systems which have made a
        * DiscoverReport request and which have not already been registered.
        */
        /**
         * Attribute 2: Contains the system titles of devices that have sent discovery reports but have not
         * yet been registered. New reports appear first, and registration removes the corresponding device
         * from the list.
         */
        gxArray reportingSystemList;
    } gxSFSKReportingSystemList;
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */

#endif /* GURUX_COSEM_GXSFSKREPORTINGSYSTEMLIST_H */
