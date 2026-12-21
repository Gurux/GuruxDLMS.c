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

/**
 * @file gxobjects.h
 * @brief COSEM interface classes, attributes and action parameter descriptions.
 *
 * Attribute and action indices are one-based. Attribute 1 is inherited from
 * gxObject::logicalName. Structured attributes may be represented by several
 * C members. Availability and access rights depend on the object version and
 * association. Action parameter descriptions describe the COSEM request;
 * parameterless actions still use the dummy scalar required by the protocol.
 *
 * Descriptions follow the local Gurux.Documenter component help. Where that
 * help omits action parameters, the current action handlers supply the C
 * encoding details. Notes identify classes with missing dispatcher support.
 */

#ifndef GXOBJECTS_H
#define GXOBJECTS_H

#include "gxcompiler.h"

#include "gxignore.h"
#include "gxint.h"
#if defined(_WIN32) || defined(_WIN64) /*Windows includes */
#include <ws2tcpip.h>
#else /*Linux includes. */
#ifndef DLMS_IGNORE_IP6_SETUP
#if __has_include(<netinet/in.h>)
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#else
typedef struct in6_addr
{
    union
    {
        unsigned char Byte[16];
        uint16_t Word[8];
    } u;
} IN6_ADDR, *PIN6_ADDR;
#endif /*__STDC_VERSION__ >= 199901L */
#define IN6_ADDR struct in6_addr

#endif /*DLMS_IGNORE_IP6_SETUP */
#endif
#include "enums.h"
#include "variant.h"
#include "date.h"
#include "gxarray.h"
#include "gxkey.h"
#include "gxdefine.h"

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "privateKey.h"
#include "gx509Certificate.h"
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */

