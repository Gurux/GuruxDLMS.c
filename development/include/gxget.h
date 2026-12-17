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

#ifndef COSEM_GET_H
#define COSEM_GET_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxobjects.h"
#include "dlmssettings.h"

    int cosem_getData(
        gxValueEventArg *e);

    int cosem_getRegister(
        gxValueEventArg *e);

#ifndef DLMS_IGNORE_CLOCK
    int cosem_getClock(
        gxValueEventArg *e);

    /*Update Daylight Saving time flag if DST is used. */
    void clock_updateDST(
        gxClock *object,
        gxtime *value);

    /*Convert UTC date time to meter date time. */
    int clock_utcToMeterTime(
        gxClock *object,
        gxtime *value);

#endif /* DLMS_IGNORE_CLOCK */

    int cosem_getActionSchedule(
        gxValueEventArg *e);

    int cosem_getActivityCalendar(
        dlmsSettings *settings,
        gxValueEventArg *e);

    /**
     * Encode an Association LN attribute up to the configured compiled version.
     * @param settings Initialized session for object list and access lookup.
     * @param e Initialized target event and writable value.byteArr; an error
     * may leave partial output. Caller synchronizes access; does not block.
     * @return Zero, an encoding error, or INVALID_PARAMETER for unavailable
     * versions/attributes. See DLMS_ASSOCIATION_LOGICAL_NAME_VERSION.
     */
    int cosem_getAssociationLogicalName(
        dlmsSettings *settings,
        gxValueEventArg *e);

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    int cosem_getAssociationShortName(
        dlmsSettings *settings,
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

    int cosem_getAutoAnswer(
        gxValueEventArg *e);

    int cosem_getAutoConnect(
        gxValueEventArg *e);

    int cosem_getDemandRegister(
        gxValueEventArg *e);

    int cosem_getMacAddressSetup(
        gxValueEventArg *e);

    int cosem_getExtendedRegister(
        gxValueEventArg *e);

    int cosem_getGprsSetup(
        gxValueEventArg *e);

    int cosem_getSecuritySetup(
        gxValueEventArg *e);

    int cosem_getIecHdlcSetup(
        gxValueEventArg *e);

    int cosem_getIecLocalPortSetup(
        gxValueEventArg *e);

    int cosem_getIP4Setup(
        gxValueEventArg *e);

    int cosem_getProfileGeneric(
        dlmsSettings *settings,
        gxValueEventArg *e);

    int cosem_getMbusSlavePortSetup(
        gxValueEventArg *e);

    int cosem_getDisconnectControl(
        gxValueEventArg *e);

    int cosem_getLimiter(
        gxValueEventArg *e);

    int cosem_getmMbusClient(
        gxValueEventArg *e);

    int cosem_getModemConfiguration(
        dlmsSettings *settings,
        gxValueEventArg *e);

    int cosem_getPppSetup(
        gxValueEventArg *e);

    int cosem_getRegisterActivation(
        dlmsSettings *settings,
        gxValueEventArg *e);

    int cosem_getRegisterMonitor(
        gxValueEventArg *e);

    int cosem_getSapAssignment(
        gxValueEventArg *e);

    int cosem_getSchedule(
        gxValueEventArg *e);

    int cosem_getScriptTable(
        gxValueEventArg *e);

    int cosem_getSpecialDaysTable(
        gxValueEventArg *e);

    int cosem_getTcpUdpSetup(
        gxValueEventArg *e);

    int cosem_getMbusMasterPortSetup(
        gxValueEventArg *e);

    int cosem_getMessageHandler(
        gxValueEventArg *e);

    /**
     * Encode a Push Setup attribute using the object's version.
     * @param e Initialized event with Push target, attribute index and writable
     * value.byteArr. The buffer may contain partial AXDR data on failure.
     * @return Zero, a buffer error, or INVALID_PARAMETER for an unavailable
     * attribute/version (greater than DLMS_PUSH_SETUP_VERSION).
     * Capture descriptors contain 4/5/6 fields in versions 0/1/2. Restrictions
     * are None and version-2 columns are empty; gxTarget retains its layout.
     * @note Nonblocking; caller synchronizes object and buffer access.
     */
    int cosem_getPushSetup(
        gxValueEventArg *e);

    /**
     * Encode an attribute selected by its COSEM class and one-based index.
     * @param settings Initialized session used by class-specific readers and object lookup.
     * @param e Initialized event with a non-NULL target. value.byteArr receives encoded output and
     * byteArray is set; static users must supply an initialized output buffer with sufficient capacity.
     * @return Zero on success or an object/encoding/capacity error; output can contain a partial encoding.
     * @note No application pre/post-read callbacks are invoked here. Heap-created event output is
     * released with normal event/variant cleanup; attached storage remains caller-owned.
     */
    int cosem_getValue(
        dlmsSettings *settings,
        gxValueEventArg *e);

    /** Encode a serializer-backed attribute into an initialized event byte buffer.
     * @param e Event with a valid target, attribute index and caller-owned output.
     * @return Zero on success, or a DLMS error for unsupported objects or invalid data.
     */
    int cosem_getStoredAttribute(gxValueEventArg *e);

#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
    int cosem_getG3PlcMacSetupNeighbourTables(
        gxArray *tables,
        uint16_t address,
        uint16_t count,
        gxValueEventArg *e);

    int cosem_getG3PlcMacSetupPosTables(
        gxArray *tables,
        uint16_t address,
        uint16_t count,
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#ifndef DLMS_IGNORE_MALLOC
    int cosem_getRow(
        gxArray *table,
        int index,
        gxArray *captureObjects,
        gxArray *columns,
        gxByteBuffer *data);
#endif /*DLMS_IGNORE_MALLOC */

    int cosem_getTariffPlan(
        gxValueEventArg *e);

#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
    int cosem_getGsmDiagnostic(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
    int cosem_getParameterMonitor(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

#ifndef DLMS_IGNORE_COMPACT_DATA
    /*Convert compact data buffer to array of values. */
    int compactData_getValues(
        dlmsSettings *settings,
        gxByteBuffer *templateDescription,
        gxByteBuffer *buffer,
        variantArray *values);
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    int cosem_getLlcSscsSetup(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    int cosem_getPrimeNbOfdmPlcPhysicalLayerCounters(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
    int cosem_getPrimeNbOfdmPlcMacSetup(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    int cosem_getPrimeNbOfdmPlcMacFunctionalParameters(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    int cosem_getPrimeNbOfdmPlcMacCounters(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    int cosem_getPrimeNbOfdmPlcMacNetworkAdministrationData(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    int cosem_getPrimeNbOfdmPlcApplicationsIdentification(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
    int cosem_getArbitrator(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    int cosem_getIec8802LlcType1Setup(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    int cosem_getIec8802LlcType2Setup(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    int cosem_getIec8802LlcType3Setup(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    int cosem_getSFSKActiveInitiator(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    int cosem_getFSKMacCounters(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    int cosem_getSFSKMacSynchronizationTimeouts(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    int cosem_getSFSKPhyMacSetUp(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
    int cosem_getSFSKReportingSystemList(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */
#ifndef DLMS_IGNORE_LTE_MONITORING
    int cosem_getLteMonitoring(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_LTE_MONITORING */
#ifndef DLMS_IGNORE_NTP_SETUP
    int cosem_getNtpSetup(
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_NTP_SETUP */

#ifndef DLMS_IGNORE_COAP_SETUP
    int cosem_getCoAPSetup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    int cosem_getCoAPDiagnostic(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_SMTP_SETUP
    int cosem_getSmtpSetup(gxValueEventArg *e);
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    int cosem_getMeasurementDataMonitoring(gxValueEventArg *e);
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    int cosem_getSensorManager(gxValueEventArg *e);
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    int cosem_getIEC6205541Attributes(gxValueEventArg *e);
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    int cosem_getAttestation(gxValueEventArg *e);
#endif /*DLMS_IGNORE_ATTESTATION */
#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    int cosem_getMeasurementSampleSize(DLMS_DATA_TYPE type);
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    int cosem_getIsoIec14908Identification(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    int cosem_getIsoIec14908ProtocolSetup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    int cosem_getIsoIec14908Status(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    int cosem_getIsoIec14908Diagnostic(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    int cosem_getHsplcMacSetup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    int cosem_getHsplcCpasSetup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    int cosem_getHsplcIpSsasSetup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    int cosem_getHsplcHdlcSsasSetup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    int cosem_getG3PlcHybridRfMacLayerCounters(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    int plc_encodeG3PlcHybridRfMacSetup8(gxG3PlcHybridRfMacSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    int cosem_getG3PlcHybridRfMacSetup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    int plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup2(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    int plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup3(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    int plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup6(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    int cosem_getG3PlcHybrid6LoWPANAdaptationLayerSetup(gxValueEventArg *e);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    int gxnet_getWiSunSetup(gxWiSunSetup *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setWiSunSetup(gxWiSunSetup *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    int gxnet_getWiSunDiagnostic(gxWiSunDiagnostic *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setWiSunDiagnostic(gxWiSunDiagnostic *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    int gxnet_getRplDiagnostic(gxRplDiagnostic *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setRplDiagnostic(gxRplDiagnostic *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    int gxnet_getMplDiagnostic(gxMplDiagnostic *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setMplDiagnostic(gxMplDiagnostic *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    int gxnet_getZigBeeTunnelSetup(gxZigBeeTunnelSetup *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setZigBeeTunnelSetup(gxZigBeeTunnelSetup *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    int gxnet_getSchcLpwanSetup(gxSchcLpwanSetup *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setSchcLpwanSetup(gxSchcLpwanSetup *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    int gxnet_getSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    int gxnet_getLoRaWanSetup(gxLoRaWanSetup *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setLoRaWanSetup(gxLoRaWanSetup *object, unsigned char index, gxByteBuffer *b);
#endif
#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    int gxnet_getLoRaWanDiagnostic(gxLoRaWanDiagnostic *object, unsigned char index, gxByteBuffer *b);
    /* Decode one complete AXDR attribute, retaining all CHOICE tags and compact descriptors. */
    int gxnet_setLoRaWanDiagnostic(gxLoRaWanDiagnostic *object, unsigned char index, gxByteBuffer *b);
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    int cosem_getZigBeeSasStartup(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    int cosem_getZigBeeSasJoin(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    int cosem_getZigBeeSasApsFragmentation(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    int cosem_getWirelessModeQChannel(gxValueEventArg *e);
#endif

#ifndef DLMS_IGNORE_REGISTER_TABLE
    int cosem_getRegisterTable(gxValueEventArg *e);
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_STATUS_MAPPING
    int cosem_getStatusMapping(gxValueEventArg *e);
#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_DATA_PROTECTION
    int cosem_getDataProtection(gxValueEventArg *e);
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    int cosem_getCommunicationPortProtection(gxValueEventArg *e);
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifdef __cplusplus
}
#endif

#endif /*COSEM_GET_H */
