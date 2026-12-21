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

/** @file gxprimenbofdmplcapplicationsidentification.h
 * @brief COSEM gxPrimeNbOfdmPlcApplicationsIdentification declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPRIMENBOFDMPLCAPPLICATIONSIDENTIFICATION_H
#define GURUX_COSEM_GXPRIMENBOFDMPLCAPPLICATIONSIDENTIFICATION_H

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcApplicationsIdentification
    */
    /**
     * @brief PRIME application identification.
     *
     * Identifies the vendor, product and firmware of a PRIME power line communication implementation.
     *
     * Source: Gurux.Documenter/pages/PRIME.application.identification.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. FirmwareVersion: Contains the firmware version of the PRIME implementation.
     *
     * 3. VendorId: Identifies the vendor of the PRIME implementation.
     *
     * 4. ProductId: Identifies the product within that vendor's product range.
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

        /*Textual description of the firmware version running on the device.*/
        /**
         * Attribute 2: Contains the firmware version of the PRIME implementation.
         */
        gxByteBuffer firmwareVersion;

        /*Unique vendor identifier assigned by PRIME Alliance.*/
        /**
         * Attribute 3: Identifies the vendor of the PRIME implementation.
         */
        uint16_t vendorId;

        /*Vendor assigned unique identifier for specific product.*/
        /**
         * Attribute 4: Identifies the product within that vendor's product range.
         */
        uint16_t productId;
    } gxPrimeNbOfdmPlcApplicationsIdentification;

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */

#endif /* GURUX_COSEM_GXPRIMENBOFDMPLCAPPLICATIONSIDENTIFICATION_H */