#ifdef __cplusplus
extern "C"
{
#endif
    typedef enum
    {
        /*
         * Write attribute.
         */
        DLMS_SCRIPT_ACTION_TYPE_WRITE = 1,
        /*
         * Execute specific method
        */
        DLMS_SCRIPT_ACTION_TYPE_EXECUTE = 2
    } DLMS_SCRIPT_ACTION_TYPE;

    typedef enum
    {
        /*
         First in first out
         When circle buffer is full first item is removed.
        */
        DLMS_SORT_METHOD_FIFO = 1,
        /*
         Last in first out.
         When circle buffer is full last item is removed.
        */
        DLMS_SORT_METHOD_LIFO = 2,
        /*
         Largest is first.
        */
        DLMS_SORT_METHOD_LARGEST = 3,
        /*
         Smallest is first.
        */
        DLMS_SORT_METHOD_SMALLEST = 4,
        /*
         Nearst to zero is first.
        */
        DLMS_SORT_METHOD_NEAREST_TO_ZERO = 5,
        /*
         Farest from zero is first.
        */
        DLMS_SORT_METHOD_FAREST_FROM_ZERO = 6
    } DLMS_SORT_METHOD;

    typedef enum
    {
        /*/ Not defined */
        DLMS_CLOCK_BASE_NONE,
        /*/ Internal Crystal */
        DLMS_CLOCK_BASE_CRYSTAL,
        /*/ Mains frequency 50 Hz, */
        DLMS_CLOCK_BASE_FREQUENCY_50,
        /*/ Mains frequency 60 Hz, */
        DLMS_CLOCK_BASE_FREQUENCY_60,
        /*/ Global Positioning System. */
        DLMS_CLOCK_BASE_GPS,
        /*/ Radio controlled. */
        DLMS_CLOCK_BASE_RADIO
    } DLMS_CLOCK_BASE;

    typedef enum
    {
        /*
         * The device never connects.
         */
        DLMS_AUTO_CONNECT_MODE_NO_AUTO_CONNECT = 0,
        /*
         * Auto dialling allowed anytime,
        */
        DLMS_AUTO_CONNECT_MODE_AUTO_DIALLING_ALLOWED_ANYTIME = 1,
        /*
         * Auto dialling allowed within the validity time of the calling window.
        */
        DLMS_AUTO_CONNECT_MODE_AUTO_DIALLING_ALLOWED_CALLING_WINDOW = 2,
        /*
         * Regular auto dialling allowed within the validity time
         * of the calling window; alarm initiated auto dialling allowed anytime,
        */
        DLMS_AUTO_CONNECT_MODE_REGULAR_AUTO_DIALLING_ALLOWED_CALLING_WINDOW = 3,
        /*
         * SMS sending via Public Land Mobile Network (PLMN),
        */
        DLMS_AUTO_CONNECT_MODE_SMS_SENDING_PLMN = 4,
        /*
         * SMS sending via PSTN.
        */
        DLMS_AUTO_CONNECT_MODE_SMS_SENDING_PSTN = 5,
        /*
         * Email sending.
        */
        DLMS_AUTO_CONNECT_MODE_EMAIL_SENDING = 6,
        /*
        * The device is permanently connected to the communication network.
        */
        DLMS_AUTO_CONNECT_MODE_PERMANENTLY_CONNECT = 101,
        /*
        * The device is permanently connected to the communication network. No
        * connection possible outside the calling window.
        */
        DLMS_AUTO_CONNECT_MODE_CONNECT_WITH_CALLING_WINDOW = 102,
        /*
        * The device is permanently connected to the communication network.
        * Connection is possible as soon as the connect method is invoked.
        */
        DLMS_AUTO_CONNECT_MODE_CONNECT_INVOKED = 103,
        /*
        * The device is usually disconnected. It connects to the communication
        * network as soon as the connect method is invoked
        */
        DLMS_AUTO_CONNECT_MODE_DISCONNECT_CONNECT_INVOKED = 104,
        /*
        * (200..255) manufacturer specific modes
        */
        DLMS_AUTO_CONNECT_MODE_MANUFACTURE_SPESIFIC = 200
    } DLMS_AUTO_CONNECT_MODE;

    typedef enum
    {
        DLMS_AUTO_ANSWER_STATUS_INACTIVE = 0,
        DLMS_AUTO_ANSWER_STATUS_ACTIVE = 1,
        DLMS_AUTO_ANSWER_STATUS_LOCKED = 2
    } DLMS_AUTO_ANSWER_STATUS;

    typedef enum
    {
        /* Line dedicated to the device. */
        DLMS_AUTO_ANSWER_MODE_DEVICE = 0,
        /* Shared line management with a limited number of calls allowed. Once the number of calls is reached, */
        /* the window status becomes inactive until the next start date, whatever the result of the call, */
        DLMS_AUTO_ANSWER_MODE_CALL = 1,
        /* Shared line management with a limited number of successful calls allowed. Once the number of */
        /*// successful communications is reached, the window status becomes inactive until the next start date, */
        DLMS_AUTO_ANSWER_MODE_CONNECTED = 2,
        /* Currently no modem connected. */
        DLMS_AUTO_ANSWER_MODE_NONE = 3
    } DLMS_AUTO_ANSWER_MODE;

    /*
     Defines the protocol used by the meter on the port.
    */
    typedef enum
    {
        /*
         Protocol according to IEC 62056-21 (modes A-E),
        */
        DLMS_OPTICAL_PROTOCOL_MODE_DEFAULT = 0,
        /*
         Protocol according to IEC 62056-46.
         Using this enumeration value all other attributes of this IC are not applicable.
        */
        DLMS_OPTICAL_PROTOCOL_MODE_NET = 1,
        /*
         Protocol not specified. Using this enumeration value,
         ProposedBaudrate is used for setting the communication speed on the port.
         All other attributes are not applicable.
        */
        DLMS_OPTICAL_PROTOCOL_MODE_UNKNOWN = 2
    } DLMS_OPTICAL_PROTOCOL_MODE;

    typedef enum
    {
        /*
         Minimium time is 20 ms.
        */
        DLMS_LOCAL_PORT_RESPONSE_TIME_20_MS = 0,
        /*
         Minimium time is 200 ms.
        */
        DLMS_LOCAL_PORT_RESPONSE_TIME_200_MS = 1
    } DLMS_LOCAL_PORT_RESPONSE_TIME;

    /*
     *
     * Defines the baud rates.
     */
    typedef enum
    {
        /*
        Baudrate is 300.
        */
        DLMS_BAUD_RATE_300 = 0,
        /*
         Baudrate is 600.
        */
        DLMS_BAUD_RATE_600,
        /*
         Baudrate is 1200.
        */
        DLMS_BAUD_RATE_1200,
        /*
         Baudrate is 2400.
        */
        DLMS_BAUD_RATE_2400,
        /*
         Baudrate is 4800.
        */
        DLMS_BAUD_RATE_4800,
        /*
         Baudrate is 9600.
        */
        DLMS_BAUD_RATE_9600,
        /*
         Baudrate is 19200.
        */
        DLMS_BAUD_RATE_19200,
        /*
         Baudrate is 38400.
        */
        DLMS_BAUD_RATE_38400,
        /*
         Baudrate is 57600.
        */
        DLMS_BAUD_RATE_57600,
        /*
         Baudrate is 115200.
        */
        DLMS_BAUD_RATE_115200
    } DLMS_BAUD_RATE;

    typedef enum
    {
        /*
         * The output_state is set to false and the consumer is disconnected.
         */
        DLMS_CONTROL_STATE_DISCONNECTED = 0,
        /*
         * The output_state is set to 1 and the consumer is connected.
        */
        DLMS_CONTROL_STATE_CONNECTED,
        /*
         * The output_state is set to false and the consumer is disconnected.
        */
        DLMS_CONTROL_STATE_READY_FOR_RECONNECTION
    } DLMS_CONTROL_STATE;

    /*
     * Configures the behaviour of the disconnect control object for all
    triggers, i.e. the possible state transitions.
     */
    typedef enum
    {
        /*
         * The disconnect control object is always in 'connected' state,
        */
        DLMS_CONTROL_MODE_NONE = 0,
        /*
         * Disconnection: Remote (b, c), manual (f), local (g)
         * Reconnection: Remote (d), manual (e).
        */
        DLMS_CONTROL_MODE_MODE_1,
        /*
         * Disconnection: Remote (b, c), manual (f), local (g)
         * Reconnection: Remote (a), manual (e).
        */
        DLMS_CONTROL_MODE_MODE_2,
        /*
         * Disconnection: Remote (b, c), manual (-), local (g)
         * Reconnection: Remote (d), manual (e).
        */
        DLMS_CONTROL_MODE_MODE_3,
        /*
         * Disconnection: Remote (b, c), manual (-), local (g)
         * Reconnection: Remote (a), manual (e)
        */
        DLMS_CONTROL_MODE_MODE_4,
        /*
         * Disconnection: Remote (b, c), manual (f), local (g)
         * Reconnection: Remote (d), manual (e), local (h),
        */
        DLMS_CONTROL_MODE_MODE_5,
        /*
         * Disconnection: Remote (b, c), manual (-), local (g)
         * Reconnection: Remote (d), manual (e), local (h)
        */
        DLMS_CONTROL_MODE_MODE_6,
        /*
         * Disconnection: Remote(b, c), manual(-), local(g)
         * Reconnection: Remote (a, i), manual (e), local (h)
         */
        DLMS_CONTROL_MODE_MODE_7
    } DLMS_CONTROL_MODE;

    /*
    PPP Authentication Type
     */
    typedef enum
    {
        /*
         No authentication.
        */
        DLMS_PPP_AUTHENTICATION_TYPE_NONE = 0,
        /*
         PAP Login
        */
        DLMS_PPP_AUTHENTICATION_TYPE_PAP = 1,
        /*
         CHAP-algorithm
        */
        DLMS_PPP_AUTHENTICATION_TYPE_CHAP = 2
    } DLMS_PPP_AUTHENTICATION_TYPE;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_DESTINATION_LENGTH];
        uint16_t size;
    } gxDestination;
