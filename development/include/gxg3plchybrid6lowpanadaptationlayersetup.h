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

/** @file gxg3plchybrid6lowpanadaptationlayersetup.h
 * @brief COSEM gxG3PlcHybrid6LoWPANAdaptationLayerSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXG3PLCHYBRID6LOWPANADAPTATIONLAYERSETUP_H
#define GURUX_COSEM_GXG3PLCHYBRID6LOWPANADAPTATIONLAYERSETUP_H

#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    typedef struct
    {
        gxObject base;
        gxArray adpRoutingTable;
        gxArray adpBlacklistTable;
        unsigned char adpLowLqiValueRf;
        unsigned char adpHighLqiValueRf;
        gxArray adpRoutingConfigurationRf;
        unsigned char adpUseBackupMedia;
        unsigned char adpWeakLqiValueRf;
        unsigned char adpTrickleLqiThresholdLowRf;
        uint16_t adpDelayLowLqiRf;
        uint16_t adpDelayHighLqiRf;
        unsigned char adpRreqJitterLowLqiRf;
        unsigned char adpRreqJitterHighLqiRf;
        uint16_t adpClusterTrickleIRf;
        unsigned char adpClusterTrickleKRf;
        unsigned char adpClusterMinLqiRf;
        unsigned char adpLastGasp;
        unsigned char adpProbingInterval;
        unsigned char adpTrickleLqiThresholdHighRf;
    } gxG3PlcHybrid6LoWPANAdaptationLayerSetup;
#endif

#endif /* GURUX_COSEM_GXG3PLCHYBRID6LOWPANADAPTATIONLAYERSETUP_H */
