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

#ifndef COSEM_SET_IGNORE_MALLOC_H
#define COSEM_SET_IGNORE_MALLOC_H

#include "gxignore.h"
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxobjects.h"
#include "dlmssettings.h"

#ifndef DLMS_IGNORE_DATA
    int cosem_setData(gxValueEventArg *e);
#endif /*DLMS_IGNORE_DATA */

#ifndef DLMS_IGNORE_REGISTER
    int cosem_setRegister(gxRegister *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_REGISTER */

#ifndef DLMS_IGNORE_CLOCK
    int cosem_setClock(dlmsSettings *settings, gxClock *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_CLOCK */

#ifndef DLMS_IGNORE_ACTION_SCHEDULE
    int cosem_setActionSchedule(dlmsSettings *settings, gxActionSchedule *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ACTION_SCHEDULE */

#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
    int cosem_setActivityCalendar(dlmsSettings *settings, gxActivityCalendar *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    /* Without malloc, objects must be registered in settings->objects and have
     * attached gxAccess buffers. The destination object array must have capacity
     * for the received list; unknown objects return UNAVAILABLE_OBJECT. */
    int cosem_parseLNObjects(dlmsSettings *settings, gxByteBuffer *data, objectArray *objects);
    /**
     * Update an Association LN attribute from AXDR bytes in value.byteArr.
     * @param settings Initialized session for reference and access-right lookup.
     * @param object Initialized object, at most the configured Association version.
     * @param index One-based attribute index valid for the object's version.
     * @param value Caller-owned input; static/exact decoding advances its buffer.
     * @return Zero or a DLMS error; unavailable versions/attributes return
     * INVALID_PARAMETER. Other failures may follow partial mutation.
     * @note Nonblocking; caller synchronizes access and retains input ownership.
     */
    int cosem_setAssociationLogicalName(dlmsSettings *settings, gxAssociationLogicalName *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    int cosem_parseSNObjects(dlmsSettings *settings, gxByteBuffer *data, objectArray *objects);
    /**
     * Set a short-name association attribute synchronously without transport I/O.
     * @param settings Initialized DLMS context.
     * @param object Borrowed association. Access buffers are owned by their target
     *               objects or supplied by the caller in no-malloc builds.
     * @param index 2 for the object list, 3 for access rights, 4 for security setup.
     * @param value Borrowed attribute input. For index 3, each row contains the
     *              short name, attribute rights and method rights. Null data
     *              revokes attribute rights. An empty array preserves rights.
     * @note Index 2 remains a no-op. Index 3 also accepts encoded bytes in
     *       byteArr. Index 4 expects an encoded logical name. Decoding advances
     *       the buffer position. Reset it before retrying. In no-malloc builds
     *       attach gxAccess buffers sized for the attribute and method counts.
     * @return Zero on success or a DLMS input, lookup or storage error.
     * @note Serialize updates. On failure, earlier changes may remain.
     */
    int cosem_setAssociationShortName(dlmsSettings *settings, gxAssociationShortName *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#ifndef DLMS_IGNORE_AUTO_ANSWER
    int cosem_setAutoAnswer(gxAutoAnswer *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_AUTO_ANSWER */

#ifndef DLMS_IGNORE_AUTO_CONNECT
    int cosem_setAutoConnect(gxAutoConnect *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_AUTO_CONNECT */

#ifndef DLMS_IGNORE_DEMAND_REGISTER
    int cosem_setDemandRegister(gxDemandRegister *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_DEMAND_REGISTER */

#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP
    int cosem_setMacAddressSetup(gxMacAddressSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */

#ifndef DLMS_IGNORE_EXTENDED_REGISTER
    int cosem_setExtendedRegister(gxExtendedRegister *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */

#ifndef DLMS_IGNORE_GPRS_SETUP
    int cosem_setGprsSetup(gxGPRSSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_GPRS_SETUP */

#ifndef DLMS_IGNORE_SECURITY_SETUP
    int cosem_setSecuritySetup(dlmsSettings *settings, gxSecuritySetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SECURITY_SETUP */

#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    int cosem_setIecHdlcSetup(gxIecHdlcSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */

#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
    int cosem_setIecLocalPortSetup(gxLocalPortSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */

#ifndef DLMS_IGNORE_IP4_SETUP
    int cosem_setIP4Setup(dlmsSettings *settings, gxIp4Setup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IP4_SETUP */

#ifndef DLMS_IGNORE_PROFILE_GENERIC
    int cosem_setProfileGeneric(dlmsSettings *settings, gxProfileGeneric *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

#ifndef DLMS_IGNORE_UTILITY_TABLES
    int cosem_setUtilityTables(gxUtilityTables *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_UTILITY_TABLES */

#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
    int cosem_setMbusSlavePortSetup(gxMbusSlavePortSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */

#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    int cosem_setDisconnectControl(gxDisconnectControl *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */

#ifndef DLMS_IGNORE_LIMITER
    int cosem_setLimiter(dlmsSettings *settings, gxLimiter *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_LIMITER */

#ifndef DLMS_IGNORE_MBUS_CLIENT
    int cosem_setmMbusClient(dlmsSettings *settings, gxMBusClient *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MBUS_CLIENT */

#ifndef DLMS_IGNORE_MODEM_CONFIGURATION
    int cosem_setModemConfiguration(gxModemConfiguration *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */

#ifndef DLMS_IGNORE_PPP_SETUP
    int cosem_setPppSetup(dlmsSettings *settings, gxPppSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PPP_SETUP */

#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
    int cosem_setRegisterActivation(dlmsSettings *settings, gxValueEventArg *e);
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */

#ifndef DLMS_IGNORE_REGISTER_MONITOR
    int cosem_setRegisterMonitor(dlmsSettings *settings, gxRegisterMonitor *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_REGISTER_MONITOR */

#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
    int cosem_setSapAssignment(gxSapAssignment *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */

#ifndef DLMS_IGNORE_SCHEDULE
    int cosem_setSchedule(dlmsSettings *settings, gxSchedule *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SCHEDULE */

#ifndef DLMS_IGNORE_SCRIPT_TABLE
    int cosem_setScriptTable(dlmsSettings *settings, gxScriptTable *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SCRIPT_TABLE */

#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
    int cosem_setSpecialDaysTable(gxSpecialDaysTable *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */

#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    int cosem_setTcpUdpSetup(dlmsSettings *settings, gxTcpUdpSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_TCP_UDP_SETUP */
#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
    int cosem_setMbusDiagnostic(gxMbusDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */
#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
    int cosem_setMbusPortSetup(gxMBusPortSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */
#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
    int cosem_setMbusMasterPortSetup(gxMBusMasterPortSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */

#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
    int cosem_setG3PlcMacLayerCounters(gxG3PlcMacLayerCounters *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS     */
#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
    int cosem_setG3PlcMacSetup(gxG3PlcMacSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP         */
#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN
    int cosem_setG3Plc6LoWPAN(gxG3Plc6LoWPAN *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */
#ifndef DLMS_IGNORE_FUNCTION_CONTROL
    int cosem_setFunctionControl(
        dlmsSettings *settings,
        gxFunctionControl *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */
#ifndef DLMS_IGNORE_ARRAY_MANAGER
    int cosem_setArrayManager(dlmsSettings *settings, gxArrayManager *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ARRAY_MANAGER */
#ifndef DLMS_IGNORE_PUSH_SETUP
    /**
     * Update a Push attribute from AXDR bytes in value.byteArr.
     * @param settings Initialized session; capture targets use its object list.
     * @param object Initialized Push Setup, at most DLMS_PUSH_SETUP_VERSION.
     * @param index One-based attribute index supported by the object's version.
     * @param value Caller-owned input; static/exact decoding advances its buffer.
     * @return Zero or a DLMS error. Unsupported capture restrictions/columns are
     * rejected; only None restrictions and empty columns can be stored.
     * Malformed input, allocation or capacity failures may leave a partial list;
     * retry with a complete list or clear the object using obj_clear.
     * @note Nonblocking; caller synchronizes access. No input ownership transfer.
     */
    int cosem_setPushSetup(dlmsSettings *settings, gxPushSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PUSH_SETUP */

#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
    int cosem_setGsmDiagnostic(gxGsmDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */

#ifndef DLMS_IGNORE_COMPACT_DATA
    int compactData_updateTemplateDescription(
        dlmsSettings *settings,
        gxCompactData *object);
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
    int cosem_setIecTwistedPairSetup(gxIecTwistedPairSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */

#ifndef DLMS_IGNORE_IP6_SETUP
    int cosem_setIP6Setup(dlmsSettings *settings, gxIp6Setup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IP6_SETUP */

#ifndef DLMS_IGNORE_IMAGE_TRANSFER
    int cosem_setImageTransfer(gxImageTransfer *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */
#ifndef DLMS_IGNORE_REGISTER_TABLE
    int cosem_setRegistertable(gxRegisterTable *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ACCOUNT
    int cosem_setAccount(gxAccount *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ACCOUNT */
#ifndef DLMS_IGNORE_CREDIT
    int cosem_setCredit(gxCredit *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_CHARGE
    int cosem_setCharge(dlmsSettings *settings, gxCharge *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
    int cosem_setTokenGateway(gxTokenGateway *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */

#ifndef DLMS_IGNORE_COMPACT_DATA
    int cosem_setCompactData(
        dlmsSettings *settings,
        gxCompactData *object,
        unsigned char index,
        dlmsVARIANT *value);

    int compactData_update(
        dlmsSettings *settings,
        gxCompactData *object,
        unsigned char isTemplate);
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
    int cosem_setParameterMonitor(
        dlmsSettings *settings,
        gxParameterMonitor *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    int cosem_setLlcSscsSetup(
        dlmsSettings *settings,
        gxLlcSscsSetup *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    int cosem_setPrimeNbOfdmPlcPhysicalLayerCounters(
        dlmsSettings *settings,
        gxPrimeNbOfdmPlcPhysicalLayerCounters *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
    int cosem_setPrimeNbOfdmPlcMacSetup(
        dlmsSettings *settings,
        gxPrimeNbOfdmPlcMacSetup *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    int cosem_setPrimeNbOfdmPlcMacFunctionalParameters(
        dlmsSettings *settings,
        gxPrimeNbOfdmPlcMacFunctionalParameters *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    int cosem_setPrimeNbOfdmPlcMacCounters(
        dlmsSettings *settings,
        gxPrimeNbOfdmPlcMacCounters *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    int cosem_setPrimeNbOfdmPlcMacNetworkAdministrationData(
        dlmsSettings *settings,
        gxPrimeNbOfdmPlcMacNetworkAdministrationData *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    int cosem_setPrimeNbOfdmPlcApplicationsIdentification(
        dlmsSettings *settings,
        gxPrimeNbOfdmPlcApplicationsIdentification *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
    int cosem_setArbitrator(
        dlmsSettings *settings,
        gxArbitrator *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ARBITRATOR */

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    int cosem_setIec8802LlcType1Setup(
        dlmsSettings *settings,
        gxIec8802LlcType1Setup *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    int cosem_setIec8802LlcType2Setup(
        dlmsSettings *settings,
        gxIec8802LlcType2Setup *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    int cosem_setIec8802LlcType3Setup(
        dlmsSettings *settings,
        gxIec8802LlcType3Setup *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */

#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    int cosem_setSFSKActiveInitiator(
        dlmsSettings *settings,
        gxSFSKActiveInitiator *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */

#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    int cosem_setFSKMacCounters(
        dlmsSettings *settings,
        gxFSKMacCounters *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    int cosem_setSFSKMacSynchronizationTimeouts(
        dlmsSettings *settings,
        gxSFSKMacSynchronizationTimeouts *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */

#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    int cosem_setSFSKPhyMacSetUp(
        dlmsSettings *settings,
        gxSFSKPhyMacSetUp *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */

#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
    int cosem_setSFSKReportingSystemList(
        dlmsSettings *settings,
        gxSFSKReportingSystemList *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */

#ifndef DLMS_IGNORE_LTE_MONITORING
    int cosem_setLteMonitoring(
        dlmsSettings *settings,
        gxLteMonitoring *object,
        unsigned char index,
        dlmsVARIANT *value);
#endif /*DLMS_IGNORE_LTE_MONITORING */

#ifndef DLMS_IGNORE_NTP_SETUP
    int cosem_setNtpSetup(gxNtpSetup *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_NTP_SETUP */

#ifdef DLMS_ITALIAN_STANDARD
    int cosem_setTariffPlan(gxTariffPlan *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_ITALIAN_STANDARD */
#ifndef DLMS_IGNORE_COAP_SETUP
    int cosem_setCoAPSetup(gxCoAPSetup *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    int cosem_setCoAPDiagnostic(gxCoAPDiagnostic *object, unsigned char index, dlmsVARIANT *value);
#endif
#ifndef DLMS_IGNORE_SMTP_SETUP
    int cosem_setSmtpSetup(gxSmtpSetup *object, unsigned char index, dlmsVARIANT *value);
#endif

#ifdef __cplusplus
}
#endif

#endif /*defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) */
#endif /*COSEM_SET_IGNORE_MALLOC_H */