#endif /*DLMS_IGNORE_MALLOC */

    /*Access modes are saved structure because they are not needed on server side and we want to save memory. */
    /*
    ---------------------------------------------------------------------------
    */
    typedef struct
    {
        gxByteBuffer attributeAccessModes;
        gxByteBuffer methodAccessModes;
    } gxAccess;

    typedef struct
    {
        uint16_t objectType;
        unsigned char version;
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
        uint16_t shortName;
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
        /**
         * @brief Attribute 1: six-octet logical name (OBIS code) identifying this object instance.
         */
        unsigned char logicalName[6];
        gxAccess *access;
    } gxObject;

    /*Returns object's logical name. */
    const unsigned char *obj_getLogicalName(gxObject *target);

    typedef struct
    {
        gxObject *key;
        unsigned char value;
    } gxListItem;

    typedef struct
    {
        gxObject **data;
        uint16_t capacity;
        uint16_t size;
#if !(defined(GX_DLMS_MICROCONTROLLER) || defined(DLMS_IGNORE_MALLOC))
        uint16_t position;
#endif /*!(defined(GX_DLMS_MICROCONTROLLER) || defined(DLMS_IGNORE_MALLOC)) */
    } objectArray;

#include "gxdata.h"

#include "gxregister.h"

#include "gxextendedregister.h"

#include "gxdemandregister.h"

#ifdef DLMS_IGNORE_OBJECT_POINTERS
    typedef struct
    {
        uint16_t objectType;
        unsigned char logicalName[6];
    } gxObjectDefinition;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

#include "gxregisteractivation.h"

#if !(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA) && defined(DLMS_IGNORE_PUSH_SETUP) && defined(DLMS_IGNORE_PARAMETER_MONITOR))
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSProfileGeneric */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCompactData */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSParameterMonitor */
    typedef struct
    {
        signed char attributeIndex;
        uint16_t dataIndex;
#ifdef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char logicalName[6];
        uint16_t objectType;
#else
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxObject *target;
#endif /*defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) */
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    } gxTarget;

    /*--------------------------------------------------------------------------- */
    /*deprecated: User gxTarget instead of gxCaptureObject. */
    typedef struct
    {
        char attributeIndex;
        uint16_t dataIndex;
    } gxCaptureObject;

#endif /*!(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA) && defined(DLMS_IGNORE_PUSH_SETUP) && defined(DLMS_IGNORE_PARAMETER_MONITOR)) */

#include "gxprofilegeneric.h"

#include "gxclock.h"

#include "gxscripttable.h"

#include "gxschedule.h"

#include "gxspecialdaystable.h"

#include "gxsecuritysetup.h"

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        /*User ID. */
        unsigned char id;
        /*User name */
        char name[MAX_USER_NAME_LENGTH];
    } gxUser;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationShortName
    */
#include "gxassociationshortname.h"

#include "gxassociationlogicalname.h"

#include "gxsapassignment.h"

#include "gximagetransfer.h"

#include "gxlocalportsetup.h"

#include "gxactivitycalendar.h"

#if !(defined(DLMS_IGNORE_LIMITER) && defined(DLMS_IGNORE_REGISTER_MONITOR) && defined(DLMS_IGNORE_ARBITRATOR))
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterMonitor
    */
    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxScriptTable *script;
#else
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        uint16_t scriptSelector;
    } gxActionItem;

#endif /* Shared action items: Limiter, Register Monitor and Arbitrator. */

#include "gxregistermonitor.h"

#include "gxactionschedule.h"

#include "gxiechdlcsetup.h"

#include "gxiectwistedpairsetup.h"

#include "gxmbusslaveportsetup.h"

#include "gxmbusdiagnostic.h"

#include "gxmbusportsetup.h"

#include "gxutilitytables.h"

#include "gxmodemconfiguration.h"

    typedef struct
    {
        gxtime first;
        gxtime second;
    } gxTimePair;

#include "gxautoanswer.h"

#include "gxautoconnect.h"

#include "gxtcpudpsetup.h"

#include "gxip4setup.h"

#include "gxip6setup.h"

#include "gxmacaddresssetup.h"

#include "gxpppsetup.h"

#include "gxgprssetup.h"

#include "gxsmtpsetup.h"

#include "gxgsmdiagnostic.h"

#include "gxregistertable.h"

#include "gxstatusmapping.h"

#include "gxdisconnectcontrol.h"

#include "gxlimiter.h"

