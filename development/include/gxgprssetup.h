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

/** @file gxgprssetup.h
 * @brief COSEM gxGPRSSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXGPRSSETUP_H
#define GURUX_COSEM_GXGPRSSETUP_H

#ifndef DLMS_IGNORE_GPRS_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGPRSSetup
    */
    typedef struct
    {
        unsigned char precedence;
        unsigned char delay;
        unsigned char reliability;
        unsigned char peakThroughput;
        unsigned char meanThroughput;
    } gxQualityOfService;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGPRSSetup
    */
    /**
     * @brief GPRS modem setup.
     *
     * This object holds the settings a cellular modem needs to obtain a GPRS packet data connection.
     * It includes the mobile network access point and requested service characteristics.
     *
     * Source: Gurux.Documenter/pages/GPRS.modem.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. APN: Sets the access point name used to reach the mobile packet data network.
     *
     * 3. PIN code: Holds the SIM personal identification number needed by the modem.
     *
     * 4. Default and requested quality of service: Holds separate default and requested service
     * parameters. Each set describes precedence, delay, reliability and throughput.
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
         * Attribute 2: Sets the access point name used to reach the mobile packet data network.
         */
        gxByteBuffer apn;
        /**
         * Attribute 3: Holds the SIM personal identification number needed by the modem.
         */
        uint16_t pinCode;
        gxQualityOfService defaultQualityOfService;
        gxQualityOfService requestedQualityOfService;
    } gxGPRSSetup;
#endif /*DLMS_IGNORE_GPRS_SETUP */

#endif /* GURUX_COSEM_GXGPRSSETUP_H */
