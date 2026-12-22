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

#include "../include/gxignore.h"
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif

#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <string.h>
#include "../include/enums.h"
#include "../include/datainfo.h"
#include "../include/dlms.h"
#include "../include/cosem.h"
#include "../include/helpers.h"
#include "../include/lnparameters.h"
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
#include "../include/snparameters.h"
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

/* cosem_getObjectSize returns zero if object is not supported. */
uint16_t cosem_getObjectSize(DLMS_OBJECT_TYPE type)
{
    int size = 0;
#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    if (type == DLMS_OBJECT_TYPE_IEC_61334_4_32_LLC_SETUP)
    {
        return sizeof(gxIec61334432LlcSetup);
    }
#endif
    switch (type)
    {
#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
        size = sizeof(gxCommunicationPortProtection);
        break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    case DLMS_OBJECT_TYPE_WIRELESS_MODE_Q_CHANNEL:
        return sizeof(gxWirelessModeQChannel);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
        size = sizeof(gxWiSunSetup);
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
        size = sizeof(gxWiSunDiagnostic);
        break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
        size = sizeof(gxRplDiagnostic);
        break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
        size = sizeof(gxMplDiagnostic);
        break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
        size = sizeof(gxZigBeeTunnelSetup);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
        size = sizeof(gxSchcLpwanSetup);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
        size = sizeof(gxSchcLpwanDiagnostic);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
        size = sizeof(gxLoRaWanSetup);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
        size = sizeof(gxLoRaWanDiagnostic);
        break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_IDENTIFICATION:
        return sizeof(gxIsoIec14908Identification);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_PROTOCOL_SETUP:
        return sizeof(gxIsoIec14908ProtocolSetup);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS:
        return sizeof(gxIsoIec14908Status);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC:
        return sizeof(gxIsoIec14908Diagnostic);
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_MAC_SETUP:
        return sizeof(gxHsplcMacSetup);
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_CPAS_SETUP:
        return sizeof(gxHsplcCpasSetup);
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_IP_SSAS_SETUP:
        return sizeof(gxHsplcIpSsasSetup);
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_HDLC_SSAS_SETUP:
        return sizeof(gxHsplcHdlcSsasSetup);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS:
        return sizeof(gxG3PlcHybridRfMacLayerCounters);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP:
        return sizeof(gxG3PlcHybridRfMacSetup);
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP:
        return sizeof(gxG3PlcHybrid6LoWPANAdaptationLayerSetup);
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
        size = sizeof(gxMeasurementDataMonitoring);
        break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
        size = sizeof(gxSensorManager);
        break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    case DLMS_OBJECT_TYPE_IEC_62055_41_ATTRIBUTES:
        size = sizeof(gxIEC6205541Attributes);
        break;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    case DLMS_OBJECT_TYPE_ATTESTATION:
        size = sizeof(gxAttestation);
        break;
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_COAP_SETUP
    case DLMS_OBJECT_TYPE_COAP_SETUP:
        size = sizeof(gxCoAPSetup);
        break;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
        size = sizeof(gxCoAPDiagnostic);
        break;
#endif

#ifndef DLMS_IGNORE_DATA
    case DLMS_OBJECT_TYPE_DATA:
        size = sizeof(gxData);
        break;
#endif /* DLMS_IGNORE_DATA */
#ifndef DLMS_IGNORE_REGISTER
    case DLMS_OBJECT_TYPE_REGISTER:
        size = sizeof(gxRegister);
        break;
#endif /* DLMS_IGNORE_REGISTER */
#ifndef DLMS_IGNORE_CLOCK
    case DLMS_OBJECT_TYPE_CLOCK:
        size = sizeof(gxClock);
        break;
#endif /* DLMS_IGNORE_CLOCK */
#ifndef DLMS_IGNORE_ACTION_SCHEDULE
    case DLMS_OBJECT_TYPE_ACTION_SCHEDULE:
        size = sizeof(gxActionSchedule);
        break;
#endif /* DLMS_IGNORE_ACTION_SCHEDULE */
#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
    case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
        size = sizeof(gxActivityCalendar);
        break;
#endif /* DLMS_IGNORE_ACTIVITY_CALENDAR */
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
        size = sizeof(gxAssociationLogicalName);
        break;
#endif /* DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME:
        size = sizeof(gxAssociationShortName);
        break;
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
#ifndef DLMS_IGNORE_AUTO_ANSWER
    case DLMS_OBJECT_TYPE_AUTO_ANSWER:
        size = sizeof(gxAutoAnswer);
        break;
#endif /* DLMS_IGNORE_AUTO_ANSWER */
#ifndef DLMS_IGNORE_AUTO_CONNECT
    case DLMS_OBJECT_TYPE_AUTO_CONNECT:
        size = sizeof(gxAutoConnect);
        break;
#endif /* DLMS_IGNORE_AUTO_CONNECT */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
    case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
        size = sizeof(gxDemandRegister);
        break;
#endif /* DLMS_IGNORE_DEMAND_REGISTER */
#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP
    case DLMS_OBJECT_TYPE_MAC_ADDRESS_SETUP:
        size = sizeof(gxMacAddressSetup);
        break;
#endif /* DLMS_IGNORE_MAC_ADDRESS_SETUP */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
    case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
        size = sizeof(gxExtendedRegister);
        break;
#endif /* DLMS_IGNORE_EXTENDED_REGISTER */
#ifndef DLMS_IGNORE_GPRS_SETUP
    case DLMS_OBJECT_TYPE_GPRS_SETUP:
        size = sizeof(gxGPRSSetup);
        break;
#endif /* DLMS_IGNORE_GPRS_SETUP */
#ifndef DLMS_IGNORE_SECURITY_SETUP
    case DLMS_OBJECT_TYPE_SECURITY_SETUP:
        size = sizeof(gxSecuritySetup);
        break;
#endif /* DLMS_IGNORE_SECURITY_SETUP */
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    case DLMS_OBJECT_TYPE_IEC_HDLC_SETUP:
        size = sizeof(gxIecHdlcSetup);
        break;
#endif /* DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
    case DLMS_OBJECT_TYPE_IEC_LOCAL_PORT_SETUP:
        size = sizeof(gxLocalPortSetup);
        break;
#endif /* DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */
#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
    case DLMS_OBJECT_TYPE_IEC_TWISTED_PAIR_SETUP:
        size = sizeof(gxIecTwistedPairSetup);
        break;
#endif /* DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */
#ifndef DLMS_IGNORE_IP4_SETUP
    case DLMS_OBJECT_TYPE_IP4_SETUP:
        size = sizeof(gxIp4Setup);
        break;
#endif /* DLMS_IGNORE_IP4_SETUP */
#ifndef DLMS_IGNORE_IP6_SETUP
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        size = sizeof(gxIp6Setup);
        break;
#endif /* DLMS_IGNORE_IP6_SETUP */
#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_SLAVE_PORT_SETUP:
        size = sizeof(gxMbusSlavePortSetup);
        break;
#endif /* DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
#ifndef DLMS_IGNORE_IMAGE_TRANSFER
    case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        size = sizeof(gxImageTransfer);
        break;
#endif /* DLMS_IGNORE_IMAGE_TRANSFER */
#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        size = sizeof(gxDisconnectControl);
        break;
#endif /* DLMS_IGNORE_DISCONNECT_CONTROL */
#ifndef DLMS_IGNORE_LIMITER
    case DLMS_OBJECT_TYPE_LIMITER:
        size = sizeof(gxLimiter);
        break;
#endif /* DLMS_IGNORE_LIMITER */
#ifndef DLMS_IGNORE_MBUS_CLIENT
    case DLMS_OBJECT_TYPE_MBUS_CLIENT:
        size = sizeof(gxMBusClient);
        break;
#endif /* */
#ifndef DLMS_IGNORE_MODEM_CONFIGURATION
    case DLMS_OBJECT_TYPE_MODEM_CONFIGURATION:
        size = sizeof(gxModemConfiguration);
        break;
#endif /* DLMS_IGNORE_MODEM_CONFIGURATION */
#ifndef DLMS_IGNORE_PPP_SETUP
    case DLMS_OBJECT_TYPE_PPP_SETUP:
        size = sizeof(gxPppSetup);
        break;
#endif /* DLMS_IGNORE_PPP_SETUP */
#ifndef DLMS_IGNORE_PROFILE_GENERIC
    case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
        size = sizeof(gxProfileGeneric);
        break;
#endif /* DLMS_IGNORE_PROFILE_GENERIC */
#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        size = sizeof(gxRegisterActivation);
        break;
#endif /* DLMS_IGNORE_REGISTER_ACTIVATION */
#ifndef DLMS_IGNORE_REGISTER_MONITOR
    case DLMS_OBJECT_TYPE_REGISTER_MONITOR:
        size = sizeof(gxRegisterMonitor);
        break;
#endif /* DLMS_IGNORE_REGISTER_MONITOR */
#ifndef DLMS_IGNORE_REGISTER_TABLE
    case DLMS_OBJECT_TYPE_REGISTER_TABLE:
        size = sizeof(gxRegisterTable);
        break;
#endif /* DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_STARTUP:
        size = sizeof(gxZigBeeSasStartup);
        break;
#endif /* DLMS_IGNORE_ZIG_BEE_SAS_STARTUP */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_JOIN:
        size = sizeof(gxZigBeeSasJoin);
        break;
#endif /* ZIG_BEE_SAS_JOIN */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_APS_FRAGMENTATION:
        size = sizeof(gxZigBeeSasApsFragmentation);
        break;
#endif /* DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION */
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
        size = sizeof(gxZigBeeNetworkControl);
        break;
#endif /* DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */
#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        size = sizeof(gxSapAssignment);
        break;
#endif /* DLMS_IGNORE_SAP_ASSIGNMENT */
#ifndef DLMS_IGNORE_SCHEDULE
    case DLMS_OBJECT_TYPE_SCHEDULE:
        size = sizeof(gxSchedule);
        break;
#endif /* DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
        size = sizeof(gxScriptTable);
        break;
#endif /* DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SMTP_SETUP
    case DLMS_OBJECT_TYPE_SMTP_SETUP:
        size = sizeof(gxSmtpSetup);
        break;
#endif /* DLMS_IGNORE_SMTP_SETUP */
#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        size = sizeof(gxSpecialDaysTable);
        break;
#endif /* DLMS_IGNORE_SPECIAL_DAYS_TABLE */
#ifndef DLMS_IGNORE_STATUS_MAPPING
    case DLMS_OBJECT_TYPE_STATUS_MAPPING:
        size = sizeof(gxStatusMapping);
        break;
#endif /* DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    case DLMS_OBJECT_TYPE_TCP_UDP_SETUP:
        size = sizeof(gxTcpUdpSetup);
        break;
#endif /* DLMS_IGNORE_TCP_UDP_SETUP */
#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
        size = sizeof(gxMbusDiagnostic);
        break;
#endif /* DLMS_IGNORE_MBUS_DIAGNOSTIC */
#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_PORT_SETUP:
        size = sizeof(gxMBusPortSetup);
        break;
#endif /* DLMS_IGNORE_MBUS_PORT_SETUP */
#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
        size = sizeof(gxG3PlcMacLayerCounters);
        break;
#endif /* DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
        size = sizeof(gxG3PlcMacSetup);
        break;
#endif /* DLMS_IGNORE_G3_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN
    case DLMS_OBJECT_TYPE_G3_PLC_6LO_WPAN:
        size = sizeof(gxG3Plc6LoWPAN);
        break;
#endif /* DLMS_IGNORE_G3_PLC_6LO_WPAN */
#ifndef DLMS_IGNORE_FUNCTION_CONTROL
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        size = sizeof(gxFunctionControl);
        break;
#endif /* DLMS_IGNORE_FUNCTION_CONTROL */
#ifndef DLMS_IGNORE_ARRAY_MANAGER
    case DLMS_OBJECT_TYPE_ARRAY_MANAGER:
        size = sizeof(gxArrayManager);
        break;
#endif /* DLMS_IGNORE_ARRAY_MANAGER */
#ifndef DLMS_IGNORE_UTILITY_TABLES
    case DLMS_OBJECT_TYPE_UTILITY_TABLES:
        size = sizeof(gxUtilityTables);
        break;
#endif /* DLMS_IGNORE_UTILITY_TABLES */
#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP:
        size = sizeof(gxMBusMasterPortSetup);
        break;
#endif /* DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */
#ifndef DLMS_IGNORE_PUSH_SETUP
    case DLMS_OBJECT_TYPE_PUSH_SETUP:
        size = sizeof(gxPushSetup);
        break;
#endif /* DLMS_IGNORE_PUSH_SETUP */
#ifndef DLMS_IGNORE_DATA_PROTECTION
    case DLMS_OBJECT_TYPE_DATA_PROTECTION:
        size = sizeof(gxDataProtection);
        break;
#endif /* DLMS_IGNORE_DATA_PROTECTION */
#ifndef DLMS_IGNORE_ACCOUNT
    case DLMS_OBJECT_TYPE_ACCOUNT:
        size = sizeof(gxAccount);
        break;
#endif /* DLMS_IGNORE_ACCOUNT */
#ifndef DLMS_IGNORE_CREDIT
    case DLMS_OBJECT_TYPE_CREDIT:
        size = sizeof(gxCredit);
        break;
#endif /* DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_CHARGE
    case DLMS_OBJECT_TYPE_CHARGE:
        size = sizeof(gxCharge);
        break;
#endif /* DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
    case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
        size = sizeof(gxTokenGateway);
        break;
#endif /* DLMS_IGNORE_TOKEN_GATEWAY */
#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_GSM_DIAGNOSTIC:
        size = sizeof(gxGsmDiagnostic);
        break;
#endif /* DLMS_IGNORE_GSM_DIAGNOSTIC */
#ifndef DLMS_IGNORE_COMPACT_DATA
    case DLMS_OBJECT_TYPE_COMPACT_DATA:
        size = sizeof(gxCompactData);
        break;
#endif /* DLMS_IGNORE_COMPACT_DATA */
#ifndef DLMS_IGNORE_PARAMETER_MONITOR
    case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
        size = sizeof(gxParameterMonitor);
        break;
#endif /* DLMS_IGNORE_PARAMETER_MONITOR */
#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    case DLMS_OBJECT_TYPE_LLC_SSCS_SETUP:
        size = sizeof(gxLlcSscsSetup);
        break;
#endif /* DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS:
        size = sizeof(gxPrimeNbOfdmPlcPhysicalLayerCounters);
        break;
#endif /* DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_SETUP:
        size = sizeof(gxPrimeNbOfdmPlcMacSetup);
        break;
#endif /* DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS:
        size = sizeof(gxPrimeNbOfdmPlcMacFunctionalParameters);
        break;
#endif /* DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_COUNTERS:
        size = sizeof(gxPrimeNbOfdmPlcMacCounters);
        break;
#endif /* DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA:
        size = sizeof(gxPrimeNbOfdmPlcMacNetworkAdministrationData);
        break;
#endif /* DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION:
        size = sizeof(gxPrimeNbOfdmPlcApplicationsIdentification);
        break;
#endif /* DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
    case DLMS_OBJECT_TYPE_ARBITRATOR:
        size = sizeof(gxArbitrator);
        break;
#endif /* DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE1_SETUP:
        size = sizeof(gxIec8802LlcType1Setup);
        break;
#endif /* DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE2_SETUP:
        size = sizeof(gxIec8802LlcType2Setup);
        break;
#endif /* DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE3_SETUP:
        size = sizeof(gxIec8802LlcType3Setup);
        break;
#endif /* DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    case DLMS_OBJECT_TYPE_SFSK_ACTIVE_INITIATOR:
        size = sizeof(gxSFSKActiveInitiator);
        break;
#endif /* DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_SFSK_MAC_COUNTERS:
        size = sizeof(gxFSKMacCounters);
        break;
#endif /* DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    case DLMS_OBJECT_TYPE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS:
        size = sizeof(gxSFSKMacSynchronizationTimeouts);
        break;
#endif /* DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    case DLMS_OBJECT_TYPE_SFSK_PHY_MAC_SETUP:
        size = sizeof(gxSFSKPhyMacSetUp);
        break;
#endif /* DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
    case DLMS_OBJECT_TYPE_SFSK_REPORTING_SYSTEM_LIST:
        size = sizeof(gxSFSKReportingSystemList);
        break;
#endif /* DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */
#ifndef DLMS_IGNORE_LTE_MONITORING
    case DLMS_OBJECT_TYPE_LTE_MONITORING:
        size = sizeof(gxLteMonitoring);
        break;
#endif /* DLMS_IGNORE_LTE_MONITORING */
#ifndef DLMS_IGNORE_NTP_SETUP
    case DLMS_OBJECT_TYPE_NTP_SETUP:
        size = sizeof(gxNtpSetup);
        break;
#endif /* DLMS_IGNORE_NTP_SETUP */
#ifdef DLMS_ITALIAN_STANDARD
    case DLMS_OBJECT_TYPE_TARIFF_PLAN:
        size = sizeof(gxTariffPlan);
        break;
#endif /* DLMS_ITALIAN_STANDARD */
    default:
        return 0;
    }
#if _MSC_VER > 1400
    {
        /*
            printf("Object %s size: %d\r\n", obj_typeToString2(type), size);
            */
    }
#endif
    return size;
}

