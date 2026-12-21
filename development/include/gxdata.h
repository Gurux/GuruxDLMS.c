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

/** @file gxdata.h
 * @brief COSEM gxData declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXDATA_H
#define GURUX_COSEM_GXDATA_H

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSData */
#ifndef DLMS_IGNORE_DATA
    /**
     * @brief Data.
     *
     * A Data object holds a value whose meaning is identified by its logical name. The value may be a
     * simple item or a structured collection.
     *
     * Source: Gurux.Documenter/pages/Data.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Value: Contains the stored data. Its type and meaning depend on the particular object
     * instance.
     *
     * For a Unix-time instance, the value is the number of seconds since 1 January 1970 at 00:00 UTC.
     * The Unix-time editor shows that instant in the local time zone; other Data instances can hold
     * entirely different kinds of values.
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
         * Attribute 2: Contains the stored data. Its type and meaning depend on the particular object
         * instance.
         *
         * For a Unix-time instance, the value is the number of seconds since 1 January 1970 at 00:00 UTC.
         * The Unix-time editor shows that instant in the local time zone; other Data instances can hold
         * entirely different kinds of values.
         */
        dlmsVARIANT value;
    } gxData;
#endif /*DLMS_IGNORE_DATA */

#endif /* GURUX_COSEM_GXDATA_H */