#include "gxmbusclient.h"

    typedef enum
    {
        DLMS_PROTECTION_TYPE_AUTHENTICATION = 1,
        DLMS_PROTECTION_TYPE_ENCRYPTION = 2,
        DLMS_PROTECTION_TYPE_AUTHENTICATION_ENCRYPTION = 3
    } DLMS_PROTECTION_TYPE;

#include "gxpushsetup.h"

#include "gxparametermonitor.h"

#include "gxwirelessmodeqchannel.h"

#include "gxmbusmasterportsetup.h"

    /*Global key types. */
    typedef enum
    {
        /*
        * Global unicast encryption key. <br>
        * Client and server uses this message to send Ephemeral Public Key to other
        * party.
        */
        DLMS_GLOBAL_KEY_TYPE_UNICAST_ENCRYPTION,
        /*
         * Global broadcast encryption key.
        */
        DLMS_GLOBAL_KEY_TYPE_BROADCAST_ENCRYPTION,
        /*
         * Authentication key.
        */
        DLMS_GLOBAL_KEY_TYPE_AUTHENTICATION,
        /*
         * Key Encrypting Key, also known as Master key.
        */
        DLMS_GLOBAL_KEY_TYPE_KEK
    } DLMS_GLOBAL_KEY_TYPE;

#ifndef DLMS_IGNORE_DATA_PROTECTION
    typedef enum
    {
        /*Used with identified_key_info_options. */
        DLMS_KEY_INFO_TYPE_IDENTIFIED_KEY = 0,
        /*Used with wrapped_key_info_options. */
        DLMS_KEY_INFO_TYPE_WRAPPED_KEY = 1,
        /*Used with agreed_key_info_options. */
        DLMS_KEY_INFO_TYPE_AGREED_KEY = 2
    } DLMS_KEY_INFO_TYPE;

    typedef enum
    {
        DLMS_IDENTIFIED_KEY_INFO_OPTIONS_GLOBAL_UNICAST_ENCRYPTION_KEY = 0,
        DLMS_IDENTIFIED_KEY_INFO_OPTIONS_GLOBAL_BROADCAST_ENCRYPTION_KEY = 1
    } DLMS_IDENTIFIED_KEY_INFO_OPTIONS;

    typedef enum
    {
        DLMS_RESTRICTION_TYPE_NONE = 0,
        /*Restriction by date. */
        DLMS_RESTRICTION_TYPE_DATE = 1,
        /*Restriction by entry. */
        DLMS_RESTRICTION_TYPE_ENTRY = 2
    } DLMS_RESTRICTION_TYPE;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMS
    */
    typedef struct
    {
        unsigned char id;
        /*Key ciphered data. */
        gxByteBuffer data;
    } gxWrappedKeyInfoOptions;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMS
    */
    typedef struct
    {
        gxByteBuffer parameters;
        gxByteBuffer cipheredData;
    } gxAgreedKeyInfoOptions;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMS
    */
    typedef struct
    {
        DLMS_KEY_INFO_TYPE type;
        DLMS_IDENTIFIED_KEY_INFO_OPTIONS identifiedOptions;
        gxWrappedKeyInfoOptions wrappedKeyoptions;
        gxAgreedKeyInfoOptions agreedOptions;
    } gxKeyinfo;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMS
    */
    typedef struct
    {
        /*Transaction id. */
        gxByteBuffer id;
        /*Originator_system_title */
        gxByteBuffer originator;
        /*Recipient System title. */
        gxByteBuffer recipient;
        /*Other information */
        gxByteBuffer information;
        gxKeyinfo info;
    } gxProtectionOptions;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMS
    */
    typedef struct
    {
        DLMS_PROTECTION_TYPE type;
        gxProtectionOptions options;
    } gxProtectionParameter;

#endif /*DLMS_IGNORE_DATA_PROTECTION */

#include "gxevent.h"

#include "gxzigbeesasstartup.h"

#include "gxzigbeesasjoin.h"

#include "gxzigbeesasapsfragmentation.h"

#include "gxdataprotection.h"

#include "gxaccount.h"

#include "gxcredit.h"

#include "gxcharge.h"

#include "gxtokengateway.h"

#include "gxzigbeenetworkcontrol.h"

#include "gxllcsscssetup.h"

#include "gxprimenbofdmplcphysicallayercounters.h"

#include "gxprimenbofdmplcmacsetup.h"

#include "gxprimenbofdmplcmacfunctionalparameters.h"

#include "gxprimenbofdmplcmaccounters.h"

#include "gxprimenbofdmplcmacnetworkadministrationdata.h"

#include "gxprimenbofdmplcapplicationsidentification.h"

#include "gxg3plcmaclayercounters.h"

#include "gxg3plcmacsetup.h"

#include "gxg3plc6lowpan.h"

#include "gxfunctioncontrol.h"

#include "gxarraymanager.h"

#include "gxcompactdata.h"

#include "gxarbitrator.h"

#include "gxiec8802llctype1setup.h"
#include "gxiec8802llctype2setup.h"

#include "gxiec8802llctype3setup.h"

#include "gxsfskactiveinitiator.h"

#include "gxfskmaccounters.h"

#include "gxsfskmacsynchronizationtimeouts.h"

#include "gxsfskphymacsetup.h"

#include "gxiec61334432llcsetup.h"

#include "gxsfskreportingsystemlist.h"

#include "gxltemonitoring.h"

#include "gxntpsetup.h"

#include "gxtariffplan.h"

    void obj_clear(gxObject *object);
#ifndef DLMS_IGNORE_NTP_SETUP
    int obj_clearNtpSetupKeys(gxArray *arr);