#ifndef DLMS_IGNORE_MALLOC
int cosem_createObject(DLMS_OBJECT_TYPE type, gxObject **object)
{
    int ret;
    static unsigned char ln[] = {0, 0, 40, 0, 0, 255};
    uint16_t size = cosem_getObjectSize(type);
    if (size == 0)
    {
        return DLMS_ERROR_CODE_UNAVAILABLE_OBJECT;
    }
    *object = (gxObject *)gxcalloc(1, size);
    if (*object == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    (*object)->objectType = type;
    /*
    #if _MSC_VER > 1400
    {
    printf("Object %s size: %d\r\n", obj_typeToString2(type),
    (int)_msize(*object));
    }
    #endif
    */

    if (type == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME)
    {
    }
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    else if (type == DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME)
    {
    }
    else
    {
        memset(ln, 0, 6);
    }
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
    ret = cosem_init2(*object, type, ln);
    return ret;
}

int cosem_createObject2(DLMS_OBJECT_TYPE type, const char *ln,
                        gxObject **object)
{
    int ret = cosem_createObject(type, object);
    if (ret != 0)
    {
        return ret;
    }
    hlp_setLogicalName((*object)->logicalName, ln);
    return 0;
}
#endif /* DLMS_IGNORE_MALLOC */

int cosem_setLogicalName(gxObject *object, const unsigned char *value)
{
    if (object == NULL || value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    memmove(object->logicalName, value, 6);
    return 0;
}

#ifndef DLMS_IGNORE_MALLOC
int cosem_init(gxObject *object, DLMS_OBJECT_TYPE type,
               const char *logicalNameString)
{
    unsigned char ln[6];
    hlp_setLogicalName(ln, logicalNameString);
    return cosem_init2(object, type, ln);
}
#endif /* DLMS_IGNORE_MALLOC */

int cosem_init2(gxObject *object, DLMS_OBJECT_TYPE type,
                const unsigned char *ln)
{
    return cosem_init3(object, 0, type, ln);
}

int cosem_init3(gxObject *object, const uint16_t expectedSize,
                DLMS_OBJECT_TYPE type, const unsigned char *ln)
{
    return cosem_init4((void *)object, expectedSize, type, ln);
}

int cosem_init4(void *object, const uint16_t expectedSize,
                DLMS_OBJECT_TYPE type, const unsigned char *ln)
{
    uint16_t size = cosem_getObjectSize(type);
    if (size == 0)
    {
        return DLMS_ERROR_CODE_UNAVAILABLE_OBJECT;
    }
    if (expectedSize != 0 && size != expectedSize)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    memset(object, 0, size);
    ((gxObject *)object)->objectType = type;
    ((gxObject *)object)->logicalName[0] = ln[0];
    ((gxObject *)object)->logicalName[1] = ln[1];
    ((gxObject *)object)->logicalName[2] = ln[2];
    ((gxObject *)object)->logicalName[3] = ln[3];
    ((gxObject *)object)->logicalName[4] = ln[4];
    ((gxObject *)object)->logicalName[5] = ln[5];
#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    if (type == DLMS_OBJECT_TYPE_IEC_61334_4_32_LLC_SETUP)
    {
        ((gxIec61334432LlcSetup *)object)->maxFrameLength = 134;
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST)
        var_init(&((gxIec61334432LlcSetup *)object)->replyStatusList);
#endif
    }
#endif
    /* Set default values, if any. */
    switch (type)
    {
#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
        ((gxCommunicationPortProtection *)object)->protectionMode =
            DLMS_PROTECTION_MODE_LOCKED_ON_FAILED_ATTEMPTS;
        ((gxCommunicationPortProtection *)object)->steepnessFactor = 1;
        bb_attach(&((gxCommunicationPortProtection *)object)->port,
                  ((gxCommunicationPortProtection *)object)->portStorage, 0, 6);
        break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    case DLMS_OBJECT_TYPE_WIRELESS_MODE_Q_CHANNEL: {
        gxWirelessModeQChannel *it = (gxWirelessModeQChannel *)object;
        it->base.version = 1;
        BYTE_BUFFER_INIT(&it->deviceAddress);
        BYTE_BUFFER_INIT(&it->addressMask);
        (void)it;
        break;
    }
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
        gxnet_initWiSunSetup((gxWiSunSetup *)object);
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
        gxnet_initWiSunDiagnostic((gxWiSunDiagnostic *)object);
        break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
        gxnet_initRplDiagnostic((gxRplDiagnostic *)object);
        break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
        gxnet_initMplDiagnostic((gxMplDiagnostic *)object);
        break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
        return gxnet_initZigBeeTunnelSetup((gxZigBeeTunnelSetup *)object);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
        gxnet_initSchcLpwanSetup((gxSchcLpwanSetup *)object);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
        gxnet_initSchcLpwanDiagnostic((gxSchcLpwanDiagnostic *)object);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
        gxnet_initLoRaWanSetup((gxLoRaWanSetup *)object);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
        gxnet_initLoRaWanDiagnostic((gxLoRaWanDiagnostic *)object);
        break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_IDENTIFICATION: {
        gxIsoIec14908Identification *it = (gxIsoIec14908Identification *)object;
        it->base.version = 0;
        it->nodeId = 1;
        it->subnetId = 1;
        BYTE_BUFFER_INIT(&it->domainId);
        bb_attach(&it->domainId, it->domainIdStorage, 3, 3);
        BYTE_BUFFER_INIT(&it->programId);
        bb_attach(&it->programId, it->programIdStorage, 8, 8);
        BYTE_BUFFER_INIT(&it->uniqueNodeId);
        bb_attach(&it->uniqueNodeId, it->uniqueNodeIdStorage, 6, 6);
        break;
    }
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_PROTOCOL_SETUP: {
        gxIsoIec14908ProtocolSetup *it = (gxIsoIec14908ProtocolSetup *)object;
        it->base.version = 0;
        it->inactivityTimeout = 0;
        break;
    }
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS: {
        gxIsoIec14908Status *it = (gxIsoIec14908Status *)object;
        it->base.version = 1;
        it->transmissionErrors = 0;
        it->transmitTxFailure = 0;
        it->transmitTxRetries = 0;
        it->receiveTxFull = 0;
        it->lostMessages = 0;
        it->missedMessages = 0;
        it->layer2Received = 0;
        it->layer3Received = 0;
        it->messagesReceived = 0;
        it->messagesValidated = 0;
        break;
    }
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC: {
        gxIsoIec14908Diagnostic *it = (gxIsoIec14908Diagnostic *)object;
        it->base.version = 1;
        it->noReceiveBuffer = 0;
        it->transmitNoData = 0;
        it->backlogOverflows = 0;
        it->lateAck = 0;
        it->frequencyInvalid = 0;
        break;
    }
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_MAC_SETUP: {
        gxHsplcMacSetup *it = (gxHsplcMacSetup *)object;
        it->base.version = 0;
        BYTE_BUFFER_INIT(&it->initialEncryptionKey);
        bb_attach(&it->initialEncryptionKey, it->initialEncryptionKeyStorage, 16,
                  16);
        break;
    }
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_CPAS_SETUP: {
        gxHsplcCpasSetup *it = (gxHsplcCpasSetup *)object;
        it->base.version = 0;
        break;
    }
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_IP_SSAS_SETUP: {
        gxHsplcIpSsasSetup *it = (gxHsplcIpSsasSetup *)object;
        it->base.version = 0;
        it->ipAliveTime = 0;
        break;
    }
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_HDLC_SSAS_SETUP: {
        gxHsplcHdlcSsasSetup *it = (gxHsplcHdlcSsasSetup *)object;
        it->base.version = 0;
        break;
    }
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS: {
        gxG3PlcHybridRfMacLayerCounters *it =
            (gxG3PlcHybridRfMacLayerCounters *)object;
        it->base.version = 0;
        it->macRetryCountRf = 0;
        it->macMultipleRetryCountRf = 0;
        it->macTxFailCountRf = 0;
        it->macTxSuccessCountRf = 0;
        it->macFcsErrorCountRf = 0;
        it->macSecurityFailureCountRf = 0;
        it->macDuplicateFrameCountRf = 0;
        it->macRxSuccessCountRf = 0;
        break;
    }
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP: {
        gxG3PlcHybridRfMacSetup *it = (gxG3PlcHybridRfMacSetup *)object;
        it->base.version = 1;
        it->macMaxBeRf = 8;
        it->macMaxCsmaBackoffsRf = 4;
        it->macMaxFrameRetriesRf = 3;
        it->macMinBeRf = 3;
        it->macFrameCounterRf = 0;
        it->macDuplicateDetectionTtlRf = 3;
        arr_init(&it->macPosTableRf);
        it->macOperatingModeRf = 1;
        it->macChannelNumberRf = 29;
        it->macDutyCycleUsageRf = 0;
        it->macDutyCyclePeriodRf = 3600;
        it->macDutyCycleLimitRf = 90;
        it->macDutyCycleThresholdRf = 90;
        it->macFrequencyBandRf = 4;
        it->macTransmitAttenRf = 0;
        it->macAdaptivePowerStepRf = 3;
        it->macAdaptivePowerHighBoundRf = 104;
        it->macAdaptivePowerLowBoundRf = 0;
        it->macBroadcastIntervalDurationRf = 400;
        it->macBroadcastSlotDurationRf = 100;
        it->macUnicastSlotDurationRf = 100;
        memset(it->macExtendedBitmapRfStorage, 0xFF, 17);
        it->macExtendedBitmapRfStorage[16] = 0x80;
        ba_attach(&it->macExtendedBitmapRf, it->macExtendedBitmapRfStorage, 129,
                  136);
        it->macBeaconRandomizationWindowLengthRf = 12000;
        it->macAdditionalChannelScanTimeRf = 50;
        it->macMaxCcaAttemptsRetriesRf = 15;
        it->macMinInterTxIntervalRf = 0;
        it->macInitialRetryTimeRf = 50;
        it->macMaximumRetryTimeRf = 1000;
        it->macMaxClockDriftRf = 20;
        it->macFhUnicastScheduleAddressRf = 65535;
        it->macMinGuardTimeRf = 2;
        it->macMaxBcastResyncWaitUnitRf = 5;
        break;
    }
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP: {
        gxG3PlcHybrid6LoWPANAdaptationLayerSetup *it =
            (gxG3PlcHybrid6LoWPANAdaptationLayerSetup *)object;
        it->base.version = 1;
        arr_init(&it->adpRoutingTable);
        arr_init(&it->adpBlacklistTable);
        it->adpLowLqiValueRf = 75;
        it->adpHighLqiValueRf = 150;
        arr_init(&it->adpRoutingConfigurationRf);
        it->adpUseBackupMedia = 1;
        it->adpWeakLqiValueRf = 85;
        it->adpTrickleLqiThresholdLowRf = 85;
        it->adpDelayLowLqiRf = 1500;
        it->adpDelayHighLqiRf = 300;
        it->adpRreqJitterLowLqiRf = 60;
        it->adpRreqJitterHighLqiRf = 180;
        it->adpClusterTrickleKRf = 3;
        it->adpClusterMinLqiRf = 90;
        it->adpProbingInterval = 0;
        it->adpTrickleLqiThresholdHighRf = 95;
        break;
    }
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
        BYTE_BUFFER_INIT(&((gxMeasurementDataMonitoring *)object)->waveformData);
        ((gxMeasurementDataMonitoring *)object)->waveformDataType =
            DLMS_DATA_TYPE_INT16;
        break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
        BYTE_BUFFER_INIT(&((gxSensorManager *)object)->serialNumber);
        BYTE_BUFFER_INIT(&((gxSensorManager *)object)->metrologicalIdentification);
        BYTE_BUFFER_INIT(&((gxSensorManager *)object)->adjustmentMethod);
        var_init(&((gxSensorManager *)object)->rawValue);
        var_init(&((gxSensorManager *)object)->status);
        time_init(&((gxSensorManager *)object)->captureTime, 2000, 1, 1, 0, 0, 0, 0,
                  0);
        ((gxSensorManager *)object)->captureTime.skip |= DATETIME_SKIPS_DAYOFWEEK;
        var_init(&((gxSensorManager *)object)->rawValueThresholds);
        arr_init(&((gxSensorManager *)object)->rawValueActions);
        var_init(&((gxSensorManager *)object)->processedValueThresholds);
        arr_init(&((gxSensorManager *)object)->processedValueActions);
        break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    case DLMS_OBJECT_TYPE_IEC_62055_41_ATTRIBUTES:
        BYTE_BUFFER_INIT(&((gxIEC6205541Attributes *)object)->commodity);
        BYTE_BUFFER_INIT(&((gxIEC6205541Attributes *)object)->tokenCarrierTypes);
        BYTE_BUFFER_INIT(&((gxIEC6205541Attributes *)object)->stsCertificate);
        break;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    case DLMS_OBJECT_TYPE_ATTESTATION:
        BYTE_BUFFER_INIT(&((gxAttestation *)object)->attestationToken);
        arr_init(&((gxAttestation *)object)->certificates);
        BYTE_BUFFER_INIT(&((gxAttestation *)object)->qualificationDeclaration);
        break;
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_COAP_SETUP
    case DLMS_OBJECT_TYPE_COAP_SETUP:
        BYTE_BUFFER_INIT(&((gxCoAPSetup *)object)->coAPUriPath);
        var_init(&((gxCoAPSetup *)object)->wrapperVersion);
        break;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
        time_init(&((gxCoAPDiagnostic *)object)->captureTime.timeStamp, 2000, 1, 1,
                  0, 0, 0, 0, 0);
        ((gxCoAPDiagnostic *)object)->captureTime.timeStamp.skip |=
            DATETIME_SKIPS_DAYOFWEEK;
        break;
#endif

    case DLMS_OBJECT_TYPE_DATA:
        break;
    case DLMS_OBJECT_TYPE_REGISTER:
        break;
    case DLMS_OBJECT_TYPE_CLOCK:
        break;
    case DLMS_OBJECT_TYPE_ACTION_SCHEDULE:
        break;
    case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
        break;
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME: {
        gxAssociationLogicalName *it = (gxAssociationLogicalName *)object;
        ((gxObject *)object)->version = DLMS_ASSOCIATION_LOGICAL_NAME_VERSION;
        it->xDLMSContextInfo.dlmsVersionNumber = 6;
        it->applicationContextName.jointIsoCtt = 2;
        it->applicationContextName.country = 16;
        it->applicationContextName.countryName = 756;
        it->applicationContextName.identifiedOrganization = 5;
        it->applicationContextName.dlmsUA = 8;
        it->applicationContextName.applicationContext = 1;
        it->applicationContextName.contextId =
            DLMS_APPLICATION_CONTEXT_NAME_LOGICAL_NAME;
        it->authenticationMechanismName.jointIsoCtt = 2;
        it->authenticationMechanismName.country = 16;
        it->authenticationMechanismName.countryName = 756;
        it->authenticationMechanismName.identifiedOrganization = 5;
        it->authenticationMechanismName.dlmsUA = 8;
        it->authenticationMechanismName.authenticationMechanismName = 2;
        it->serverSAP = 1;
    }
    break;
#endif /* DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME: {
        ((gxObject *)object)->shortName = 0xFA00;
        ((gxObject *)object)->version = 2;
    }
    break;
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
#ifndef DLMS_IGNORE_PROFILE_GENERIC
    case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
        ((gxObject *)object)->version = 1;
        break;
#endif /* DLMS_IGNORE_PROFILE_GENERIC */
    case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
        ((gxObject *)object)->version = DLMS_PARAMETER_MONITOR_VERSION;
        break;
    case DLMS_OBJECT_TYPE_COMPACT_DATA:
        ((gxObject *)object)->version = DLMS_COMPACT_DATA_VERSION;
        break;
    case DLMS_OBJECT_TYPE_AUTO_ANSWER:
        ((gxObject *)object)->version = DLMS_AUTO_ANSWER_VERSION;
        break;
    case DLMS_OBJECT_TYPE_AUTO_CONNECT:
        ((gxObject *)object)->version = 2;
        break;
    case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
        break;
    case DLMS_OBJECT_TYPE_MAC_ADDRESS_SETUP:
        break;
    case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
        break;
    case DLMS_OBJECT_TYPE_GPRS_SETUP:
        break;
#ifndef DLMS_IGNORE_SECURITY_SETUP
    case DLMS_OBJECT_TYPE_SECURITY_SETUP: {
        /* Set default keys. */
#ifdef DLMS_IGNORE_MALLOC
        memcpy(((gxSecuritySetup *)object)->gak, DEFAULT_AUTHENTICATION_KEY,
               sizeof(DEFAULT_AUTHENTICATION_KEY));
        memcpy(((gxSecuritySetup *)object)->guek, DEFAULT_BLOCK_CIPHER_KEY,
               sizeof(DEFAULT_BLOCK_CIPHER_KEY));
        memcpy(((gxSecuritySetup *)object)->gbek,
               DEFAULT_BROADCAST_BLOCK_CIPHER_KEY,
               sizeof(DEFAULT_BROADCAST_BLOCK_CIPHER_KEY));
#else
        BYTE_BUFFER_INIT(&((gxSecuritySetup *)object)->guek);
        bb_set(&((gxSecuritySetup *)object)->guek, DEFAULT_BLOCK_CIPHER_KEY,
               sizeof(DEFAULT_BLOCK_CIPHER_KEY));
        BYTE_BUFFER_INIT(&((gxSecuritySetup *)object)->gbek);
        bb_set(&((gxSecuritySetup *)object)->gbek,
               DEFAULT_BROADCAST_BLOCK_CIPHER_KEY,
               sizeof(DEFAULT_BROADCAST_BLOCK_CIPHER_KEY));
        BYTE_BUFFER_INIT(&((gxSecuritySetup *)object)->gak);
        bb_set(&((gxSecuritySetup *)object)->gak, DEFAULT_AUTHENTICATION_KEY,
               sizeof(DEFAULT_AUTHENTICATION_KEY));
#endif /* DLMS_IGNORE_MALLOC */

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_1)
        ((gxObject *)object)->version = 1;
        priv_init(&((gxSecuritySetup *)object)->signingKey);
        priv_init(&((gxSecuritySetup *)object)->keyAgreementKey);
        priv_init(&((gxSecuritySetup *)object)->tlsKey);
#endif /* defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_1) */
    }
    break;
#endif /* DLMS_IGNORE_SECURITY_SETUP */
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    case DLMS_OBJECT_TYPE_IEC_HDLC_SETUP:
        ((gxObject *)object)->version = 1;
        ((gxIecHdlcSetup *)object)->communicationSpeed = DLMS_BAUD_RATE_9600;
        ((gxIecHdlcSetup *)object)->windowSizeTransmit = 1;
        ((gxIecHdlcSetup *)object)->windowSizeReceive = 1;
        ((gxIecHdlcSetup *)object)->maximumInfoLengthTransmit = 128;
        ((gxIecHdlcSetup *)object)->maximumInfoLengthReceive = 128;
        ((gxIecHdlcSetup *)object)->interCharachterTimeout = 25;
        ((gxIecHdlcSetup *)object)->inactivityTimeout = 120;
        ((gxIecHdlcSetup *)object)->deviceAddress = 0x10;
        break;
#endif /* DLMS_IGNORE_IEC_HDLC_SETUP */
    case DLMS_OBJECT_TYPE_IEC_LOCAL_PORT_SETUP:
        ((gxObject *)object)->version = 1;
        break;
    case DLMS_OBJECT_TYPE_IEC_TWISTED_PAIR_SETUP:
        ((gxObject *)object)->version = 1;
        break;
    case DLMS_OBJECT_TYPE_IP4_SETUP:
        break;
#ifndef DLMS_IGNORE_IP6_SETUP
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        memset(&((gxIp6Setup *)object)->primaryDNSAddress, 0, sizeof(IN6_ADDR));
        memset(&((gxIp6Setup *)object)->secondaryDNSAddress, 0, sizeof(IN6_ADDR));
        break;
#endif /* DLMS_IGNORE_IP6_SETUP */
    case DLMS_OBJECT_TYPE_MBUS_SLAVE_PORT_SETUP:
        break;
    case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        break;
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        ((gxObject *)object)->version = 1;
        break;
    case DLMS_OBJECT_TYPE_LIMITER:
        break;
    case DLMS_OBJECT_TYPE_MBUS_CLIENT:
        ((gxObject *)object)->version = DLMS_MBUS_CLIENT_VERSION;
        break;
    case DLMS_OBJECT_TYPE_MODEM_CONFIGURATION:
        ((gxObject *)object)->version = 1;
        break;
    case DLMS_OBJECT_TYPE_PPP_SETUP:
        break;
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        break;
    case DLMS_OBJECT_TYPE_REGISTER_MONITOR:
        break;
#ifndef DLMS_IGNORE_REGISTER_TABLE
    case DLMS_OBJECT_TYPE_REGISTER_TABLE:
        va_init(&((gxRegisterTable *)object)->tableCellValues);
        BYTE_BUFFER_INIT(&((gxRegisterTable *)object)->tableCellDefinition.groupEValues);
        ((gxRegisterTable *)object)->tableCellDefinition.classId =
            DLMS_OBJECT_TYPE_REGISTER;
        ((gxRegisterTable *)object)->tableCellDefinition.logicalName[4] = 255;
        ((gxRegisterTable *)object)->tableCellDefinition.logicalName[5] = 255;
        ((gxRegisterTable *)object)->tableCellDefinition.attributeIndex = 2;
        ((gxRegisterTable *)object)->unit = DLMS_UNIT_NONE;
        break;
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_STARTUP: {
        gxZigBeeSasStartup *it = (gxZigBeeSasStartup *)object;
        it->base.version = 0;
        it->shortAddress = 65535;
        BYTE_BUFFER_INIT(&it->extendedPanId);
        bb_attach(&it->extendedPanId, it->extendedPanIdStorage, 8, 8);
        it->panId = 65535;
        it->channelMask = 0;
        it->protocolVersion = 2;
        it->stackProfile = 2;
        it->startUpControl = 2;
        BYTE_BUFFER_INIT(&it->trustCenterAddress);
        bb_attach(&it->trustCenterAddress, it->trustCenterAddressStorage, 8, 8);
        BYTE_BUFFER_INIT(&it->linkKey);
        bb_attach(&it->linkKey, it->linkKeyStorage, 16, 16);
        BYTE_BUFFER_INIT(&it->networkKey);
        bb_attach(&it->networkKey, it->networkKeyStorage, 16, 16);
        it->useInsecureJoin = 0;
        (void)it;
        break;
    }
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_JOIN: {
        gxZigBeeSasJoin *it = (gxZigBeeSasJoin *)object;
        it->base.version = 0;
        it->scanAttempts = 3;
        it->timeBetweenScans = 1;
        it->rejoinInterval = 60;
        it->rejoinRetryInterval = 900;
        (void)it;
        break;
    }
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_APS_FRAGMENTATION: {
        gxZigBeeSasApsFragmentation *it = (gxZigBeeSasApsFragmentation *)object;
        it->base.version = 0;
        it->apsInterframeDelay = 50;
        it->apsMaxWindowSize = 1;
        (void)it;
        break;
    }
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
        ((gxZigBeeNetworkControl *)object)->joinTimeout = 60;
        arr_init(&((gxZigBeeNetworkControl *)object)->activeDevices);
        break;
#endif
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        break;
#ifndef DLMS_IGNORE_SCHEDULE
    case DLMS_OBJECT_TYPE_SCHEDULE:
        break;
#endif /* DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
        break;
#endif /* DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SMTP_SETUP
    case DLMS_OBJECT_TYPE_SMTP_SETUP:
        BYTE_BUFFER_INIT(&((gxSmtpSetup *)object)->userName);
        BYTE_BUFFER_INIT(&((gxSmtpSetup *)object)->loginPassword);
        BYTE_BUFFER_INIT(&((gxSmtpSetup *)object)->serverAddress);
        BYTE_BUFFER_INIT(&((gxSmtpSetup *)object)->senderAddress);
        ((gxSmtpSetup *)object)->serverPort = 25;
        break;
#endif
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        break;
#ifndef DLMS_IGNORE_STATUS_MAPPING
    case DLMS_OBJECT_TYPE_STATUS_MAPPING:
        var_init(&((gxStatusMapping *)object)->statusWord);
        var_init(&((gxStatusMapping *)object)->mappingTable.referenceTableMapping);
        break;
#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    case DLMS_OBJECT_TYPE_TCP_UDP_SETUP:
        ((gxTcpUdpSetup *)object)->maximumSimultaneousConnections = 1;
        ((gxTcpUdpSetup *)object)->maximumSegmentSize = 40;
        ((gxTcpUdpSetup *)object)->inactivityTimeout = 180;
        break;
#endif /* DLMS_IGNORE_TCP_UDP_SETUP */
    case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
        break;
    case DLMS_OBJECT_TYPE_UTILITY_TABLES:
        break;
    case DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP:
        break;
    case DLMS_OBJECT_TYPE_PUSH_SETUP:
        ((gxObject *)object)->version = DLMS_PUSH_SETUP_VERSION;
        break;
#ifndef DLMS_IGNORE_DATA_PROTECTION
    case DLMS_OBJECT_TYPE_DATA_PROTECTION:
        BYTE_BUFFER_INIT(&((gxDataProtection *)object)->protection_buffer);
        arr_init(&((gxDataProtection *)object)->protectionObjectList);
        arr_init(&((gxDataProtection *)object)->protectionParametersGet);
        arr_init(&((gxDataProtection *)object)->protectionParametersSet);
        break;
#endif /*DLMS_IGNORE_DATA_PROTECTION */
    case DLMS_OBJECT_TYPE_ACCOUNT:
        break;
    case DLMS_OBJECT_TYPE_CREDIT:
        break;
    case DLMS_OBJECT_TYPE_CHARGE:
        break;
    case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
        break;
    case DLMS_OBJECT_TYPE_GSM_DIAGNOSTIC:
        ((gxObject *)object)->version = 1;
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
        ((gxObject *)object)->version = 1;
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
#if !defined(DLMS_IGNORE_G3_PLC_MAC_SETUP) && DLMS_G3_PLC_MAC_SETUP_VERSION >= 4
        ((gxG3PlcMacSetup *)object)->macPosRecentEntryThreshold = 120;
        ((gxG3PlcMacSetup *)object)->macPosRecentEntries = 1;
        ((gxG3PlcMacSetup *)object)->macPreambleLength = 8;
#endif
        ((gxObject *)object)->version = DLMS_G3_PLC_MAC_SETUP_VERSION;
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_6LO_WPAN:
#if !defined(DLMS_IGNORE_G3_PLC_6LO_WPAN) && DLMS_G3_PLC_6LO_WPAN_VERSION >= 4
        ((gxG3Plc6LoWPAN *)object)->rreqJitterLowLqi = 52;
        ((gxG3Plc6LoWPAN *)object)->rreqJitterHighLqi = 120;
        ((gxG3Plc6LoWPAN *)object)->trickleLqiThresholdLow = 80;
        ((gxG3Plc6LoWPAN *)object)->trickleStep = 1;
        ((gxG3Plc6LoWPAN *)object)->trickleImin = 1200;
        ((gxG3Plc6LoWPAN *)object)->trickleMaxKi = 3;
        ((gxG3Plc6LoWPAN *)object)->trickleAdaptiveImin = 1;
        ((gxG3Plc6LoWPAN *)object)->clusterMinLqi = 90;
        ((gxG3Plc6LoWPAN *)object)->clusterTrickleK = 3;
        ((gxG3Plc6LoWPAN *)object)->clusterRreqRouteCostDeviation = 4;
        ((gxG3Plc6LoWPAN *)object)->trickleLqiThresholdHigh = 90;
#endif
        ((gxObject *)object)->version = DLMS_G3_PLC_6LO_WPAN_VERSION;
        break;
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        break;
    case DLMS_OBJECT_TYPE_LTE_MONITORING:
        ((gxObject *)object)->version = 1;
        break;
    default:
        break;
    }
    return 0;
}

