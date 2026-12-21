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

#ifndef COSEM_SET_H
#define COSEM_SET_H

#ifdef __cplusplus
extern "C"
{
#endif

#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
#include "../include/gxsetignoremalloc.h"
#else
#include "../include/gxsetmalloc.h"
#endif /*DLMS_IGNORE_MALLOC */
#include "gxobjects.h"
#include "dlmssettings.h"
#if (!defined(DLMS_IGNORE_COMPACT_DATA) && DLMS_COMPACT_DATA_VERSION >= 1) || (!defined(DLMS_IGNORE_PUSH_SETUP) && DLMS_PUSH_SETUP_VERSION >= 1)
    /** Parse one capture descriptor suffix and copy non-default options to object storage.
     * @param input Encoded bytes, advanced past the restriction and optional columns.
     * @param storage Object-owned sparse list, attached by the caller in static builds.
     * @param index Zero-based descriptor number.
     * @param wide Nonzero requires UINT32 entry limits. Zero also accepts legacy UINT16 pairs.
     * @param columns Nonzero if the restriction is followed by a column array.
     * @return Zero for valid input, otherwise a DLMS format or storage error. */
    int cosem_readCaptureOptions(gxByteBuffer *input, gxByteBuffer *storage, uint16_t index,
        unsigned char wide, unsigned char columns);
#endif

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /**
     * Apply decoded SN access rows to matching objects without an association fallback.
     * @param objectList Borrowed object list with initialized short names.
     * @param data Borrowed array of short name, attribute list and method list rows.
     * @return Zero on success, otherwise a DLMS validation, lookup or storage error.
     * @note Earlier changes can remain on error. Serialize access to the objects.
     */
    int updateSNAccessRights(objectArray *objectList, variantArray *data);

    /**
     * Apply attribute 3, including rows for the association itself.
     * @param association Borrowed SN association and object list.
     * @param value Borrowed decoded rights or encoded input in static and exact builds.
     * @return Zero on success, otherwise a DLMS decoding, lookup or storage error.
     * @note Serialize updates. Errors may leave partial updates and advance encoded input.
     */
    int cosem_updateSNAccessRights(gxAssociationShortName *association, dlmsVARIANT *value);
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

    /**
     * Dispatch an attribute update to the target COSEM class.
     * @param settings Initialized session used for object-reference lookup and active execution scope.
     * @param e Initialized event with non-NULL target, one-based index and input value.
     * Normal malloc builds use decoded variants; static/exact builds consume AXDR data in value.byteArr.
     * @return Zero on success or a DLMS_ERROR_CODE value; an error can follow partial attribute mutation.
     * @note No application pre/post-write callbacks are invoked by this setter. In WELMEC builds
     * an active domain is checked before mutation. The target and event remain caller-owned;
     * release their variant/object resources through their normal cleanup APIs.
     */
    int cosem_setValue(dlmsSettings *settings, gxValueEventArg *e);

    /** Restore one decoded serializer attribute without invoking server operations.
     * @param settings Session owning the referenced objects.
     * @param e Event with the destination object, attribute index and decoded value.
     * @return Zero on success, otherwise a DLMS error.
     */
    int cosem_setStoredAttribute(dlmsSettings *settings, gxValueEventArg *e);

    /*/////////////////////////////////////////////////////////////////////// */
    /* The season profile is sorted according to start date */
    /* (in increasing order). */
    int cosem_orderSeasonProfile(gxArray *profile);
#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    int cosem_setMeasurementDataMonitoring(gxMeasurementDataMonitoring *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    int cosem_setSensorManager(gxSensorManager *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    int cosem_setIEC6205541Attributes(gxIEC6205541Attributes *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    int cosem_setAttestation(gxAttestation *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    int cosem_setIsoIec14908Identification(gxIsoIec14908Identification *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    int cosem_setIsoIec14908ProtocolSetup(gxIsoIec14908ProtocolSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    int cosem_setIsoIec14908Status(gxIsoIec14908Status *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    int cosem_setIsoIec14908Diagnostic(gxIsoIec14908Diagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    int cosem_setHsplcMacSetup(gxHsplcMacSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    int cosem_setHsplcCpasSetup(gxHsplcCpasSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    int cosem_setHsplcIpSsasSetup(gxHsplcIpSsasSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    int cosem_setHsplcHdlcSsasSetup(gxHsplcHdlcSsasSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    int cosem_setG3PlcHybridRfMacLayerCounters(gxG3PlcHybridRfMacLayerCounters *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    int cosem_setG3PlcHybridRfMacSetup(gxG3PlcHybridRfMacSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    int cosem_setG3PlcHybrid6LoWPANAdaptationLayerSetup(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, unsigned char index, dlmsVARIANT *value);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    int cosem_setWiSunSetup(gxWiSunSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    int cosem_setWiSunDiagnostic(gxWiSunDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    int cosem_setRplDiagnostic(gxRplDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    int cosem_setMplDiagnostic(gxMplDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    int cosem_setZigBeeTunnelSetup(gxZigBeeTunnelSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    int cosem_setSchcLpwanSetup(gxSchcLpwanSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    int cosem_setSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    int cosem_setLoRaWanSetup(gxLoRaWanSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    int cosem_setLoRaWanDiagnostic(gxLoRaWanDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    int cosem_setZigBeeSasStartup(gxZigBeeSasStartup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    int cosem_setZigBeeSasJoin(gxZigBeeSasJoin *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    int cosem_setZigBeeSasApsFragmentation(gxZigBeeSasApsFragmentation *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    int cosem_setWirelessModeQChannel(gxWirelessModeQChannel *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    int cosem_setZigBeeNetworkControl(gxZigBeeNetworkControl *object, unsigned char index, dlmsVARIANT *value);
#endif

#ifndef DLMS_IGNORE_REGISTER_TABLE
    int legacy_setRegisterTable(gxRegisterTable *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_REGISTER_TABLE
    int legacy_readRegisterTable(gxRegisterTable *object, unsigned char index, gxByteBuffer *bb);
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_STATUS_MAPPING
    int legacy_setStatusMapping(gxStatusMapping *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_STATUS_MAPPING
    int legacy_readStatusMapping(gxStatusMapping *object, unsigned char index, gxByteBuffer *bb);
#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_DATA_PROTECTION
    int legacy_setDataProtection(gxDataProtection *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_DATA_PROTECTION */
#ifndef DLMS_IGNORE_DATA_PROTECTION
    int legacy_readDataProtection(gxDataProtection *object, unsigned char index, gxByteBuffer *bb);
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    int cosem_setCommunicationPortProtection(gxCommunicationPortProtection *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifdef __cplusplus
}
#endif

#endif /*COSEM_SET_H */