#endif

#ifndef DLMS_IGNORE_PUSH_SETUP
    void obj_clearPushProtectionParameter(gxPushProtectionParameters *value);
    int obj_clearPushProtectionParameters(gxArray *list);
#endif

    int obj_clearProfileGenericBuffer(gxArray *buffer);

    int obj_clearSapList(gxArray *buffer);

#if !(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA) && defined(DLMS_IGNORE_PUSH_SETUP))
    int obj_clearPushObjectList(gxArray *buffer);
    /*/////////////////////////////////////////////////////////////////////// */
    /* Clear capture object list. */
    /* */
    /* captureObjects: List of objects to clear. */
    int obj_clearProfileGenericCaptureObjects(gxArray *captureObjects);
#endif /*!(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA)) */

    int obj_clearSeasonProfile(gxArray *list);

    int obj_clearWeekProfileTable(gxArray *list);

    int obj_clearDayProfileTable(gxArray *list);

    int obj_clearRegisterMonitorActions(gxArray *list);

    int obj_clearModemConfigurationInitialisationStrings(gxArray *list);

    int obj_clearScheduleEntries(gxArray *list);
    int obj_clearScriptTable(gxArray *list);

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
    int obj_clearCertificates(gxArray *list);
#endif /*defined(DLMS_SECURITY_SUITE_1) ||defined(DLMS_SECURITY_SUITE_2)  */

#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES))
    int obj_clearRegisterActivationAssignment(objectArray *list);
#else
int obj_clearRegisterActivationAssignment(gxArray *list);
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC)) */

    int obj_clearRegisterActivationMaskList(gxArray *list);

    int obj_clearIP4SetupOptions(gxArray *list);

    int obj_clearPPPSetupIPCPOptions(gxArray *list);
    int obj_clearPPPSetupLCPOptions(gxArray *list);

    int obj_clearActiveDevices(gxArray *list);

    /*Clear bit array list. */
    int obj_clearBitArrayList(gxArray *list);

    /*Clear variant array list. */
    int obj_clearVariantList(gxArray *list);

    int obj_clearChargeTables(gxArray *list);

    int obj_clearCreditChargeConfigurations(gxArray *list);

    int obj_clearTokenGatewayConfigurations(gxArray *list);

    /**
     * Return the number of COSEM attributes for the object version.
     * @param object Initialized, non-NULL object.
     * @return Attribute count, or zero for an unknown class or an Association
     * LN/Push version newer than the compiled version. Does not modify state.
     */
    unsigned char obj_attributeCount(
        gxObject *object);

    /**
     * Return the number of COSEM methods for the object version.
     * @param object Initialized, non-NULL object.
     * @return Method count, or zero for classes without methods, unknown classes,
     * or Association LN/Push versions newer than the compiled version.
     */
    unsigned char obj_methodCount(
        gxObject *object);

    int obj_getAttributeIndexToRead(
        gxObject *object,
        gxByteBuffer *ba);

    /*Returns collection of attributes to read. */
    int obj_getAttributeIndexToRead(
        gxObject *object,
        gxByteBuffer *ba);

#ifndef DLMS_IGNORE_DATA_PROTECTION
    void clear_ProtectionParameter(gxProtectionParameter *target);
    void init_ProtectionParameter(gxProtectionParameter *target);
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
    int obj_clearParametersList(gxArray *buffer);
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

    int obj_clearCertificateInfo(gxArray *arr);

    /*Clear user list. */
    int obj_clearUserList(
        gxArray *list);

    /*Clear neighbour table. */
    int obj_clearNeighbourTable(
        gxArray *list);

    /*Clear available switches. */
    int obj_clearAvailableSwitches(
        gxArray *list);

#if !defined(DLMS_IGNORE_MBUS_CLIENT) && !defined(DLMS_IGNORE_MALLOC)
    /**
     * Release all owned DIB and VIB buffers in an initialized M-Bus capture list.
     * @param list Capture definition to reset, ready for reuse on return.
     */
    void obj_clearMBusCaptureDefinition(gxArray *list);

    /**
     * Append an empty pair of owned octet strings to an initialized capture list.
     * @param list M-Bus capture definition. Release with obj_clearMBusCaptureDefinition.
     * @param dib Receives the borrowed data information buffer on success.
     * @param vib Receives the borrowed value information buffer on success.
     * @return Zero on success, or an allocation or array error. No pair is added on failure.
     */
    int obj_addMBusCaptureDefinition(gxArray *list, gxByteBuffer **dib, gxByteBuffer **vib);
#endif

    /*Clear byte buffer list. */
    int obj_clearByteBufferList(
        gxArray *list);

#include "gxcoapsetup.h"
#include "gxcoapdiagnostic.h"

#include "gxmeasurementdatamonitoring.h"
#include "gxsensormanager.h"
#include "gxiec6205541attributes.h"
#include "gxattestation.h"

