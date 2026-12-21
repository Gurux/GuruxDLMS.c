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

/** @file gxdataprotection.h
 * @brief COSEM gxDataProtection declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXDATAPROTECTION_H
#define GURUX_COSEM_GXDATAPROTECTION_H

#ifndef DLMS_IGNORE_DATA_PROTECTION
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDataProtection
    */
    /** Attribute 3 object descriptor, including optional selective restriction. */
    typedef struct
    {
        uint16_t type;
        unsigned char logicalName[6];
        signed char attributeIndex;
        uint16_t dataIndex;
        struct
        {
            unsigned char type; /* 0: none, 1: date range, 2: entry range. */
            gxByteBuffer fromDate, toDate;
            uint32_t fromEntry, toEntry;
        } restriction;
    } gxDataProtectionObject;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDataProtection
    */
    /**
     * @brief Data protection.
     *
     * Data protection applies security to a selected group of object attributes. It allows those
     * values to be exchanged as a protected payload.
     *
     * Source: Gurux.Documenter/pages/Data.protection.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Buffer: Contains the protected payload. Reading captures and protects the configured
     * attributes; writing verifies the payload before applying its values.
     *
     * 3. Object list: Lists the objects, attributes and optional selections included in the protected
     * exchange.
     *
     * 4. Get parameters: Defines the security and key parameters used to protect data returned by a
     * read.
     *
     * 5. Set parameters: Defines the security and key parameters used to verify and process written
     * data.
     *
     * 6. Required protection: Specifies the protection required for protected reads, writes and method
     * requests.
     *
     * @par COSEM actions
     * 1. Get protected attributes: Requests protected values of the configured attributes.
     *
     * Parameter: Protection request data as defined by the configured protection parameters; this
     * library has no generic invoke handler for this class.
     *
     * 2. Set protected attributes: Writes protected attribute values.
     *
     * Parameter: Protected write data as defined by the configured protection parameters; this library
     * has no generic invoke handler for this class.
     *
     * 3. Invoke protected method: Requests a protected method invocation.
     *
     * Parameter: Protected method request as defined by the configured protection parameters; this
     * library has no generic invoke handler for this class.
     *
     * @note This class has no case in the generic cosem_invoke dispatcher.
     * The server application must provide the action processing.
     */
    typedef struct
    {
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Contains the protected payload. Reading captures and protects the configured
         * attributes; writing verifies the payload before applying its values.
         */
        gxByteBuffer protection_buffer;
        gxArray protectionObjectList; /* gxDataProtectionObject entries. */
        /**
         * Attribute 4: Defines the security and key parameters used to protect data returned by a read.
         */
        gxArray protectionParametersGet; /*gxProtectionParameter. */
        /**
         * Attribute 5: Defines the security and key parameters used to verify and process written data.
         */
        gxArray protectionParametersSet; /*gxProtectionParameter. */
        /**
         * Attribute 6: Specifies the protection required for protected reads, writes and method requests.
         */
        DLMS_REQUIRED_PROTECTION requiredProtection;
    } gxDataProtection;
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#endif /* GURUX_COSEM_GXDATAPROTECTION_H */
