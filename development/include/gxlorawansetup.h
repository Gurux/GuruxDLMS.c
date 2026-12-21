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

/** @file gxlorawansetup.h
 * @brief COSEM gxLoRaWanSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXLORAWANSETUP_H
#define GURUX_COSEM_GXLORAWANSETUP_H

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    typedef struct
    {
        gxObject base;
        unsigned char deviceClass;
        unsigned char state;
        signed char maximumTransmitEirpSetting;
        unsigned char adaptiveDataRateMode;
        unsigned char regionalParameters;
        gxLoRaWanDeviceOperation deviceOperation;
        gxLoRaWanModemVersions modemVersions;
        uint32_t deviceAddress;
        unsigned char joinStrategy;
        gxArray multicastParameters;
    } gxLoRaWanSetup;
    void gxnet_initLoRaWanSetup(gxLoRaWanSetup *object);
    void gxnet_clearLoRaWanSetup(gxLoRaWanSetup *object);
#endif

#endif /* GURUX_COSEM_GXLORAWANSETUP_H */