#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    typedef struct
    {
        uint16_t shortAddress;
        unsigned char forwardLqi;
        unsigned char reverseLqi;
        unsigned char dutyCycle;
        unsigned char forwardTxPowerOffset;
        unsigned char reverseTxPowerOffset;
        unsigned char posValidTime;
        uint16_t slotNumber;
        unsigned char offset;
        unsigned char clockDrift;
        unsigned char timingAccuracy;
        unsigned char reverseLqiValidTime;
    } gxHybridRfPosEntry;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    typedef struct
    {
        uint16_t destinationAddress;
        uint16_t nextHopAddress;
        uint16_t routeCost;
        unsigned char hopCount;
        unsigned char weakLinkCount;
        uint16_t validTime;
        unsigned char mediaType;
        unsigned char isRouter;
    } gxHybridRoutingTable;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    typedef struct
    {
        uint16_t blacklistedNeighbourAddress;
        uint16_t validTime;
        unsigned char mediaType;
    } gxHybridBlacklistEntry;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    typedef struct
    {
        unsigned char kq;
        unsigned char kh;
        unsigned char krt;
        unsigned char kdc;
    } gxHybridRoutingConfiguration;
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    typedef enum
    {
        DLMS_HS_PLC_ENCRYPTION_MODE_AES128 = 0,
        DLMS_HS_PLC_ENCRYPTION_MODE_RESERVED = 1
    } DLMS_HS_PLC_ENCRYPTION_MODE;
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    typedef enum
    {
        DLMS_HS_PLC_IP_HEADER_COMPRESSION_IPV4 = 0,
        DLMS_HS_PLC_IP_HEADER_COMPRESSION_IPV6 = 1,
        DLMS_HS_PLC_IP_HEADER_COMPRESSION_VAN_JACOBSON = 2,
        DLMS_HS_PLC_IP_HEADER_COMPRESSION_IP_HEADER = 3,
        DLMS_HS_PLC_IP_HEADER_COMPRESSION_ROHC = 4
    } DLMS_HS_PLC_IP_HEADER_COMPRESSION;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    typedef enum
    {
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_NO_TRAFFIC = 0,
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_OTHER_TRAFFIC = 1,
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_LOW_MARGIN = 2,
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_MEDIUM_MARGIN = 3,
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_HIGH_MARGIN = 4,
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_EXPIRED_LOW_MARGIN = 5,
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_EXPIRED_MEDIUM_MARGIN = 6,
        DLMS_ISO_IEC_14908_SIGNAL_QUALITY_EXPIRED_HIGH_MARGIN = 7
    } DLMS_ISO_IEC_14908_SIGNAL_QUALITY;
    typedef enum
    {
        DLMS_ISO_IEC_14908_MODULE_STATE_INVALID = 0,
        DLMS_ISO_IEC_14908_MODULE_STATE_UNCONFIGURED = 2,
        DLMS_ISO_IEC_14908_MODULE_STATE_APPLICATIONLESS = 3,
        DLMS_ISO_IEC_14908_MODULE_STATE_CONFIGURED = 4,
        DLMS_ISO_IEC_14908_MODULE_STATE_HARD_OFFLINE = 6,
        DLMS_ISO_IEC_14908_MODULE_STATE_SOFT_OFFLINE = 12,
        DLMS_ISO_IEC_14908_MODULE_STATE_BYPASS = 140,
        DLMS_ISO_IEC_14908_MODULE_STATE_NO_REPLY = 255
    } DLMS_ISO_IEC_14908_MODULE_STATE;
#endif
#include "gxisoiec14908identification.h"
#include "gxisoiec14908protocolsetup.h"
#include "gxisoiec14908status.h"
#include "gxisoiec14908diagnostic.h"
#include "gxhsplcmacsetup.h"
#include "gxhsplccpassetup.h"
#include "gxhsplcipssassetup.h"
#include "gxhsplchdlcssassetup.h"
#include "gxg3plchybridrfmaclayercounters.h"
#include "gxg3plchybridrfmacsetup.h"
#include "gxg3plchybrid6lowpanadaptationlayersetup.h"

#if !defined(DLMS_IGNORE_WI_SUN_SETUP) || !defined(DLMS_IGNORE_WI_SUN_DIAGNOSTIC) || !defined(DLMS_IGNORE_RPL_DIAGNOSTIC) || !defined(DLMS_IGNORE_MPL_DIAGNOSTIC) || !defined(DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP) || !defined(DLMS_IGNORE_SCHC_LPWAN_SETUP) || !defined(DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC) || !defined(DLMS_IGNORE_LORA_WAN_SETUP) || !defined(DLMS_IGNORE_LORA_WAN_DIAGNOSTIC)
    /* A modem version preserves its octet-string or visible-string alternative. */
    typedef struct
    {
        unsigned char type;
        gxByteBuffer value;
    } gxNetworkVersion;
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef struct
    {
        unsigned char regulatoryDomainIdentifier;
        unsigned char operatingClassDesignator;
    } gxWiSunChannelPlan;
    void gxnet_initWiSunChannelPlan(gxWiSunChannelPlan *object);
    void gxnet_clearWiSunChannelPlan(gxWiSunChannelPlan *object);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef struct
    {
        uint16_t startChannelNumber;
        uint16_t endChannelNumber;
    } gxWiSunChannelRange;
    void gxnet_initWiSunChannelRange(gxWiSunChannelRange *object);
    void gxnet_clearWiSunChannelRange(gxWiSunChannelRange *object);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef struct
    {
        /* DLMS_DATA_TYPE_NONE, BIT_STRING, or STRUCTURE selects the active alternative. */
        unsigned char type;
        bitArray mask;
        gxArray ranges;
    } gxWiSunExcludedChannels;
    void gxnet_initWiSunExcludedChannels(gxWiSunExcludedChannels *object);
    void gxnet_clearWiSunExcludedChannels(gxWiSunExcludedChannels *object);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef struct
    {
        uint16_t numberOfChannels;
        bitArray excludedChannels;
    } gxWiSunChannelExclusions;
    void gxnet_initWiSunChannelExclusions(gxWiSunChannelExclusions *object);
    void gxnet_clearWiSunChannelExclusions(gxWiSunChannelExclusions *object);