int cosem_checkStructure(gxByteBuffer *bb, uint16_t expectedItemCount)
{
    int ret;
    uint16_t cnt;
    if ((ret = cosem_getStructure(bb, &cnt)) == 0)
    {
        if (cnt != expectedItemCount)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
    }
    return ret;
}

int cosem_getStructure(gxByteBuffer *bb, uint16_t *count)
{
    int ret;
    unsigned char value;
    uint16_t cnt;
    if ((ret = bb_getUInt8(bb, &value)) != 0)
    {
        return ret;
    }
    if (value != DLMS_DATA_TYPE_STRUCTURE)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    /* Get structure count. */
    if ((ret = hlp_getObjectCount2(bb, &cnt)) != 0)
    {
        return ret;
    }
    *count = cnt;
    return 0;
}

int cosem_checkArray(gxByteBuffer *bb, uint16_t *count)
{
    return cosem_checkArray2(bb, count, 1);
}

int cosem_checkArray2(gxByteBuffer *bb, uint16_t *count,
                      unsigned char checkDataType)
{
    int ret;
    unsigned char ch;
    uint16_t cnt;
    if (checkDataType)
    {
        if ((ret = bb_getUInt8(bb, &ch)) != 0)
        {
            return ret;
        }
        if (ch != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    /* Get array count. */
    if ((ret = hlp_getObjectCount2(bb, &cnt)) != 0)
    {
        return ret;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (*count < cnt)
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
#endif /* DLMS_COSEM_EXACT_DATA_TYPES */
    *count = cnt;
    return 0;
}

int cosem_getUInt8(gxByteBuffer *bb, unsigned char *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_UINT8)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt8(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getUInt16(gxByteBuffer *bb, uint16_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_UINT16)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt16(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getUInt32(gxByteBuffer *bb, uint32_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_UINT32)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt32(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getInt8(gxByteBuffer *bb, signed char *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_INT8)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getInt8(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getInt16(gxByteBuffer *bb, int16_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_INT16)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getInt16(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getInt32(gxByteBuffer *bb, int32_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_INT32)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getInt32(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getOctetStringBase(gxByteBuffer *bb, gxByteBuffer *value,
                             unsigned char type, unsigned char exact)
{
    int ret;
    unsigned char tmp;
    uint16_t count;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != type)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    if ((exact && count != bb_getCapacity(value)) ||
#ifdef DLMS_IGNORE_MALLOC
        count > bb_getCapacity(value))
#else
        (bb_isAttached(value) && count > bb_getCapacity(value)))
#endif
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    if ((ret = bb_clear(value)) != 0 ||
        (ret = bb_set2(value, bb, bb->position, count)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getOctetStringBase2(gxByteBuffer *bb, unsigned char *value,
                              uint16_t capacity, uint16_t *size,
                              unsigned char type)
{
    int ret;
    unsigned char tmp;
    uint16_t count;
    memset(value, 0, capacity);
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != type)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    if (count > capacity)
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    if (size != NULL)
    {
        *size = count;
    }
    return bb_get(bb, value, count);
}

int cosem_getOctetString(gxByteBuffer *bb, gxByteBuffer *value)
{
    return cosem_getOctetStringBase(bb, value, DLMS_DATA_TYPE_OCTET_STRING, 0);
}

int cosem_getString(gxByteBuffer *bb, gxByteBuffer *value)
{
    return cosem_getOctetStringBase(bb, value, DLMS_DATA_TYPE_STRING, 0);
}

int cosem_getOctetString2(gxByteBuffer *bb, unsigned char *value,
                          uint16_t capacity, uint16_t *size)
{
    return cosem_getOctetStringBase2(bb, value, capacity, size,
                                     DLMS_DATA_TYPE_OCTET_STRING);
}

int cosem_getOctetString3(gxByteBuffer *bb, gxByteBuffer *value,
                          unsigned char exact)
{
    return cosem_getOctetStringBase(bb, value, DLMS_DATA_TYPE_OCTET_STRING,
                                    exact);
}

int cosem_getString2(gxByteBuffer *bb, char *value, uint16_t capacity)
{
    uint16_t size;
    if (capacity != 0)
    {
        --capacity;
    }
    {
        int ret = cosem_getOctetStringBase2(bb, (unsigned char *)value, capacity,
                                            &size, DLMS_DATA_TYPE_STRING);
        if (ret == 0)
        {
            value[size] = 0;
        }
        return ret;
    }
}

static int cosem_getDateTimeBase(gxByteBuffer *bb, gxtime *value,
                                 unsigned char type,
                                 unsigned char checkDataType)
{
    int ret;
    unsigned char ch;
    gxDataInfo info;
    dlmsVARIANT tmp;
    gxtime parsed;
    time_clear(&parsed);
    if (checkDataType)
    {
        if ((ret = bb_getUInt8(bb, &ch)) != 0)
        {
            return ret;
        }
        if (ch != type)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    GX_DATETIME(tmp) = &parsed;
    di_init(&info);
    info.type = (DLMS_DATA_TYPE)type;
    ret = dlms_getData(bb, &info, &tmp);
    if (ret == 0)
    {
        if (!info.complete)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        *value = parsed;
    }
    return ret;
}

/* Get date time value from octect string. */
int cosem_getDateTimeFromOctetStringBase(gxByteBuffer *bb, gxtime *value,
                                         unsigned char type,
                                         unsigned char checkDataType)
{
    int ret;
    unsigned char ch;
    uint16_t count;
    gxDataInfo info;
    dlmsVARIANT tmp;
    time_clear(value);
    GX_DATETIME(tmp) = value;
    if (checkDataType)
    {
        if ((ret = bb_getUInt8(bb, &ch)) != 0)
        {
            return ret;
        }
        if (ch != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    if (type == DLMS_DATA_TYPE_DATETIME)
    {
        if (count != 12)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    else if (type == DLMS_DATA_TYPE_DATE)
    {
        if (count != 5)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    else if (type == DLMS_DATA_TYPE_TIME)
    {
        if (count != 4)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    di_init(&info);
    info.type = (DLMS_DATA_TYPE)type;
    ret = dlms_getData(bb, &info, &tmp);
    if (ret == 0 && !info.complete)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

int cosem_getDateTimeFromOctetString(gxByteBuffer *bb, gxtime *value)
{
    return cosem_getDateTimeFromOctetStringBase(bb, value,
                                                DLMS_DATA_TYPE_DATETIME, 1);
}

int cosem_getDateFromOctetString(gxByteBuffer *bb, gxtime *value)
{
    return cosem_getDateTimeFromOctetStringBase(bb, value, DLMS_DATA_TYPE_DATE,
                                                1);
}

int cosem_getTimeFromOctetString(gxByteBuffer *bb, gxtime *value)
{
    return cosem_getDateTimeFromOctetStringBase(bb, value, DLMS_DATA_TYPE_TIME,
                                                1);
}

int cosem_getDateTimeFromOctetString2(gxByteBuffer *bb, gxtime *value,
                                      unsigned char checkDataType)
{
    return cosem_getDateTimeFromOctetStringBase(
        bb, value, DLMS_DATA_TYPE_DATETIME, checkDataType);
}

int cosem_getDateFromOctetString2(gxByteBuffer *bb, gxtime *value,
                                  unsigned char checkDataType)
{
    return cosem_getDateTimeFromOctetStringBase(bb, value, DLMS_DATA_TYPE_DATE,
                                                checkDataType);
}

int cosem_getTimeFromOctetString2(gxByteBuffer *bb, gxtime *value,
                                  unsigned char checkDataType)
{
    return cosem_getDateTimeFromOctetStringBase(bb, value, DLMS_DATA_TYPE_TIME,
                                                checkDataType);
}

int cosem_getBitString2(gxByteBuffer *bb, unsigned char *value,
                        uint16_t capacity, uint16_t *size)
{
    int ret;
    unsigned char ch;
    uint16_t count;
    bitArray tmp;
    ba_attach(&tmp, value, 0, capacity);
    if ((ret = bb_getUInt8(bb, &ch)) != 0)
    {
        return ret;
    }
    if (ch != DLMS_DATA_TYPE_BIT_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    ret = hlp_add(&tmp, bb, count);
    if (ret == 0)
    {
        *size = count;
    }
    return ret;
}

int cosem_getBitString(gxByteBuffer *bb, bitArray *value)
{
    int ret;
    unsigned char ch;
    uint16_t count;
    ba_clear(value);
    if ((ret = bb_getUInt8(bb, &ch)) != 0)
    {
        return ret;
    }
    if (ch != DLMS_DATA_TYPE_BIT_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    return hlp_add(value, bb, count);
}

int cosem_getIntegerFromBitString(gxByteBuffer *bb, uint32_t *value)
{
    int ret;
    unsigned char ch;
    uint16_t count;
    bitArray ba;
    if ((ret = bb_getUInt8(bb, &ch)) != 0)
    {
        return ret;
    }
    if (ch != DLMS_DATA_TYPE_BIT_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    ba_attach(&ba, bb->data + bb->position, count, count);
    bb->position += ba_getByteCount(count);
    return ba_toInteger(&ba, value);
}

/* Check the AXDR frame before allowing a decoder to touch destination storage.
 */
static int cosem_skipVariantDescription(gxByteBuffer *bb, unsigned char depth)
{
    unsigned char type;
    unsigned char first = depth;
    uint16_t count, pending[33];
    int ret;
    if (depth > 32)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    pending[depth] = 1;
    for (;;)
    {
        if (pending[depth] == 0)
        {
            if (depth == first)
            {
                return 0;
            }
            --depth;
            continue;
        }
        --pending[depth];
        if ((ret = bb_getUInt8(bb, &type)) != 0)
        {
            return ret;
        }
        count = 0;
        if (type == DLMS_DATA_TYPE_ARRAY)
        {
            if ((ret = bb_getUInt16(bb, &count)) != 0)
            {
                return ret;
            }
            count = 1;
        }
        else if (type == DLMS_DATA_TYPE_STRUCTURE)
        {
            /* TypeDescription uses Unsigned8, not an AXDR length prefix. */
            if ((ret = bb_getUInt8(bb, &type)) != 0)
            {
                return ret;
            }
            count = type;
        }
        else if (!(hlp_getDataTypeSize((DLMS_DATA_TYPE)type) >= 0 ||
                   type == DLMS_DATA_TYPE_OCTET_STRING || type == DLMS_DATA_TYPE_STRING ||
                   type == DLMS_DATA_TYPE_STRING_UTF8 || type == DLMS_DATA_TYPE_BIT_STRING ||
                   type == DLMS_DATA_TYPE_FLOAT32 || type == DLMS_DATA_TYPE_FLOAT64))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if (count != 0)
        {
            if (depth == 32)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            pending[++depth] = count;
        }
    }
}
static int cosem_skipVariantFrame(gxByteBuffer *bb, unsigned char depth);
int cosem_validateVariant(gxByteBuffer *bb)
{
    gxByteBuffer probe;
    if (bb == NULL || bb->position > bb->size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    probe = *bb;
    return cosem_skipVariantFrame(&probe, 0);
}
static int cosem_skipVariantFrame(gxByteBuffer *bb, unsigned char depth)
{
    unsigned char type, first = depth;
    uint16_t count, pending[33];
    uint32_t length;
    int ret, size;
    if (bb == NULL || bb->position > bb->size || depth > 32)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* Explicit nesting storage bounds stack use for untrusted input. */
    pending[depth] = 1;
    for (;;)
    {
        if (pending[depth] == 0)
        {
            if (depth == first)
            {
                return 0;
            }
            --depth;
            continue;
        }
        --pending[depth];
        if ((ret = bb_getUInt8(bb, &type)) != 0)
        {
            return ret;
        }
        if (type == DLMS_DATA_TYPE_ARRAY || type == DLMS_DATA_TYPE_STRUCTURE)
        {
            if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
            {
                return ret;
            }
            if (count != 0)
            {
                if (depth == 32)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                pending[++depth] = count;
            }
            continue;
        }
        if (type == DLMS_DATA_TYPE_COMPACT_ARRAY)
        {
            if ((ret = cosem_skipVariantDescription(bb, (unsigned char)(depth + 1))) != 0 ||
                (ret = hlp_getObjectCount2(bb, &count)) != 0)
            {
                return ret;
            }
            length = count;
        }
        else if (type == DLMS_DATA_TYPE_OCTET_STRING || type == DLMS_DATA_TYPE_STRING ||
                 type == DLMS_DATA_TYPE_STRING_UTF8 || type == DLMS_DATA_TYPE_BIT_STRING)
        {
            if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
            {
                return ret;
            }
            length = type == DLMS_DATA_TYPE_BIT_STRING ? ((uint32_t)count + 7) / 8 : count;
        }
        else
        {
            size = hlp_getDataTypeSize((DLMS_DATA_TYPE)type);
            if (type == DLMS_DATA_TYPE_FLOAT32)
            {
                size = 4;
            }
            if (type == DLMS_DATA_TYPE_FLOAT64)
            {
                size = 8;
            }
            if (size < 0)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            length = (uint32_t)size;
        }
        if (length > bb_available(bb))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        bb->position += length;
    }
}
int cosem_skipVariant(gxByteBuffer *bb)
{
    return cosem_skipVariantFrame(bb, 0);
}
#ifdef DLMS_IGNORE_MALLOC
static int cosem_checkVariantStorage(gxByteBuffer *bb, dlmsVARIANT *value,
                                     unsigned char depth)
{
    unsigned char type = bb->data[bb->position];
    uint16_t count, pos;
    int ret;
    if (depth > 32)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((value->vt & DLMS_DATA_TYPE_BYREF) != 0)
    {
        if (value->pVal == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        if ((value->vt & ~DLMS_DATA_TYPE_BYREF) != type)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    if (type == DLMS_DATA_TYPE_ARRAY || type == DLMS_DATA_TYPE_STRUCTURE)
    {
        variantArray storage;
        dlmsVARIANT *child;
        if ((value->vt & DLMS_DATA_TYPE_BYREF) == 0)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        ++bb->position;
        if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
        {
            return ret;
        }
        if (count > va_getCapacity(value->Arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        storage = *value->Arr;
        storage.size = count;
        if (count != 0 && storage.data == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = va_getByIndex(&storage, pos, &child)) != 0 ||
                (ret = cosem_checkVariantStorage(bb, child,
                                                 (unsigned char)(depth + 1))) != 0)
            {
                return ret;
            }
        }
        return 0;
    }
    if (type == DLMS_DATA_TYPE_COMPACT_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (type == DLMS_DATA_TYPE_OCTET_STRING || type == DLMS_DATA_TYPE_STRING ||
        type == DLMS_DATA_TYPE_STRING_UTF8 || type == DLMS_DATA_TYPE_BIT_STRING)
    {
        gxByteBuffer header = *bb;
        if ((value->vt & DLMS_DATA_TYPE_BYREF) == 0)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        ++header.position;
        if ((ret = hlp_getObjectCount2(&header, &count)) != 0)
        {
            return ret;
        }
        if (type == DLMS_DATA_TYPE_BIT_STRING)
        {
            if (count > ba_getCapacity(value->bitArr))
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
        }
        else if (count > value->capacity)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
    }
    if ((type == DLMS_DATA_TYPE_DATETIME || type == DLMS_DATA_TYPE_DATE ||
         type == DLMS_DATA_TYPE_TIME) &&
        (value->vt & DLMS_DATA_TYPE_BYREF) == 0)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    return cosem_skipVariantFrame(bb, depth);
}
#endif
int cosem_getVariantStrict(gxByteBuffer *bb, dlmsVARIANT *value)
{
    gxDataInfo info;
    dlmsVARIANT parsed;
    int ret;
    if (value == NULL || (ret = cosem_validateVariant(bb)) != 0)
    {
        return value == NULL ? DLMS_ERROR_CODE_INVALID_PARAMETER : ret;
    }
#ifdef DLMS_IGNORE_MALLOC
    {
        gxByteBuffer probe = *bb;
        if ((ret = cosem_checkVariantStorage(&probe, value, 0)) != 0)
        {
            return ret;
        }
    }
    parsed = *value;
#else
    var_init(&parsed);
#endif
    di_init(&info);
    ret = dlms_getData(bb, &info, &parsed);
    if (ret == 0 && !info.complete)
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (ret == 0)
    {
#ifndef DLMS_IGNORE_MALLOC
        var_clear(value);
#endif
        *value = parsed;
    }
#ifndef DLMS_IGNORE_MALLOC
    else
    {
        var_clear(&parsed);
    }
#endif
    return ret;
}

int cosem_getVariant(gxByteBuffer *bb, dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    gxDataInfo info;
    var_clear(value);
    if ((ret = bb_getUInt8(bb, &ch)) == 0)
    {
        if (ch != DLMS_DATA_TYPE_NONE)
        {
            di_init(&info);
            --bb->position;
            ret = dlms_getData(bb, &info, value);
        }
    }
    return ret;
}

int cosem_getVariantExact(gxByteBuffer *bb, dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    gxDataInfo info;
    if ((ret = bb_getUInt8(bb, &ch)) == 0)
    {
        if (ch != value->vt)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            var_clear(value);
            if (ch != DLMS_DATA_TYPE_NONE)
            {
                di_init(&info);
                --bb->position;
                ret = dlms_getData(bb, &info, value);
            }
        }
    }
    return ret;
}

int cosem_getEnum(gxByteBuffer *bb, unsigned char *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_ENUM)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt8(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getBoolean(gxByteBuffer *bb, unsigned char *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_BOOLEAN)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt8(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getUtf8String(gxByteBuffer *bb, gxByteBuffer *value)
{
    return cosem_getOctetStringBase(bb, value, DLMS_DATA_TYPE_STRING_UTF8, 0);
}

int cosem_getUtf8String2(gxByteBuffer *bb, char *value, uint16_t capacity,
                         uint16_t *size)
{
    return cosem_getOctetStringBase2(bb, (unsigned char *)value, capacity, size,
                                     DLMS_DATA_TYPE_STRING_UTF8);
}

int cosem_setDateTimeAsOctetString(gxByteBuffer *bb, gxtime *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
        (ret = bb_setUInt8(bb, 12)) != 0 ||
        (ret = var_getDateTime2(value, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setDateAsOctetString(gxByteBuffer *bb, gxtime *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
        (ret = bb_setUInt8(bb, 5)) != 0 || (ret = var_getDate(value, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setBitString(gxByteBuffer *bb, uint32_t value, uint16_t count)
{
    int ret = 0;
    uint16_t pos;
    if (count > 32)
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    else
    {
        uint16_t capacity = count == 0 ? 2 : (3 + (count / 8));
        capacity += (uint16_t)bb_size(bb);
        if (bb_getCapacity(bb) < capacity)
        {
            ret = bb_capacity(bb, capacity);
        }
        if (ret == 0 && (ret = bb_setUInt8(bb, DLMS_DATA_TYPE_BIT_STRING)) == 0 &&
            (ret = hlp_setObjectCount(count, bb)) == 0)
        {
            bitArray ba;
            ba_attach(&ba, bb->data + bb->size, 0, count);
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = ba_setByIndex(&ba, pos, value & 01)) != 0)
                {
                    break;
                }
                value >>= 1;
            }
            bb->size += ba_getByteCount(count);
        }
    }
    return ret;
}

int cosem_setTimeAsOctetString(gxByteBuffer *bb, gxtime *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
        (ret = bb_setUInt8(bb, 4)) != 0 || (ret = var_getTime(value, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setOctetString(gxByteBuffer *bb, gxByteBuffer *value)
{
    int ret;
    if (value == NULL)
    {
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(bb, 0)) != 0)
        {
            /* Error code is returned at the end of the function. */
        }
    }
    else if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
             (ret = hlp_setObjectCount(value->size, bb)) != 0 ||
             (ret = bb_set(bb, value->data, (uint16_t)value->size)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setString(gxByteBuffer *bb, const char *value, uint16_t len)
{
    int ret;
    if (value == NULL || len == 0)
    {
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRING)) != 0 ||
            (ret = bb_setUInt8(bb, 0)) != 0)
        {
            /* Error code is returned at the end of the function. */
        }
    }
    else
    {
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRING)) != 0 ||
            (ret = hlp_setObjectCount(len, bb)) != 0 ||
            (ret = bb_set(bb, (unsigned char *)value, len)) != 0)
        {
            /* Error code is returned at the end of the function. */
        }
    }
    return ret;
}

int cosem_setString2(gxByteBuffer *bb, gxByteBuffer *value)
{
    int ret;
    uint16_t len = (uint16_t)bb_size(value);
    if (bb_size(value) == 0)
    {
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRING)) != 0 ||
            (ret = bb_setUInt8(bb, 0)) != 0)
        {
            /* Error code is returned at the end of the function. */
        }
    }
    else
    {
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRING)) != 0 ||
            (ret = hlp_setObjectCount(len, bb)) != 0 ||
            (ret = bb_set(bb, value->data, len)) != 0)
        {
            /* Error code is returned at the end of the function. */
        }
    }
    return ret;
}

int cosem_setDateTime(gxByteBuffer *bb, gxtime *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DATETIME)) != 0 ||
        (ret = var_getDateTime2(value, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setDate(gxByteBuffer *bb, gxtime *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DATE)) != 0 ||
        (ret = var_getDate(value, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setTime(gxByteBuffer *bb, gxtime *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_TIME)) != 0 ||
        (ret = var_getTime(value, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setOctetString2(gxByteBuffer *bb, const unsigned char *value,
                          uint16_t size)
{
    int ret;
    if (value == NULL || size == 0)
    {
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(bb, 0)) != 0)
        {
            /* Error code is returned at the end of the function. */
        }
    }
    else if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
             (ret = hlp_setObjectCount(size, bb)) != 0 ||
             (ret = bb_set(bb, value, size)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_getDateTime(gxByteBuffer *bb, gxtime *value)
{
    return cosem_getDateTimeBase(bb, value, DLMS_DATA_TYPE_DATETIME, 1);
}

int cosem_getDate(gxByteBuffer *bb, gxtime *value)
{
    return cosem_getDateTimeBase(bb, value, DLMS_DATA_TYPE_DATE, 1);
}

int cosem_getTime(gxByteBuffer *bb, gxtime *value)
{
    return cosem_getDateTimeBase(bb, value, DLMS_DATA_TYPE_TIME, 1);
}

int cosem_getDateTime2(gxByteBuffer *bb, gxtime *value,
                       unsigned char checkDataType)
{
    return cosem_getDateTimeBase(bb, value, DLMS_DATA_TYPE_DATETIME,
                                 checkDataType);
}

int cosem_getDate2(gxByteBuffer *bb, gxtime *value,
                   unsigned char checkDataType)
{
    return cosem_getDateTimeBase(bb, value, DLMS_DATA_TYPE_DATE, checkDataType);
}

int cosem_getTime2(gxByteBuffer *bb, gxtime *value,
                   unsigned char checkDataType)
{
    return cosem_getDateTimeBase(bb, value, DLMS_DATA_TYPE_TIME, checkDataType);
}

int cosem_setUInt8(gxByteBuffer *bb, unsigned char value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setUInt16(gxByteBuffer *bb, uint16_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_UINT16)) != 0 ||
        (ret = bb_setUInt16(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setUInt32(gxByteBuffer *bb, uint32_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_UINT32)) != 0 ||
        (ret = bb_setUInt32(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setUInt64(gxByteBuffer *bb, uint64_t *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_UINT64)) != 0 ||
        (ret = bb_setUInt64(bb, *value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setInt8(gxByteBuffer *bb, char value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_INT8)) != 0 ||
        (ret = bb_setInt8(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setInt16(gxByteBuffer *bb, int16_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_INT16)) != 0 ||
        (ret = bb_setInt16(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setInt32(gxByteBuffer *bb, int32_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_INT32)) != 0 ||
        (ret = bb_setInt32(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setInt64(gxByteBuffer *bb, int64_t *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_INT64)) != 0 ||
        (ret = bb_setInt64(bb, *value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setVariant(gxByteBuffer *bb, dlmsVARIANT *value)
{
    if (value->vt == DLMS_DATA_TYPE_NONE)
    {
        return bb_setUInt8(bb, 0);
    }
    return dlms_setData(bb, value->vt, value);
}

int cosem_setStructure(gxByteBuffer *bb, uint16_t count)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
        (ret = hlp_setObjectCount(count, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setArray(gxByteBuffer *bb, uint16_t count)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_ARRAY)) != 0 ||
        (ret = hlp_setObjectCount(count, bb)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setEnum(gxByteBuffer *bb, unsigned char value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_ENUM)) != 0 ||
        (ret = bb_setInt8(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setBoolean(gxByteBuffer *bb, unsigned char value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_BOOLEAN)) != 0 ||
        (ret = bb_setInt8(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

#ifndef DLMS_IGNORE_PROFILE_GENERIC

#ifndef DLMS_IGNORE_MALLOC
/* Check the tag before accessing any member of the variant union. */
static int get_column_field(variantArray *values, uint16_t index,
                            DLMS_DATA_TYPE type, dlmsVARIANT **value)
{
    if (values == NULL || values->data == NULL ||
        va_getByIndex(values, index, value) != 0 ||
        *value == NULL || (*value)->vt != type)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return 0;
}

/**
 * Append borrowed capture objects matching the range selection.
 * @param captureObjects Available capture objects.
 * @param cols Array of four-field capture object descriptors.
 * @param columns Initialized output. On error discard any partial selection.
 * @return Zero on success, UNMATCH_TYPE for malformed descriptors or an array error.
 */
int getSelectedColumns(gxArray *captureObjects, variantArray *cols,
                       gxArray *columns)
{
    gxKey *c;
    dlmsVARIANT *it, *it2;
    unsigned char *ln;
    DLMS_OBJECT_TYPE ot;
    int ret, dataIndex;
    uint16_t pos, pos2;
    unsigned char attributeIndex;
    if (cols == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    for (pos = 0; pos != cols->size; ++pos)
    {
        if (get_column_field(cols, pos, DLMS_DATA_TYPE_STRUCTURE, &it) != 0 ||
            it->Arr == NULL || it->Arr->size != 4 ||
            get_column_field(it->Arr, 0, DLMS_DATA_TYPE_UINT16, &it2) != 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        ot = (DLMS_OBJECT_TYPE)it2->uiVal;
        if (get_column_field(it->Arr, 1, DLMS_DATA_TYPE_OCTET_STRING, &it2) != 0 ||
            it2->byteArr == NULL || it2->byteArr->size != 6 ||
            it2->byteArr->data == NULL)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        ln = it2->byteArr->data;
        if (get_column_field(it->Arr, 2, DLMS_DATA_TYPE_INT8, &it2) != 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        attributeIndex = (unsigned char)it2->cVal;
        if (get_column_field(it->Arr, 3, DLMS_DATA_TYPE_UINT16, &it2) != 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        dataIndex = it2->uiVal;
        /* Find columns and update only them. */
        for (pos2 = 0; pos2 != captureObjects->size; ++pos2)
        {
            if ((ret = arr_getByIndex(captureObjects, pos2, (void **)&c)) != 0)
            {
                return ret;
            }
            if (((gxObject *)c->key)->objectType == ot &&
                ((gxTarget *)c->value)->attributeIndex == attributeIndex &&
                ((gxTarget *)c->value)->dataIndex == dataIndex &&
                memcmp(((gxObject *)c->key)->logicalName, ln, 6) == 0)
            {
                if ((ret = arr_push(columns, c)) != 0)
                {
                    return ret;
                }
                break;
            }
        }
    }
    return 0;
}
#endif /* DLMS_IGNORE_MALLOC */

/** Resolve selective-access columns into a caller-initialized array. Heap
 * variants borrow capture descriptors. Entry column bounds are one-based and
 * inclusive; a zero upper bound selects through the final capture object.
 * Return a DLMS error for invalid bounds or insufficient storage.
 */
int cosem_getColumns(gxArray *captureObjects, unsigned char selector,
                     dlmsVARIANT *parameters, gxArray *columns)
{
    uint16_t pos, start = 0, count = 0;
    int ret = 0;
    arr_empty(columns);
    {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        int index = 0;
        gxTarget *k;
        gxTarget *k2;
        if (selector == 1) /* Read by range */
        {
            count = arr_getCapacity(columns);
            if ((ret = cosem_checkArray(parameters->byteArr, &count)) != 0)
            {
                return ret;
            }
            /* Add all. */
            if (count == 0)
            {
                count = captureObjects->size;
                columns->size = count;
                for (pos = 0; pos != count; ++pos)
                {
#ifndef DLMS_IGNORE_MALLOC
                    if ((ret = arr_getByIndex(captureObjects, pos, (void **)&k)) != 0 ||
                        (ret = arr_getByIndex(columns, pos, (void **)&k2)) != 0)
                    {
                        break;
                    }
#else
                    if ((ret = arr_getByIndex(captureObjects, pos, (void **)&k,
                                              sizeof(gxTarget))) != 0 ||
                        (ret = arr_getByIndex(columns, pos, (void **)&k2,
                                              sizeof(gxTarget))) != 0)
                    {
                        break;
                    }
#endif /* DLMS_IGNORE_MALLOC */
                    memcpy(k2, k, sizeof(gxTarget));
                }
            }
            else
            {
                int pos2;
                uint16_t ot, dIndex;
                unsigned char ln[6];
                signed char aIndex;
                columns->size = 0;
                for (pos = 0; pos != count; ++pos)
                {
                    if ((ret = cosem_checkStructure(parameters->byteArr, 4)) != 0 ||
                        (ret = cosem_getUInt16(parameters->byteArr, &ot)) != 0 ||
                        (ret = cosem_getOctetString2(parameters->byteArr, ln, 6, NULL)) !=
                            0 ||
                        (ret = cosem_getInt8(parameters->byteArr, &aIndex)) != 0 ||
                        (ret = cosem_getUInt16(parameters->byteArr, &dIndex)) != 0)
                    {
                        break;
                    }
                    for (pos2 = 0; pos2 != captureObjects->size; ++pos2)
                    {
#ifndef DLMS_IGNORE_MALLOC
                        if ((ret = arr_getByIndex(captureObjects, pos2, (void **)&k)) !=
                            0)
                        {
                            break;
                        }
#else
                        if ((ret = arr_getByIndex(captureObjects, pos2, (void **)&k,
                                                  sizeof(gxTarget))) != 0)
                        {
                            break;
                        }
#endif /* DLMS_IGNORE_MALLOC */
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                        if (k->objectType == ot && memcmp(k->logicalName, ln, 6) == 0)
#else
                        if (k->target->objectType == ot &&
                            memcmp(k->target->logicalName, ln, 6) == 0)
#endif /* DLMS_IGNORE_OBJECT_POINTERS */
                        {
                            if (!(columns->size < arr_getCapacity(columns)))
                            {
                                return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                            }
                            ++columns->size;
#ifndef DLMS_IGNORE_MALLOC
                            if ((ret = arr_getByIndex(columns, index, (void **)&k2)) != 0)
                            {
                                break;
                            }
#else
                            if ((ret = arr_getByIndex(columns, index, (void **)&k2,
                                                      sizeof(gxTarget))) != 0)
                            {
                                break;
                            }
#endif /* DLMS_IGNORE_MALLOC */
                            memcpy(k2, k, sizeof(gxTarget));
                            ++index;
                            break;
                        }
                    }
                }
            }
        }
        else if (selector == 2) /* Read by entry. */
        {
            if ((ret = cosem_getUInt16(parameters->byteArr, &start)) != 0 ||
                (ret = cosem_getUInt16(parameters->byteArr, &count)) != 0)
            {
                return ret;
            }
            if (count == 0)
            {
                count = captureObjects->size - start + 1;
            }
            if (!(count <= captureObjects->size || start < count))
            {
                return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
            columns->size = count;
            for (pos = start - 1; pos != count; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(captureObjects, pos, (void **)&k)) != 0 ||
                    (ret = arr_getByIndex(columns, index, (void **)&k2)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(captureObjects, pos, (void **)&k,
                                          sizeof(gxTarget))) != 0 ||
                    (ret = arr_getByIndex(columns, index, (void **)&k2,
                                          sizeof(gxTarget))) != 0)
                {
                    break;
                }
#endif /* DLMS_IGNORE_MALLOC */
                memcpy(k2, k, sizeof(gxTarget));
                ++index;
            }
        }
#else
        uint16_t addAllColumns = 1;
        gxKey *k;
        dlmsVARIANT *it;
        if (selector == 1) /* Read by range */
        {
            if (parameters == NULL || parameters->vt != DLMS_DATA_TYPE_STRUCTURE ||
                parameters->Arr == NULL)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            if (parameters->Arr->size > 3)
            {
                if (get_column_field(parameters->Arr, 3, DLMS_DATA_TYPE_ARRAY, &it) != 0)
                {
                    return DLMS_ERROR_CODE_UNMATCH_TYPE;
                }
                ret = getSelectedColumns(captureObjects, it->Arr, columns);
                if (ret != 0)
                {
                    arr_empty(columns);
                }
                return ret;
            }
        }
        if (parameters->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            if (selector == 2) /* Read by entry. */
            {
                if (parameters->Arr->size > 2)
                {
                    if ((ret = va_getByIndex(parameters->Arr, 2, &it)) != 0)
                    {
                        return ret;
                    }
                    start = (uint16_t)var_toInteger(it);
                }
                if (parameters->Arr->size > 3)
                {
                    if ((ret = va_getByIndex(parameters->Arr, 3, &it)) != 0)
                    {
                        return ret;
                    }
                    count = (uint16_t)var_toInteger(it);
                }
                else if (start != 1)
                {
                    count = captureObjects->size;
                }
                if (start != 1 || count != 0)
                {
                    addAllColumns = 0;
                    if (start == 0)
                    {
                        start = 1;
                    }
                    if (count == 0)
                    {
                        count = captureObjects->size;
                    }
                    if (start > captureObjects->size || count > captureObjects->size || count < start)
                    {
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                    for (pos = start - 1; pos != count; ++pos)
                    {
                        if ((ret = arr_getByIndex(captureObjects, pos, (void **)&k)) != 0 ||
                            (ret = arr_push(columns, k)) != 0)
                        {
                            return ret;
                        }
                    }
                }
            }
            /* Add all objects. */
            if (addAllColumns)
            {
                for (pos = 0; pos != captureObjects->size; ++pos)
                {
                    if ((ret = arr_getByIndex(captureObjects, pos, (void **)&k)) != 0 ||
                        (ret = arr_push(columns, k)) != 0)
                    {
                        break;
                    }
                }
            }
        }
#endif /* DLMS_IGNORE_MALLOC */
        return ret;
    }
}
#endif /* DLMS_IGNORE_PROFILE_GENERIC */

int cosem_findObjectByLN(dlmsSettings *settings, DLMS_OBJECT_TYPE ot,
                         const unsigned char *ln, gxObject **object)
{
    int ret;
    if (memcmp(ln, EMPTY_LN, sizeof(EMPTY_LN)) != 0)
    {
        if ((ret = oa_findByLN(&settings->objects, ot, ln, object)) == 0)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (*object == NULL)
            {
                if ((ret = oa_findByLN(&settings->releasedObjects, ot, ln, object)) ==
                    0)
                {
                    if (*object == NULL && ot != DLMS_OBJECT_TYPE_NONE)
                    {
                        if ((ret = cosem_createObject(ot, object)) == 0)
                        {
                            memcpy((*object)->logicalName, ln, 6);
                            oa_push(&settings->releasedObjects, *object);
                        }
                    }
                }
            }
#endif /* DLMS_IGNORE_MALLOC */
        }
    }
    else
    {
        *object = NULL;
        ret = 0;
    }
    return ret;
}

#ifndef DLMS_IGNORE_DELTA_VALUE
int cosem_setDeltaUInt8(gxByteBuffer *bb, unsigned char value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DELTA_UINT8)) != 0 ||
        (ret = bb_setUInt8(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setDeltaUInt16(gxByteBuffer *bb, uint16_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DELTA_UINT16)) != 0 ||
        (ret = bb_setUInt16(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setDeltaUInt32(gxByteBuffer *bb, uint32_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DELTA_UINT32)) != 0 ||
        (ret = bb_setUInt32(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setDeltaInt8(gxByteBuffer *bb, char value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DELTA_INT8)) != 0 ||
        (ret = bb_setInt8(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setDeltaInt16(gxByteBuffer *bb, int16_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DELTA_INT16)) != 0 ||
        (ret = bb_setInt16(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_setDeltaInt32(gxByteBuffer *bb, int32_t value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_DELTA_INT32)) != 0 ||
        (ret = bb_setInt32(bb, value)) != 0)
    {
        /* Error code is returned at the end of the function. */
    }
    return ret;
}

int cosem_getDeltaUInt8(gxByteBuffer *bb, unsigned char *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_DELTA_UINT8)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt8(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getDeltaUInt16(gxByteBuffer *bb, uint16_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_DELTA_UINT16)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt16(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getDeltaUInt32(gxByteBuffer *bb, uint32_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_DELTA_UINT32)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getUInt32(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getDeltaInt8(gxByteBuffer *bb, signed char *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_DELTA_INT8)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getInt8(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getDeltaInt16(gxByteBuffer *bb, int16_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_DELTA_INT16)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getInt16(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getDeltaInt32(gxByteBuffer *bb, int32_t *value)
{
    int ret;
    unsigned char tmp;
    if ((ret = bb_getUInt8(bb, &tmp)) != 0)
    {
        return ret;
    }
    if (tmp != DLMS_DATA_TYPE_DELTA_INT32)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_getInt32(bb, value)) != 0)
    {
        return ret;
    }
    return 0;
}
#endif /* DLMS_IGNORE_DELTA_VALUE */
