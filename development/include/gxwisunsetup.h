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

/** @file gxwisunsetup.h
 * @brief COSEM gxWiSunSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXWISUNSETUP_H
#define GURUX_COSEM_GXWISUNSETUP_H

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef struct
    {
        gxObject base;
        gxByteBuffer networkName;
        unsigned char routingMethod;
        uint16_t panId;
        unsigned char discoveryMinimumInterval;
        unsigned char discoveryMaximumInterval;
        unsigned char dataMessageMinimumInterval;
        unsigned char dataMessageMaximumInterval;
        unsigned char defaultDioIntervalMinimum;
        unsigned char defaultDioIntervalDoublings;
        gxWiSunChannelPlan channelPlan;
        unsigned char channelFunction;
        gxWiSunExcludedChannels excludedChannels;
        unsigned char joinState;
        gxWiSunChannelExclusions regulatoryChannelExclusions;
    } gxWiSunSetup;
    void gxnet_initWiSunSetup(gxWiSunSetup *object);
    void gxnet_clearWiSunSetup(gxWiSunSetup *object);
#endif

#endif /* GURUX_COSEM_GXWISUNSETUP_H */