#endif

#include "gxwisunsetup.h"

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    typedef struct
    {
        gxByteBuffer description;
        gxByteBuffer physicalAddress;
        uint32_t inOctets;
        uint32_t inUnicastPackets;
        uint32_t inNonUnicastPackets;
        uint32_t inErrors;
        uint32_t inUnknownProtocols;
        uint32_t outOctets;
        uint32_t outUnicastPackets;
        uint32_t outNonUnicastPackets;
        uint32_t outErrors;
        uint32_t outQueueLength;
    } gxWiSunInterface;
    void gxnet_initWiSunInterface(gxWiSunInterface *object);
    void gxnet_clearWiSunInterface(gxWiSunInterface *object);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    typedef struct
    {
        gxByteBuffer neighbourId;
        unsigned char neighbourType;
        unsigned char deviceRank;
        uint16_t rssi;
        uint32_t etxToParent;
    } gxWiSunNeighbour;
    void gxnet_initWiSunNeighbour(gxWiSunNeighbour *object);
    void gxnet_clearWiSunNeighbour(gxWiSunNeighbour *object);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    typedef struct
    {
        gxByteBuffer neighbourId;
        uint32_t numberOfReceptions;
        uint32_t numberOfSuccessfulTransmissions;
        uint32_t numberOfFailedTransmissions;
    } gxWiSunTransmission;
    void gxnet_initWiSunTransmission(gxWiSunTransmission *object);
    void gxnet_clearWiSunTransmission(gxWiSunTransmission *object);
#endif

#include "gxwisundiagnostic.h"

#include "gxrpldiagnostic.h"

#include "gxmpldiagnostic.h"

#include "gxzigbeetunnelsetup.h"

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    typedef struct
    {
        unsigned char fieldId;
        unsigned char fieldLength;
        unsigned char fieldPosition;
        unsigned char directionIndicator;
        /* Complete encoded AXDR CHOICE, including its type tag and compact descriptor. */
        gxByteBuffer targetValue;
        unsigned char matchingOperator;
        unsigned char compressionDecompressionAction;
    } gxSchcFieldDescriptor;
    void gxnet_initSchcFieldDescriptor(gxSchcFieldDescriptor *object);
    void gxnet_clearSchcFieldDescriptor(gxSchcFieldDescriptor *object);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    typedef struct
    {
        unsigned char ruleId;
        gxArray fieldDescriptors;
    } gxSchcCompressionRule;
    void gxnet_initSchcCompressionRule(gxSchcCompressionRule *object);
    void gxnet_clearSchcCompressionRule(gxSchcCompressionRule *object);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    typedef struct
    {
        unsigned char ruleId;
        unsigned char ruleIdLength;
        unsigned char datagramTagLength;
        unsigned char windowLength;
        unsigned char fragmentCompressedNumberLength;
        unsigned char rcsAlgorithm;
        unsigned char reliabilityMode;
        uint16_t retransmissionTimer;
        uint16_t inactivityTimer;
        unsigned char maximumAckRequests;
    } gxSchcFragmentationRule;
    void gxnet_initSchcFragmentationRule(gxSchcFragmentationRule *object);
    void gxnet_clearSchcFragmentationRule(gxSchcFragmentationRule *object);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    typedef struct
    {
        unsigned char ruleIdScheme;
        uint16_t maximumPacketSize;
        unsigned char paddingLayer2WordSize;
        unsigned char paddingBitsValue;
        uint16_t delayAfterTransmission;
        unsigned char interleavedPacketTransmission;
        unsigned char windowSize;
        gxArray ruleParameters;
    } gxSchcFragmentationParameters;
    void gxnet_initSchcFragmentationParameters(gxSchcFragmentationParameters *object);
    void gxnet_clearSchcFragmentationParameters(gxSchcFragmentationParameters *object);
#endif

#include "gxschclpwansetup.h"

#include "gxschclpwandiagnostic.h"

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    typedef struct
    {
        uint16_t totalJoinRequestCounter;
        uint16_t timeSinceLastJoinRequest;
        uint16_t timeSinceLastJoinAccept;
    } gxLoRaWanDeviceOperation;
    void gxnet_initLoRaWanDeviceOperation(gxLoRaWanDeviceOperation *object);
    void gxnet_clearLoRaWanDeviceOperation(gxLoRaWanDeviceOperation *object);
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    typedef struct
    {
        gxNetworkVersion hardwareVersion;
        gxNetworkVersion softwareVersion;
        gxNetworkVersion regionalParametersVersion;
        gxNetworkVersion protocolVersion;
    } gxLoRaWanModemVersions;
    void gxnet_initLoRaWanModemVersions(gxLoRaWanModemVersions *object);
    void gxnet_clearLoRaWanModemVersions(gxLoRaWanModemVersions *object);
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    typedef struct
    {
        uint32_t address;
        gxByteBuffer key;
        uint32_t minimumFrameCounter;
        uint32_t maximumFrameCounter;
        gxtime startTime;
        uint16_t duration;
        unsigned char deviceClass;
        unsigned char downlinkDataRate;
        uint32_t downlinkFrequency;
    } gxLoRaWanMulticastParameters;
    void gxnet_initLoRaWanMulticastParameters(gxLoRaWanMulticastParameters *object);
    void gxnet_clearLoRaWanMulticastParameters(gxLoRaWanMulticastParameters *object);
