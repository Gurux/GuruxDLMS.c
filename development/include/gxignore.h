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

#ifndef GXIGNORE_H
#define GXIGNORE_H

#ifdef __cplusplus
extern "C"
{
#endif

    /* Uncomment defines to ignore non-needed parts to make image size smaller. */

    /* Enable selective background execution. Requires svr_getObjectScope. */
    /* #define DLMS_WELMEC */

    /* #define DLMS_IGNORE_HDLC */
    /* #define DLMS_IGNORE_WRAPPER */
    /* #define DLMS_IGNORE_PLC */
    /* #define DLMS_IGNORE_IEC */
    /* #define DLMS_IGNORE_NOTIFY */
    /* #define DLMS_IGNORE_SERVER */
    /* #define DLMS_IGNORE_CLIENT */

    /** Define to omit ACCESS service handling and association capability.
     * GET/SET/ACTION and selective access remain available. Public ACCESS
     * entry points return NOT_IMPLEMENTED. Apply consistently to all units.
     */
    /* #define DLMS_IGNORE_ACCESS */

    /** Define to omit General Block Transfer and its association capability.
     * Service-specific GET/SET/ACTION block transfers remain available.
     * dlms_getGbtBlock returns NOT_IMPLEMENTED. Apply to all translation units.
     */
    /* #define DLMS_IGNORE_GENERAL_BLOCK_TRANSFER */

    /* Internal capability masks. Protocol enum values and public layouts do
     * not depend on feature selection. These expand after enums are declared. */
#ifdef DLMS_IGNORE_ACCESS
#define GX_DLMS_ACCESS_CONFORMANCE 0
#else
#define GX_DLMS_ACCESS_CONFORMANCE DLMS_CONFORMANCE_ACCESS
#endif
#ifdef DLMS_IGNORE_GENERAL_BLOCK_TRANSFER
#define GX_DLMS_GBT_CONFORMANCE 0
#else
#define GX_DLMS_GBT_CONFORMANCE DLMS_CONFORMANCE_GENERAL_BLOCK_TRANSFER
#endif
#define GX_DLMS_CONFORMANCE_MASK                                                                                       \
    (~((DLMS_CONFORMANCE_ACCESS ^ GX_DLMS_ACCESS_CONFORMANCE) |                                                        \
       (DLMS_CONFORMANCE_GENERAL_BLOCK_TRANSFER ^ GX_DLMS_GBT_CONFORMANCE)))

    /* #define GX_DLMS_MICROCONTROLLER */
    /* #define DLMS_IGNORE_HIGH_SHA256 */
    /* #define DLMS_IGNORE_HIGH_SHA1 */
    /* #define DLMS_IGNORE_HIGH_MD5 */
    /* #define DLMS_IGNORE_AES */
    /* #define DLMS_IGNORE_HIGH_GMAC */
    /* #define DLMS_IGNORE_DATA */
    /* #define DLMS_IGNORE_REGISTER */
    /* #define DLMS_IGNORE_EXTENDED_REGISTER */
    /* #define DLMS_IGNORE_DEMAND_REGISTER */
    /* #define DLMS_IGNORE_REGISTER_ACTIVATION */
    /* #define DLMS_IGNORE_PROFILE_GENERIC */
    /* #define DLMS_IGNORE_CLOCK */
    /* #define DLMS_IGNORE_SCRIPT_TABLE */
    /* #define DLMS_IGNORE_SCHEDULE */
    /* #define DLMS_IGNORE_SPECIAL_DAYS_TABLE */
    /* #define DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
    /* #define DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
    /* #define DLMS_IGNORE_SAP_ASSIGNMENT */
    /* #define DLMS_IGNORE_IMAGE_TRANSFER */
    /* #define DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */
    /* #define DLMS_IGNORE_ACTIVITY_CALENDAR */
    /* #define DLMS_IGNORE_REGISTER_MONITOR */
    /* #define DLMS_IGNORE_ACTION_SCHEDULE */
    /* #define DLMS_IGNORE_IEC_HDLC_SETUP */
    /* #define DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */
    /* #define DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
    /* #define DLMS_IGNORE_UTILITY_TABLES */
    /* #define DLMS_IGNORE_MODEM_CONFIGURATION */
    /* #define DLMS_IGNORE_AUTO_ANSWER */
    /* #define DLMS_IGNORE_AUTO_CONNECT */
    /* #define DLMS_IGNORE_TCP_UDP_SETUP */
    /* #define DLMS_IGNORE_IP4_SETUP */
    /* #define DLMS_IGNORE_IP6_SETUP */
    /* #define DLMS_IGNORE_MAC_ADDRESS_SETUP */
    /* #define DLMS_IGNORE_PPP_SETUP */
    /* #define DLMS_IGNORE_GPRS_SETUP */
    /* #define DLMS_IGNORE_SMTP_SETUP */
    /* #define DLMS_IGNORE_GSM_DIAGNOSTIC */
    /* #define DLMS_IGNORE_REGISTER_TABLE */
    /* #define DLMS_IGNORE_STATUS_MAPPING */
    /* #define DLMS_IGNORE_SECURITY_SETUP */
    /* #define DLMS_IGNORE_DISCONNECT_CONTROL */
    /* #define DLMS_IGNORE_LIMITER */
    /* #define DLMS_IGNORE_MBUS_CLIENT */
    /* #define DLMS_IGNORE_PUSH_SETUP */
    /* #define DLMS_IGNORE_PARAMETER_MONITOR */
    /* #define DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL */
    /* #define DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */
    /* #define DLMS_IGNORE_ZIG_BEE_SAS_STARTUP */
    /* #define DLMS_IGNORE_ZIG_BEE_SAS_JOIN */
    /* #define DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION */
    /* #define DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */
    /* #define DLMS_IGNORE_DATA_PROTECTION */
    /* #define DLMS_IGNORE_ACCOUNT */
    /* #define DLMS_IGNORE_CREDIT */
    /* #define DLMS_IGNORE_CHARGE */
    /* #define DLMS_IGNORE_TOKEN_GATEWAY */
    /* #define DLMS_IGNORE_COMPACT_DATA */
    /* #define DLMS_IGNORE_LLC_SSCS_SETUP */
    /* #define DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
    /* #define DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
    /* #define DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
    /* #define DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
    /* #define DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
    /* #define DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
    /* #define DLMS_IGNORE_ARBITRATOR */
    /* #define DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */
    /* #define DLMS_IGNORE_G3_PLC_MAC_SETUP */
    /* #define DLMS_IGNORE_G3_PLC_6LO_WPAN */
    /* #define DLMS_IGNORE_FUNCTION_CONTROL */
    /* #define DLMS_IGNORE_ARRAY_MANAGER */
    /* #define DLMS_IGNORE_NTP_SETUP */

    /* #define DLMS_IGNORE_MALLOC */
    /* #define DLMS_USE_CUSTOM_MALLOC */

    /* #define DLMS_IGNORE_OBJECT_POINTERS */

    /* #define DLMS_IGNORE_FLOAT32 */
    /* #define DLMS_IGNORE_FLOAT64 */

    /** Define to exclude all six delta-integer data types and their helper APIs. */
    /* #define DLMS_IGNORE_DELTA_VALUE */

    /* Keep the original feature flag source-compatible. */
#if defined(DLMS_IGNORE_DELTA) && !defined(DLMS_IGNORE_DELTA_VALUE)
#define DLMS_IGNORE_DELTA_VALUE
#endif
#if defined(DLMS_IGNORE_DELTA_VALUE) && !defined(DLMS_IGNORE_DELTA)
#define DLMS_IGNORE_DELTA
#endif

    /*Use EPOCH time. This can be used to improve memory usage. */
    /* #define DLMS_USE_EPOCH_TIME */

    /*Use UTC time zone. Read more: https://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSClock */
    /* #define DLMS_USE_UTC_TIME_ZONE */

    /* #define DLMS_IGNORE_SET */
    /* #define DLMS_IGNORE_ACTION */

    /* String converters are not used. */
    /* #define DLMS_IGNORE_STRING_CONVERTER */

    /*Framework send debug information that can be used in debugging. */
    /* #define DLMS_DEBUG */

    /*Defined if AVR is used. */
    /* #define USE_AVR */

    /*Defined if program memory (flash) is used instead of SRAM. */
    /* #define USE_PROGMEM */

    /* COSEM objects are using DLMS standard data types. */
    /* Using exact data types will save memory, but reading failes if meter returns wrong data type, */
    /* ex. Int8 when data type should be UInt8. */
    /* #define DLMS_COSEM_EXACT_DATA_TYPES */

    /* If innovation counter size is UInt64 and not default UInt32. */
    /* #define DLMS_COSEM_INVOCATION_COUNTER_SIZE64 */

    /* Use 32 bit max size bytebuffer instead of 16 bit. */
    /* This might be used in client side if a lot of data is read from the meter. */
    /* #define GX_DLMS_BYTE_BUFFER_SIZE_32 */

    /*Serializer is not used. */
    /*#define DLMS_IGNORE_SERIALIZER */
    /*Serializer is used instead of file system. */
    /*#define GX_DLMS_SERIALIZER */

    /*GENERAL_CIPHERING is not used. */
    /*#define DLMS_IGNORE_GENERAL_CIPHERING */

    /** Define to omit ECDSA GeneralSigning even when an ECC suite is enabled. */
    /*#define DLMS_IGNORE_GENERAL_SIGNING */

    /**
    *  Ignore HDLC Control field check.
    Some meters are sending invalid control field.
    Note! It's not recommended to use this.
    */
    /*#define DLMS_IGNORE_HDLC_CHECK */

    /* #define DLMS_ITALIAN_STANDARD */
    /* #define DLMS_INDONESIA_STANDARD */

    /* Show decoded PDU.  */
    /* This can be used to show decoded PDU. */
    /* #define DLMS_TRACE_PDU */

    /* Some DLMS standard define that invocation counter must between given range. */
    /* The server can validate IC using svr_validInvocationCounter method. */
    /*#define DLMS_INVOCATION_COUNTER_VALIDATOR */

    /* Server notifies invalid authentication error. */
    /* #define DLMS_NOTIFY_AUTHENTICATION_ERROR */

    /*Security Suite 1 is used. */
    /* #define DLMS_SECURITY_SUITE_1 */

    /*Security Suite 2 is used. */
    /*#define DLMS_SECURITY_SUITE_2 */

    /* Meter can return a list of supported access selectors in the association view. */
    /* Empty list is returned if this is not defined. */
    /* #define DLMS_USE_ACCESS_SELECTOR */

    /* Defined when the external AES Hardware Security Module using is used. */
    /* The application must implement methods. */
    /* Called to encrypt the data using external AES Hardware Security Module.*/
    /* extern int gx_hsmAesEncrypt(const DLMS_AES aes, */
    /* const unsigned char* data, */
    /* const unsigned char* secret, */
    /* unsigned char* output); */
    /*Called to decrypt the data using external AES Hardware Security Module.*/
    /* extern int gx_hsmAesDecrypt(const DLMS_AES aes, */
    /* const unsigned char* data, */
    /* const unsigned char* secret, */
    /* unsigned char* output); */
    /* Add DLMS_IGNORE_AES is AES table is not needed. */
    /*#define DLMS_USE_AES_HARDWARE_SECURITY_MODULE */

    /* Defined when the external CRC Hardware Security Module is used. */
    /* The application must implement this method. */
    /* extern uint16_t gx_hsmCrc(const unsigned char* data, const uint16_t length); */
    /* #define DLMS_USE_CRC_HARDWARE_SECURITY_MODULE */

    /* #define DLMS_MULTIPLE_ASSOCIATION_VIEWS */
    /* Defined when multiple associations are shown in the association view. */
    /* In default, only currect association is included to the association view. */

    /* #define DLMS_WRITE_MULTIPLE_DATABLOCKS */
    /* Used when the client sends data larger than the allowed PDU size. */
    /* The meter is capable of writing such data directly to flash memory. */

    /* #define DLMS_CUSTOM_PDU */
    /* Used when the Custom PDUs are used. Some DLMS sub standards need this,  */
    /* ex. DLMS-COSEM for Smart Meters in Spain. */

    /* #define DLMS_IGNORE_COAP_SETUP */
    /* #define DLMS_IGNORE_COAP_DIAGNOSTIC */
    /* #define DLMS_IGNORE_LTE_MONITORING */
    /* #define DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
    /* #define DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
    /* #define DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
    /* #define DLMS_IGNORE_MBUS_DIAGNOSTIC */
    /* #define DLMS_IGNORE_MBUS_PORT_SETUP */
    /* #define DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
    /* #define DLMS_IGNORE_SFSK_MAC_COUNTERS */
    /* #define DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
    /* #define DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
    /** Define to exclude IEC 61334-4-32 LLC Setup (class 55, versions 0 and 1). */
    /* #define DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP */
    /* #define DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */

    /* #define DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
    /* #define DLMS_IGNORE_SENSOR_MANAGER */
    /* #define DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
    /* #define DLMS_IGNORE_ATTESTATION */

    /* #define DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION */
    /* #define DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP */
    /* #define DLMS_IGNORE_ISO_IEC_14908_STATUS */
    /* #define DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC */
    /* #define DLMS_IGNORE_HS_PLC_MAC_SETUP */
    /* #define DLMS_IGNORE_HS_PLC_CPAS_SETUP */
    /* #define DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP */
    /* #define DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP */
    /* #define DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS */
    /* #define DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP */
    /* #define DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP */

    /* #define DLMS_IGNORE_WI_SUN_SETUP */
    /* #define DLMS_IGNORE_WI_SUN_DIAGNOSTIC */
    /* #define DLMS_IGNORE_RPL_DIAGNOSTIC */
    /* #define DLMS_IGNORE_MPL_DIAGNOSTIC */
    /* #define DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP */
    /* #define DLMS_IGNORE_SCHC_LPWAN_SETUP */
    /* #define DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC */
    /* #define DLMS_IGNORE_LORA_WAN_SETUP */
    /* #define DLMS_IGNORE_LORA_WAN_DIAGNOSTIC */

    /* #define DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

    /** Define to enable compression support. */
    /* #define USE_COMPRESSION */
#ifdef ARDUINO
/*/////////////////////////////////////////////////////////////////////////// */
/*If Arduino is used. */
#include "../ArduinoIgnore.h"
/*/////////////////////////////////////////////////////////////////////////// */
#endif /*ARDUINO */

#ifdef ARDUINO_ARCH_AVR
/*/////////////////////////////////////////////////////////////////////////// */
/*If Arduino is used. */
#include "../ArduinoIgnore.h"
#define DLMS_IGNORE_IP6_SETUP
#define DLMS_USE_EPOCH_TIME
#define DLMS_IGNORE_NOTIFY
#define GX_DLMS_MICROCONTROLLER
#define DLMS_IGNORE_HIGH_SHA256
#define DLMS_IGNORE_HIGH_SHA1
#define DLMS_IGNORE_HIGH_MD5
#define USE_PROGMEM
/*/////////////////////////////////////////////////////////////////////////// */
#endif /*ARDUINO_ARCH_AVR */

#ifdef ARDUINO_ARCH_ESP32
/*/////////////////////////////////////////////////////////////////////////// */
/*If Arduino ESP32 is used. */
#include "../ArduinoIgnore.h"
#define DLMS_IGNORE_IP6_SETUP
#define DLMS_USE_EPOCH_TIME
#define DLMS_IGNORE_NOTIFY
#define GX_DLMS_MICROCONTROLLER
#define DLMS_IGNORE_HIGH_SHA256
#define DLMS_IGNORE_HIGH_SHA1
#define DLMS_IGNORE_HIGH_MD5
/*/////////////////////////////////////////////////////////////////////////// */
#endif /*ARDUINO_ARCH_ESP32 */

#ifdef ARDUINO_ARCH_ESP8266
/*/////////////////////////////////////////////////////////////////////////// */
/*If Arduino ESP is used. */
#include "../ArduinoIgnore.h"
#define ESP_PLATFORM
#define DLMS_IGNORE_IP6_SETUP
#define DLMS_USE_EPOCH_TIME
#define DLMS_IGNORE_NOTIFY
#define GX_DLMS_MICROCONTROLLER
#define DLMS_IGNORE_HIGH_SHA256
#define DLMS_IGNORE_HIGH_SHA1
#define DLMS_IGNORE_HIGH_MD5
/*/////////////////////////////////////////////////////////////////////////// */
#endif /*ARDUINO_ARCH_ESP8266 */

/* Use the same class versions in all translation units. Lower versions omit
 * newer fields from public structures. Rebuild consumers after changing them. */
/** Default Auto Answer version (0-2). Version 2 enables allowed callers. */
#ifndef DLMS_AUTO_ANSWER_VERSION
#define DLMS_AUTO_ANSWER_VERSION 2
#endif
#if DLMS_AUTO_ANSWER_VERSION < 0 || DLMS_AUTO_ANSWER_VERSION > 2
#error DLMS_AUTO_ANSWER_VERSION must be in the range 0-2.
#endif

/** Default M-Bus Client version (0-2). Version 2 enables invocation status and configuration extension. */
#ifndef DLMS_MBUS_CLIENT_VERSION
#define DLMS_MBUS_CLIENT_VERSION 2
#endif
#if DLMS_MBUS_CLIENT_VERSION < 0 || DLMS_MBUS_CLIENT_VERSION > 2
#error DLMS_MBUS_CLIENT_VERSION must be in the range 0-2.
#endif

/** Default G3-PLC MAC Setup version (0-4). Version 4 enables attributes 27-29. */
#ifndef DLMS_G3_PLC_MAC_SETUP_VERSION
#define DLMS_G3_PLC_MAC_SETUP_VERSION 4
#endif
#if DLMS_G3_PLC_MAC_SETUP_VERSION < 0 || DLMS_G3_PLC_MAC_SETUP_VERSION > 4
#error DLMS_G3_PLC_MAC_SETUP_VERSION must be in the range 0-4.
#endif

/** Default G3-PLC 6LoWPAN version (0-4). Version 4 enables attributes 24-40. */
#ifndef DLMS_G3_PLC_6LO_WPAN_VERSION
#define DLMS_G3_PLC_6LO_WPAN_VERSION 4
#endif
#if DLMS_G3_PLC_6LO_WPAN_VERSION < 0 || DLMS_G3_PLC_6LO_WPAN_VERSION > 4
#error DLMS_G3_PLC_6LO_WPAN_VERSION must be in the range 0-4.
#endif

/** Default Parameter Monitor version (0-1). Version 1 enables attributes 5-8. */
#ifndef DLMS_PARAMETER_MONITOR_VERSION
#define DLMS_PARAMETER_MONITOR_VERSION 1
#endif
#if DLMS_PARAMETER_MONITOR_VERSION < 0 || DLMS_PARAMETER_MONITOR_VERSION > 1
#error DLMS_PARAMETER_MONITOR_VERSION must be in the range 0-1.
#endif

/** Default Compact Data version (0-1). Version 1 enables capture restrictions. */
#ifndef DLMS_COMPACT_DATA_VERSION
#define DLMS_COMPACT_DATA_VERSION 1
#endif
#if DLMS_COMPACT_DATA_VERSION < 0 || DLMS_COMPACT_DATA_VERSION > 1
#error DLMS_COMPACT_DATA_VERSION must be in the range 0-1.
#endif

/**
 * Highest compiled Push Setup version and default version of new objects (0-3).
 * Version 0 includes attributes 1-7; version 1 adds 8-10 and capture restrictions;
 * version 2 adds 11-13, capture columns and structured repetition delay.
 * Version 3 requires 32-bit entry indices. Versions 1 and 2 also accept legacy 16-bit pairs.
 * Older object versions remain usable. Newer versions return INVALID_PARAMETER
 * from COSEM GET/SET. Select independently of Association Logical Name.
 * Version 0 omits capture option storage from gxPushSetup.
 */
#ifndef DLMS_PUSH_SETUP_VERSION
#define DLMS_PUSH_SETUP_VERSION 3
#endif

/**
 * Define DLMS_IEC_61334_REPLY_STATUS_LIST consistently across the library and
 * its consumers to store pending replies in attribute 3 of class 55 version 1. This adds one
 * owned variant to gxIec61334432LlcSetup. Attribute 2 works without it.
 */
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST) && (defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES))
#error DLMS_IEC_61334_REPLY_STATUS_LIST requires dynamic variant storage.
#endif

#if DLMS_PUSH_SETUP_VERSION < 0 || DLMS_PUSH_SETUP_VERSION > 3
#error DLMS_PUSH_SETUP_VERSION must be 0, 1, 2 or 3.
#endif

/**
 * Highest compiled Association Logical Name version and default for new objects
 * (0-3). Version 0 includes attributes 1-8 and methods 1-4; version 1 adds the
 * security setup reference; version 2 adds users and methods 5-6; version 3
 * selects protected access rights. Select independently of Push Setup.
 * Public structure layouts are retained. Apply the same defines to all units.
 */
#ifndef DLMS_ASSOCIATION_LOGICAL_NAME_VERSION
#define DLMS_ASSOCIATION_LOGICAL_NAME_VERSION 2
#endif

#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION < 0 || DLMS_ASSOCIATION_LOGICAL_NAME_VERSION > 3
#error DLMS_ASSOCIATION_LOGICAL_NAME_VERSION must be 0, 1, 2 or 3.
#endif

#ifdef __cplusplus
}
#endif

#endif /*GXIGNORE_H */
