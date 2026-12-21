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

/** @file gxg3plchybridrfmacsetup.h
 * @brief COSEM gxG3PlcHybridRfMacSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXG3PLCHYBRIDRFMACSETUP_H
#define GURUX_COSEM_GXG3PLCHYBRIDRFMACSETUP_H

#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    typedef struct
    {
        gxObject base;
        unsigned char macMaxBeRf;
        unsigned char macMaxCsmaBackoffsRf;
        unsigned char macMaxFrameRetriesRf;
        unsigned char macMinBeRf;
        uint32_t macFrameCounterRf;
        unsigned char macDuplicateDetectionTtlRf;
        gxArray macPosTableRf;
        unsigned char macOperatingModeRf;
        uint16_t macChannelNumberRf;
        unsigned char macDutyCycleUsageRf;
        uint16_t macDutyCyclePeriodRf;
        uint16_t macDutyCycleLimitRf;
        unsigned char macDutyCycleThresholdRf;
        unsigned char macDisablePhyRf;
        unsigned char macFrequencyBandRf;
        unsigned char macTransmitAttenRf;
        unsigned char macAdaptivePowerStepRf;
        unsigned char macAdaptivePowerHighBoundRf;
        unsigned char macAdaptivePowerLowBoundRf;
        uint16_t macPosRecentEntriesRf;
        unsigned char macHoppingEnabledRf;
        uint16_t macBroadcastIntervalDurationRf;
        unsigned char macBroadcastSlotDurationRf;
        unsigned char macUnicastSlotDurationRf;
        bitArray macExtendedBitmapRf;
        uint16_t macBeaconRandomizationWindowLengthRf;
        unsigned char macAdditionalChannelScanTimeRf;
        unsigned char macMaxCcaAttemptsRetriesRf;
        uint16_t macMinInterTxIntervalRf;
        uint16_t macInitialRetryTimeRf;
        uint16_t macMaximumRetryTimeRf;
        unsigned char macMaxClockDriftRf;
        uint16_t macFhUnicastScheduleAddressRf;
        uint16_t macFhUnicastSlotNumberRf;
        unsigned char macFhUnicastOffsetRf;
        unsigned char macMinGuardTimeRf;
        unsigned char macMaxBcastResyncWaitUnitRf;
        unsigned char macExtendedBitmapRfStorage[17];
    } gxG3PlcHybridRfMacSetup;
#endif

#endif /* GURUX_COSEM_GXG3PLCHYBRIDRFMACSETUP_H */