#endif

#include "gxlorawansetup.h"

#include "gxlorawandiagnostic.h"

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    void gxnet_clearArrayWiSunChannelRange(gxArray *arr);
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    void gxnet_clearArrayWiSunInterface(gxArray *arr);
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    void gxnet_clearArrayWiSunNeighbour(gxArray *arr);
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    void gxnet_clearArrayWiSunTransmission(gxArray *arr);
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    void gxnet_clearArraySchcFieldDescriptor(gxArray *arr);
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    void gxnet_clearArraySchcFragmentationRule(gxArray *arr);
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    void gxnet_clearArraySchcCompressionRule(gxArray *arr);
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    void gxnet_clearArrayLoRaWanMulticastParameters(gxArray *arr);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef enum
    {
        DLMS_WI_SUN_ROUTING_METHOD_LAYER2 = 0,
        DLMS_WI_SUN_ROUTING_METHOD_LAYER3 = 1
    } DLMS_WI_SUN_ROUTING_METHOD;
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef enum
    {
        DLMS_WI_SUN_JOIN_STATE_INITIALIZATION = 0,
        DLMS_WI_SUN_JOIN_STATE_SELECT_PAN = 1,
        DLMS_WI_SUN_JOIN_STATE_AUTHENTICATE = 2,
        DLMS_WI_SUN_JOIN_STATE_ACQUIRE_PAN_CONFIGURATION = 3,
        DLMS_WI_SUN_JOIN_STATE_CONFIGURE_ROUTING = 4,
        DLMS_WI_SUN_JOIN_STATE_OPERATIONAL = 5
    } DLMS_WI_SUN_JOIN_STATE;
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
    typedef enum
    {
        DLMS_WI_SUN_CHANNEL_FUNCTION_FIXED = 0,
        DLMS_WI_SUN_CHANNEL_FUNCTION_TR51_CF = 1,
        DLMS_WI_SUN_CHANNEL_FUNCTION_DH1_CF = 2,
        DLMS_WI_SUN_CHANNEL_FUNCTION_VENDOR_DEFINED = 3
    } DLMS_WI_SUN_CHANNEL_FUNCTION;
#endif
#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    typedef enum
    {
        DLMS_RPL_MODE_OF_OPERATION_NO_DOWNWARD_ROUTES = 0,
        DLMS_RPL_MODE_OF_OPERATION_NON_STORING = 1,
        DLMS_RPL_MODE_OF_OPERATION_STORING_WITHOUT_MULTICAST = 2,
        DLMS_RPL_MODE_OF_OPERATION_STORING_WITH_MULTICAST = 3
    } DLMS_RPL_MODE_OF_OPERATION;
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    typedef enum
    {
        DLMS_LORA_WAN_CLASS_A = 0,
        DLMS_LORA_WAN_CLASS_B = 1,
        DLMS_LORA_WAN_CLASS_C = 2
    } DLMS_LORA_WAN_CLASS;
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    typedef enum
    {
        DLMS_LORA_WAN_STATE_NOT_CONNECTED = 0,
        DLMS_LORA_WAN_STATE_JOINING = 1,
        DLMS_LORA_WAN_STATE_PREVIOUSLY_CONNECTED = 2,
        DLMS_LORA_WAN_STATE_CONNECTED = 3,
        DLMS_LORA_WAN_STATE_JOIN_ERROR = 4
    } DLMS_LORA_WAN_STATE;
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    typedef enum
    {
        DLMS_LORA_WAN_REGION_EU868 = 0,
        DLMS_LORA_WAN_REGION_US915 = 1,
        DLMS_LORA_WAN_REGION_CN779 = 2,
        DLMS_LORA_WAN_REGION_EU433 = 3,
        DLMS_LORA_WAN_REGION_AU915 = 4,
        DLMS_LORA_WAN_REGION_CN470 = 5,
        DLMS_LORA_WAN_REGION_AS923_1 = 6,
        DLMS_LORA_WAN_REGION_AS923_2 = 7,
        DLMS_LORA_WAN_REGION_AS923_3 = 8,
        DLMS_LORA_WAN_REGION_KR920 = 9,
        DLMS_LORA_WAN_REGION_IN865 = 10,
        DLMS_LORA_WAN_REGION_RU864 = 11
    } DLMS_LORA_WAN_REGION;
#endif

#include "gxcommunicationportprotection.h"

#if _CVI_ /*If LabWindows/CVI */
#define BASE(X) &X.base
#define INIT_OBJECT(X, Y, Z) cosem_init4(&X, sizeof(X), Y, Z)
#else
#define BASE(X) &X.base
#define INIT_OBJECT(X, Y, Z) cosem_init4(&X.base, sizeof(X), Y, Z)
#endif /*_CVI_ */

#define SET_OCTET_STRING(X, V, S) \
    memcpy(X.value, V, S);        \
    X.size = S

#ifndef DLMS_IGNORE_SENSOR_MANAGER
    void obj_clearSensorManagerRawValueActions(gxArray *list);
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    void obj_clearSensorManagerProcessedValueActions(gxArray *list);
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_ATTESTATION
    void obj_clearAttestationCertificates(gxArray *list);
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_DATA_PROTECTION
    void legacy_clearObjects(gxArray *list);
    void legacy_clearParameters(gxArray *list);
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_REGISTER_TABLE
#ifndef DLMS_IGNORE_MALLOC
    int legacy_replaceCells(variantArray *target, variantArray *source);
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif /*GXOBJECTS_H */
