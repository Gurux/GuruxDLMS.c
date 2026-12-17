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

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSData */
#ifndef DLMS_IGNORE_DATA
    /**
     * @brief Data.
     *
     * A Data object holds a value whose meaning is identified by its logical name. The value may be a
     * simple item or a structured collection.
     *
     * Source: Gurux.Documenter/pages/Data.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Value: Contains the stored data. Its type and meaning depend on the particular object
     * instance.
     *
     * For a Unix-time instance, the value is the number of seconds since 1 January 1970 at 00:00 UTC.
     * The Unix-time editor shows that instant in the local time zone; other Data instances can hold
     * entirely different kinds of values.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Contains the stored data. Its type and meaning depend on the particular object
         * instance.
         *
         * For a Unix-time instance, the value is the number of seconds since 1 January 1970 at 00:00 UTC.
         * The Unix-time editor shows that instant in the local time zone; other Data instances can hold
         * entirely different kinds of values.
         */
        dlmsVARIANT value;
    } gxData;
#endif /*DLMS_IGNORE_DATA */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegister */
#ifndef DLMS_IGNORE_REGISTER
    /**
     * @brief Register.
     *
     * A register holds a measurement together with its scale and physical unit. The scale tells a
     * reader how to convert the stored number into the displayed engineering value.
     *
     * Source: Gurux.Documenter/pages/Register.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Value: Contains the measurement value.
     *
     * Read Scaler and unit (attribute 3) before interpreting an unscaled measurement.
     *
     * 3. Scaler and unit: Defines the decimal exponent and unit. Multiply the stored value by 10
     * raised to the scaler to obtain the value in that unit.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Contains the measurement value.
         *
         * Read Scaler and unit (attribute 3) before interpreting an unscaled measurement.
         */
        dlmsVARIANT value;
        /**
         * Attribute 3: Defines the decimal exponent and unit. Multiply the stored value by 10 raised to
         * the scaler to obtain the value in that unit.
         */
        signed char scaler;
        /**
         * Attribute 3: Defines the decimal exponent and unit. Multiply the stored value by 10 raised to
         * the scaler to obtain the value in that unit.
         */
        unsigned char unit;
        unsigned char unitRead;
    } gxRegister;
#endif /* DLMS_IGNORE_REGISTER */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSExtendedRegister */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
    /**
     * @brief Extended register.
     *
     * An extended register adds status and a capture timestamp to a scaled measurement. This helps a
     * reader interpret both the value and the circumstances of its capture.
     *
     * Source: Gurux.Documenter/pages/Extended.register.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Value: Contains the measured or captured value.
     *
     * 3. Scaler and unit: Defines the power-of-ten multiplier and physical unit applied to the value.
     *
     * 4. Status: Contains status information associated with the value.
     *
     * 5. Capture time: Records when the value was captured.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value. Note! There is no default value
     * and for this reason meter must handle this in preAction or postAction. This value is clear by
     * default.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Contains the measured or captured value.
         */
        dlmsVARIANT value;
        /**
         * Attribute 3: Defines the power-of-ten multiplier and physical unit applied to the value.
         */
        signed char scaler;
        /**
         * Attribute 3: Defines the power-of-ten multiplier and physical unit applied to the value.
         */
        unsigned char unit;
        /**
         * Attribute 5: Records when the value was captured.
         */
        gxtime captureTime;
        /**
         * Attribute 4: Contains status information associated with the value.
         */
        dlmsVARIANT status;
    } gxExtendedRegister;
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDemandRegister */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
    /**
     * @brief Demand register.
     *
     * A demand register calculates an average measurement over a defined interval. It keeps the
     * current calculation and the result of the previous completed interval.
     *
     * Source: Gurux.Documenter/pages/Demand.register.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Current average value: Shows the average being calculated for the current interval.
     *
     * 3. Last average value: Shows the average from the last completed interval.
     *
     * 4. Scaler and unit: Defines the power-of-ten multiplier and physical unit for the values.
     *
     * 5. Status: Provides status information associated with the measurement.
     *
     * 6. Capture time: Records the capture time associated with the last completed average.
     *
     * 7. Start time current: Records when the current averaging interval began.
     *
     * 8. Period: Defines the averaging period in seconds.
     *
     * 9. Number of periods: Defines how many periods are used in the demand calculation, including
     * sliding-demand calculations.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Next period: Closes the current measuring period.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Shows the average being calculated for the current interval.
         */
        dlmsVARIANT currentAverageValue;
        /**
         * Attribute 3: Shows the average from the last completed interval.
         */
        dlmsVARIANT lastAverageValue;
        /**
         * Attribute 4: Defines the power-of-ten multiplier and physical unit for the values.
         */
        signed char scaler;
        /**
         * Attribute 4: Defines the power-of-ten multiplier and physical unit for the values.
         */
        unsigned char unit;
        unsigned char unitRead;
        /**
         * Attribute 5: Provides status information associated with the measurement.
         */
        dlmsVARIANT status;
        /**
         * Attribute 6: Records the capture time associated with the last completed average.
         */
        gxtime captureTime;
        /**
         * Attribute 7: Records when the current averaging interval began.
         */
        gxtime startTimeCurrent;
        /**
         * Attribute 9: Defines how many periods are used in the demand calculation, including
         * sliding-demand calculations.
         */
        uint16_t numberOfPeriods;
        /**
         * Attribute 8: Defines the averaging period in seconds.
         */
        uint32_t period;
    } gxDemandRegister;
#endif /* DLMS_IGNORE_DEMAND_REGISTER */

#ifdef DLMS_IGNORE_OBJECT_POINTERS
    typedef struct
    {
        uint16_t objectType;
        unsigned char logicalName[6];
    } gxObjectDefinition;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        /*Name length. */
        unsigned char length;
        /*Name of the mask. */
        unsigned char name[MAX_REGISTER_ACTIVATION_MASK_NAME_LENGTH];
        /*Index count */
        unsigned char count;
        /*Mask index list. */
        unsigned char indexes[9];
#else
        gxByteBuffer name;
        gxByteBuffer indexes;
#endif /*DLMS_IGNORE_MALLOC */
    } gxRegisterActivationMask;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterActivation */
    /**
     * @brief Register activation.
     *
     * Register activation selects which registers in an assigned group are active. Named masks allow
     * different subsets to be selected without rebuilding the group.
     *
     * Source: Gurux.Documenter/pages/Register.activation.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Register assignment: Lists the register objects managed by this activation object.
     *
     * 3. Mask list: Defines named masks, each containing the indexes of registers that belong to that
     * selection.
     *
     * 4. Active mask: Identifies the mask currently used to select active registers.
     *
     * @par COSEM actions
     * 1. Add register: Adds new register to assignment list.
     *
     * Parameter: structure { class_id: unsigned 16-bit class identifier, logical_name: six-octet
     * object identifier }.
     *
     * 2. Add mask: Adds new register to the mask list.
     *
     * Parameter: structure { mask_name: octet-string, index_list: array of unsigned 8-bit assignment
     * indices }; assignment indices are one-based.
     *
     * 3. Delete mask: Deletes register from the mask list.
     *
     * Parameter: mask_name: octet-string identifying the mask to remove.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
#if !defined(DLMS_IGNORE_OBJECT_POINTERS) && !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /**
         * Attribute 2: Lists the register objects managed by this activation object.
         */
        objectArray registerAssignment;
#else
        /**
         * Attribute 2: Lists the register objects managed by this activation object.
         */
        gxArray registerAssignment;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Defines named masks, each containing the indexes of registers that belong to that
         * selection.
         */
        gxArray maskList;
        /**
         * Attribute 4: Identifies the mask currently used to select active registers.
         */
        gxByteBuffer activeMask;
    } gxRegisterActivation;
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */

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

#ifndef DLMS_IGNORE_PROFILE_GENERIC
#ifndef DLMS_IGNORE_MALLOC
    /*Create capture object with given attribute and data indexes. */
    gxTarget *co_init(unsigned char attributeIndex, unsigned char dataIndex);
#endif /*DLMS_IGNORE_MALLOC */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSProfileGeneric */
    /**
     * @brief Profile generic.
     *
     * A profile stores rows of captured object values. Its capture list defines the columns, while
     * capture and sorting settings control how rows are collected and retained.
     *
     * Source: Gurux.Documenter/pages/Profile.generic.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Buffer: Contains the stored rows of captured values.
     *
     * Read Capture objects before decoding the buffer so the column definitions are available.
     *
     * 3. Capture objects: Defines the columns by listing each source object class, logical name,
     * attribute index and data index. The data index can select an element of a structured attribute;
     * zero selects the complete attribute.
     *
     * 4. Capture period: Sets the automatic capture interval in seconds. A value of zero disables
     * periodic capture.
     *
     * 5. Sort method: Selects the ordering and retention rule, such as first-in first-out or sorting
     * by a captured value.
     *
     * 6. Sort object: Identifies the sorting key by object class, logical name, attribute index and
     * data index.
     *
     * A captured Clock value can provide the time-based sorting key when the profile is configured
     * that way.
     *
     * 7. Entries in use: Shows the number of rows currently stored.
     *
     * 8. Profile entries: Defines the maximum number of rows the profile can hold.
     *
     * @par Versions
     * Versions 0 and 1 use the same attribute indexes and names. Use the object version and the
     * device-supported access selections when retrieving profile rows.
     *
     * @par COSEM actions
     * 1. Reset: Clears the buffer.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Capture: Captures values from the capture object list to the buffer.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

#ifndef DLMS_IGNORE_MALLOC
        /*There is no buffer is malloc is not used. */
        /*Reason for this is that we don't know the structure of the data and where example octect string is saved. */
        /*User must do this manually! */
        /**
         * Attribute 2: Contains the stored rows of captured values.
         *
         * Read Capture objects before decoding the buffer so the column definitions are available.
         */
        gxArray buffer;
#endif /*DLMS_IGNORE_MALLOC */
        /**
         * Attribute 3: Defines the columns by listing each source object class, logical name, attribute
         * index and data index. The data index can select an element of a structured attribute; zero
         * selects the complete attribute.
         */
        gxArray captureObjects;
        /**
         * Attribute 4: Sets the automatic capture interval in seconds. A value of zero disables periodic
         * capture.
         */
        uint32_t capturePeriod;
        /**
         * Attribute 5: Selects the ordering and retention rule, such as first-in first-out or sorting by a
         * captured value.
         */
        DLMS_SORT_METHOD sortMethod;
        /**
         * Attribute 6: Identifies the sorting key by object class, logical name, attribute index and data
         * index.
         *
         * A captured Clock value can provide the time-based sorting key when the profile is configured
         * that way.
         */
        gxObject *sortObject;
        /**
         * Attribute 8: Defines the maximum number of rows the profile can hold.
         */
        uint32_t profileEntries;
        /**
         * Attribute 7: Shows the number of rows currently stored.
         */
        uint32_t entriesInUse;
        /**
         * Attribute 6: Identifies the sorting key by object class, logical name, attribute index and data
         * index.
         *
         * A captured Clock value can provide the time-based sorting key when the profile is configured
         * that way.
         */
        signed char sortObjectAttributeIndex;
        /**
         * Attribute 6: Identifies the sorting key by object class, logical name, attribute index and data
         * index.
         *
         * A captured Clock value can provide the time-based sorting key when the profile is configured
         * that way.
         */
        uint16_t sortObjectDataIndex;
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxProfileGeneric;
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSClock */
#ifndef DLMS_IGNORE_CLOCK
    /**
     * @brief Clock.
     *
     * A clock exposes the device date and time together with time-zone, daylight-saving and
     * clock-quality settings. Other objects use this time for schedules and recorded timestamps.
     *
     * Source: Gurux.Documenter/pages/Clock.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Time: Shows the current device date and time, including the associated deviation and status
     * fields.
     *
     * 3. Time zone: Sets the minutes added to local normal time to obtain UTC, excluding daylight
     * saving. For a normal time zone of UTC+2, the value is -120.
     *
     * See Deviation in date time below for the relationship between the time zone and daylight-saving
     * adjustment, including the existing device-specific convention notes.
     *
     * 4. Status: Reports clock-quality flags, such as invalid or doubtful time and active daylight
     * saving.
     *
     * 5. Begin: Defines when the daylight-saving period begins.
     *
     * 6. End: Defines when the daylight-saving period ends.
     *
     * 7. Deviation: Defines the daylight-saving adjustment in minutes.
     *
     * This daylight-saving adjustment is distinct from the normal-time-zone deviation in attribute 3.
     *
     * 8. Enabled: Enables or disables the daylight-saving calculation.
     *
     * 9. Clock base: Identifies the source on which the device clock is based.
     *
     * @par COSEM actions
     * 1. Adjust to quarter: Sets the meter's time to the nearest (+/-) quarter of an hour value.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Adjust to measuring period: Sets the meter's time to the nearest (+/-) starting point of a
     * measuring period.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Adjust to minute: Sets the meter's time to the nearest minute.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Adjust to preset time: Adjust to preset time
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 5. Preset adjusting time.: Preset adjusting time.
     *
     * Parameter: structure { preset_time: date-time encoded as an octet-string,
     * validity_interval_start: date-time octet-string, validity_interval_end: date-time octet-string
     * }; the current handler stores preset_time only.
     *
     * 6. Shift time: Shifts the clock by the given number of seconds.
     *
     * Parameter: shift: signed integer number of seconds to add to the clock; a negative value moves
     * time backwards.
     *
     * @note The generic handler does not implement method 2 (adjust to measuring period).
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /**
         * Attribute 9: Identifies the source on which the device clock is based.
         */
        GX_C90_EXTENSION DLMS_CLOCK_BASE clockBase : 8;
        /**
         * Attribute 7: Defines the daylight-saving adjustment in minutes.
         *
         * This daylight-saving adjustment is distinct from the normal-time-zone deviation in attribute 3.
         */
        signed char deviation;
        /**
         * Attribute 8: Enables or disables the daylight-saving calculation.
         */
        unsigned char enabled;
        /**
         * Attribute 6: Defines when the daylight-saving period ends.
         */
        gxtime end;
        /**
         * Attribute 4: Reports clock-quality flags, such as invalid or doubtful time and active daylight
         * saving.
         */
        GX_C90_EXTENSION DLMS_CLOCK_STATUS status : 8;
        /**
         * Attribute 5: Defines when the daylight-saving period begins.
         */
        gxtime begin;
        /**
         * Attribute 3: Sets the minutes added to local normal time to obtain UTC, excluding daylight
         * saving. For a normal time zone of UTC+2, the value is -120.
         *
         * See Deviation in date time below for the relationship between the time zone and daylight-saving
         * adjustment, including the existing device-specific convention notes.
         */
        int16_t timeZone;
        /**
         * Attribute 2: Shows the current device date and time, including the associated deviation and
         * status fields.
         */
        gxtime time;
        gxtime presetTime;
    } gxClock;

#ifndef DLMS_IGNORE_CLOCK
    /*Update Daylight Saving time flag if DST is used. */
    void clock_updateDST(
        gxClock *object,
        gxtime *value);

    /*Convert UTC date time to meter date time. */
    int clock_utcToMeterTime(
        gxClock *object,
        gxtime *value);
#endif /* DLMS_IGNORE_CLOCK */

#endif /*DLMS_IGNORE_CLOCK */

#ifndef DLMS_IGNORE_SCRIPT_TABLE
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSScriptTable */
    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        uint16_t objectType;
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        DLMS_SCRIPT_ACTION_TYPE type;
        dlmsVARIANT parameter;
        signed char index;
    } gxScriptAction;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSScriptTable */
    typedef struct
    {
        /*Script ID. */
        uint16_t id;
        /*Script actions. */
        gxArray actions;
    } gxScript;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSScriptTable */
    /**
     * @brief Script table.
     *
     * A script table stores named sequences of operations on other objects. Schedules, monitors and
     * other controls can refer to a script by its selector.
     *
     * Source: Gurux.Documenter/pages/Script.table.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Scripts: Lists the script selectors and their ordered actions. Each action identifies the
     * target object, attribute or method, and the parameter to use.
     *
     * @par COSEM actions
     * 1. Execute: Executes given script.
     *
     * Parameter: script_identifier: unsigned 16-bit script selector from the scripts list.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Lists the script selectors and their ordered actions. Each action identifies the
         * target object, attribute or method, and the parameter to use.
         */
        gxArray scripts;
    } gxScriptTable;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */

#ifndef DLMS_IGNORE_SCHEDULE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSchedule
    */
    typedef struct
    {
        /*
        * Schedule entry index.
        */
        uint16_t index;

        /*
        * Is Schedule entry enabled.
        */
        unsigned char enable;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxScriptTable *scriptTable;
#else
        /*
        * Logical name of the Script table object.
        */
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

        /*
        * Script identifier of the script to be executed.
        */
        uint16_t scriptSelector;

        /*
        *
        */
        gxtime switchTime;

        /*
        * Defines a period in minutes, in which an entry shall be processed after power fail.
        */
        uint16_t validityWindow;

        /*
        * BitArray days of the week on which the entry is valid.
        */
        GX_C90_EXTENSION DLMS_WEEKDAYS execWeekdays : 7;

        /*
        * Perform the link to the IC Special days table, day_id.
        */
        bitArray execSpecDays;

        /*
        * Date starting period in which the entry is valid.
        */
        gxtime beginDate;

        /*
        * Date starting period in which the entry is valid.
        */
        gxtime endDate;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char weekdayBits;
#endif
    } gxScheduleEntry;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSchedule
    */
    /**
     * @brief Schedule.
     *
     * A schedule contains individual entries that run scripts at specified times under weekday,
     * date-range and special-day conditions. Each entry can be enabled independently.
     *
     * Source: Gurux.Documenter/pages/Schedule.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Entries: Contains the schedule entries, including their identifiers, enable flags, script
     * references, switching times, validity windows and day or date conditions.
     *
     * @par COSEM actions
     * 1. Enable/disable: Changes the enabled state of schedule entries.
     *
     * Parameter: structure { first_disable: unsigned 16-bit, last_disable: unsigned 16-bit,
     * first_enable: unsigned 16-bit, last_enable: unsigned 16-bit }; each pair specifies an inclusive
     * index range, with zero used for an unused range.
     *
     * 2. Insert: Inserts or replaces a schedule entry.
     *
     * Parameter: entry: structure containing index, enable flag, script logical name and selector,
     * switch time, validity window, weekdays, special-day selection and date range.
     *
     * 3. Delete: Deletes schedule entries.
     *
     * Parameter: structure { first_index: unsigned 16-bit first entry index, last_index: unsigned
     * 16-bit last entry index }.
     *
     * @note The generic action handler enables, inserts and deletes schedule entries.
     * Referenced script objects must be configured before insertion.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*
        * Specifies the scripts to be executed at given times.
        */
        /**
         * Attribute 2: Contains the schedule entries, including their identifiers, enable flags, script
         * references, switching times, validity windows and day or date conditions.
         */
        gxArray entries; /*gxScheduleEntry */
    } gxSchedule;
#endif /*DLMS_IGNORE_SCHEDULE */

#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSpecialDaysTable
    */
    typedef struct
    {
        uint16_t index;
        gxtime date;
        unsigned char dayId;
    } gxSpecialDay;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSpecialDaysTable
    */
    /**
     * @brief Special days table.
     *
     * A special days table assigns day identifiers to calendar dates. Calendar and schedule objects
     * can use these identifiers to apply exceptions to the normal weekday program.
     *
     * Source: Gurux.Documenter/pages/Special.days.table.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Entries: Lists the indexed special dates and their day identifiers. The day identifier
     * selects the applicable special-day behavior in the associated scheduling objects.
     *
     * @par COSEM actions
     * 1. Insert: Insert new special day to the table.
     *
     * Parameter: structure { index: unsigned 16-bit entry identifier, date: date encoded as an
     * octet-string, day_id: unsigned 8-bit day profile identifier }.
     *
     * 2. Delete: Removed special day from the table.
     *
     * Parameter: index: unsigned 16-bit identifier of the special-day entry to remove.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Lists the indexed special dates and their day identifiers. The day identifier
         * selects the applicable special-day behavior in the associated scheduling objects.
         */
        gxArray entries; /*gxSpecialDay[] */
    } gxSpecialDaysTable;
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */

#ifndef DLMS_IGNORE_SECURITY_SETUP
    typedef struct
    {
#ifndef DLMS_IGNORE_CLIENT
        /* Used certificate entity. */
        DLMS_CERTIFICATE_ENTITY entity;

        /* Used certificate type. */
        DLMS_CERTIFICATE_TYPE type;

#ifdef DLMS_IGNORE_MALLOC
        /* Certificate serial number. */
        char serialNumber[MAX_CERTIFICATE_SERIAL_NUMBER_LENGTH];

        /* Certificate issuer. */
        char issuer[MAX_CERTIFICATE_ISSUER_LENGTH];

        /* Certificate subject. */
        char subject[MAX_CERTIFICATE_SUBJECT_LENGTH];
        /* Certificate subject alt name. */
        char subjectAltName[MAX_CERTIFICATE_SUBJECT_ALT_LENGTH];
#else
        /* Certificate serial number. */
        char *serialNumber;

        /* Certificate issuer. */
        char *issuer;

        /* Certificate subject. */
        char *subject;
        /* Certificate subject alt name. */
        char *subjectAltName;
#endif /*DLMS_IGNORE_MALLOC */
#endif /*DLMS_IGNORE_CLIENT */
#ifndef DLMS_IGNORE_SERVER
        /*Server side sertificate.  */
        gxByteBuffer cert;
#ifdef DLMS_IGNORE_MALLOC
        unsigned char CERTIFICATE_BUFFER[DLMS_X509_CETRIFICATE_MAX_SIZE];
#endif /*DLMS_IGNORE_MALLOC */
#endif /*DLMS_IGNORE_SERVER */
    } gxCertificateInfo;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSecuritySetup
    */
    /**
     * @brief Security setup.
     *
     * This object manages application communication protection for one or more associations. It
     * identifies the required security policy, cryptographic suite and communicating systems.
     *
     * Source: Gurux.Documenter/pages/Security.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Security policy (version 0): Selects no protection, authentication of all messages,
     * encryption of all messages, or both authentication and encryption.
     *
     * 2. Security policy (version 1): Defines separate authentication, encryption and digital
     * signature requirements for requests and responses using a set of policy flags.
     *
     * 3. Security suite (version 0): Specifies suite 0: AES-GCM-128 authenticated encryption and
     * AES-128 key wrapping.
     *
     * 3. Security suite (version 1): Selects suite 0, 1 or 2. Suites 1 and 2 support digital
     * signatures and key agreement in addition to authenticated encryption, with the algorithms and
     * key sizes defined by the selected suite.
     *
     * 4. Client system title: Identifies the client system in protected communication. This identifier
     * is distinct from its network address.
     *
     * 5. Server system title: Identifies the meter's server system in protected communication.
     *
     * 6. Certificates: Lists certificate information associated with public key security, including
     * certificate role and identity details.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-5; version 1: attributes 1-6). Use the version-specific descriptions above when an
     * attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Security activate: Activates and strengthens the security policy.
     *
     * Parameter: policy: enum security policy; the handler only allows strengthening the current
     * policy.
     *
     * 2. Key transfer: Transfer symmetric keys.
     *
     * Parameter: array of structures { key_id: enum key type, key_ciphered: octet-string wrapped
     * symmetric key }; keys are unwrapped with the key-encrypting key.
     *
     * 3. Key agreement: Agrees public/private keys.
     *
     * Parameter: Key-agreement data for the selected security suite; the current generic handler
     * rejects this method.
     *
     * 4. Generate key pair: Generate public/private key pair.
     *
     * Parameter: type: enum certificate/key usage selecting the signing, key-agreement or TLS key
     * pair.
     *
     * 5. Generate certificate request: Generates certificate request
     *
     * Parameter: type: enum certificate/key usage selecting the public key for the certificate
     * request.
     *
     * 6. Import certificate: Imports certificate.
     *
     * Parameter: certificate: octet-string containing a DER-encoded X.509 certificate.
     *
     * 7. Export certificate: Exports certificate.
     *
     * Parameter: structure { identification_type: enum, identification: structure }; identify by
     * entity { entity: enum, certificate_type: enum, system_title: octet-string } or by serial {
     * serial_number: octet-string, issuer: octet-string }.
     *
     * 8. Remove certificate: Removes certificate.
     *
     * Parameter: structure { identification_type: enum, identification: structure }; identify by
     * entity { entity: enum, certificate_type: enum, system_title: octet-string } or by serial {
     * serial_number: octet-string, issuer: octet-string }.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2 (Security policy (version 0)): Selects no protection, authentication of all
         * messages, encryption of all messages, or both authentication and encryption. Attribute 2
         * (Security policy (version 1)): Defines separate authentication, encryption and digital signature
         * requirements for requests and responses using a set of policy flags.
         */
        DLMS_SECURITY_POLICY securityPolicy;
        /**
         * Attribute 3 (Security suite (version 0)): Specifies suite 0: AES-GCM-128 authenticated
         * encryption and AES-128 key wrapping. Attribute 3 (Security suite (version 1)): Selects suite 0,
         * 1 or 2. Suites 1 and 2 support digital signatures and key agreement in addition to authenticated
         * encryption, with the algorithms and key sizes defined by the selected suite.
         */
        DLMS_SECURITY_SUITE securitySuite;
        /**
         * Attribute 5: Identifies the meter's server system in protected communication.
         */
        gxByteBuffer serverSystemTitle;
        /**
         * Attribute 4: Identifies the client system in protected communication. This identifier is
         * distinct from its network address.
         */
        gxByteBuffer clientSystemTitle;
        /**
         * Attribute 6: Lists certificate information associated with public key security, including
         * certificate role and identity details.
         */
        gxArray certificates;
        /*Minimum client invocation counter value. Server can use this. */
#ifdef DLMS_COSEM_INVOCATION_COUNTER_SIZE64
        uint64_t minimumInvocationCounter;
#else
        uint32_t minimumInvocationCounter;
#endif  /*DLMS_COSEM_INVOCATION_COUNTER_SIZE64 */
        /*Block cipher key. */
#ifdef DLMS_IGNORE_MALLOC
        unsigned char guek[32];
#else
        gxByteBuffer guek;
#endif  /*DLMS_IGNORE_MALLOC */
        /*Broadcast block cipher key. */
#ifdef DLMS_IGNORE_MALLOC
        unsigned char gbek[32];
#else
        gxByteBuffer gbek;
#endif /*DLMS_IGNORE_MALLOC */

        /*Authentication key. */
#ifdef DLMS_IGNORE_MALLOC
        unsigned char gak[32];
#else
        gxByteBuffer gak;
#endif /*DLMS_IGNORE_MALLOC */

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        /*Signing key of the server. */
        gxPrivateKey signingKey;

        /*Key agreement key of the server. */
        gxPrivateKey keyAgreementKey;

        /*TLS pair of the server. */
        gxPrivateKey tlsKey;

#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    } gxSecuritySetup;
#endif /*DLMS_IGNORE_SECURITY_SETUP */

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
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /**
     * @brief Short name association.
     *
     * This object describes a client connection that accesses meter attributes through short
     * addresses. It provides the address information needed to find objects in that connection.
     *
     * Source: Gurux.Documenter/pages/Association.Short.Name.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Object list: Lists the objects visible to the client, with each object's base short name,
     * class, version and logical name.
     *
     * 3. Access rights list: Describes which attributes can be read or written and which methods can
     * be called.
     *
     * 4. Security setup reference: Identifies the Security setup object responsible for this
     * association's communication protection.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-2; version 1: attributes 1-2; version 2: attributes 1-4). Use the version-specific
     * descriptions above where provided.
     *
     * @par COSEM actions
     * 1. Get list by class ID: Returns the object-list entries for the requested class.
     *
     * Parameter: class_id: identifier of the COSEM class to select.
     *
     * 2. Get object by logical name: Looks up an object using its logical name.
     *
     * Parameter: logical_name: six-octet OBIS object identifier.
     *
     * 3. Read by logical name: Requests an attribute using logical-name identification.
     *
     * Parameter: Object logical name and attribute selector identifying the value to read.
     *
     * 4. Get attributes and services: Requests the attribute and method information for an object.
     *
     * Parameter: Object identification selecting the requested object.
     *
     * 5. Change LLS secret: Changes the low-level authentication secret.
     *
     * Parameter: secret: octet-string containing the new low-level authentication secret.
     *
     * 6. Change HLS secret: Changes the high-level authentication secret.
     *
     * Parameter: secret: octet-string containing the new high-level authentication secret.
     *
     * 7. Get HLS challenge: Requests the authentication challenge.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 8. Reply to HLS authentication: Verifies the client response and returns the server response.
     *
     * Parameter: response: octet-string containing the HLS authentication response.
     *
     * 9. Add user: Adds a user (version 3 and later in this C library).
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * 10. Remove user: Removes a user (version 3 and later in this C library).
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * @note The generic handler implements method 8 only. Other method parameter
     * layouts are not decoded by this C implementation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Lists the objects visible to the client, with each object's base short name, class,
         * version and logical name.
         */
        objectArray objectList;
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        /**
         * Attribute 4: Identifies the Security setup object responsible for this association's
         * communication protection.
         */
        gxSecuritySetup *securitySetup;
#else
        /**
         * Attribute 4: Identifies the Security setup object responsible for this association's
         * communication protection.
         */
        unsigned char securitySetupReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        gxByteBuffer secret;
        /*
        * User list.
        */
        gxArray userList;
        /*
        * Current user.
        */
#ifdef DLMS_IGNORE_MALLOC
        gxUser currentUser;
#else
        gxKey2 currentUser;
#endif /*DLMS_IGNORE_MALLOC */
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /* Access list can precede the SN object list. */
        gxByteBuffer clientRights;
#endif
    } gxAssociationShortName;
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    typedef struct
    {
        unsigned char logicalName[6];
        unsigned char jointIsoCtt;
        unsigned char country;
        uint16_t countryName;
        unsigned char identifiedOrganization;
        unsigned char dlmsUA;
        unsigned char applicationContext;
        unsigned char contextId;
    } gxApplicationContextName;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    typedef struct
    {
        DLMS_CONFORMANCE conformance;
        uint16_t maxReceivePduSize;
        uint16_t maxSendPduSize;
        unsigned char dlmsVersionNumber;
        signed char qualityOfService;
        gxByteBuffer cypheringInfo;
    } gxXDLMSContextType;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    typedef struct
    {
        unsigned char jointIsoCtt;
        unsigned char country;
        uint16_t countryName;
        unsigned char identifiedOrganization;
        unsigned char dlmsUA;
        unsigned char authenticationMechanismName;
        DLMS_AUTHENTICATION mechanismId;
    } gxAuthenticationMechanismName;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    /**
     * @brief Association Logical Name.
     *
     * This object describes the connection between a client and a meter when objects are addressed by
     * logical name. It defines which objects and operations the client can use, together with
     * authentication and session settings.
     *
     * Source: Gurux.Documenter/pages/Association.Logical.Name.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Object list (versions 0-2): Lists the objects visible through this association, including
     * their class, version, logical name and attribute and method access rights.
     *
     * 2. Object list (version 3): Lists the objects visible through this association, including their
     * class, version, logical name and access rights. Access rights specify permitted operations and
     * their authentication, encryption and digital signature requirements.
     *
     * 3. Associated partners ID: Identifies the client and server application partners for this
     * association.
     *
     * 4. Application context name: Identifies the application context, including logical name
     * referencing and whether protected communication is used.
     *
     * 5. xDLMS context information: Describes supported services, message size limits and protocol
     * settings used when establishing the session.
     *
     * The supported services are described by the conformance settings.
     *
     * 6. Authentication mechanism name: Identifies the authentication method required to establish
     * this association.
     *
     * 7. Secret: Holds the password or shared secret used by the selected authentication method. Some
     * methods manage their keys through Security setup instead.
     *
     * 8. Association status: Shows whether the association is disconnected, being established or
     * established.
     *
     * 9. Security setup reference: Identifies the Security setup object that manages protection for
     * this association.
     *
     * See Security setup for the protection settings referenced by this association.
     *
     * 10. User list: Lists the user identifiers and names allowed to use the association. An empty
     * list allows any user identifier.
     *
     * 11. Current user: Identifies the user of the current association.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-8; version 1: attributes 1-9; version 2: attributes 1-11; version 3: attributes
     * 1-11). Use the version-specific descriptions above when an attribute's meaning or representation
     * differs.
     *
     * @par COSEM actions
     * 1. Reply to HLS authentication: Verifies the client's response to the server-to-client
     * challenge and returns the server's response to the client-to-server challenge.
     *
     * Parameter: response: octet-string HLS authentication response to the server-to-client challenge;
     * its contents depend on the negotiated authentication mechanism.
     *
     * 2. Change HLS secret: This action is used to change HLS password.
     *
     * Parameter: secret: octet-string containing the new HLS secret.
     *
     * 3. Add object: Add new object to object list..
     *
     * Parameter: object: object-list entry identifying the class, version, six-octet logical name and
     * access rights of the object to add.
     *
     * 4. Remove object: Remove object from the object list..
     *
     * Parameter: object: object-list entry identifying the object to remove.
     *
     * 5. Add user: Add new user to user list..
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * 6. Remove user: Remove user from the user list..
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * @note The generic handler does not add or remove objects through methods 3 and 4.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /**
         * Attribute 8: Shows whether the association is disconnected, being established or established.
         */
        DLMS_ASSOCIATION_STATUS associationStatus;
        /**
         * Attribute 2 (Object list (versions 0-2)): Lists the objects visible through this association,
         * including their class, version, logical name and attribute and method access rights. Attribute 2
         * (Object list (version 3)): Lists the objects visible through this association, including their
         * class, version, logical name and access rights. Access rights specify permitted operations and
         * their authentication, encryption and digital signature requirements.
         */
        objectArray objectList;
        /**
         * Attribute 3: Identifies the client and server application partners for this association.
         */
        signed char clientSAP;
        /**
         * Attribute 3: Identifies the client and server application partners for this association.
         */
        uint16_t serverSAP;
        /**
         * Attribute 4: Identifies the application context, including logical name referencing and whether
         * protected communication is used.
         */
        gxApplicationContextName applicationContextName;
        gxXDLMSContextType xDLMSContextInfo;
        /**
         * Attribute 6: Identifies the authentication method required to establish this association.
         */
        gxAuthenticationMechanismName authenticationMechanismName;
        /**
         * Attribute 7: Holds the password or shared secret used by the selected authentication method.
         * Some methods manage their keys through Security setup instead.
         */
        gxByteBuffer secret;
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        /**
         * Attribute 9: Identifies the Security setup object that manages protection for this association.
         *
         * See Security setup for the protection settings referenced by this association.
         */
        gxSecuritySetup *securitySetup;
#else
        /**
         * Attribute 9: Identifies the Security setup object that manages protection for this association.
         *
         * See Security setup for the protection settings referenced by this association.
         */
        unsigned char securitySetupReference[6];
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP)) */
        /*
        * User list.
        */
        /**
         * Attribute 10: Lists the user identifiers and names allowed to use the association. An empty list
         * allows any user identifier.
         */
        gxArray userList;
        /*
        * Current user.
        */
#ifdef DLMS_IGNORE_MALLOC
        /**
         * Attribute 11: Identifies the user of the current association.
         */
        gxUser currentUser;
#else
        /**
         * Attribute 11: Identifies the user of the current association.
         */
        gxKey2 currentUser;
#endif /*DLMS_IGNORE_MALLOC */
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char contextStructure;
        unsigned char mechanismStructure;
        /* Client view includes per-association access selectors and duplicate entries. */
        gxByteBuffer clientView;
#endif
    } gxAssociationLogicalName;

#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */

#ifndef DLMS_IGNORE_SAP_ASSIGNMENT

    typedef struct
    {
        unsigned char value[MAX_SAP_ITEM_NAME_LENGTH];
        uint16_t size;
    } gxSapItemName;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSapAssignment
    */
    typedef struct
    {
        uint16_t id;
#ifdef DLMS_IGNORE_MALLOC
        gxSapItemName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
    } gxSapItem;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSapAssignment
    */
    /**
     * @brief SAP assignment.
     *
     * SAP assignment maps server service access points to logical device names. This helps a client
     * identify the logical devices available through a physical device.
     *
     * Source: Gurux.Documenter/pages/SAP.assignment.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Sap assignment list: Lists each assigned service access point identifier and its logical
     * device name.
     *
     * @par COSEM actions
     * 1. Connect logical device: Connects a logical device to a SAP.
     *
     * Parameter: structure { sap: unsigned 16-bit service access point, logical_device_name:
     * octet-string }; a zero SAP removes the assignment for that device name.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Lists each assigned service access point identifier and its logical device name.
         */
        gxArray sapAssignmentList; /*List of gxSapItems. */
    } gxSapAssignment;

#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */

#ifndef DLMS_IGNORE_IMAGE_TRANSFER

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char data[MAX_IMAGE_IDENTIFICATION_LENGTH];
        uint16_t size;
    } gxImageIdentification;

    typedef struct
    {
        unsigned char data[MAX_IMAGE_SIGNATURE_LENGTH];
        uint16_t size;
    } gxImageSignature;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSImageTransfer
    */
    typedef struct
    {
        uint32_t size;

#ifdef DLMS_IGNORE_MALLOC
        gxImageIdentification identification;
        gxImageSignature signature;
#else
        gxByteBuffer identification;
        gxByteBuffer signature;
#endif /*DLMS_IGNORE_MALLOC */
    } gxImageActivateInfo;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSImageTransfer
    */
    /**
     * @brief Image transfer.
     *
     * This object manages downloading and activating a software or firmware image in a meter. It
     * exposes block transfer progress separately from image verification and activation.
     *
     * Source: Gurux.Documenter/pages/Image.transfer.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Image block size: Reports the size in bytes of the blocks used to transfer the image. The
     * final block may be shorter.
     *
     * The meter determines the supported block size; do not assume this attribute is writable.
     * Transfer blocks must also fit within the negotiated PDU limits.
     *
     * 3. Transferred blocks status: Shows which image blocks have been received, with one bit for each
     * block.
     *
     * A zero bit marks a missing block. The first block is represented by the leftmost bit of the bit
     * string.
     *
     * 4. First not transferred block number: Identifies the first block still missing, helping a
     * client resume an interrupted transfer.
     *
     * Block numbering starts at zero.
     *
     * 5. Image transfer enabled: Controls whether image transfer operations are allowed.
     *
     * 6. Image transfer status: Reports the current stage or result of transfer, verification and
     * activation.
     *
     * 7. Image activation information: Lists images available for activation, with their size,
     * identifier and signature information.
     *
     * @par COSEM actions
     * 1. Image transfer initiate: Initiate image transfer. This method initiates a new image update.
     * Some meters expect the image identifier to be the exact name the meter manufacturer has given.
     * Some meters accept any name as an image identifier.
     *
     * Parameter: structure { image_identifier: octet-string manufacturer-defined image identifier,
     * image_size: unsigned 32-bit total image size in bytes }.
     *
     * 2. Image blocktransfer: Move image blocks to the device. The image must be verified and
     * activated after the image blocks are transferred.
     *
     * Parameter: structure { image_block_number: unsigned 32-bit zero-based block index,
     * image_block_value: octet-string containing this block }; the final block may be shorter than
     * imageBlockSize.
     *
     * 3. Image verify.: Verify image.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Image activate: Activates the verified image. The meter may reboot before replying;
     * activation time depends on the device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Reports the size in bytes of the blocks used to transfer the image. The final block
         * may be shorter.
         *
         * The meter determines the supported block size; do not assume this attribute is writable.
         * Transfer blocks must also fit within the negotiated PDU limits.
         */
        uint32_t imageBlockSize;
        /**
         * Attribute 3: Shows which image blocks have been received, with one bit for each block.
         *
         * A zero bit marks a missing block. The first block is represented by the leftmost bit of the bit
         * string.
         */
        bitArray imageTransferredBlocksStatus;
        /**
         * Attribute 4: Identifies the first block still missing, helping a client resume an interrupted
         * transfer.
         *
         * Block numbering starts at zero.
         */
        uint32_t imageFirstNotTransferredBlockNumber;
        /**
         * Attribute 5: Controls whether image transfer operations are allowed.
         */
        unsigned char imageTransferEnabled;
        /**
         * Attribute 6: Reports the current stage or result of transfer, verification and activation.
         */
        DLMS_IMAGE_TRANSFER_STATUS imageTransferStatus;
        /**
         * Attribute 7: Lists images available for activation, with their size, identifier and signature
         * information.
         */
        gxArray imageActivateInfo; /* gxImageActivateInfo */
    } gxImageTransfer;
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */

#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIECLocalPortSetup
    */
    /**
     * @brief IEC local port setup.
     *
     * This object configures the meter's local communication port, including its opening procedure,
     * negotiated speed and local access passwords.
     *
     * Source: Gurux.Documenter/pages/IEC.local.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Default mode: Selects the protocol behavior used when communication starts on the port.
     *
     * 3. Default baud rate: Sets the communication rate used for the initial opening exchange.
     *
     * 4. Proposed baud rate: Sets the communication rate proposed by the meter for the session after
     * the opening exchange.
     *
     * 5. Response time: Sets the minimum delay between receiving a request and beginning the response.
     *
     * 6. Device address: Holds the address used to select the meter during local communication.
     *
     * 7. Password 1: Holds the password for the local protocol's P1 password operation.
     *
     * 8. Password 2: Holds the password for the local protocol's P2 password operation.
     *
     * 9. Password 5: Holds the W5 password reserved for national applications.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-9; version 1: attributes 1-9). Use the version-specific descriptions above when an
     * attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 7: Holds the password for the local protocol's P1 password operation.
         */
        gxByteBuffer password1;
        /**
         * Attribute 8: Holds the password for the local protocol's P2 password operation.
         */
        gxByteBuffer password2;
        /**
         * Attribute 9: Holds the W5 password reserved for national applications.
         */
        gxByteBuffer password5;
        /**
         * Attribute 2: Selects the protocol behavior used when communication starts on the port.
         */
        DLMS_OPTICAL_PROTOCOL_MODE defaultMode;
        /**
         * Attribute 3: Sets the communication rate used for the initial opening exchange.
         */
        DLMS_BAUD_RATE defaultBaudrate;
        /**
         * Attribute 4: Sets the communication rate proposed by the meter for the session after the opening
         * exchange.
         */
        DLMS_BAUD_RATE proposedBaudrate;
        /**
         * Attribute 5: Sets the minimum delay between receiving a request and beginning the response.
         */
        DLMS_LOCAL_PORT_RESPONSE_TIME responseTime;
        /**
         * Attribute 6: Holds the address used to select the meter during local communication.
         */
        gxByteBuffer deviceAddress;
    } gxLocalPortSetup;
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */

#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_SEASON_PROFILE_NAME_LENGTH];
        uint16_t size;
    } gxSeasonProfileName;
#endif /*DLMS_IGNORE_MALLOC */

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_SEASON_PROFILE_WEEK_NAME_LENGTH];
        uint16_t size;
    } gxSeasonProfileWeekName;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxSeasonProfileName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        gxtime start;
#ifdef DLMS_IGNORE_MALLOC
        gxSeasonProfileWeekName weekName;
#else
        gxByteBuffer weekName;
#endif /*DLMS_IGNORE_MALLOC */
    } gxSeasonProfile;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_SEASON_WEEK_PROFILE_NAME_LENGTH];
        uint16_t size;
    } gxWeekProfileName;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxWeekProfileName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        unsigned char monday;
        unsigned char tuesday;
        unsigned char wednesday;
        unsigned char thursday;
        unsigned char friday;
        unsigned char saturday;
        unsigned char sunday;
    } gxWeekProfile;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
        gxtime startTime;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *script;
#else
        unsigned char scriptLogicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        uint16_t scriptSelector;
    } gxDayProfileAction;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    typedef struct
    {
        unsigned char dayId;
        gxArray daySchedules; /*gxDayProfileAction */
    } gxDayProfile;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActivityCalendar
    */
    /**
     * @brief Activity calendar.
     *
     * An activity calendar chooses daily actions through season, week and day profiles. Separate
     * active and passive calendars allow a new timetable to be prepared before it takes effect.
     *
     * Source: Gurux.Documenter/pages/Activity.calendar.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Active calendar name: Names the calendar currently in operation.
     *
     * 3. Active season profile: Defines when each active season starts and which week profile it uses.
     *
     * 4. Active week profile table: Maps weekdays to day profiles for the active calendar.
     *
     * 5. Active day profile table: Defines the timed script actions in each active day profile.
     *
     * Prepare changes in the passive day profile table, then use the Activate passive calendar action
     * to make the new calendar active.
     *
     * 6. Passive calendar name: Names the calendar being prepared for later use.
     *
     * 7. Passive season profile: Defines the seasons and their week profiles in the passive calendar.
     *
     * 8. Passive week profile table: Maps weekdays to day profiles in the passive calendar.
     *
     * 9. Passive day profile table: Defines the timed script actions in the passive day profiles.
     *
     * 10. Time: Sets the date and time for activating the passive calendar.
     *
     * @par COSEM actions
     * 1. Activate passive calendar: Copy all passive calendar targets to active.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        gxByteBuffer calendarNameActive;
        gxByteBuffer calendarNamePassive;
        gxArray seasonProfileActive;     /* gxSeasonProfile */
        gxArray weekProfileTableActive;  /* gxWeekProfile */
        gxArray dayProfileTableActive;   /* gxDayProfile */
        gxArray seasonProfilePassive;    /* gxSeasonProfile */
        gxArray dayProfileTablePassive;  /* gxDayProfile */
        gxArray weekProfileTablePassive; /* gxWeekProfile */
        /*Activate passive calendar time. */
        /**
         * Attribute 10: Sets the date and time for activating the passive calendar.
         */
        gxtime time;
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxActivityCalendar;

#endif /* DLMS_IGNORE_ACTIVITY_CALENDAR */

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

#ifndef DLMS_IGNORE_REGISTER_MONITOR
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterMonitor
    */
    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        uint16_t objectType;
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        signed char attributeIndex;
    } gxMonitoredValue;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterMonitor
    */
    typedef struct
    {
        gxActionItem actionUp;
        gxActionItem actionDown;
    } gxActionSet;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterMonitor
    */
    /**
     * @brief Register Monitor.
     *
     * A register monitor compares a selected measurement with one or more thresholds. It associates
     * upward and downward crossings with script actions.
     *
     * Source: Gurux.Documenter/pages/Register.Monitor.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Thresholds: Lists the threshold values against which the measurement is compared.
     *
     * 3. Monitored value: Identifies the object and attribute whose value is monitored.
     *
     * 4. Actions: Defines the upward-crossing and downward-crossing script actions for each threshold.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 4: Defines the upward-crossing and downward-crossing script actions for each
         * threshold.
         */
        gxArray actions; /*gxActionSet */
        /**
         * Attribute 3: Identifies the object and attribute whose value is monitored.
         */
        gxMonitoredValue monitoredValue;
        /*List of threshold values. */
        /**
         * Attribute 2: Lists the threshold values against which the measurement is compared.
         */
        variantArray thresholds; /*dlmsVARIANT */
        /*List of last values. This is needed so script is not invoked several times. */
        variantArray lastValues;
    } gxRegisterMonitor;

#endif /*DLMS_IGNORE_REGISTER_MONITOR */

#ifndef DLMS_IGNORE_ACTION_SCHEDULE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSActionSchedule
    */
    /**
     * @brief Single action schedule.
     *
     * An action schedule runs a selected script at configured dates and times. It is useful for timed
     * operations that do not need a full tariff calendar.
     *
     * Source: Gurux.Documenter/pages/Single.action.schedule.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Executed script logical name: Identifies the Script table object and the script selector to
     * execute.
     *
     * See Script table for the script definition.
     *
     * 3. Type: Defines the scheduling pattern and which date or time fields can vary.
     *
     * 4. Execution time: Lists the dates and times at which the selected script should run.
     *
     * The execution time does not carry time-zone or daylight-saving fields. Follow the meter's
     * documented interpretation of the schedule time; do not assume every meter uses the same time
     * convention.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxScriptTable *executedScript;
#else
        /**
         * Attribute 2: Identifies the Script table object and the script selector to execute.
         *
         * See Script table for the script definition.
         */
        unsigned char executedScriptLogicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        uint16_t executedScriptSelector;
        /**
         * Attribute 3: Defines the scheduling pattern and which date or time fields can vary.
         */
        DLMS_SINGLE_ACTION_SCHEDULE_TYPE type;
        /**
         * Attribute 4: Lists the dates and times at which the selected script should run.
         *
         * The execution time does not carry time-zone or daylight-saving fields. Follow the meter's
         * documented interpretation of the schedule time; do not assume every meter uses the same time
         * convention.
         */
        gxArray executionTime; /*gxTime */
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxActionSchedule;

#endif /*DLMS_IGNORE_ACTION_SCHEDULE */

#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIecHdlcSetup
    */
    /**
     * @brief IEC HDLC setup.
     *
     * This object configures the meter's HDLC communication port. It defines the line speed,
     * addressing, frame limits and timeouts used for a serial connection.
     *
     * Source: Gurux.Documenter/pages/IEC.HDLC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Communication speed: Sets the port's communication rate. Another protocol's entry procedure
     * may override this rate.
     *
     * 3. Window size transmit: Sets how many frames the meter may send before receiving an
     * acknowledgement. Connection setup can negotiate another value.
     *
     * 4. Window size receive: Sets how many frames the meter may receive before sending an
     * acknowledgement. Connection setup can negotiate another value.
     *
     * 5. Maximum information length transmit (version 0): Limits the information field in transmitted
     * frames to 32-128 bytes. A smaller size can be agreed during connection setup.
     *
     * 5. Maximum information length transmit (version 1): Limits the information field in transmitted
     * frames to 32-2030 bytes. A smaller size can be agreed during connection setup.
     *
     * 6. Maximum information length receive (version 0): Limits the information field in received
     * frames to 32-128 bytes. A smaller size can be agreed during connection setup.
     *
     * 6. Maximum information length receive (version 1): Limits the information field in received
     * frames to 32-2030 bytes. A smaller size can be agreed during connection setup.
     *
     * 7. Intercharacter timeout (version 0): Sets the gap in milliseconds after which received bytes
     * are treated as a complete frame. The configured range is 20-1000 milliseconds.
     *
     * 7. Intercharacter timeout (version 1): Sets the gap in milliseconds after which received bytes
     * are treated as a complete frame. The configured range is 20-6000 milliseconds.
     *
     * 8. Inactivity timeout: Sets how many seconds without a received frame cause disconnection. Zero
     * disables this timeout.
     *
     * 9. Device address: Holds the physical HDLC address used to reach the device.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-9; version 1: attributes 1-9). Use the version-specific descriptions above when an
     * attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 8: Sets how many seconds without a received frame cause disconnection. Zero disables
         * this timeout.
         */
        uint16_t inactivityTimeout;
        /**
         * Attribute 9: Holds the physical HDLC address used to reach the device.
         */
        uint16_t deviceAddress;
        uint16_t maximumInfoLengthTransmit;
        /**
         * Attribute 2: Sets the port's communication rate. Another protocol's entry procedure may override
         * this rate.
         */
        DLMS_BAUD_RATE communicationSpeed;
        /**
         * Attribute 3: Sets how many frames the meter may send before receiving an acknowledgement.
         * Connection setup can negotiate another value.
         */
        unsigned char windowSizeTransmit;
        /**
         * Attribute 4: Sets how many frames the meter may receive before sending an acknowledgement.
         * Connection setup can negotiate another value.
         */
        unsigned char windowSizeReceive;
        uint16_t interCharachterTimeout;
        uint16_t maximumInfoLengthReceive;
    } gxIecHdlcSetup;

#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */

#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIecTwistedPairSetup
    */
    /**
     * @brief Twisted pair setup.
     *
     * This object configures communication over a twisted pair line with carrier signalling. It
     * defines how the meter participates in the network and which addressing information it accepts.
     *
     * Source: Gurux.Documenter/pages/Twisted.pair.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Mode: Selects whether the interface is inactive, always active or uses a
     * manufacturer-specific operating mode.
     *
     * 3. Speed: Sets the communication rate supported by the port.
     *
     * 4. Primary addresses: Lists the primary station addresses assigned to the device's logical
     * devices.
     *
     * 5. TABi values: Lists the TAB(i) response values used when stations are discovered or called
     * without their normal address.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     *
     * @note obj_methodCount reports one method slot, but no action description
     * or generic invoke handler is provided for that slot.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*
         * Working mode.
         */
        /**
         * Attribute 2: Selects whether the interface is inactive, always active or uses a
         * manufacturer-specific operating mode.
         */
        DLMS_IEC_TWISTED_PAIR_SETUP_MODE mode;

        /*
         * Communication speed.
         */
        /**
         * Attribute 3: Sets the communication rate supported by the port.
         */
        DLMS_BAUD_RATE speed;

        /*
         * List of Primary Station Addresses.
         */
        /**
         * Attribute 4: Lists the primary station addresses assigned to the device's logical devices.
         */
        gxByteBuffer primaryAddresses;

        /*
         * List of the TAB(i) for which the real equipment has been programmed in
         * the case of forgotten station call.
         */
        gxByteBuffer tabis;
    } gxIecTwistedPairSetup;
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */

#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMbusSlavePortSetup
    */
    /**
     * @brief M-Bus slave port setup.
     *
     * Configures the speed and address of a device responding as an M-Bus slave.
     *
     * Source: Gurux.Documenter/pages/M-Bus.slave.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Default Baud Rate: Selects the baud rate used when the port starts or returns to its default
     * state.
     *
     * 3. Available Baud rate: Shows the communication speed available for operation on the port.
     *
     * 4. Address State: Reports whether an address has been assigned to the device since power up.
     *
     * 5. Bus Address: Contains the bus address used by the master to select this slave.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        DLMS_BAUD_RATE defaultBaud;
        DLMS_BAUD_RATE availableBaud;
        /**
         * Attribute 4: Reports whether an address has been assigned to the device since power up.
         */
        DLMS_ADDRESS_STATE addressState;
        /**
         * Attribute 5: Contains the bus address used by the master to select this slave.
         */
        unsigned char busAddress;
    } gxMbusSlavePortSetup;

#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */

#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
    /*Last changed value.*/
    typedef struct
    {
        /*Attribute ID.*/
        unsigned char attributeId;
        gxtime timeStamp;
    } gxCaptureTime;

    typedef struct
    {
        /*Client ID.*/
        unsigned char clientId;
        /*Counter.*/
        uint32_t counter;
        /*Time stamp.*/
        gxtime timeStamp;
    } gxBroadcastFrameCounter;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMbusDiagnostic
    */
    /**
     * @brief M-Bus diagnostics.
     *
     * Shows the health and traffic statistics of an M-Bus communication link.
     *
     * Source: Gurux.Documenter/pages/M-Bus.diagnostics.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Received signal strength: Shows the strength of the last received wireless M-Bus signal in
     * dBm. This applies to bidirectional wireless communication.
     *
     * 3. Channel Id: Identifies the channel on which communication is taking place.
     *
     * 4. Link status: Reports the current condition of the communication link.
     *
     * 5. Broadcast frames: Records broadcast reception counts separately for each client identifier,
     * together with the time of the last received frame.
     *
     * 6. Transmissions: Counts frames transmitted by the interface.
     *
     * 7. Received frames: Counts received frames that passed their checksum check.
     *
     * 8. Failed received frames: Counts received frames that failed their checksum check.
     *
     * 9. Capture time: Identifies the most recently changed diagnostic attribute and records when it
     * changed.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note The generic action handler resets diagnostic counters and capture time.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*Received signal strength in dBm.*/
        /**
         * Attribute 2: Shows the strength of the last received wireless M-Bus signal in dBm. This applies
         * to bidirectional wireless communication.
         */
        unsigned char receivedSignalStrength;
        /*Currently used channel ID.*/
        /**
         * Attribute 3: Identifies the channel on which communication is taking place.
         */
        unsigned char channelId;
        /*Link status.*/
        /**
         * Attribute 4: Reports the current condition of the communication link.
         */
        DLMS_MBUS_LINK_STATUS linkStatus;
        /*Broadcast frame counters*/
        /**
         * Attribute 5: Records broadcast reception counts separately for each client identifier, together
         * with the time of the last received frame.
         */
        gxArray broadcastFrames;
        /*Transmitted frames.*/
        /**
         * Attribute 6: Counts frames transmitted by the interface.
         */
        uint32_t transmissions;
        /*Received frames with a correct checksum.*/
        /**
         * Attribute 7: Counts received frames that passed their checksum check.
         */
        uint32_t receivedFrames;
        /*Received frames with a incorrect checksum.*/
        /**
         * Attribute 8: Counts received frames that failed their checksum check.
         */
        uint32_t failedReceivedFrames;
        /* Last time when receivedSignalStrength, linkStatus, transmissions,
        receivedFrames or failedReceivedFrames was changed.*/
        /**
         * Attribute 9: Identifies the most recently changed diagnostic attribute and records when it
         * changed.
         */
        gxCaptureTime captureTime;
    } gxMbusDiagnostic;
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */

#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMBusPortSetup
    */
    /**
     * @brief M-Bus port setup.
     *
     * Configures an M-Bus port through which a device provides its DLMS server. It includes
     * addressing, packet size and listening periods.
     *
     * Source: Gurux.Documenter/pages/M-Bus.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Profile selection: Selects the wired or wireless M-Bus communication profile used by the
     * port.
     *
     * 3. Port communication status: Reports whether the port is available for communication and its
     * current communication state.
     *
     * 4. Data header type: Selects the format of the M-Bus header carried before the application data.
     *
     * 5. Primary address: Sets the short M-Bus address used to address the device.
     *
     * 6. Identification number: Contains the device identification number used in its M-Bus identity.
     *
     * 7. Manufacturer Id: Contains the manufacturer code in the M-Bus identity.
     *
     * 8. MBus version: Contains the device revision used in the M-Bus identity.
     *
     * 9. Device type: Identifies the device category or measured medium in the M-Bus identity.
     *
     * 10. Max PDU size: Sets the largest protocol data unit that the port can handle.
     *
     * 11. Listening window: Lists the time periods during which the port listens for incoming
     * communication.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*References an M-Bus communication port setup object describing
        the physical capabilities for wired or wireless communication.*/
        /**
         * Attribute 2: Selects the wired or wireless M-Bus communication profile used by the port.
         */
        unsigned char profileSelection[6];
        /*Communication status of the M-Bus node.*/
        /**
         * Attribute 3: Reports whether the port is available for communication and its current
         * communication state.
         */
        DLMS_MBUS_PORT_COMMUNICATION_STATE portCommunicationStatus;
        /*M-Bus data header type.*/
        /**
         * Attribute 4: Selects the format of the M-Bus header carried before the application data.
         */
        DLMS_MBUS_DATA_HEADER_TYPE dataHeaderType;
        /*he primary address of the M-Bus slave device.*/
        /**
         * Attribute 5: Sets the short M-Bus address used to address the device.
         */
        unsigned char primaryAddress;
        /*Identification Number element of the data header.*/
        /**
         * Attribute 6: Contains the device identification number used in its M-Bus identity.
         */
        uint32_t identificationNumber;
        /*Manufacturer Identification element.*/
        /**
         * Attribute 7: Contains the manufacturer code in the M-Bus identity.
         */
        uint16_t manufacturerId;
        /*M-Bus version.*/
        /**
         * Attribute 8: Contains the device revision used in the M-Bus identity.
         */
        unsigned char mBusVersion;
        /*Device type.*/
        /**
         * Attribute 9: Identifies the device category or measured medium in the M-Bus identity.
         */
        DLMS_MBUS_METER_TYPE deviceType;
        /**
         * Attribute 10: Sets the largest protocol data unit that the port can handle.
         */
        uint16_t maxPduSize;
        /**
         * Attribute 11: Lists the time periods during which the port listens for incoming communication.
         */
        gxArray listeningWindow;
    } gxMBusPortSetup;
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */

#ifndef DLMS_IGNORE_UTILITY_TABLES
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSUtilityTables
    */
    /**
     * @brief Utility tables.
     *
     * Utility tables exposes a table identified by a table number as a sequence of bytes. The meaning
     * of those bytes belongs to the table format used by the device.
     *
     * Source: Gurux.Documenter/pages/Utility.tables.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Table id: Identifies the table represented by this object.
     *
     * For an ANSI C12.19 mapping, this is the ANSI table number.
     *
     * 3. Length: Shows the table length in bytes.
     *
     * For an ANSI C12.19 mapping, this is the length of that table.
     *
     * 4. Buffer: Contains the table data as bytes.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     *
     * @note obj_methodCount reports one method slot, but no action description
     * or generic invoke handler is provided for that slot.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Identifies the table represented by this object.
         *
         * For an ANSI C12.19 mapping, this is the ANSI table number.
         */
        uint16_t tableId;
        /**
         * Attribute 4: Contains the table data as bytes.
         */
        gxByteBuffer buffer;
    } gxUtilityTables;
#endif /*DLMS_IGNORE_UTILITY_TABLES */

#ifndef DLMS_IGNORE_MODEM_CONFIGURATION

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_MODEM_INITIALIZATION_STRING_LENGTH];
        uint16_t size;
    } gxModemInitialisationString;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSModemConfiguration
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxModemInitialisationString request;
        gxModemInitialisationString response;
#else
        gxByteBuffer request;
        gxByteBuffer response;
#endif /*DLMS_IGNORE_MALLOC */
        uint16_t delay;
    } gxModemInitialisation;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_MODEM_PROFILE_STRING_LENGTH];
        uint16_t size;
    } gxModemProfile;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSModemConfiguration
    */
    /**
     * @brief Modem configuration.
     *
     * This object configures communication between a meter and its modem. It supplies the serial rate,
     * startup commands and modem-specific response strings.
     *
     * Source: Gurux.Documenter/pages/Modem.configuration.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Communication speed: Sets the rate between the meter and modem. This may differ from the
     * speed of the external network connection.
     *
     * 3. Initialization strings: Lists startup commands and their expected responses, in execution
     * order. Each entry includes the wait in milliseconds after its matching response before the next
     * command is sent.
     *
     * 4. Modem profile: Maps familiar modem responses such as connect, busy or no carrier to the text
     * used by the installed modem.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        gxArray initialisationStrings; /*gxModemInitialisation */
        /**
         * Attribute 4: Maps familiar modem responses such as connect, busy or no carrier to the text used
         * by the installed modem.
         */
        gxArray modemProfile; /* gxByteBuffer */
        /**
         * Attribute 2: Sets the rate between the meter and modem. This may differ from the speed of the
         * external network connection.
         */
        DLMS_BAUD_RATE communicationSpeed;
    } gxModemConfiguration;

#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */

    typedef struct
    {
        gxtime first;
        gxtime second;
    } gxTimePair;

#ifndef DLMS_IGNORE_AUTO_ANSWER
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAutoAnswer
    */
    /**
     * @brief Auto answer.
     *
     * This object controls how a meter answers incoming modem calls. It can share a telephone line by
     * limiting answering times, accepted calls and ring counts.
     *
     * Source: Gurux.Documenter/pages/Auto.answer.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Mode: Selects how incoming calls are handled, including dedicated or shared line operation
     * and limits based on calls or successful sessions.
     *
     * 3. Listening window: Lists the start and end times of periods in which the meter can answer.
     * Date patterns can make the periods repeat.
     *
     * 4. Status: Shows whether answering is active, inactive or locked for the current window. The
     * next listening window can enable answering again.
     *
     * 5. Number of calls: Sets the call limit used by shared line modes. Zero means there is no limit.
     *
     * 6. Number of rings: Sets separate ring counts for answering inside and outside the listening
     * window. A zero count disables answering for that case.
     *
     * 7. Allowed callers: Lists caller numbers accepted for normal calls or wake-up requests. Caller
     * identification support is required.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-6; version 1: attributes 1-6; version 2: attributes 1-7). Use the version-specific
     * descriptions above when an attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 6: Sets separate ring counts for answering inside and outside the listening window. A
         * zero count disables answering for that case.
         */
        unsigned char numberOfRingsInListeningWindow;
        /**
         * Attribute 6: Sets separate ring counts for answering inside and outside the listening window. A
         * zero count disables answering for that case.
         */
        unsigned char numberOfRingsOutListeningWindow;
        /**
         * Attribute 2: Selects how incoming calls are handled, including dedicated or shared line
         * operation and limits based on calls or successful sessions.
         */
        DLMS_AUTO_ANSWER_MODE mode;
        /**
         * Attribute 3: Lists the start and end times of periods in which the meter can answer. Date
         * patterns can make the periods repeat.
         */
        gxArray listeningWindow;
        /**
         * Attribute 4: Shows whether answering is active, inactive or locked for the current window. The
         * next listening window can enable answering again.
         */
        DLMS_AUTO_ANSWER_STATUS status;
        /**
         * Attribute 5: Sets the call limit used by shared line modes. Zero means there is no limit.
         */
        unsigned char numberOfCalls;
    } gxAutoAnswer;

#endif /*DLMS_IGNORE_AUTO_ANSWER */

#ifndef DLMS_IGNORE_AUTO_CONNECT
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAutoConnect
    */
    /**
     * @brief Auto Connect.
     *
     * This object controls outgoing connections or messages initiated by a meter. It defines
     * connection timing, retry behavior and destinations.
     *
     * Source: Gurux.Documenter/pages/Auto.Connect.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Mode (version 0): Selects whether automatic dialling is disabled, always allowed, limited to
     * the calling window, or allowed outside the window for alarms. Values 200-255 are manufacturer
     * specific.
     *
     * 2. Mode (version 1): Selects automatic dialling timing or delivery by SMS over the mobile or
     * telephone network, or by email. Values 200-255 are manufacturer specific.
     *
     * 2. Mode (version 2): Selects dialling and message delivery behavior, or packet network
     * connection modes 101-104. Packet modes keep the device connected permanently or during the
     * calling window, or connect when the connect method is invoked. Values 200-255 are manufacturer
     * specific.
     *
     * 3. Repetitions: Sets the maximum number of retries after unsuccessful connection attempts.
     *
     * 4. Repetition delay: Sets the wait in seconds before retrying a failed connection. Zero leaves
     * the delay unspecified.
     *
     * 5. Calling window: Lists the periods during which outgoing connection activity is allowed,
     * subject to the selected mode.
     *
     * 6. Phone list (version 0): Lists telephone numbers the modem calls for outgoing communication.
     *
     * 6. Destinations (versions 1-2): Lists remote destinations, such as telephone numbers or email
     * addresses, used for outgoing communication.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-6; version 1: attributes 1-6; version 2: attributes 1-6). Use the version-specific
     * descriptions above when an attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Connect: Requests a connection using the configured destinations and connection policy.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Communication is performed by the application action callback.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2 (Mode (version 0)): Selects whether automatic dialling is disabled, always allowed,
         * limited to the calling window, or allowed outside the window for alarms. Values 200-255 are
         * manufacturer specific. Attribute 2 (Mode (version 1)): Selects automatic dialling timing or
         * delivery by SMS over the mobile or telephone network, or by email. Values 200-255 are
         * manufacturer specific. Attribute 2 (Mode (version 2)): Selects dialling and message delivery
         * behavior, or packet network connection modes 101-104. Packet modes keep the device connected
         * permanently or during the calling window, or connect when the connect method is invoked. Values
         * 200-255 are manufacturer specific.
         */
        DLMS_AUTO_CONNECT_MODE mode;
        /**
         * Attribute 5: Lists the periods during which outgoing connection activity is allowed, subject to
         * the selected mode.
         */
        gxArray callingWindow;
        /*Array of destination strings. */
        /**
         * Attribute 6: Lists remote destinations, such as telephone numbers or email addresses, used for
         * outgoing communication.
         */
        gxArray destinations;
        /**
         * Attribute 4: Sets the wait in seconds before retrying a failed connection. Zero leaves the delay
         * unspecified.
         */
        uint16_t repetitionDelay;
        /**
         * Attribute 3: Sets the maximum number of retries after unsuccessful connection attempts.
         */
        unsigned char repetitions;
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
    } gxAutoConnect;
#endif /*DLMS_IGNORE_AUTO_CONNECT */

#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTcpUdpSetup
    */
    /**
     * @brief Tcp Udp Setup.
     *
     * This object configures the transport endpoint used for meter communication over an IP network.
     * It links the listening port to IP settings and defines connection limits.
     *
     * Source: Gurux.Documenter/pages/Tcp.Udp.Setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Port: Sets the TCP or UDP listening port for meter communication, or the UDP endpoint used by
     * CoAP.
     *
     * 3. IP reference: Identifies the IPv4 or IPv6 setup object that supplies the underlying network
     * configuration.
     *
     * See IPv4 setup and IPv6 setup for the underlying interface settings.
     *
     * 4. Maximum segment size: Advertises the maximum TCP receive segment size to the other endpoint
     * during connection establishment.
     *
     * 5. Maximum simultaneous connections: Limits how many transport connections the meter can support
     * at once.
     *
     * 6. Inactivity timeout: Sets how many seconds without received traffic cause an idle TCP
     * connection to close. Zero disables this timeout.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Sets the TCP or UDP listening port for meter communication, or the UDP endpoint
         * used by CoAP.
         */
        uint16_t port;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        /**
         * Attribute 3: Identifies the IPv4 or IPv6 setup object that supplies the underlying network
         * configuration.
         *
         * See IPv4 setup and IPv6 setup for the underlying interface settings.
         */
        gxObject *ipSetup;
#else
        /*Logical name. */
        /**
         * Attribute 3: Identifies the IPv4 or IPv6 setup object that supplies the underlying network
         * configuration.
         *
         * See IPv4 setup and IPv6 setup for the underlying interface settings.
         */
        unsigned char ipReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 5: Limits how many transport connections the meter can support at once.
         */
        unsigned char maximumSimultaneousConnections;
        /**
         * Attribute 6: Sets how many seconds without received traffic cause an idle TCP connection to
         * close. Zero disables this timeout.
         */
        uint16_t inactivityTimeout;
        /**
         * Attribute 4: Advertises the maximum TCP receive segment size to the other endpoint during
         * connection establishment.
         */
        uint16_t maximumSegmentSize;
    } gxTcpUdpSetup;

#endif /*DLMS_IGNORE_TCP_UDP_SETUP */

#ifndef DLMS_IGNORE_IP4_SETUP
#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_IP4_SETUP_IP_OPTION_DATA_LENGTH];
        uint16_t size;
    } gxip4SetupIpOptionData;
#endif /*DLMS_IGNORE_MALLOC */
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSip4SetupIpOption
    */
    typedef struct
    {
        DLMS_IP_OPTION_TYPE type;
        unsigned char length;
#ifdef DLMS_IGNORE_MALLOC
        gxip4SetupIpOptionData data;
#else
        gxByteBuffer data;
#endif /*DLMS_IGNORE_MALLOC */
    } gxip4SetupIpOption;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIp4Setup
    */
    /**
     * @brief IPv4 setup.
     *
     * This object holds the IPv4 network settings for a meter interface. It connects IP addressing and
     * routing to the underlying communication link.
     *
     * Source: Gurux.Documenter/pages/IPv4.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Data link layer reference: Identifies the setup object for the link that carries IPv4
     * traffic.
     *
     * For an Ethernet interface, the reference can identify the MAC address setup object.
     *
     * 3. IP address: Holds the IPv4 address assigned to this interface.
     *
     * 4. Multicast IP addresses: Lists multicast group addresses used by the interface to receive
     * group traffic.
     *
     * 5. IP options: Holds optional IPv4 packet settings, with each option's type, length and data.
     *
     * 6. Subnet mask: Defines which part of an IPv4 address identifies the local network.
     *
     * 7. Gateway IP address: Sets the router address used to reach destinations outside the local
     * network.
     *
     * 8. Use DHCP: Selects whether the interface obtains IPv4 configuration automatically through
     * DHCP.
     *
     * 9. Primary DNS address: Sets the preferred DNS server used to resolve host names.
     *
     * 10. Secondary DNS address: Sets an additional DNS server for name resolution when the preferred
     * server is unavailable.
     *
     * @par COSEM actions
     * 1. Add multicast IP address: Adds an address to the multicast address list.
     *
     * Parameter: address: unsigned 32-bit IPv4 multicast address.
     *
     * 2. Delete multicast IP address: Removes an address from the multicast address list.
     *
     * Parameter: address: unsigned 32-bit IPv4 multicast address.
     *
     * 3. Get number of multicast IP addresses: Returns the number of multicast addresses.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Network-dependent actions are supplied through the application action callback.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        /**
         * Attribute 2: Identifies the setup object for the link that carries IPv4 traffic.
         *
         * For an Ethernet interface, the reference can identify the MAC address setup object.
         */
        gxObject *dataLinkLayer;
#else
        /**
         * Attribute 2: Identifies the setup object for the link that carries IPv4 traffic.
         *
         * For an Ethernet interface, the reference can identify the MAC address setup object.
         */
        unsigned char dataLinkLayerReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Holds the IPv4 address assigned to this interface.
         */
        uint32_t ipAddress;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxArray multicastIPAddress;
#else
        variantArray multicastIPAddress;
#endif /*DLMS_IGNORE_MALLOC */
        /**
         * Attribute 5: Holds optional IPv4 packet settings, with each option's type, length and data.
         */
        gxArray ipOptions; /*gxip4SetupIpOption */
        /**
         * Attribute 6: Defines which part of an IPv4 address identifies the local network.
         */
        uint32_t subnetMask;
        /**
         * Attribute 7: Sets the router address used to reach destinations outside the local network.
         */
        uint32_t gatewayIPAddress;
        /**
         * Attribute 8: Selects whether the interface obtains IPv4 configuration automatically through
         * DHCP.
         */
        unsigned char useDHCP;
        /**
         * Attribute 9: Sets the preferred DNS server used to resolve host names.
         */
        uint32_t primaryDNSAddress;
        /**
         * Attribute 10: Sets an additional DNS server for name resolution when the preferred server is
         * unavailable.
         */
        uint32_t secondaryDNSAddress;
        dlmsVARIANT value;
    } gxIp4Setup;
#endif /*DLMS_IGNORE_IP4_SETUP */

#ifndef DLMS_IGNORE_IP6_SETUP

    /* Enumerated Address config modes. */
    typedef enum
    {
        /* Auto Configuration. */
        DLMS_IP6_ADDRESS_CONFIG_MODE_AUTO,
        /* DHCP v6. */
        DLMS_IP6_ADDRESS_CONFIG_MODE_DHCP_V6,
        /* Manual */
        DLMS_IP6_ADDRESS_CONFIG_MODE_MANUAL,
        /* Neighbour Discovery. */
        DLMS_IP6_ADDRESS_CONFIG_MODE_NEIGHBOUR_DISCOVERY
    } DLMS_IP6_ADDRESS_CONFIG_MODE;

    typedef struct
    {
        /**
        * Gives the maximum number of router solicitation retries to be performed
        * by a node if the expected router advertisement has not been received.
        */
        unsigned char maxRetry;
        /**
        * Gives the waiting time in milliseconds between two successive router
        * solicitation retries.
        */
        uint16_t retryWaitTime;
        /**
        * Gives the router advertisement transmission period in seconds.
        */
        uint32_t sendPeriod;
    } gxNeighborDiscoverySetup;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIp6Setup
    */
    /**
     * @brief IPv6 setup.
     *
     * This object holds IPv6 addressing and network behavior for a meter interface. An interface can
     * have several addresses and gateway entries.
     *
     * Source: Gurux.Documenter/pages/IPv6.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Data link layer reference: Identifies the setup object for the link that carries IPv6
     * traffic.
     *
     * 3. Address configuration mode: Selects how IPv6 addresses are obtained, such as automatic
     * configuration, DHCPv6 or manual settings.
     *
     * 4. Unicast IP addresses: Lists the interface's individual IPv6 addresses, including local or
     * global addresses.
     *
     * 5. Multicast IP addresses: Lists the IPv6 multicast groups used by the interface.
     *
     * 6. Gateway IP addresses: Lists IPv6 router addresses used to reach other networks.
     *
     * 7. Primary DNS address: Sets the preferred IPv6 DNS server for resolving host names.
     *
     * 8. Secondary DNS address: Sets an additional IPv6 DNS server for name resolution.
     *
     * 9. Traffic class: Sets the IPv6 traffic class field used to identify traffic treatment or
     * priority.
     *
     * 10. Neighbor discovery setup: Sets the maximum router solicitation retries, the wait between
     * retries and the interval for sending router advertisements.
     *
     * @par COSEM actions
     * 1. Add IPv6 address: Add IPv6 address.
     *
     * Parameter: structure { type: enum selecting unicast, multicast or gateway, address: 16-octet
     * IPv6 address }.
     *
     * 2. Remove IPv6 address: Remove IPv6 address.
     *
     * Parameter: structure { type: enum selecting unicast, multicast or gateway, address: 16-octet
     * IPv6 address }.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        /**
         * Attribute 2: Identifies the setup object for the link that carries IPv6 traffic.
         */
        gxObject *dataLinkLayer;
#else
        /**
         * Attribute 2: Identifies the setup object for the link that carries IPv6 traffic.
         */
        unsigned char dataLinkLayerReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        DLMS_IP6_ADDRESS_CONFIG_MODE addressConfigMode;
        gxArray unicastIPAddress;   /*List<IN6_ADDR> */
        gxArray multicastIPAddress; /*List<IN6_ADDR> */
        gxArray gatewayIPAddress;   /*List<IN6_ADDR> */
        /**
         * Attribute 7: Sets the preferred IPv6 DNS server for resolving host names.
         */
        IN6_ADDR primaryDNSAddress;
        /**
         * Attribute 8: Sets an additional IPv6 DNS server for name resolution.
         */
        IN6_ADDR secondaryDNSAddress;
        /**
         * Attribute 9: Sets the IPv6 traffic class field used to identify traffic treatment or priority.
         */
        unsigned char trafficClass;
        /**
         * Attribute 10: Sets the maximum router solicitation retries, the wait between retries and the
         * interval for sending router advertisements.
         */
        gxArray neighborDiscoverySetup; /*List<gxNeighborDiscoverySetup> */
    } gxIp6Setup;
#endif /*DLMS_IGNORE_IP6_SETUP */

#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMacAddressSetup
    */
    /**
     * @brief MAC address setup.
     *
     * This object holds the hardware address used by a network interface. The MAC address identifies
     * the interface on its local link.
     *
     * Source: Gurux.Documenter/pages/MAC.address.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. MAC address: Holds the interface's link layer address, commonly shown as six hexadecimal byte
     * pairs for Ethernet.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Holds the interface's link layer address, commonly shown as six hexadecimal byte
         * pairs for Ethernet.
         */
        gxByteBuffer macAddress;
    } gxMacAddressSetup;
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */

#ifndef DLMS_IGNORE_PPP_SETUP
    typedef enum
    {
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_MAX_REC_UNIT = 1,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_ASYNC_CONTROL_CHAR_MAP = 2,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_AUTH_PROTOCOL = 3,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_MAGIC_NUMBER = 5,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_PROTOCOL_FIELD_COMPRESSION = 7,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_ADDRESS_AND_CTR_COMPRESSION = 8,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_FCS_ALTERNATIVES = 9,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_CALLBACK = 13
    } DLMS_PPP_SETUP_LCP_OPTION_TYPE;

    typedef enum
    {
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_IPCOMPRESSIONPROTOCOL = 2,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_PREFLOCALIP = 3,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_PREFPEERIP = 20,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_GAO = 21,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_USIP = 22
    } DLMS_PPP_SETUP_IPCP_OPTION_TYPE;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPppSetup
    */
    typedef struct
    {
        DLMS_PPP_SETUP_LCP_OPTION_TYPE type;
        unsigned char length;
        dlmsVARIANT data;
    } gxpppSetupLcpOption;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPppSetup
    */
    typedef struct
    {
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE type;
        unsigned char length;
        dlmsVARIANT data;
    } gxpppSetupIPCPOption;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPppSetup
    */
    /**
     * @brief PPP setup.
     *
     * This object configures a point-to-point connection that can carry IP communication. It links the
     * physical port to link negotiation, IP negotiation and authentication settings.
     *
     * Source: Gurux.Documenter/pages/PPP.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Physical layer reference: Identifies the setup object for the physical interface that carries
     * the PPP connection.
     *
     * 3. LCP options: Lists link negotiation options, such as receive size, authentication protocol
     * and compression settings.
     *
     * 4. IPCP options: Lists options negotiated for IP communication over the PPP link, such as IP
     * addressing.
     *
     * 5. PPP authentication: Holds the user name and password used when authentication is required for
     * the PPP connection.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 4: Lists options negotiated for IP communication over the PPP link, such as IP
         * addressing.
         */
        gxArray ipcpOptions; /* gxpppSetupIPCPOption */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *phy;
#else
        unsigned char PHYReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Lists link negotiation options, such as receive size, authentication protocol and
         * compression settings.
         */
        gxArray lcpOptions; /*CGXDLMSPppSetupLcpOption */
        gxByteBuffer userName;
        gxByteBuffer password;
        DLMS_PPP_AUTHENTICATION_TYPE authentication;
    } gxPppSetup;
#endif /*DLMS_IGNORE_PPP_SETUP */

#ifndef DLMS_IGNORE_GPRS_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGPRSSetup
    */
    typedef struct
    {
        unsigned char precedence;
        unsigned char delay;
        unsigned char reliability;
        unsigned char peakThroughput;
        unsigned char meanThroughput;
    } gxQualityOfService;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGPRSSetup
    */
    /**
     * @brief GPRS modem setup.
     *
     * This object holds the settings a cellular modem needs to obtain a GPRS packet data connection.
     * It includes the mobile network access point and requested service characteristics.
     *
     * Source: Gurux.Documenter/pages/GPRS.modem.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. APN: Sets the access point name used to reach the mobile packet data network.
     *
     * 3. PIN code: Holds the SIM personal identification number needed by the modem.
     *
     * 4. Default and requested quality of service: Holds separate default and requested service
     * parameters. Each set describes precedence, delay, reliability and throughput.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Sets the access point name used to reach the mobile packet data network.
         */
        gxByteBuffer apn;
        /**
         * Attribute 3: Holds the SIM personal identification number needed by the modem.
         */
        uint16_t pinCode;
        gxQualityOfService defaultQualityOfService;
        gxQualityOfService requestedQualityOfService;
    } gxGPRSSetup;
#endif /*DLMS_IGNORE_GPRS_SETUP */

#ifndef DLMS_IGNORE_SMTP_SETUP
    /** COSEM SmtpSetup (class 46), version 0. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: serverPort. */
        uint16_t serverPort;
        /** Attribute 3: userName. */
        gxByteBuffer userName;
        /** Attribute 4: loginPassword. */
        gxByteBuffer loginPassword;
        /** Attribute 5: serverAddress. */
        gxByteBuffer serverAddress;
        /** Attribute 6: senderAddress. */
        gxByteBuffer senderAddress;
    } gxSmtpSetup;
#endif

#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGsmDiagnostic
    */
    typedef struct
    {
        /*
        * Cell ID.
        */
        uint32_t cellId;

        /*
        * Location area code (LAC).
        */
        uint16_t locationId;

        /*
        * Signal quality.
        */
        unsigned char signalQuality;
        /*
        * Bit Error Rate.
        */
        unsigned char ber;
        /*
        * Mobile Country Code.
        */
        uint16_t mobileCountryCode;

        /*
        * Mobile Network Code.
        */
        uint16_t mobileNetworkCode;

        /*
        * Absolute radio frequency channel number.
        */
        uint32_t channelNumber;
    } gxGSMCellInfo;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGsmDiagnostic
    */
    typedef struct
    {
        /*
        * Four-byte cell ID.
        */
        uint32_t cellId;

        /*
        * Signal quality.
        */
        unsigned char signalQuality;
    } gxAdjacentCell;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGsmDiagnostic
    */
    /**
     * @brief GSM diagnostic.
     *
     * This object reports mobile network registration, active services and radio cell information. It
     * helps explain whether a meter's modem can communicate through the cellular network.
     *
     * Source: Gurux.Documenter/pages/GSM.diagnostic.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Operator: Shows the name of the mobile network operator.
     *
     * 3. Status: Shows modem registration state, such as searching, registered at home, roaming or
     * denied.
     *
     * 4. Circuit switch status: Shows whether the circuit switched service is inactive, receiving a
     * call or active.
     *
     * 5. Packet switch status (version 0): Reports inactive service, GPRS, EDGE, UMTS or HSDPA.
     *
     * 5. Packet switch status (versions 1-2): Reports inactive service, GPRS, EDGE, UMTS, HSDPA, LTE
     * or CDMA.
     *
     * 6. Cell information (version 0): Describes the serving cell using a 16-bit cell identifier,
     * location area code, signal quality and bit error rate.
     *
     * 6. Cell information (versions 1-2): Describes the serving cell using a 32-bit cell identifier,
     * location or tracking area code, signal quality, bit error rate, mobile country code, mobile
     * network code and radio channel number.
     *
     * 7. Adjacent cells (version 0): Lists nearby cells using 16-bit cell identifiers and their signal
     * quality.
     *
     * 7. Adjacent cells (versions 1-2): Lists nearby cells using 32-bit cell identifiers and their
     * signal quality.
     *
     * 8. Capture time: Shows when the diagnostic information was last captured.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-8; version 1: attributes 1-8; version 2: attributes 1-8). Use the version-specific
     * descriptions above when an attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*
        * Name of network operator.
        */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxByteBuffer operatorName;
#else
        char *operatorName;
#endif /*DLMS_IGNORE_MALLOC */

        /*
        * Registration status of the modem.
        */
        /**
         * Attribute 3: Shows modem registration state, such as searching, registered at home, roaming or
         * denied.
         */
        DLMS_GSM_STATUS status;

        /*
        * Registration status of the modem.
        */
        /**
         * Attribute 4: Shows whether the circuit switched service is inactive, receiving a call or active.
         */
        DLMS_GSM_CIRCUIT_SWITCH_STATUS circuitSwitchStatus;

        /*
        * Registration status of the modem.
        */
        /**
         * Attribute 5 (Packet switch status (version 0)): Reports inactive service, GPRS, EDGE, UMTS or
         * HSDPA. Attribute 5 (Packet switch status (versions 1-2)): Reports inactive service, GPRS, EDGE,
         * UMTS, HSDPA, LTE or CDMA.
         */
        DLMS_GSM_PACKET_SWITCH_STATUS packetSwitchStatus;

        /*
        * Registration status of the modem.
        */
        gxGSMCellInfo cellInfo;

        /*
        * Adjacent cells.
        */
        /**
         * Attribute 7 (Adjacent cells (version 0)): Lists nearby cells using 16-bit cell identifiers and
         * their signal quality. Attribute 7 (Adjacent cells (versions 1-2)): Lists nearby cells using
         * 32-bit cell identifiers and their signal quality.
         */
        gxArray adjacentCells; /*<GXAdjacentCell*> */

        /*
        * Date and time when the data have been last captured.
        */
        /**
         * Attribute 8: Shows when the diagnostic information was last captured.
         */
        gxtime captureTime;
    } gxGsmDiagnostic;
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */

#ifndef DLMS_IGNORE_REGISTER_TABLE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSRegisterTable
    */
    /**
     * @brief Properties.
     *
     * Register table object is used to group homogeneous entries.
     *
     * # Properties
     *
     * - 1. Logical Name
     *
     * Logical name of the object. - 2. Table cell values
     *
     * Array of the captured attributes , - 3. Table cell definition
     *
     * Array of captured register object and attribute index pairs. - 4. Scaler and unit.
     *
     * Used unit and the scaler of the value.
     *
     * Source: Gurux.Documenter/pages/Register.table.md.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Capture: Copies the target values to the table cell values list
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note This class has no case in the generic cosem_invoke dispatcher.
     * The server application must provide the action processing.
     *
     * @note The help describes reset and capture, while obj_methodCount reports
     * one method for this class. Neither action has a generic dispatcher case.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        variantArray tableCellValues;
        /** Attribute 3: common class, wildcard logical name and group E cells. */
        struct
        {
            uint16_t classId;
            unsigned char logicalName[6];
            gxByteBuffer groupEValues;
            signed char attributeIndex;
        } tableCellDefinition;
        signed char scaler;
        unsigned char unit;
        unsigned char unitRead;
    } gxRegisterTable;
#endif /*DLMS_IGNORE_REGISTER_TABLE */

#ifndef DLMS_IGNORE_STATUS_MAPPING
    /** COSEM class 63, version 0. Maps a status value to a reference table. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: status word, retaining its original DLMS type. */
        dlmsVARIANT statusWord;
        /** Attribute 3: reference table id and dynamically typed bit mapping. */
        struct
        {
            unsigned char referenceTableId;
            dlmsVARIANT referenceTableMapping;
        } mappingTable;
    } gxStatusMapping;
#endif /*DLMS_IGNORE_STATUS_MAPPING */

#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDisconnectControl
    */
    /**
     * @brief Disconnect control.
     *
     * Disconnect control represents a supply switch and the rules governing disconnection and
     * reconnection. It distinguishes the physical output from the control state.
     *
     * Source: Gurux.Documenter/pages/Disconnect.control.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Output state: Shows whether the physical output is connected or disconnected.
     *
     * 3. Control state: Shows the control state, such as disconnected, connected or ready for
     * reconnection.
     *
     * 4. Control mode (version 0): Selects modes 0-6, defining the allowed disconnection and
     * reconnection transitions and the roles of remote, manual and local control.
     *
     * 4. Control mode (version 1): Selects modes 0-7, defining the allowed disconnection and
     * reconnection transitions. Mode 7 permits local or remote reconnection from ready for
     * reconnection to connected, as well as manual reconnection.
     *
     * @par Versions
     * Versions 0 and 1 have the same attribute indexes. Version 1 extends the available control modes;
     * interpret the mode value according to the object version.
     *
     * @par COSEM actions
     * 1. Remote disconnect: Remote disconnect.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Remote reconnect: Remote reconnect.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Shows whether the physical output is connected or disconnected.
         */
        unsigned char outputState;
        /**
         * Attribute 3: Shows the control state, such as disconnected, connected or ready for reconnection.
         */
        DLMS_CONTROL_STATE controlState;
        /**
         * Attribute 4 (Control mode (version 0)): Selects modes 0-6, defining the allowed disconnection
         * and reconnection transitions and the roles of remote, manual and local control. Attribute 4
         * (Control mode (version 1)): Selects modes 0-7, defining the allowed disconnection and
         * reconnection transitions. Mode 7 permits local or remote reconnection from ready for
         * reconnection to connected, as well as manual reconnection.
         */
        DLMS_CONTROL_MODE controlMode;
    } gxDisconnectControl;
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */

#ifndef DLMS_IGNORE_LIMITER
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLimiter
    */
    typedef struct
    {
        uint16_t id;
        gxtime activationTime;
        uint32_t duration;
    } gxEmergencyProfile;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLimiter
    */
    /**
     * @brief Limiter.
     *
     * A limiter watches a measurement against a threshold and can trigger actions after a sustained
     * crossing. It supports normal and emergency operating limits.
     *
     * Source: Gurux.Documenter/pages/Limiter.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Monitored value: Identifies the source object, attribute and optional element being
     * monitored.
     *
     * 3. Active threshold: Shows the threshold currently in effect.
     *
     * 4. Normal threshold: Defines the threshold used during normal operation.
     *
     * 5. Emergency threshold: Defines the threshold used while an emergency profile is active.
     *
     * 6. Threshold duration min over: Sets how long the measurement must remain above the limit before
     * the over-limit action occurs.
     *
     * The duration is expressed in seconds.
     *
     * 7. Threshold duration min under: Sets how long the measurement must remain below the limit
     * before the under-limit action occurs.
     *
     * The duration is expressed in seconds.
     *
     * 8. Emergency profile: Defines an emergency profile identifier, start time and duration.
     *
     * 9. Emergency profile group: Lists the emergency profile identifiers applicable to this limiter.
     *
     * 10. Emergency profile active: Shows whether emergency limiting is currently active.
     *
     * 11. Actions: Defines the scripts to execute for sustained over-limit and under-limit conditions.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /**
         * Attribute 2: Identifies the source object, attribute and optional element being monitored.
         */
        gxObject *monitoredValue;
        /*Selected attribute index of monitored value. */
        signed char selectedAttributeIndex;

        dlmsVARIANT thresholdActive;
        dlmsVARIANT thresholdNormal;
        dlmsVARIANT thresholdEmergency;
        uint32_t minOverThresholdDuration;
        uint32_t minUnderThresholdDuration;
        /**
         * Attribute 8: Defines an emergency profile identifier, start time and duration.
         */
        gxEmergencyProfile emergencyProfile;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxArray emergencyProfileGroupIDs;
#else
        variantArray emergencyProfileGroupIDs;
#endif /*DLMS_IGNORE_MALLOC */
        /**
         * Attribute 10: Shows whether emergency limiting is currently active.
         */
        unsigned char emergencyProfileActive;
        /**
         * Attribute 11: Defines the scripts to execute for sustained over-limit and under-limit
         * conditions.
         */
        gxActionItem actionOverThreshold;
        /**
         * Attribute 11: Defines the scripts to execute for sustained over-limit and under-limit
         * conditions.
         */
        gxActionItem actionUnderThreshold;
        /*Threshold activation time in seconds.
        This is internally used and it's not serialized.*/
        uint32_t activationTime;
        /*Is threshold over or under.
        This is internally used and it's not serialized.*/
        unsigned char overThreshold;
    } gxLimiter;
#endif /*DLMS_IGNORE_LIMITER */

#ifndef DLMS_IGNORE_MBUS_CLIENT

    typedef enum
    {
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_NO_ENCRYPTION_KEY = 0,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_SET,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_TRANSFERRED,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_SET_AND_TRANSFERRED,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_INUSE
    } DLMS_MBUS_ENCRYPTION_KEY_STATUS;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_CAPTURE_DEFINITION_ELEMENT_LENGTH];
        uint16_t size;
    } gxCaptureDefinitionElement;

    typedef struct
    {
        gxCaptureDefinitionElement data;
        gxCaptureDefinitionElement value;
    } gxCaptureDefinition;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMBusClient
    */
    /**
     * @brief M-Bus Client.
     *
     * Represents an M-Bus device read by a DLMS meter or gateway. It links the communication port,
     * selected data records and identity of the attached device.
     *
     * Source: Gurux.Documenter/pages/M-Bus.Client.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MBus Port Reference: Identifies the M-Bus port object used to communicate with the attached
     * device.
     *
     * 3. Capture Definition: Identifies the M-Bus data records to capture using their data-information
     * and value-information blocks.
     *
     * 4. Capture Period: Sets the interval between automatic data collections in seconds. A zero value
     * disables periodic collection.
     *
     * 5. Primary Address: Contains the short M-Bus address used to select the attached device.
     *
     * 6. Identification Number: Contains the identification number reported by the attached device.
     *
     * 7. Manufacturer ID: Contains the manufacturer code reported in the M-Bus device identity.
     *
     * 8. Version: Contains the M-Bus product or device revision reported by the attached device.
     *
     * 9. Device Type: Identifies the type of device or measured medium, such as water, heat or gas.
     *
     * 10. Access Number: Contains the access number from the last M-Bus response, which helps identify
     * successive telegrams.
     *
     * 11. Status: Contains status flags reported by the attached device, such as temporary or
     * permanent errors.
     *
     * 12. Alarm: Contains alarm information reported by the attached device.
     *
     * 13. Configuration: Shows the configuration field received from the M-Bus device, including its
     * encryption mode and number of encrypted bytes. Updated on each device readout.
     *
     * 14. Encryption Key Status: Reports the state of the encryption key used with the attached
     * device.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-12; version 1: attributes 1-14). Use the version-specific descriptions above when
     * an attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Slave install: Installs a unconfigured slave device.
     *
     * Parameter: primary_address: unsigned 8-bit primary address of the slave to install.
     *
     * 2. Slave deinstall: De-installs the slave device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Capture: Capture values.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Reset alarm: Reset alarm state of the M-Bus slave device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 5. Synchronize clock: Synchronize the clock of the M-Bus slave device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 6. Data send: Send data to the M-Bus slave device.
     *
     * Parameter: data: array of M-Bus data records to transmit, including data information, value
     * information and data bytes.
     *
     * 7. Set encryption key: Sets encryption key to be used with the M-Bus slave device.
     *
     * Parameter: key: octet-string containing the encryption key for communication with the slave.
     *
     * 8. Transfer key: Transfers an encryption key to the M-Bus slave.
     *
     * .
     *
     * Parameter: key: octet-string containing the encryption key to transfer to the slave.
     *
     * @note M-Bus communication is performed by the application action callback.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 4: Sets the interval between automatic data collections in seconds. A zero value
         * disables periodic collection.
         */
        uint32_t capturePeriod;
        /**
         * Attribute 5: Contains the short M-Bus address used to select the attached device.
         */
        unsigned char primaryAddress;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *mBusPort;
#else
        /**
         * Attribute 2: Identifies the M-Bus port object used to communicate with the attached device.
         */
        unsigned char mBusPortReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Identifies the M-Bus data records to capture using their data-information and
         * value-information blocks.
         */
        gxArray captureDefinition;
        /**
         * Attribute 6: Contains the identification number reported by the attached device.
         */
        uint32_t identificationNumber;
        /**
         * Attribute 7: Contains the manufacturer code reported in the M-Bus device identity.
         */
        uint16_t manufacturerID;
        unsigned char dataHeaderVersion;
        /**
         * Attribute 9: Identifies the type of device or measured medium, such as water, heat or gas.
         */
        unsigned char deviceType;
        /**
         * Attribute 10: Contains the access number from the last M-Bus response, which helps identify
         * successive telegrams.
         */
        unsigned char accessNumber;
        /**
         * Attribute 11: Contains status flags reported by the attached device, such as temporary or
         * permanent errors.
         */
        unsigned char status;
        /**
         * Attribute 12: Contains alarm information reported by the attached device.
         */
        unsigned char alarm;
        /**
         * Attribute 13: Shows the configuration field received from the M-Bus device, including its
         * encryption mode and number of encrypted bytes. Updated on each device readout.
         */
        uint16_t configuration;
        /**
         * Attribute 14: Reports the state of the encryption key used with the attached device.
         */
        DLMS_MBUS_ENCRYPTION_KEY_STATUS encryptionKeyStatus;
    } gxMBusClient;
#endif /*DLMS_IGNORE_MBUS_CLIENT */

    typedef enum
    {
        DLMS_PROTECTION_TYPE_AUTHENTICATION = 1,
        DLMS_PROTECTION_TYPE_ENCRYPTION = 2,
        DLMS_PROTECTION_TYPE_AUTHENTICATION_ENCRYPTION = 3
    } DLMS_PROTECTION_TYPE;

#ifndef DLMS_IGNORE_PUSH_SETUP
    /*This structure is used to count repetition delay for the next push message.*/
    typedef struct
    {
        /**
        * The minimum delay until a next push attempt is started in seconds.
        */
        uint16_t min;

        /**
         * Calculating the next delay.
         */
        uint16_t exponent;

        /**
         * The maximum delay until a next push attempt is started in seconds.
         */
        uint16_t max;

    } gxRepetitionDelay;

    /*Data protection identified key.*/
    typedef struct
    {
        /*Data protection key type.*/
        DLMS_DATA_PROTECTION_IDENTIFIED_KEY_TYPE keyType;
    } gxDataProtectionIdentifiedKey;

    /*Data protection wrapped key.*/
    typedef struct
    {
        /*Data protectionKey type.*/
        DLMS_DATA_PROTECTION_WRAPPED_KEY_TYPE keyType;

        /*Key ciphered data.*/
        gxByteBuffer key;
    } gxDataProtectionWrappeddKey;

    /*Data protection agreed key.*/
    typedef struct
    {
        /*Key parameters.*/
        gxByteBuffer parameters;

        /*Key ciphered data.*/
        gxByteBuffer data;
    } gxDataProtectionAgreedKey;

    /*Data protection Key.*/
    typedef struct
    {
        /*Data protectionKey type.*/
        DLMS_DATA_PROTECTION_KEY_TYPE dataProtectionKeyType;

        /*Identified key parameters.*/
        gxDataProtectionIdentifiedKey identifiedKey;

        /*Wrapped key parameters.*/
        gxDataProtectionWrappeddKey wrappedKey;
        /*Agreed key parameters.*/
        gxDataProtectionAgreedKey agreedKey;
    } gxDataProtectionKey;

    typedef struct
    {
        /*Protection type.*/
        DLMS_PROTECTION_TYPE protectionType;

        /**
         * Transaction Id.
         */
        gxByteBuffer transactionId;

        /**
         * Originator system title.
         */
        unsigned char originatorSystemTitle[8];

        /**
         * Recipient system title.
         */
        unsigned char recipientSystemTitle[8];

        /**
         * Other information.
         */
        gxByteBuffer otherInformation;

        /**
         * Key info.
         */
        gxDataProtectionKey keyInfo;
    } gxPushProtectionParameters;

    /*Push confirmation parameters.*/
    typedef struct
    {
        /**
     * Confirmation start date. Fields of date-time not specified are not used.
     */
        gxtime startDate;
        /**
         * Confirmation time interval in seconds. Disabled, if zero.
         */
        uint32_t interval;
    } gxPushConfirmationParameter;

    /* Transport-independent state for one Push operation. Times are monotonic seconds. */
    typedef struct
    {
        DLMS_PUSH_STATUS status;
        gxByteBuffer data;
        uint32_t invokeId;
        uint32_t nextAttempt;
        uint32_t waitStarted;
        uint32_t ackTimeout;
        uint16_t attempts;
        uint16_t delayMin;
        uint16_t delayExponent;
        uint16_t delayMax;
        unsigned char retries;
        unsigned char operation;
        unsigned char managed;
        unsigned char bodyReady;
        unsigned char lastSendSucceeded;
        unsigned char awaitingSendResult;
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t date;
#else
        unsigned char hasDate;
        struct tm date;
#endif
    } gxPushDelivery;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPushSetup
    */
    /**
     * @brief Push Setup.
     *
     * Push setup defines which object values a device sends automatically, where it sends them and how
     * delivery is retried. It supports event-driven reporting without a separate read request for
     * every value.
     *
     * Source: Gurux.Documenter/pages/Push.Setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Object list: Lists the objects, attributes and optional element selections included in the
     * push message.
     *
     * The receiving application needs the capture list to interpret the values. The existing Gurux
     * guidance recommends including the Logical Device Name to identify the sender. A push can include
     * its object-list attribute as self-description, or identify the Push setup instance so the
     * receiver can use a previously known capture list. Including the full list increases the message
     * size.
     *
     * 3. Send destination and method: Defines the transport service, destination address and message
     * representation.
     *
     * The available destinations and transports depend on the meter. Some implementations send to a
     * configured network address; others use an existing connection.
     *
     * 4. Communication window: Lists the time windows during which push communication is allowed.
     *
     * 5. Randomisation start interval: Sets the maximum initial random delay in seconds, helping
     * spread traffic from many devices.
     *
     * 6. Number of retries: Sets how many retries may follow an unsuccessful attempt.
     *
     * 7. Repetition delay (versions 0-1): Sets a single delay, in seconds, between push delivery
     * attempts.
     *
     * 7. Repetition delay (version 2): Defines the minimum delay, exponential growth factor and
     * maximum delay used to schedule successive push delivery attempts.
     *
     * 8. Port reference: References the communication port used for the push.
     *
     * 9. Push client sap: Specifies the client service access point used for the push destination.
     *
     * 10. Push protection parameters: Defines the security protection applied to the pushed data.
     *
     * 11. Push operation method: Selects the push delivery and confirmation behavior.
     *
     * 12. Confirmation parameters: Defines the timing parameters for confirming a push.
     *
     * 13. Last confirmation date time: Records the date and time of the most recently confirmed push.
     *
     * @par Versions
     * Version 0 provides attributes 1-7. Version 1 adds attributes 8-10. Version 2 adds attributes
     * 11-13 and changes attribute 7 to a structured retry-delay configuration.
     * Capture descriptors have 4, 5 and 6 fields in versions 0, 1 and 2. Versions
     * 1-2 encode restriction None; version 2 encodes an empty column list.
     * Selective restrictions and nonempty columns cannot be stored by gxTarget
     * and are rejected by SET. DLMS_PUSH_SETUP_VERSION selects compiled support
     * and the default object version without changing this structure's layout.
     *
     * @par COSEM actions
     * 1. Push: Requests transmission of the configured push values.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Reset: Resets the push delivery process (version 2).
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Push transport and reset are supplied through the application action callback.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Lists the objects, attributes and optional element selections included in the push
         * message.
         *
         * The receiving application needs the capture list to interpret the values. The existing Gurux
         * guidance recommends including the Logical Device Name to identify the sender. A push can include
         * its object-list attribute as self-description, or identify the Push setup instance so the
         * receiver can use a previously known capture list. Including the full list increases the message
         * size.
         */
        gxArray pushObjectList;

        /**
         * Attribute 3: Defines the transport service, destination address and message representation.
         *
         * The available destinations and transports depend on the meter. Some implementations send to a
         * configured network address; others use an existing connection.
         */
        DLMS_SERVICE_TYPE service;

        /*Destination. */
        /**
         * Attribute 3: Defines the transport service, destination address and message representation.
         *
         * The available destinations and transports depend on the meter. Some implementations send to a
         * configured network address; others use an existing connection.
         */
        gxByteBuffer destination;

        /**
         * Attribute 3: Defines the transport service, destination address and message representation.
         *
         * The available destinations and transports depend on the meter. Some implementations send to a
         * configured network address; others use an existing connection.
         */
        DLMS_MESSAGE_TYPE message;

        /**
         * Attribute 4: Lists the time windows during which push communication is allowed.
         */
        gxArray communicationWindow;
        /**
         * Attribute 5: Sets the maximum initial random delay in seconds, helping spread traffic from many
         * devices.
         */
        uint16_t randomisationStartInterval;
        /**
         * Attribute 6: Sets how many retries may follow an unsuccessful attempt.
         */
        unsigned char numberOfRetries;
        /* Repetition delay for version #0 and #1.*/
        /**
         * Attribute 7 (Repetition delay (versions 0-1)): Sets a single delay, in seconds, between push
         * delivery attempts. Attribute 7 (Repetition delay (version 2)): Defines the minimum delay,
         * exponential growth factor and maximum delay used to schedule successive push delivery attempts.
         */
        uint16_t repetitionDelay;
        /* Repetition delay for Version #2.*/
        /**
         * Attribute 7 (Repetition delay (versions 0-1)): Sets a single delay, in seconds, between push
         * delivery attempts. Attribute 7 (Repetition delay (version 2)): Defines the minimum delay,
         * exponential growth factor and maximum delay used to schedule successive push delivery attempts.
         */
        gxRepetitionDelay repetitionDelay2;
        /*The logical name of a communication port setup object.*/
#ifdef DLMS_IGNORE_MALLOC
        /**
         * Attribute 8: References the communication port used for the push.
         */
        unsigned char portReference[6];
#else
        /**
         * Attribute 8: References the communication port used for the push.
         */
        gxObject *portReference;
#endif /*DLMS_IGNORE_MALLOC */
        /*Push client SAP.*/
        /**
         * Attribute 9: Specifies the client service access point used for the push destination.
         */
        signed char pushClientSAP;
        /*Push protection parameters.*/
        /**
         * Attribute 10: Defines the security protection applied to the pushed data.
         */
        gxArray pushProtectionParameters;
        /*Push operation method.*/
        /**
         * Attribute 11: Selects the push delivery and confirmation behavior.
         */
        DLMS_PUSH_OPERATION_METHOD pushOperationMethod;
        /**
         * Attribute 12: Defines the timing parameters for confirming a push.
         */
        gxPushConfirmationParameter confirmationParameters;
        /*Last confirmation date time.*/
        /**
         * Attribute 13: Records the date and time of the most recently confirmed push.
         */
        gxtime lastConfirmationDateTime;
        /* Internal state for a transmitted confirmed Push. */
        uint32_t pendingInvokeId;
        unsigned char confirmationPending;
        gxPushDelivery delivery;
        /*Executed time. This is for internal use. */
        uint32_t executedTime;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char emptyPortReference;
#endif
    } gxPushSetup;
#endif /*DLMS_IGNORE_PUSH_SETUP */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR

    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        DLMS_OBJECT_TYPE type;
        /*Logical name. */
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        signed char attributeIndex;
        dlmsVARIANT value;
    } gxChangedParameter;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSParameterMonitor
    */
    /**
     * @brief Parameter monitor.
     *
     * A parameter monitor records a change to one of a configured set of attributes. It provides the
     * changed parameter and the time of that change.
     *
     * Source: Gurux.Documenter/pages/Parameter.monitor.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Changed parameter: Identifies the most recently changed object and attribute, together with
     * its recorded value.
     *
     * 3. Capture time: Records when the monitored parameter change occurred.
     *
     * 4. Parameters: Lists the objects and attributes whose changes are monitored.
     *
     * @par COSEM actions
     * 1. Add parameter: Adds an attribute to the monitored parameter list.
     *
     * Parameter: structure { class_id: unsigned 16-bit class identifier, logical_name: six-octet
     * object identifier, attribute_index: signed 8-bit attribute index }.
     *
     * 2. Delete parameter: Removes an attribute from the monitored parameter list.
     *
     * Parameter: structure { class_id: unsigned 16-bit class identifier, logical_name: six-octet
     * object identifier, attribute_index: signed 8-bit attribute index }.
     *
     * @note The generic action handler inserts, replaces and removes monitored targets.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*Changed parameter. */
        /**
         * Attribute 2: Identifies the most recently changed object and attribute, together with its
         * recorded value.
         */
        gxChangedParameter changedParameter;

        /* Capture time. */
        /**
         * Attribute 3: Records when the monitored parameter change occurred.
         */
        gxtime captureTime;

        /* Changed Parameter */
        /**
         * Attribute 4: Lists the objects and attributes whose changes are monitored.
         */
        gxArray parameters;
    } gxParameterMonitor;
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSWirelessModeQChannel
    */
    /**
     * @brief Wireless mode Q channel.
     *
     * Configures the device and group addressing used by a wireless mode Q communication channel.
     *
     * Source: Gurux.Documenter/pages/Wireless.mode.Q.channel.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Address State: Reports whether the device has been assigned an address since power up.
     *
     * 3. Device Address: Contains the current network address assigned to this device.
     *
     * 4. Address Mask: Defines the group address to which the device responds when short form
     * addressing is used.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-4; version 1: attributes 1-4). Use the version-specific descriptions above where
     * provided.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        gxObject base;
        unsigned char addressState;
        gxByteBuffer deviceAddress;
        gxByteBuffer addressMask;
    } gxWirelessModeQChannel;

#endif /*DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL */

#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMBusMasterPortSetup
    */
    /**
     * @brief M-Bus master port setup.
     *
     * Sets the communication speed of a wired M-Bus port acting as the master.
     *
     * Source: Gurux.Documenter/pages/M-Bus.master.port.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Comm Speed: Selects the baud rate used by the master port to communicate with attached M-Bus
     * devices.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Selects the baud rate used by the master port to communicate with attached M-Bus
         * devices.
         */
        DLMS_BAUD_RATE commSpeed;
    } gxMBusMasterPortSetup;

#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */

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

#ifndef DLMS_IGNORE_EVENT
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSEvent
    */
    /**
     * @brief Event.
     *
     * Placeholder for a COSEM event object. Only the common COSEM base is represented by this
     * structure.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
    } gxEvent;
#endif /*DLMS_IGNORE_EVENT */

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeSasStartup
    */
    /**
     * @brief ZigBee SAS startup.
     *
     * Stores the ZigBee SAS configuration attributes defined by this interface class.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        gxObject base;
        uint16_t shortAddress;
        gxByteBuffer extendedPanId;
        uint16_t panId;
        uint32_t channelMask;
        unsigned char protocolVersion;
        unsigned char stackProfile;
        unsigned char startUpControl;
        gxByteBuffer trustCenterAddress;
        gxByteBuffer linkKey;
        gxByteBuffer networkKey;
        unsigned char useInsecureJoin;
        unsigned char extendedPanIdStorage[8];
        unsigned char panIdStorage[8];
        unsigned char trustCenterAddressStorage[8];
        unsigned char linkKeyStorage[16];
        unsigned char networkKeyStorage[16];
    } gxZigBeeSasStartup;

#endif /*DLMS_IGNORE_ZIG_BEE_SAS_STARTUP */

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeSasJoin
    */
    /**
     * @brief ZigBee SAS join.
     *
     * Stores the ZigBee SAS configuration attributes defined by this interface class.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        gxObject base;
        unsigned char scanAttempts;
        uint16_t timeBetweenScans;
        uint16_t rejoinInterval;
        uint16_t rejoinRetryInterval;
    } gxZigBeeSasJoin;
#endif /*DLMS_IGNORE_ZIG_BEE_SAS_JOIN */

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeSasApsFragmentation
    */
    /**
     * @brief ZigBee SAS APS fragmentation.
     *
     * Stores the ZigBee SAS configuration attributes defined by this interface class.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        gxObject base;
        uint16_t apsInterframeDelay;
        uint16_t apsMaxWindowSize;
    } gxZigBeeSasApsFragmentation;
#endif /*DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION */

#ifndef DLMS_IGNORE_DATA_PROTECTION
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDataProtection
    */
    /** Attribute 3 object descriptor, including optional selective restriction. */
    typedef struct
    {
        uint16_t type;
        unsigned char logicalName[6];
        signed char attributeIndex;
        uint16_t dataIndex;
        struct
        {
            unsigned char type; /* 0: none, 1: date range, 2: entry range. */
            gxByteBuffer fromDate, toDate;
            uint32_t fromEntry, toEntry;
        } restriction;
    } gxDataProtectionObject;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDataProtection
    */
    /**
     * @brief Data protection.
     *
     * Data protection applies security to a selected group of object attributes. It allows those
     * values to be exchanged as a protected payload.
     *
     * Source: Gurux.Documenter/pages/Data.protection.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Buffer: Contains the protected payload. Reading captures and protects the configured
     * attributes; writing verifies the payload before applying its values.
     *
     * 3. Object list: Lists the objects, attributes and optional selections included in the protected
     * exchange.
     *
     * 4. Get parameters: Defines the security and key parameters used to protect data returned by a
     * read.
     *
     * 5. Set parameters: Defines the security and key parameters used to verify and process written
     * data.
     *
     * 6. Required protection: Specifies the protection required for protected reads, writes and method
     * requests.
     *
     * @par COSEM actions
     * 1. Get protected attributes: Requests protected values of the configured attributes.
     *
     * Parameter: Protection request data as defined by the configured protection parameters; this
     * library has no generic invoke handler for this class.
     *
     * 2. Set protected attributes: Writes protected attribute values.
     *
     * Parameter: Protected write data as defined by the configured protection parameters; this library
     * has no generic invoke handler for this class.
     *
     * 3. Invoke protected method: Requests a protected method invocation.
     *
     * Parameter: Protected method request as defined by the configured protection parameters; this
     * library has no generic invoke handler for this class.
     *
     * @note This class has no case in the generic cosem_invoke dispatcher.
     * The server application must provide the action processing.
     */
    typedef struct
    {
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Contains the protected payload. Reading captures and protects the configured
         * attributes; writing verifies the payload before applying its values.
         */
        gxByteBuffer protection_buffer;
        gxArray protectionObjectList; /* gxDataProtectionObject entries. */
        /**
         * Attribute 4: Defines the security and key parameters used to protect data returned by a read.
         */
        gxArray protectionParametersGet; /*gxProtectionParameter. */
        /**
         * Attribute 5: Defines the security and key parameters used to verify and process written data.
         */
        gxArray protectionParametersSet; /*gxProtectionParameter. */
        /**
         * Attribute 6: Specifies the protection required for protected reads, writes and method requests.
         */
        DLMS_REQUIRED_PROTECTION requiredProtection;
    } gxDataProtection;
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_ACCOUNT
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccountModeAndStatus
    */
    typedef struct
    {
        /*CREDIT_MODE = 1, PREPAYMENT_MODE = 2 */
        unsigned char paymentMode;
        /* NEW_INACTIVE_ACCOUNT = 1, ACCOUNT_ACTIVE = 2, ACCOUNT_CLOSED = 3 */
        unsigned char accountStatus;
    } gxAccountModeAndStatus;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCreditChargeConfiguration
    */
    typedef struct
    {
        unsigned char creditReference[6];
        unsigned char chargeReference[6];
        DLMS_CREDIT_COLLECTION_CONFIGURATION collectionConfiguration;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char collectionBits;
#endif
    } gxCreditChargeConfiguration;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGatewayConfiguration
    */
    typedef struct
    {
        unsigned char creditReference[6];
        unsigned char tokenProportion;
    } gxTokenGatewayConfiguration;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        char value[MAX_CURRENCY_NAME_LENGTH];
        uint16_t size;
    } gxCurrencyName;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    Used currency.
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
    */
    typedef struct
    {
        /* Currency name. */
#ifdef DLMS_IGNORE_MALLOC
        gxCurrencyName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        /* Currency scale. */
        signed char scale;
        /* Currency unit. */
        DLMS_CURRENCY unit;
    } gxCurrency;

    /*
    * Online help:<br/>
    * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
    */
    /**
     * @brief Account.
     *
     * An account brings together the credit balances, charges and payment settings used to manage a
     * supply contract. It provides an overall view of the money available and the debts linked to that
     * account.
     *
     * Source: Gurux.Documenter/pages/Account.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Payment mode: Contains both the payment mode and the account status, such as active or
     * closed.
     *
     * 3. Current credit in use: Gives the index in Credit references of the credit currently being
     * used.
     *
     * 4. Current credit status: Reports flags describing the current credit situation, including
     * conditions that affect whether supply can continue.
     *
     * 5. Available credit: Shows the combined credit currently available to the account.
     *
     * 6. Amount to clear: Shows the credit needed to clear negative balances and restore repayable
     * credit, including the clearance threshold. This amount is represented as a negative value.
     *
     * 7. Clearance threshold: Sets the available credit level needed after clearing negative balances
     * before repayable credits become enabled again.
     *
     * 8. Aggregated debt: Shows the sum still to collect from this account's fixed-total charges.
     * Continuous charges are excluded.
     *
     * 9. Credit references: Lists the logical names of the Credit objects belonging to this account.
     *
     * 10. Charge references: Lists the logical names of the Charge objects belonging to this account.
     *
     * 11. Credit charge configurations: Links credits to charges and specifies the conditions under
     * which charges may be collected from each credit.
     *
     * 12. Token gateway configurations: Defines how incoming token credit is allocated among the
     * referenced credits.
     *
     * 13. Account activation time: Records or schedules when the account becomes active.
     *
     * 14. Account closure time: Records or schedules when the account closes.
     *
     * 15. Currency: Defines the currency name, monetary scale and currency unit used for account
     * amounts.
     *
     * 16. Low credit threshold: Shows the warning level associated with the credit currently in use.
     *
     * 17. Next credit available threshold: Shows the availability threshold for the next credit that
     * may become usable.
     *
     * 18. Max provision: Limits the total amount that payment-event charges can collect from top-ups
     * during the provision period.
     *
     * 19. Max provision period: Defines the period, in seconds, over which the maximum provision limit
     * applies.
     *
     * @par COSEM actions
     * 1. Activate account: Activates the account.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Close account: Closes the account.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Reset account: Resets the account.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Activation and closure require the server default clock. Meter-specific reset
     * is supplied through the application action callback.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*
        * Payment mode.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 2: Contains both the payment mode and the account status, such as active or closed.
         */
        DLMS_ACCOUNT_PAYMENT_MODE paymentMode;

        /*
        * Account status.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 2: Contains both the payment mode and the account status, such as active or closed.
         */
        DLMS_ACCOUNT_STATUS accountStatus;

        /*
        * Credit In Use.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 3: Gives the index in Credit references of the credit currently being used.
         */
        unsigned char currentCreditInUse;

        /*
        * Credit status.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 4: Reports flags describing the current credit situation, including conditions that
         * affect whether supply can continue.
         */
        DLMS_ACCOUNT_CREDIT_STATUS currentCreditStatus;

        /*
        * The available_credit attribute is the sum of the positive current credit
        * amount values in the instances of the Credit class. <br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 5: Shows the combined credit currently available to the account.
         */
        int32_t availableCredit;

        /*
        * Amount to clear.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 6: Shows the credit needed to clear negative balances and restore repayable credit,
         * including the clearance threshold. This amount is represented as a negative value.
         */
        int32_t amountToClear;

        /*
        * Conjunction with the amount to clear, and is included in the description
        * of that attribute.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 7: Sets the available credit level needed after clearing negative balances before
         * repayable credits become enabled again.
         */
        int32_t clearanceThreshold;

        /*
        * Aggregated debt.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 8: Shows the sum still to collect from this account's fixed-total charges. Continuous
         * charges are excluded.
         */
        int32_t aggregatedDebt;

        /*
        * Credit references.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 9: Lists the logical names of the Credit objects belonging to this account.
         */
        gxArray creditReferences; /*List<String> */

        /*
        * Charge references.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 10: Lists the logical names of the Charge objects belonging to this account.
         */
        gxArray chargeReferences; /*List<String> */
        /*
        * Credit charge configurations.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 11: Links credits to charges and specifies the conditions under which charges may be
         * collected from each credit.
         */
        gxArray creditChargeConfigurations; /*List<GXCreditChargeConfiguration> */

        /*
        * Token gateway configurations.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 12: Defines how incoming token credit is allocated among the referenced credits.
         */
        gxArray tokenGatewayConfigurations; /*List<GXTokenGatewayConfiguration> */
        /*
        * Account activation time.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 13: Records or schedules when the account becomes active.
         */
        gxtime accountActivationTime;

        /*
        * Account closure time.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 14: Records or schedules when the account closes.
         */
        gxtime accountClosureTime;

        /*
        * Currency.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 15: Defines the currency name, monetary scale and currency unit used for account
         * amounts.
         */
        gxCurrency currency;
        /*
        * Low credit threshold.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 16: Shows the warning level associated with the credit currently in use.
         */
        int32_t lowCreditThreshold;
        /*
        * Next credit available threshold.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 17: Shows the availability threshold for the next credit that may become usable.
         */
        int32_t nextCreditAvailableThreshold;
        /*
        * Max Provision.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 18: Limits the total amount that payment-event charges can collect from top-ups during
         * the provision period.
         */
        uint16_t maxProvision;

        /*
        * Max provision period.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 19: Defines the period, in seconds, over which the maximum provision limit applies.
         */
        int32_t maxProvisionPeriod;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char statusBits;
#endif
    } gxAccount;
#endif /*DLMS_IGNORE_ACCOUNT */

#ifndef DLMS_IGNORE_CREDIT
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCredit
    */
    /**
     * @brief Credit.
     *
     * A credit object represents one source of spendable credit, such as purchased credit, emergency
     * credit or an allowance. Its settings control when that credit can be selected and used.
     *
     * Source: Gurux.Documenter/pages/Credit.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Current credit amount: Shows the present credit balance.
     *
     * 3. Type: Identifies the kind of credit, such as token credit or emergency credit.
     *
     * 4. Priority: Sets the order in which this credit is considered relative to other credits.
     *
     * 5. Warning threshold: Sets the balance at which a low-credit warning is raised.
     *
     * 6. Limit: Defines the lower limit to which this credit may be consumed.
     *
     * 7. Credit configuration: Controls credit behavior, including whether confirmation or other
     * selection conditions apply.
     *
     * 8. Status: Shows the current credit state, such as available, selected or exhausted.
     *
     * 9. Preset credit amount: Defines the amount used when this credit is preset or restored under
     * its configured rules.
     *
     * 10. Credit available threshold: Sets the level used to determine whether this credit can become
     * available.
     *
     * 11. Period: Defines when time-based or consumption-based credit is automatically reset to the
     * preset amount. Wildcard date and time fields allow a repeating reset; an entirely unspecified
     * time disables this reset.
     *
     * @par COSEM actions
     * 1. Update amount: Adds an amount to the current credit.
     *
     * Parameter: amount: integer credit adjustment in the account currency scale.
     *
     * 2. Set amount to value: Replaces the current credit amount.
     *
     * Parameter: amount: integer new credit amount in the account currency scale.
     *
     * 3. Invoke credit: Requests credit selection using the device-specific mechanism.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /**
         * Attribute 2: Shows the present credit balance.
         */
        int32_t currentCreditAmount;
        /**
         * Attribute 3: Identifies the kind of credit, such as token credit or emergency credit.
         */
        DLMS_CREDIT_TYPE type;
        /**
         * Attribute 4: Sets the order in which this credit is considered relative to other credits.
         */
        unsigned char priority;
        /**
         * Attribute 5: Sets the balance at which a low-credit warning is raised.
         */
        int32_t warningThreshold;
        /**
         * Attribute 6: Defines the lower limit to which this credit may be consumed.
         */
        int32_t limit;
        /**
         * Attribute 7: Controls credit behavior, including whether confirmation or other selection
         * conditions apply.
         */
        DLMS_CREDIT_CONFIGURATION creditConfiguration;
        /**
         * Attribute 8: Shows the current credit state, such as available, selected or exhausted.
         */
        unsigned char status;
        /**
         * Attribute 9: Defines the amount used when this credit is preset or restored under its configured
         * rules.
         */
        int32_t presetCreditAmount;
        /**
         * Attribute 10: Sets the level used to determine whether this credit can become available.
         */
        int32_t creditAvailableThreshold;
        /**
         * Attribute 11: Defines when time-based or consumption-based credit is automatically reset to the
         * preset amount. Wildcard date and time fields allow a repeating reset; an entirely unspecified
         * time disables this reset.
         */
        gxtime period;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char creditBits;
#endif
    } gxCredit;

#endif /*DLMS_IGNORE_CREDIT */

#ifndef DLMS_IGNORE_CHARGE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
        signed char commodityScale;
        signed char priceScale;
    } gxChargePerUnitScaling;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        DLMS_OBJECT_TYPE type;
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        signed char attributeIndex;
    } gxCommodity;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char data[MAX_CHARGE_TABLE_INDEX_LENGTH];
        uint16_t size;
    } gxChargeTableIndex;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxChargeTableIndex index;
#else
        gxByteBuffer index;
#endif /*DLMS_IGNORE_MALLOC */
        int16_t chargePerUnit;
    } gxChargeTable;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
        gxChargePerUnitScaling chargePerUnitScaling;
        gxCommodity commodity;
        gxArray chargeTables;
    } gxUnitCharge;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge */
    /**
     * @brief Charge.
     *
     * A charge defines how money is collected for consumption, elapsed time or a payment event. It
     * holds the pricing settings and tracks the amounts collected.
     *
     * Source: Gurux.Documenter/pages/Charge.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Total amount paid: Shows the total amount collected by this charge.
     *
     * 3. Charge type: Selects whether collection is based on consumption, time or payment events.
     *
     * 4. Priority: Sets the collection priority relative to other charges.
     *
     * 5. Unit charge active: Contains the active commodity reference, scaling and price table.
     *
     * 6. Unit charge passive: Contains a replacement unit charge prepared for later activation.
     *
     * 7. Unit charge activation time: Sets when the passive unit charge becomes active.
     *
     * 8. Period: Defines the collection period in seconds for periodic charging.
     *
     * 9. Charge configuration: Sets options such as percentage-based collection and continuous
     * collection.
     *
     * 10. Last collection time: Records when the most recent collection occurred.
     *
     * 11. Last collection amount: Shows the amount taken in the most recent collection.
     *
     * 12. Total amount remaining: Shows how much is still to be collected when collection has a fixed
     * total.
     *
     * 13. Proportion: Sets the share of a top-up collected by a percentage-based payment-event charge.
     * Values from 0 to 10,000 represent 0 to 100 percent.
     *
     * @par COSEM actions
     * 1. Update unit charge: Updates the passive charge per unit.
     *
     * Parameter: value: integer charge per unit; the current handler applies it to every passive
     * charge table entry.
     *
     * 2. Activate passive unit charge: Copies the passive unit charge to the active unit charge.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Collect: Requests collection of the charge.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Update total amount remaining: Adds an adjustment to the total amount remaining.
     *
     * Parameter: amount: integer adjustment in the charge monetary scale.
     *
     * 5. Set total amount remaining: Sets the remaining amount.
     *
     * Parameter: amount: integer replacement amount in the charge monetary scale.
     *
     * @note The generic handler implements methods 1, 2 and 4; methods 3 and 5 are rejected.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Shows the total amount collected by this charge.
         */
        int32_t totalAmountPaid;

        /**
         * Attribute 3: Selects whether collection is based on consumption, time or payment events.
         */
        DLMS_CHARGE_TYPE chargeType;
        /**
         * Attribute 4: Sets the collection priority relative to other charges.
         */
        unsigned char priority;
        /**
         * Attribute 5: Contains the active commodity reference, scaling and price table.
         */
        gxUnitCharge unitChargeActive;
        /**
         * Attribute 6: Contains a replacement unit charge prepared for later activation.
         */
        gxUnitCharge unitChargePassive;
        /**
         * Attribute 7: Sets when the passive unit charge becomes active.
         */
        gxtime unitChargeActivationTime;
        /**
         * Attribute 8: Defines the collection period in seconds for periodic charging.
         */
        uint32_t period;
        /**
         * Attribute 9: Sets options such as percentage-based collection and continuous collection.
         */
        DLMS_CHARGE_CONFIGURATION chargeConfiguration;
        /**
         * Attribute 10: Records when the most recent collection occurred.
         */
        gxtime lastCollectionTime;
        /**
         * Attribute 11: Shows the amount taken in the most recent collection.
         */
        int32_t lastCollectionAmount;
        /**
         * Attribute 12: Shows how much is still to be collected when collection has a fixed total.
         */
        int32_t totalAmountRemaining;
        /**
         * Attribute 13: Sets the share of a top-up collected by a percentage-based payment-event charge.
         * Values from 0 to 10,000 represent 0 to 100 percent.
         */
        uint16_t proportion;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char chargeBits;
#endif
    } gxCharge;
#endif /*DLMS_IGNORE_CHARGE */

#ifndef DLMS_IGNORE_TOKEN_GATEWAY
#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_TOKEN_GATEWAY_DESCRIPTION_LENGTH];
        uint16_t size;
    } gxTokenGatewayDescription;
#endif /*DLMS_IGNORE_MALLOC */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
    /**
     * @brief Token gateway.
     *
     * A token gateway receives and processes tokens for a payment application. It reports the received
     * token, its origin and the processing result.
     *
     * Source: Gurux.Documenter/pages/Token.gateway.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Token: Contains the token submitted to the gateway.
     *
     * 3. Time: Records the date and time associated with receiving the token.
     *
     * 4. Description: Contains descriptive information associated with the token.
     *
     * 5. Delivery method: Identifies how the token was delivered, such as remote or local entry.
     *
     * 6. Status: Reports the processing result and associated result data.
     *
     * @par COSEM actions
     * 1. Enter: Submits a payment token.
     *
     * Parameter: token: octet-string containing the token bytes.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /* Token. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 2: Contains the token submitted to the gateway.
         */
        gxByteBuffer token;

        /* Time. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 3: Records the date and time associated with receiving the token.
         */
        gxtime time;

        /* Descriptions. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        gxArray descriptions;

        /* Token Delivery method. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 5: Identifies how the token was delivered, such as remote or local entry.
         */
        DLMS_TOKEN_DELIVERY deliveryMethod;

        /*  Token status code. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 6: Reports the processing result and associated result data.
         */
        DLMS_TOKEN_STATUS_CODE status;

        /* Token data value. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        bitArray dataValue;
    } gxTokenGateway;
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */

#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeNetworkControl
    */
    typedef struct
    {
        gxByteBuffer macAddress;
        DLMS_ZIG_BEE_STATUS status;
        char maxRSSI;
        char averageRSSI;
        char minRSSI;
        unsigned char maxLQI;
        unsigned char averageLQI;
        unsigned char minLQI;
        gxtime lastCommunicationDateTime;
        unsigned char numberOfHops;
        unsigned char transmissionFailures;
        unsigned char transmissionSuccesses;
        unsigned char applicationVersion;
        unsigned char stackVersion;
        unsigned char macAddressStorage[8];
    } gxActiveDevice;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeNetworkControl
    */
    /**
     * @brief ZigBee network control.
     *
     * Controls device joining and maintains the list of active ZigBee devices.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. Enable disable joining: Controls whether new devices may join the network.
     *
     * 3. Join timeout: Time window for device joining.
     *
     * 4. Active devices: Registered device MAC addresses and status information.
     *
     * @par COSEM actions
     * 1. Register device: Registers a device in the active-device list.
     *
     * Parameter: structure containing the MAC address as an octet-string and device status as a
     * bit-string.
     *
     * 2. Unregister device: Removes a device from the active-device list.
     *
     * Parameter: mac_address: eight-octet device MAC address.
     *
     * 3. Unregister all devices: Clears the active-device list.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Backup PAN: Requests a PAN backup; backup storage is supplied by the server application.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 5. Restore PAN: Requests restoration of a PAN from server-managed backup information.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note The eleven network management actions are application callback responsibilities.
     * The built-in handler returns read/write denied, matching the .NET reference.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /**
         * Attribute 2: Controls whether new devices may join the network.
         */
        unsigned char enableDisableJoining;
        /**
         * Attribute 3: Time window for device joining.
         */
        uint16_t joinTimeout;
        /**
         * Attribute 4: Registered device MAC addresses and status information.
         */
        gxArray activeDevices;
    } gxZigBeeNetworkControl;

#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */

#ifndef DLMS_IGNORE_LLC_SSCS_SETUP

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLlcSscsSetup
    */
    /**
     * @brief LLC SSCS setup.
     *
     * Shows the addresses assigned when a service node registers with a base node on a power line
     * network.
     *
     * Source: Gurux.Documenter/pages/LLC.SSCS.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. ServiceNodeAddress: Contains the service node address assigned during registration. After
     * deregistration it returns to the unassigned NEW address.
     *
     * 3. BaseNodeAddress: Contains the address of the base node with which this node is registered. A
     * zero value indicates that it is not registered.
     *
     * @par COSEM actions
     * 1. Reset: Resets the LLC SSCS addressing state.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*Address assigned to the service node during its registration by the base node.*/
        /**
         * Attribute 2: Contains the service node address assigned during registration. After
         * deregistration it returns to the unassigned NEW address.
         */
        uint16_t serviceNodeAddress;
        /* Base node address to which the service node is registered.*/
        /**
         * Attribute 3: Contains the address of the base node with which this node is registered. A zero
         * value indicates that it is not registered.
         */
        uint16_t baseNodeAddress;

    } gxLlcSscsSetup;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcPhysicalLayerCounters
    */
    /**
     * @brief PRIME physical layer counters.
     *
     * Records corrupted bursts and queue overflows in the PRIME physical layer.
     *
     * Source: Gurux.Documenter/pages/PRIME.physical.layer.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. CrcIncorrectCount: Counts received bursts whose CRC integrity check failed.
     *
     * 3. CrcFailedCount: Counts bursts whose CRC passed but whose physical header contained an invalid
     * protocol value, revealing an error missed by the CRC.
     *
     * 4. TxDropCount: Counts occasions when the transmit queue was full and new or queued data had to
     * be discarded.
     *
     * 5. RxDropCount: Counts occasions when the receive queue was full and newly received or queued
     * data had to be discarded.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*Number of bursts received on the physical layer for which the CRC was incorrect.*/
        /**
         * Attribute 2: Counts received bursts whose CRC integrity check failed.
         */
        uint16_t crcIncorrectCount;

        /* Number of bursts received on the physical layer for which the CRC was correct, but the Protocol field of PHY header had invalid value.*/
        /**
         * Attribute 3: Counts bursts whose CRC passed but whose physical header contained an invalid
         * protocol value, revealing an error missed by the CRC.
         */
        uint16_t crcFailedCount;

        /*Number of times when PHY layer received new data to transmit.*/
        /**
         * Attribute 4: Counts occasions when the transmit queue was full and new or queued data had to be
         * discarded.
         */
        uint16_t txDropCount;

        /*Number of times when the PHY layer received new data on the channel.*/
        /**
         * Attribute 5: Counts occasions when the receive queue was full and newly received or queued data
         * had to be discarded.
         */
        uint16_t rxDropCount;
    } gxPrimeNbOfdmPlcPhysicalLayerCounters;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacSetup
    */
    /**
     * @brief PRIME MAC setup.
     *
     * Configures how a PRIME node discovers switches, advertises beacons and retries link control
     * messages.
     *
     * Source: Gurux.Documenter/pages/PRIME.MAC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MacMinSwitchSearchTime: Sets how many seconds a disconnected service node scans for beacons
     * before requesting switch promotion.
     *
     * 3. MacMaxPromotionPdu: Limits the number of promotion request packets that a service node may
     * send within the configured period.
     *
     * 4. MacPromotionPduTxPeriod: Sets the period, in seconds, over which the promotion request packet
     * limit applies.
     *
     * 5. MacBeaconsPerFrame: Limits the number of beacon slots that a base node may allocate in each
     * frame.
     *
     * 6. MacScpMaxTxAttempts: Limits channel access attempts when earlier attempts found the channel
     * busy.
     *
     * 7. MacCtlReTxTimer: Sets how many seconds to wait for acknowledgement of a link control packet
     * before retrying.
     *
     * 8. MacMaxCtlReTx: Limits retransmissions of a link control packet that has not been
     * acknowledged.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*PIB attribute 0x0010.*/
        /**
         * Attribute 2: Sets how many seconds a disconnected service node scans for beacons before
         * requesting switch promotion.
         */
        unsigned char macMinSwitchSearchTime;

        /*PIB attribute 0x0011.*/
        /**
         * Attribute 3: Limits the number of promotion request packets that a service node may send within
         * the configured period.
         */
        unsigned char macMaxPromotionPdu;

        /*PIB attribute 0x0012.*/
        /**
         * Attribute 4: Sets the period, in seconds, over which the promotion request packet limit applies.
         */
        unsigned char macPromotionPduTxPeriod;

        /*PIB attribute 0x0013.*/
        /**
         * Attribute 5: Limits the number of beacon slots that a base node may allocate in each frame.
         */
        unsigned char macBeaconsPerFrame;

        /*PIB attribute 0x0014.*/
        /**
         * Attribute 6: Limits channel access attempts when earlier attempts found the channel busy.
         */
        unsigned char macScpMaxTxAttempts;

        /*PIB attribute 0x0015.*/
        /**
         * Attribute 7: Sets how many seconds to wait for acknowledgement of a link control packet before
         * retrying.
         */
        unsigned char macCtlReTxTimer;

        /*PIB attribute 0x0018.*/
        /**
         * Attribute 8: Limits retransmissions of a link control packet that has not been acknowledged.
         */
        unsigned char macMaxCtlReTx;
    } gxPrimeNbOfdmPlcMacSetup;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    /*
   ---------------------------------------------------------------------------
   Online help:
   http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacFunctionalParameters
   */
    /**
     * @brief PRIME MAC functional parameters.
     *
     * Shows a PRIME node's assigned identities, network role and current beacon arrangement.
     *
     * Source: Gurux.Documenter/pages/PRIME.MAC.functional.parameters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. LnId: Contains the local node identifier assigned when this node registered.
     *
     * 3. LsId: Contains the local switch identifier assigned when the node became a switch. It is not
     * used while the node is a terminal.
     *
     * 4. SId: Identifies the switch through which this node joins the subnetwork. It does not apply to
     * a base node.
     *
     * 5. SNa: Contains the subnetwork address to which the node is registered.
     *
     * 6. State: Reports whether the node is disconnected, a terminal, a switch or a base node.
     *
     * 7. ScpLength: Shows the length, in symbols, of the shared contention period in the current
     * frame.
     *
     * 8. NodeHierarchyLevel: Shows how deep this node is in the subnetwork hierarchy.
     *
     * 9. BeaconSlotCount: Shows how many beacon slots are provided in the current frame.
     *
     * 10. BeaconRxSlot: Identifies the slot in which this node receives its parent switch's beacon.
     *
     * 11. BeaconTxSlot: Identifies the slot in which this node sends its own beacon, when its role
     * requires one.
     *
     * 12. BeaconRxFrequency: Shows the number of frames between received beacons. Zero means a beacon
     * is received in every frame.
     *
     * 13. BeaconTxFrequency: Shows the number of frames between transmitted beacons. Zero means a
     * beacon is sent in every frame.
     *
     * 14. Capabilities: Shows supported functions, such as switching, multicast, retransmission and
     * direct connections, as capability flags.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*LNID allocated to this node at time of its registration.*/
        /**
         * Attribute 2: Contains the local node identifier assigned when this node registered.
         */
        int16_t lnId;

        /*LSID allocated to this node at the time of its promotion.*/
        /**
         * Attribute 3: Contains the local switch identifier assigned when the node became a switch. It is
         * not used while the node is a terminal.
         */
        unsigned char lsId;

        /*SID of the switch node through which this node is connected to the subnetwork.*/
        /**
         * Attribute 4: Identifies the switch through which this node joins the subnetwork. It does not
         * apply to a base node.
         */
        unsigned char sId;

        /*Subnetwork address to which this node is registered.*/
        /**
         * Attribute 5: Contains the subnetwork address to which the node is registered.
         */
        gxByteBuffer sna;

        /*Present functional state of the node.*/

        /**
         * Attribute 6: Reports whether the node is disconnected, a terminal, a switch or a base node.
         */
        DLMS_MAC_STATE state;

        /*The SCP length, in symbols, in present frame.*/
        /**
         * Attribute 7: Shows the length, in symbols, of the shared contention period in the current frame.
         */
        int16_t scpLength;

        /*Level of this node in subnetwork hierarchy.*/
        /**
         * Attribute 8: Shows how deep this node is in the subnetwork hierarchy.
         */
        unsigned char nodeHierarchyLevel;

        /*Number of beacon slots provisioned in present frame structure.*/
        /**
         * Attribute 9: Shows how many beacon slots are provided in the current frame.
         */
        unsigned char beaconSlotCount;

        /*Beacon slot in which this device's switch node transmits its beacon.*/
        /**
         * Attribute 10: Identifies the slot in which this node receives its parent switch's beacon.
         */
        unsigned char beaconRxSlot;

        /*Beacon slot in which this device transmits its beacon.*/
        /**
         * Attribute 11: Identifies the slot in which this node sends its own beacon, when its role
         * requires one.
         */
        unsigned char beaconTxSlot;

        /*Number of frames between receptions of two successive beacons.*/
        /**
         * Attribute 12: Shows the number of frames between received beacons. Zero means a beacon is
         * received in every frame.
         */
        unsigned char beaconRxFrequency;

        /*Number of frames between transmissions of two successive beacons.*/
        /**
         * Attribute 13: Shows the number of frames between transmitted beacons. Zero means a beacon is
         * sent in every frame.
         */
        unsigned char beaconTxFrequency;

        /*This attribute defines the capabilities of the node.*/
        /**
         * Attribute 14: Shows supported functions, such as switching, multicast, retransmission and direct
         * connections, as capability flags.
         */
        DLMS_MAC_CAPABILITIES capabilities;
    } gxPrimeNbOfdmPlcMacFunctionalParameters;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacCounters
    */
    /**
     * @brief PRIME MAC counters.
     *
     * Records successful traffic and channel access problems in the PRIME link layer.
     *
     * Source: Gurux.Documenter/pages/PRIME.MAC.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. TxDataPktCount: Counts data packets successfully transmitted.
     *
     * 3. RxDataPktCount: Counts data packets successfully received.
     *
     * 4. TxCtrlPktCount: Counts link control packets successfully transmitted.
     *
     * 5. RxCtrlPktCount: Counts link control packets successfully received.
     *
     * 6. CsmaFailCount: Counts transmission requests that failed to gain channel access after the
     * permitted attempts.
     *
     * 7. CsmaChBusyCount: Counts channel access attempts that found the channel busy.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*Count of successfully transmitted MSDUs.*/
        /**
         * Attribute 2: Counts data packets successfully transmitted.
         */
        uint32_t txDataPktCount;

        /*Count of successfully received MSDUs whose destination address was this node.*/
        /**
         * Attribute 3: Counts data packets successfully received.
         */
        uint32_t rxDataPktCount;

        /*Count of successfully transmitted MAC control packets.*/
        /**
         * Attribute 4: Counts link control packets successfully transmitted.
         */
        uint32_t txCtrlPktCount;

        /*Count of successfully received MAC control packets whose destination was this node.*/
        /**
         * Attribute 5: Counts link control packets successfully received.
         */
        uint32_t rxCtrlPktCount;

        /*Count of failed CSMA transmit attempts.*/
        /**
         * Attribute 6: Counts transmission requests that failed to gain channel access after the permitted
         * attempts.
         */
        uint32_t csmaFailCount;

        /*Count of number of times this node has to back off SCP transmission due to channel busy state.*/
        /**
         * Attribute 7: Counts channel access attempts that found the channel busy.
         */
        uint32_t csmaChBusyCount;
    } gxPrimeNbOfdmPlcMacCounters;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    /*Multicast switching table.*/
    typedef struct
    {
        /*LCID of multicast group.*/
        signed char id;
        /*Number of child nodes.*/
        int16_t members;
    } gxMacMulticastEntry;

    /*MAC direct table element.*/
    typedef struct
    {
        /*SID of switch through which the source service node is connected.*/
        int16_t sourceSId;

        /*NID allocated to the source service node.*/
        int16_t sourceLnId;
        /*LCID allocated to this connection at the source.*/
        int16_t sourceLcId;

        /*SID of the switch through which the destination service node is connected.*/
        int16_t destinationSId;
        /*NID allocated to the destination service node.*/
        int16_t destinationLnId;

        /*LCID allocated to this connection at the destination.*/
        int16_t destinationLcId;
        /*Entry DID is the EUI-48 of the direct switch.*/
        unsigned char did[6];
    } gxMacDirectTable;

    /*MAC available switch.*/
    typedef struct
    {
        /*EUI-48 of the subnetwork.*/
        gxByteBuffer sna;

        /*SID of this switch.*/
        int16_t lsId;

        /*Level of this switch in subnetwork hierarchy.*/
        signed char level;

        /*The received signal level for this switch.*/
        signed char rxLevel;
        /*The signal to noise ratio for this switch.*/
        signed char rxSnr;
    } gxMacAvailableSwitch;

    /*MAC PHY communication parameters.*/
    typedef struct
    {
        /*EUI is the EUI-48 of the other device.*/
        unsigned char eui[6];

        /*The tx power of GPDU packets sent to the device.*/
        signed char txPower;

        /*The Tx coding of GPDU packets sent to the device.*/
        signed char txCoding;

        /*The Rx coding of GPDU packets received from the device.*/
        signed char rxCoding;

        /*The Rx power level of GPDU packets received from the device.*/
        signed char rxLvl;

        /*SNR of GPDU packets received from the device.*/
        signed char snr;

        /*The number of times the Tx power was modified.*/
        signed char txPowerModified;

        /*The number of times the Tx coding was modified.*/
        signed char txCodingModified;

        /*The number of times the Rx coding was modified.*/
        signed char rxCodingModified;
    } gxMacPhyCommunication;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacNetworkAdministrationData
    */
    /**
     * @brief PRIME network administration data.
     *
     * Shows the tables used to manage PRIME multicast, forwarding and active communications.
     *
     * Source: Gurux.Documenter/pages/PRIME.network.administration.data.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MulticastEntries: Lists multicast groups and the number of nodes associated with each group.
     *
     * 3. SwitchTable: Lists switch identifiers known to the node for forwarding within the subnetwork.
     *
     * 4. DirectTable: Lists direct connections, including source and destination identities and
     * connection identifiers.
     *
     * 5. AvailableSwitches: Lists candidate switches that the node can hear, with connection and
     * signal information.
     *
     * 6. Communications: Lists known communication peers and link performance information, such as
     * received signal levels and transmission settings.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*List of entries in multicast switching table.*/
        /**
         * Attribute 2: Lists multicast groups and the number of nodes associated with each group.
         */
        gxArray multicastEntries; /*gxMacMulticastEntry[] */

        /*Switch table.*/
        /**
         * Attribute 3: Lists switch identifiers known to the node for forwarding within the subnetwork.
         */
        gxArray switchTable; /*uint16_t[] */

        /*List of entries in multicast switching table.*/
        /**
         * Attribute 4: Lists direct connections, including source and destination identities and
         * connection identifiers.
         */
        gxArray directTable; /*gxMacDirectTable[] */

        /*List of available switches.*/
        /**
         * Attribute 5: Lists candidate switches that the node can hear, with connection and signal
         * information.
         */
        gxArray availableSwitches; /*gxMacAvailableSwitch[] */

        /*List of PHY communication parameters.*/
        /**
         * Attribute 6: Lists known communication peers and link performance information, such as received
         * signal levels and transmission settings.
         */
        gxArray communications; /*gxMacPhyCommunication[] */

    } gxPrimeNbOfdmPlcMacNetworkAdministrationData;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcApplicationsIdentification
    */
    /**
     * @brief PRIME application identification.
     *
     * Identifies the vendor, product and firmware of a PRIME power line communication implementation.
     *
     * Source: Gurux.Documenter/pages/PRIME.application.identification.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. FirmwareVersion: Contains the firmware version of the PRIME implementation.
     *
     * 3. VendorId: Identifies the vendor of the PRIME implementation.
     *
     * 4. ProductId: Identifies the product within that vendor's product range.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*Textual description of the firmware version running on the device.*/
        /**
         * Attribute 2: Contains the firmware version of the PRIME implementation.
         */
        gxByteBuffer firmwareVersion;

        /*Unique vendor identifier assigned by PRIME Alliance.*/
        /**
         * Attribute 3: Identifies the vendor of the PRIME implementation.
         */
        uint16_t vendorId;

        /*Vendor assigned unique identifier for specific product.*/
        /**
         * Attribute 4: Identifies the product within that vendor's product range.
         */
        uint16_t productId;
    } gxPrimeNbOfdmPlcApplicationsIdentification;

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */

#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3PlcMacLayerCounters
    */
    /**
     * @brief G3-PLC MAC layer counters.
     *
     * Records traffic and communication problems at the G3 power line link layer. Comparing readings
     * over time helps reveal congestion or poor links.
     *
     * Source: Gurux.Documenter/pages/G3-PLC.MAC.layer.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. TxDataPacketCount: Counts data packets successfully sent.
     *
     * 3. RxDataPacketCount: Counts data packets successfully received.
     *
     * 4. TxCmdPacketCount: Counts link management command packets successfully sent.
     *
     * 5. RxCmdPacketCount: Counts link management command packets successfully received.
     *
     * 6. CSMAFailCount: Counts attempts abandoned after reaching the channel access backoff limit.
     *
     * 7. CSMANoAckCount: Counts unicast data transmissions for which the expected acknowledgement did
     * not arrive.
     *
     * 8. BadCrcCount: Counts received frames that failed the CRC integrity check.
     *
     * 9. TxDataBroadcastCount: Counts broadcast data frames sent.
     *
     * 10. RxDataBroadcastCount: Counts broadcast data frames successfully received.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-10; version 1: attributes 1-10). Use the version-specific descriptions above where
     * provided.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note The generic action handler resets all nine counters.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*Successfully transmitted data packets.*/
        /**
         * Attribute 2: Counts data packets successfully sent.
         */
        uint32_t txDataPacketCount;
        /*Successfully received data packets.*/
        /**
         * Attribute 3: Counts data packets successfully received.
         */
        uint32_t rxDataPacketCount;
        /*Successfully transmitted command packets.*/
        /**
         * Attribute 4: Counts link management command packets successfully sent.
         */
        uint32_t txCmdPacketCount;
        /*Successfully received command packets.*/
        /**
         * Attribute 5: Counts link management command packets successfully received.
         */
        uint32_t rxCmdPacketCount;
        /*Counts the number of times when CSMA backoffs reach macMaxCSMABackoffs.*/
        /**
         * Attribute 6: Counts attempts abandoned after reaching the channel access backoff limit.
         */
        uint32_t cSMAFailCount;
        /*Counts the number of times when an ACK is not received while transmitting a unicast data frame.*/
        /**
         * Attribute 7: Counts unicast data transmissions for which the expected acknowledgement did not
         * arrive.
         */
        uint32_t cSMANoAckCount;
        /*Number of frames received with bad CRC.*/
        /**
         * Attribute 8: Counts received frames that failed the CRC integrity check.
         */
        uint32_t badCrcCount;
        /*The number of broadcast frames sent.*/
        /**
         * Attribute 9: Counts broadcast data frames sent.
         */
        uint32_t txDataBroadcastCount;
        /*Successfully received broadcast packets.*/
        /**
         * Attribute 10: Counts broadcast data frames successfully received.
         */
        uint32_t rxDataBroadcastCount;
    } gxG3PlcMacLayerCounters;
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP

    typedef struct
    {
        /*Transmitter gain size. */
        unsigned char size;
        /*Gain */
        unsigned char value[MAX_G3_MAC_NEIGHBOUR_TABLE_GAIN_ITEM_SIZE];
    } gxNeighbourTableTransmitterGain;

    typedef struct
    {
        /*Transmitter tone map. */
        unsigned char size;
        /*Tone map */
        unsigned char value[MAX_G3_MAC_NEIGHBOUR_TABLE_TONE_MAP_ITEM_SIZE];
    } gxNeighbourTableToneMap;

    typedef struct
    {
        /*
        MAC Short Address of the node.
        */
        uint16_t shortAddress;
        /*
        Is Payload Modulation scheme used.
        */
        unsigned char payloadModulationScheme;

        /*Frequency sub-band can be used for communication with the device.*/
#ifdef DLMS_IGNORE_MALLOC
        gxNeighbourTableToneMap toneMap[MAX_G3_MAC_NEIGHBOUR_TABLE_TONE_MAP_SIZE];
#else
        bitArray toneMap;
#endif /*DLMS_IGNORE_MALLOC */
        /*Modulation type.*/
        DLMS_G3_PLC_MODULATION modulation;
        /*Tx Gain.*/
        signed char txGain;
        /*Tx Gain resolution.*/
        DLMS_G3_PLC_GAIN_RESOLUTION txRes;
        /*Transmitter gain for each group of tones represented by one valid bit of the tone map.*/
#ifdef DLMS_IGNORE_MALLOC
        gxNeighbourTableTransmitterGain txCoeff[MAX_G3_MAC_NEIGHBOUR_TABLE_GAIN_SIZE];
#else
        bitArray txCoeff;
#endif /*DLMS_IGNORE_MALLOC */

        /*Link Quality Indicator.*/
        unsigned char lqi;
        /*Phase difference in multiples of 60 degrees between the mains phase of the local node
        and the neighbour node. */
        signed char phaseDifferential;
        /*Remaining time in minutes until which the tone map response parameters in the neighbour table are considered valid.*/
        unsigned char tmrValidTime;
        /*Optinal data.*/
        unsigned char noData;
    } gxNeighbourTable;

    typedef struct
    {
        /* The 16-bit address the device is using to communicate through the PAN. */
        uint16_t shortAddress;
        /* Link Quality Indicator. */
        unsigned char lqi;
        /* Valid time. */
        unsigned char validTime;
    } gxMacPosTable;

    typedef struct
    {
        /*Key ID. */
        unsigned char id;
        /*Key */
        unsigned char key[MAX_G3_MAC_KEY_TABLE_KEY_SIZE];
    } gxG3MacKeyTable;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3PlcMacSetup
    */
    /**
     * @brief G3-PLC MAC setup.
     *
     * Configures addressing, security and access to the shared power line channel for a G3 modem.
     * Neighbour information helps the modem choose suitable transmission settings.
     *
     * Source: Gurux.Documenter/pages/G3-PLC.MAC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MacShortAddress: Contains the short address used by this device on the local network.
     *
     * 3. MacRcCoord: Shows the route cost to the coordinator for use in beacon announcements.
     *
     * 4. MacPANId: Identifies the personal area network to which the device belongs.
     *
     * 5. MacKeyTable: Stores indexed encryption keys used to protect link layer frames.
     *
     * 6. MacFrameCounter: Tracks the security frame number used to distinguish new protected frames
     * from replayed frames.
     *
     * 7. MacToneMask: Selects which carrier frequencies the modem may use for communication.
     *
     * 8. MacTmrTtl: Sets how long learned tone map settings remain usable before they need refreshing,
     * in minutes.
     *
     * 9. MacMaxFrameRetries: Limits how often a frame is sent again after an unsuccessful
     * transmission.
     *
     * 10. MacNeighbourTableEntryTtl (versions 0-2): Sets how long a neighbour table entry remains
     * valid, in minutes.
     *
     * 10. MacPosTableEntryTtl (version 3): Sets how long direct-neighbour reachability entries in the
     * POS table remain valid, in minutes.
     *
     * 11. MacNeighbourTable: Lists nearby devices and learned settings such as usable tones,
     * modulation, gain and link quality.
     *
     * 12. MacHighPriorityWindowSize: Sets the number of channel access slots reserved for high
     * priority traffic.
     *
     * 13. MacCscmFairnessLimit: Sets the number of failed backoffs used by the fairness mechanism
     * before resetting its waiting range.
     *
     * 14. MacBeaconRandomizationWindowLength: Sets the time range over which beacon transmission is
     * randomly delayed to reduce collisions.
     *
     * 15. MacA: Controls how quickly the adaptive contention window is reduced after channel access
     * conditions improve.
     *
     * 16. MacK: Adjusts the rate at which the channel access fairness limit adapts.
     *
     * 17. MacMinCwAttempts: Sets the number of consecutive transmission attempts made with the minimum
     * contention window.
     *
     * 18. MacCenelecLegacyMode: Reports whether the modem uses older or newer interleaving behaviour
     * in the CENELEC frequency band.
     *
     * 19. MacFCCLegacyMode: Reports whether the modem uses older or newer modulation and interleaving
     * behaviour in the FCC frequency band.
     *
     * 20. MacMaxBe: Sets the upper limit of the exponent that determines the random channel access
     * waiting range.
     *
     * 21. MacMaxCsmaBackoffs: Limits the number of times channel access may be deferred before an
     * attempt fails.
     *
     * 22. MacMinBe: Sets the lower limit of the exponent that determines the random channel access
     * waiting range.
     *
     * 23. MacBroadcastMaxCwEnabled: Controls whether broadcast transmissions use the maximum
     * contention window to reduce collisions.
     *
     * 24. MacTransmitAtten: Reduces the modem output level by the configured attenuation in decibels.
     *
     * 25. MacPosTable: Lists devices within direct communication range, with information used to track
     * their reachability.
     *
     * 26. MacDuplicateDetectionTtl: Sets how long received frame identifiers are retained to recognise
     * and reject duplicate frames.
     *
     * @par Versions
     * The installed component exposes attributes 1-22 for versions 0 and 1, attributes 1-25 for
     * version 2, and attributes 1-26 for version 3. Version 3 changes attribute 10 to the POS table
     * entry lifetime.
     *
     * The component uses the version 1 field meanings for version 0 as well. It does not implement the
     * original version 0 layout with 11 attributes and its different addressing, security and timer
     * definitions.
     *
     * @par COSEM actions
     * 1. Get neighbour table entry: Returns neighbour table entries for the supplied short address.
     *
     * Parameter: address: unsigned 16-bit neighbour short address.
     *
     * 2. Get MAC POS table entry: Returns MAC POS table entries for the supplied short address
     * (version 3 and later).
     *
     * Parameter: address: unsigned 16-bit neighbour short address.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        uint16_t shortAddress;
        uint16_t rcCoord;
        uint16_t panId;
        gxArray keyTable;
        uint32_t frameCounter;
        bitArray toneMask;
        uint8_t tmrTtl;
        uint8_t maxFrameRetries;
        uint8_t neighbourTableEntryTtl;
        gxArray neighbourTable;
        uint8_t highPriorityWindowSize;
        uint8_t cscmFairnessLimit;
        uint8_t beaconRandomizationWindowLength;
        /**
         * Attribute 15: Controls how quickly the adaptive contention window is reduced after channel
         * access conditions improve.
         */
        uint8_t macA;
        /**
         * Attribute 16: Adjusts the rate at which the channel access fairness limit adapts.
         */
        uint8_t macK;
        uint8_t minCwAttempts;
        uint8_t cenelecLegacyMode;
        uint8_t fccLegacyMode;
        uint8_t maxBe;
        uint8_t maxCsmaBackoffs;
        uint8_t minBe;
        /*If true, MAC uses maximum contention window.*/
        /**
         * Attribute 23: Controls whether broadcast transmissions use the maximum contention window to
         * reduce collisions.
         */
        unsigned char macBroadcastMaxCwEnabled;
        /*Attenuation of the output level in dB.*/
        /**
         * Attribute 24: Reduces the modem output level by the configured attenuation in decibels.
         */
        unsigned char macTransmitAtten;
        /*The neighbour table contains some information
          about all the devices within the POS of the device.
        */
        /**
         * Attribute 25: Lists devices within direct communication range, with information used to track
         * their reachability.
         */
        gxArray macPosTable;
        /*Duplicate frame detection time in seconds.*/
        /**
         * Attribute 26: Sets how long received frame identifiers are retained to recognise and reject
         * duplicate frames.
         */
        unsigned char macDuplicateDetectionTTL;
    } gxG3PlcMacSetup;
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN

    /* The routing configuration element specifies all parameters linked to the routing mechanism described in ITU-T G.9903:2014. */
    typedef struct
    {
        /* Maximum time that a packet is expected to take to reach any node from any node in seconds.  */
        /* */
        /* PIB attribute: 0x11.      */
        unsigned char netTraversalTime;

        /* Maximum time-to-live of a routing table entry (in minutes).  */
        /* */
        /* PIB attribute: 0x12. */
        uint16_t routingTableEntryTtl;

        /* A weight factor for the Robust Mode to calculate link cost.  */
        /* */
        /* PIB attribute: 0x13. */
        unsigned char kr;

        /* A weight factor for modulation to calculate link cost. */
        /* */
        /* PIB attribute: 0x14.      */
        unsigned char km;

        /* A weight factor for number of active tones to calculate link cost.  */
        /* */
        /* PIB attribute: 0x15.  */
        unsigned char kc;

        /* A weight factor for LQI to calculate route cost. */
        /* */
        /* PIB attribute: 0x16.  */
        unsigned char kq;

        /*  A weight factor for hop to calculate link cost.  */
        /* */
        /* PIB attribute: 0x17. */
        unsigned char kh;

        /* A weight factor for the number of active routes in the routing table to calculate link cost.  */
        /* */
        /* PIB attribute: 0x1B.  */
        unsigned char krt;

        /* The number of RREQ retransmission in case of RREP reception time out.  */
        /* */
        /* PIB attribute: 0x18. */
        unsigned char rReqRetries;

        /* The number of seconds to wait between two consecutive RREQ - RERR generations. */
        /* */
        /* PIB attribute: 0x19.      */
        unsigned char rReqReqWait;

        /* Maximum time-to-live of a blacklisted neighbour entry (in minutes).  */
        /* */
        /* PIB attribute: 0x1F. */
        uint16_t blacklistTableEntryTtl;

        /*  If TRUE, the RREQ shall be generated with its 'unicast RREQ'. */
        /* */
        /* PIB attribute: 0x0D.      */
        unsigned char unicastRreqGenEnable;

        /* Enable the sending of RLCREQ frame by the device. */
        /* */
        /* PIB attribute: 0x09.      */
        unsigned char rlcEnabled;

        /* It represents an additional cost to take into account a possible asymmetry in the link. */
        /* */
        /* PIB attribute: 0x0A.      */
        unsigned char addRevLinkCost;
    } gxRoutingConfiguration;

    typedef struct
    {
        /* Address of the destination. */
        uint16_t destinationAddress;

        /* Address of the next hop on the route towards the destination. */
        uint16_t nextHopAddress;

        /* Cumulative link cost along the route towards the destination. */
        uint16_t routeCost;

        /* Number of hops of the selected route to the destination. */
        unsigned char hopCount;

        /* Number of weak links to destination. */
        unsigned char weakLinkCount;

        /* Remaining time in minutes until when this entry in the routing table is considered valid. */
        uint16_t validTime;
    } gxRoutingTable;

    typedef struct
    {

        /* Corresponds to the 4-bit context information used for source and destination addresses (SCI, DCI). */
        unsigned char cid;

        /*The length of the carried context */
        unsigned char contextLength;

        /* Context. */
        unsigned char context[16];

        /* Indicates if the context is valid for use in compression. */
        unsigned char compression;

        /* Remaining time in minutes during which the context information table is considered valid. It is updated upon reception of the advertised context.  */
        uint16_t validLifetime;
    } gxContextInformationTable;

    /*Contains the list of the blacklisted neighbours.*/
    typedef struct
    {
        /*Blacklisted neighbour address.*/
        uint16_t neighbourAddress;
        /*Remaining time in minutes until which this entry in
        the blacklisted neighbour table is considered valid.*/
        uint16_t validTime;
    } gxBlacklistTable;

    typedef struct
    {
        /*  Source address of a broadcast packet. */
        uint16_t sourceAddress;

        /*  The sequence number contained in the BC0 header */
        unsigned char sequenceNumber;

        /*  Remaining time in minutes until when this entry in the broadcast log table is considered valid. */
        uint16_t validTime;
    } gxBroadcastLogTable;

    /*
       ---------------------------------------------------------------------------
       Online help:
       http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3Plc6LoWPAN
       */
    /**
     * @brief G3-PLC 6LoWPAN setup.
     *
     * Controls how IPv6 traffic is carried and routed over a G3 power line network. It includes route
     * discovery, network membership and link security settings.
     *
     * Source: Gurux.Documenter/pages/G3-PLC.6LoWPAN.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MaxHops: Limits how many forwarding steps a packet may take before it is discarded.
     *
     * 3. WeakLqiValue: Sets the link quality level below which a neighbouring link is treated as weak
     * during routing.
     *
     * 4. SecurityLevel: Selects the protection applied to adaptation layer traffic, such as
     * authentication and encryption.
     *
     * 5. PrefixTable: Lists IPv6 prefixes that can be shortened when packet headers are compressed.
     *
     * 6. RoutingConfiguration: Sets route discovery and route maintenance parameters, including
     * timing, retries and route cost calculation.
     *
     * 7. BroadcastLogTableEntryTtl: Sets how long received broadcast identifiers remain in the
     * duplicate detection log.
     *
     * 8. RoutingTable: Lists known destinations, the next hop towards each one, route cost and
     * remaining route lifetime.
     *
     * 9. ContextInformationTable: Stores the IPv6 compression contexts used to shorten packet headers
     * and their remaining lifetimes.
     *
     * 10. BlacklistTable: Lists neighbours temporarily excluded from routing and how long each
     * exclusion lasts.
     *
     * 11. BroadcastLogTable: Records recently seen broadcast sources and sequence numbers so repeated
     * copies are discarded.
     *
     * 12. GroupTable: Lists the multicast groups to which the device belongs.
     *
     * 13. MaxJoinWaitTime: Limits how long a device waits for a response while joining the network.
     *
     * 14. PathDiscoveryTime: Sets the time allowed for discovering a route to a destination, in
     * seconds.
     *
     * 15. ActiveKeyIndex: Selects the group master key used to protect outgoing traffic.
     *
     * 16. MetricType: Selects the method used to calculate and compare route costs.
     *
     * 17. CoordShortAddress: Contains the short network address of the coordinator.
     *
     * 18. DisableDefaultRouting: Controls whether the normal LOADng route discovery mechanism is
     * disabled.
     *
     * 19. DeviceType: Identifies the device role, such as a network device or the network coordinator.
     *
     * 20. Default coord route enabled: Controls whether joining the network automatically creates a
     * default route to the coordinator.
     *
     * 21. Destination address: Lists destination addresses for devices whose connectivity is provided
     * by this router.
     *
     * 22. Low LQI: Sets the link quality boundary below which a link is regarded as unreliable when
     * calculating route cost.
     *
     * 23. High LQI: Sets the link quality boundary above which a link is regarded as reliable when
     * calculating route cost.
     *
     * @par Versions
     * Version 0 provides attributes 1-16. Version 1 provides attributes 1-19. Version 2 adds
     * attributes 20-21, and version 3 adds attributes 22-23.
     *
     * The installed component uses the version 1 field meanings for attributes 4, 5, 14, 15 and 16 in
     * version 0 as well. It does not implement the original version 0 tone mask, discovery wait,
     * millisecond path discovery timer or group master key transition timers at those indexes.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /* Defines the maximum number of hops to be used by the routing algorithm. */

        /* */
        /* PIB attribute 0x0F. */
        /**
         * Attribute 2: Limits how many forwarding steps a packet may take before it is discarded.
         */
        unsigned char maxHops;

        /* The weak link value defines the LQI value below which a link to a neighbour is considered as a weak link. */
        /* */
        /* PIB attribute 0x1A. */
        /**
         * Attribute 3: Sets the link quality level below which a neighbouring link is treated as weak
         * during routing.
         */
        unsigned char weakLqiValue;

        /* The minimum security level to be used for incoming and outgoing adaptation frames. */
        /* */
        /* PIB attribute 0x00. */
        /**
         * Attribute 4: Selects the protection applied to adaptation layer traffic, such as authentication
         * and encryption.
         */
        unsigned char securityLevel;

        /*  Contains the list of prefixes defined on this PAN */
        /* */
        /* PIB attribute 0x01. */
        /**
         * Attribute 5: Lists IPv6 prefixes that can be shortened when packet headers are compressed.
         */
        gxByteBuffer prefixTable;

        /* The routing configuration element specifies all parameters linked to the routing mechanism described in ITU-T G.9903:2014. */
        /**
         * Attribute 6: Sets route discovery and route maintenance parameters, including timing, retries
         * and route cost calculation.
         */
        gxArray routingConfiguration;

        /* Maximum time to live of an adpBroadcastLogTable entry (in minutes). */
        /* */
        /* PIB attribute 0x02. */
        /**
         * Attribute 7: Sets how long received broadcast identifiers remain in the duplicate detection log.
         */
        uint16_t broadcastLogTableEntryTtl;

        /* Routing table */
        /* PIB attribute 0x03. */
        /**
         * Attribute 8: Lists known destinations, the next hop towards each one, route cost and remaining
         * route lifetime.
         */
        gxArray routingTable;

        /*  Contains the context information associated to each CID extension field. */
        /* */
        /* PIB attribute 0x07. */
        /**
         * Attribute 9: Stores the IPv6 compression contexts used to shorten packet headers and their
         * remaining lifetimes.
         */
        gxArray contextInformationTable;

        /* Contains the list of the blacklisted neighbours.Key is 16-bit address of the blacklisted neighbour. */
        /* Value is Remaining time in minutes until which this entry in the blacklisted neighbour table is considered valid. */
        /* */
        /* PIB attribute 0x1E. */
        /**
         * Attribute 10: Lists neighbours temporarily excluded from routing and how long each exclusion
         * lasts.
         */
        gxArray blacklistTable;

        /*  Broadcast log table */
        /* */
        /* PIB attribute 0x0B. */
        /**
         * Attribute 11: Records recently seen broadcast sources and sequence numbers so repeated copies
         * are discarded.
         */
        gxArray broadcastLogTable;

        /* Contains the group addresses to which the device belongs. */
        /* */
        /* PIB attribute 0x0E. */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /**
         * Attribute 12: Lists the multicast groups to which the device belongs.
         */
        gxArray groupTable;
#else
        /**
         * Attribute 12: Lists the multicast groups to which the device belongs.
         */
        variantArray groupTable;
#endif /*DLMS_IGNORE_MALLOC */

        /*  Network join timeout in seconds for LBD */
        /* */
        /* PIB attribute 0x20. */
        /**
         * Attribute 13: Limits how long a device waits for a response while joining the network.
         */
        uint16_t maxJoinWaitTime;

        /* Timeout for path discovery in seconds. */
        /* */
        /* PIB attribute 0x21. */
        /**
         * Attribute 14: Sets the time allowed for discovering a route to a destination, in seconds.
         */
        unsigned char pathDiscoveryTime;

        /* Index of the active GMK to be used for data transmission. */
        /* */
        /* PIB attribute 0x22. */
        /**
         * Attribute 15: Selects the group master key used to protect outgoing traffic.
         */
        unsigned char activeKeyIndex;

        /* Metric Type to be used for routing purposes. */
        /* */
        /* PIB attribute 0x3. */
        /**
         * Attribute 16: Selects the method used to calculate and compare route costs.
         */
        unsigned char metricType;

        /* Defines the short address of the coordinator. */
        /* */
        /* PIB attribute 0x8. */
        /**
         * Attribute 17: Contains the short network address of the coordinator.
         */
        uint16_t coordShortAddress;

        /* Is default routing (LOADng) disabled. */
        /* */
        /* PIB attribute 0xF0. */
        /**
         * Attribute 18: Controls whether the normal LOADng route discovery mechanism is disabled.
         */
        unsigned char disableDefaultRouting;

        /* Defines the type of the device connected to the modem. */
        /* */
        /* PIB attribute 0x10. */
        /**
         * Attribute 19: Identifies the device role, such as a network device or the network coordinator.
         */
        DLMS_PAN_DEVICE_TYPE deviceType;

        /* If true, the default route will be created. */
        /* */
        /* PIB attribute 0x24 */
        /**
         * Attribute 20: Controls whether joining the network automatically creates a default route to the
         * coordinator.
         */
        unsigned char defaultCoordRouteEnabled;

        /* List of the addresses of the devices for which this LOADng  */
        /* router is providing connectivity. */
        /* */
        /* PIB attribute 0x23. */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /**
         * Attribute 21: Lists destination addresses for devices whose connectivity is provided by this
         * router.
         */
        gxArray destinationAddress;
#else
        /**
         * Attribute 21: Lists destination addresses for devices whose connectivity is provided by this
         * router.
         */
        variantArray destinationAddress;
#endif /*DLMS_IGNORE_MALLOC */
        /*  PIB attribute 0x04. */
        /**
         * Attribute 22: Sets the link quality boundary below which a link is regarded as unreliable when
         * calculating route cost.
         */
        unsigned char lowLQI;
        /*  PIB attribute 0x04. */
        /**
         * Attribute 23: Sets the link quality boundary above which a link is regarded as reliable when
         * calculating route cost.
         */
        unsigned char highLQI;
    } gxG3Plc6LoWPAN;

#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */

#ifndef DLMS_IGNORE_FUNCTION_CONTROL

    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        /* Function name. */
        unsigned char name[MAX_FUNCTION_NAME_LENGTH];
        /* Function name size. */
        uint16_t size;
#else
        /*function name. */
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        /*Function status.*/
        uint8_t status;
    } functionStatus;

    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        /* Function name. */
        unsigned char name[MAX_FUNCTION_NAME_LENGTH];
        /* Function name size. */
        uint16_t nameSize;
#else
        /*function name. */
        gxByteBuffer name;
#endif  /*DLMS_IGNORE_MALLOC */
        /*Target objects.*/

#if !defined(DLMS_IGNORE_OBJECT_POINTERS) && !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        objectArray functionSpecifications;
#else
        gxObject *functionSpecifications[MAX_FUNCTION_TARGET_LENGTH];
        /* Function specifications size. */
        uint16_t functionSpecificationsSize;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    } functionalBlock;
    /*
       ---------------------------------------------------------------------------
       Online help:
       http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3Plc6LoWPAN
    */
    /**
     * @brief Function control.
     *
     * Function control groups device features into named functional blocks that can be enabled or
     * disabled together. A block can refer to several objects.
     *
     * Source: Gurux.Documenter/pages/Function.control.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Activation status: Lists each functional block and whether it is enabled.
     *
     * 3. Function list: Defines the named blocks and the objects participating in each block.
     *
     * @par COSEM actions
     * 1. Set activation status: Enables or disables named functions.
     *
     * Parameter: array of structures { name: octet-string function name, status: boolean activation
     * state }.
     *
     * 2. Add function: Adds or replaces a named function block.
     *
     * Parameter: structure { name: octet-string, specifications: array of structures { class_id:
     * unsigned 16-bit class identifier, logical_name: six-octet object identifier } }.
     *
     * 3. Remove function: Removes a function and its activation status.
     *
     * Parameter: name: octet-string identifying the function to remove.
     */
    typedef struct
    {
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /*The current status of each functional block.*/
        /**
         * Attribute 2: Lists each functional block and whether it is enabled.
         */
        gxArray activationStatus;
        /*Function list.*/
        gxArray functions;
    } gxFunctionControl;

    /*Clear activation status of the function control. */
    int obj_clearActivationStatus(gxArray *list);

    /*Clear function list of the function control. */
    int obj_clearFunctionList(gxArray *list);

#endif /*DLMS_IGNORE_FUNCTION_CONTROL */

#ifndef DLMS_IGNORE_ARRAY_MANAGER
    typedef struct
    {
        /* Target object. */
        gxObject *target;
        /* Attribute Index of DLMS object. */
        signed char attributeIndex;
    } gxTargetObject;

    typedef struct
    {
        /*/ Array object ID. */
        unsigned char id;
        /*/ <summary> */
        /*/ Array objects. */
        /*/ </summary> */
        gxTargetObject element;
    } gxArrayManagerItem;

    /*
      ---------------------------------------------------------------------------
      Online help:
      http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSArrayManager
    */
    /**
     * @brief Array manager.
     *
     * An array manager provides a common way to access and maintain arrays stored in other objects.
     * Each managed array is assigned a small identifier.
     *
     * Source: Gurux.Documenter/pages/Array.manager.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Objects: Maps array identifiers to the objects and attributes containing the managed arrays.
     *
     * @par COSEM actions
     * 1. Retrieve number of entries: Returns the number of entries in a managed array.
     *
     * Parameter: id: unsigned 8-bit managed-array identifier.
     *
     * 2. Retrieve entries: Returns an inclusive range of entries.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, range: structure { from_entry:
     * unsigned 16-bit first entry, to_entry: unsigned 16-bit last entry } }; entry indices are
     * one-based.
     *
     * 3. Insert entry: Inserts an entry into the managed array.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, entry: structure { index: unsigned
     * 16-bit entry position, data: entry value } }; positions are one-based.
     *
     * 4. Update entry: Replaces an entry in the managed array.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, entry: structure { index: unsigned
     * 16-bit entry position, data: replacement value } }; positions are one-based.
     *
     * 5. Remove entries: Removes an inclusive range of entries.
     *
     * Parameter: structure { id: unsigned 8-bit array identifier, range: structure { from_entry:
     * unsigned 16-bit first entry, to_entry: unsigned 16-bit last entry } }; entry indices are
     * one-based.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 2: Maps array identifiers to the objects and attributes containing the managed arrays.
         */
        gxArray elements;
    } gxArrayManager;

#endif /*DLMS_IGNORE_ARRAY_MANAGER */

#ifndef DLMS_IGNORE_COMPACT_DATA

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCompactData
    */
    /**
     * @brief Compact data.
     *
     * Compact data stores captured values in a compact binary representation. A template describes the
     * data types so a reader can decode the buffer without repeated type information.
     *
     * Source: Gurux.Documenter/pages/Compact.data.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Buffer: Contains the compact encoded captured values.
     *
     * 3. Capture objects: Lists the source objects, attribute indexes and optional element indexes to
     * capture.
     *
     * 4. Template id: Identifies the template associated with the buffer.
     *
     * 5. Template description: Describes the structure and data types required to decode the buffer.
     *
     * 6. Capture method: Selects how captures are initiated, such as explicit capture or capture when
     * the buffer is read.
     *
     * In read-based capture, reading the buffer initiates capture. In action-based capture, the
     * Capture action initiates it.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-6; version 1: attributes 1-6). Use the version-specific descriptions above when an
     * attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Reset: Clears the buffer.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Capture: Saves objects defined in Capture Objects to the buffer.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /**
         * Attribute 2: Contains the compact encoded captured values.
         */
        gxByteBuffer buffer;
        /**
         * Attribute 3: Lists the source objects, attribute indexes and optional element indexes to
         * capture.
         */
        gxArray captureObjects; /*gxkey<gxObject*, gxTarget*> */
        /**
         * Attribute 4: Identifies the template associated with the buffer.
         */
        unsigned char templateId;
        /**
         * Attribute 5: Describes the structure and data types required to decode the buffer.
         */
        gxByteBuffer templateDescription;
        /**
         * Attribute 6: Selects how captures are initiated, such as explicit capture or capture when the
         * buffer is read.
         *
         * In read-based capture, reading the buffer initiates capture. In action-based capture, the
         * Capture action initiates it.
         */
        DLMS_CAPTURE_METHOD captureMethod;
    } gxCompactData;
#endif /*DLMS_IGNORE_COMPACT_DATA */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSArbitrator */
#ifndef DLMS_IGNORE_ARBITRATOR
    /**
     * @brief Arbitrator.
     *
     * An arbitrator resolves competing requests for a set of actions. Permissions and priorities
     * determine which requested action is selected.
     *
     * Source: Gurux.Documenter/pages/Arbitrator.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Actions: Lists the script actions that can be selected.
     *
     * 3. Permissions table: Defines which actions each requesting actor is permitted to request.
     *
     * 4. Weightings table: Assigns weights to actors and actions so competing requests can be
     * compared.
     *
     * 5. Most recent requests table: Shows the latest action requests received from the actors.
     *
     * 6. Last outcome: Identifies the action selected by the latest arbitration result.
     *
     * @par COSEM actions
     * 1. Request action: Submits an actor request to the arbitrator.
     *
     * Parameter: structure { actor: unsigned 8-bit actor identifier, actions: bit-string selecting
     * requested actions }.
     *
     * 2. Reset: Resets the arbitrator request state.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Native server invocation masks requests with permissions, sums actor
     * weights and executes the uniquely selected script through the usual action
     * callbacks. Actor and outcome indexes are one-based. Ties execute nothing.
     * Physical I/O and persistent storage remain application responsibilities.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /**
        * Requested actions.
        */
        /**
         * Attribute 2: Lists the script actions that can be selected.
         */
        gxArray actions; /*List<gxActionItem>; */

        /**
         * Permissions for each actor to request actions.
         */
        /**
         * Attribute 3: Defines which actions each requesting actor is permitted to request.
         */
        gxArray permissionsTable; /*List<bitArray> */
        /**
         * Weight allocated for each actor and to each possible action of that
         * actor.
         */
        /**
         * Attribute 4: Assigns weights to actors and actions so competing requests can be compared.
         */
        gxArray weightingsTable; /*List<List<UInt16>> */
        /**
         * The most recent requests of each actor.
         */
        /**
         * Attribute 5: Shows the latest action requests received from the actors.
         */
        gxArray mostRecentRequestsTable; /*List<bitArray> */
        /**
         * The number identifies a bit in the Actions.
         */
        /**
         * Attribute 6: Identifies the action selected by the latest arbitration result.
         */
        unsigned char lastOutcome;
    } gxArbitrator;
#endif /*DLMS_IGNORE_ARBITRATOR */

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIec8802LlcType1Setup */
    /**
     * @brief IEC 8802 LLC type 1 setup.
     *
     * Configures the maximum UI PDU size for connectionless LLC type 1 communication.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. maximum Octets Ui Pdu: Maximum number of octets in a UI PDU.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Maximum number of octets in a UI PDU.
        */
        /**
         * Attribute 2: Maximum number of octets in a UI PDU.
         */
        uint16_t maximumOctetsUiPdu;
    } gxIec8802LlcType1Setup;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIec8802LlcType2Setup */
    /**
     * @brief IEC 8802 LLC type 2 setup.
     *
     * Configures LLC type 2 windows, PDU size, retransmissions and protocol timers.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. transmit Window Size K: Transmit Window Size K.
     *
     * 3. transmit Window Size RW: Transmit Window Size RW.
     *
     * 4. maximum Octets Pdu: Maximum octets in I Pdu N1.
     *
     * 5. maximum Number Transmissions: Maximum number of transmissions, N2.
     *
     * 6. acknowledgement Timer: Acknowledgement timer in seconds.
     *
     * 7. bit Timer: P-bit timer in seconds.
     *
     * 8. reject Timer: Reject timer.
     *
     * 9. busy State Timer: Busy state timer.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Transmit Window Size K.
        */
        /**
         * Attribute 2: Transmit Window Size K.
         */
        unsigned char transmitWindowSizeK;
        /**
        * Transmit Window Size RW.
        */
        /**
         * Attribute 3: Transmit Window Size RW.
         */
        unsigned char transmitWindowSizeRW;
        /**
        * Maximum octets in I Pdu N1.
        */
        /**
         * Attribute 4: Maximum octets in I Pdu N1.
         */
        uint16_t maximumOctetsPdu;
        /**
        * Maximum number of transmissions, N2.
        */
        /**
         * Attribute 5: Maximum number of transmissions, N2.
         */
        unsigned char maximumNumberTransmissions;
        /**
        * Acknowledgement timer in seconds.
        */
        /**
         * Attribute 6: Acknowledgement timer in seconds.
         */
        uint16_t acknowledgementTimer;
        /**
        * P-bit timer in seconds.
        */
        /**
         * Attribute 7: P-bit timer in seconds.
         */
        uint16_t bitTimer;
        /**
        * Reject timer.
        */
        /**
         * Attribute 8: Reject timer.
         */
        uint16_t rejectTimer;
        /**
        * Busy state timer.
        */
        /**
         * Attribute 9: Busy state timer.
         */
        uint16_t busyStateTimer;
    } gxIec8802LlcType2Setup;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIec8802LlcType3Setup */
    /**
     * @brief IEC 8802 LLC type 3 setup.
     *
     * Configures acknowledged connectionless LLC type 3 PDU size, retries and lifetimes.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. maximum Octets ACn Pdu: Maximum number of octets in an ACn command PDU, N3.
     *
     * 3. maximum Transmissions: Maximum number of times in transmissions N4.
     *
     * 4. acknowledgement Time: Acknowledgement time, T1.
     *
     * 5. receive Lifetime: Receive lifetime variable, T2.
     *
     * 6. transmit Lifetime: Transmit lifetime variable, T3.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Maximum number of octets in an ACn command PDU, N3.
        */
        /**
         * Attribute 2: Maximum number of octets in an ACn command PDU, N3.
         */
        uint16_t maximumOctetsACnPdu;
        /**
        * Maximum number of times in transmissions N4.
        */
        /**
         * Attribute 3: Maximum number of times in transmissions N4.
         */
        unsigned char maximumTransmissions;
        /**
        * Acknowledgement time, T1.
        */
        /**
         * Attribute 4: Acknowledgement time, T1.
         */
        uint16_t acknowledgementTime;
        /**
        * Receive lifetime variable, T2.
        */
        /**
         * Attribute 5: Receive lifetime variable, T2.
         */
        uint16_t receiveLifetime;
        /**
        * Transmit lifetime variable, T3.
        */
        /**
         * Attribute 6: Transmit lifetime variable, T3.
         */
        uint16_t transmitLifetime;
    } gxIec8802LlcType3Setup;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */

#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKActiveInitiator */
    /**
     * @brief S-FSK active initiator.
     *
     * Identifies the initiator currently responsible for an S-FSK server on a power line network.
     *
     * Source: Gurux.Documenter/pages/S-FSK.active.initiator.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. Active Initiator: Contains the active initiator's MAC address, service access point selector
     * and system title. These values identify the initiator at both link and application level.
     *
     * @par COSEM actions
     * 1. Reset NEW not synchronized: Resets the new-not-synchronized state of the active initiator.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Hardware-dependent actions are supplied through the application action callback.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * System title of active initiator.
        */
        gxByteBuffer systemTitle;
        /**
        * MAC address of active initiator.
        */
        uint16_t macAddress;
        /**
        * L SAP selector of active initiator.
        */
        unsigned char lSapSelector;
    } gxSFSKActiveInitiator;
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */

#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    typedef struct
    {
        uint16_t first;
        uint32_t second;
    } gxUint16PairUint32;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKMacCounters */
    /**
     * @brief S-FSK MAC counters.
     *
     * Records synchronisation history, repeated traffic and frame integrity results on an S-FSK
     * network.
     *
     * Source: Gurux.Documenter/pages/S-FSK.MAC.counters.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. SynchronizationRegister: Records how often the device has synchronised with each initiator.
     *
     * 3. Desynchronization listing: Counts losses of synchronisation according to their cause, helping
     * distinguish timeouts from other failures.
     *
     * 4. BroadcastFramesCounter: Counts received broadcast frames separately for each source MAC
     * address.
     *
     * 5. RepetitionsCounter: Counts repetition phases in which the device forwards a received frame as
     * a repeater. Several copies sent during one repetition phase count only once.
     *
     * 6. TransmissionsCounter: Counts transmission phases initiated by the device, including
     * repetitions of its own frame. Forwarding a received frame is counted separately as a repetition
     * phase.
     *
     * 7. CrcOkFramesCounter: Counts received frames that passed their CRC integrity check.
     *
     * 8. CrcNOkFramesCounter: Counts received frames that failed their CRC integrity check.
     *
     * @par COSEM actions
     * 1. Reset: Resets the diagnostic counters or administration tables.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Hardware-dependent actions are supplied through the application action callback.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * List of synchronization registers.
        */
        /**
         * Attribute 2: Records how often the device has synchronised with each initiator.
         */
        gxArray synchronizationRegister; /*List<gxUint16PairUint32> */

        uint32_t physicalLayerDesynchronization;
        uint32_t timeOutNotAddressedDesynchronization;

        uint32_t timeOutFrameNotOkDesynchronization;

        uint32_t writeRequestDesynchronization;
        uint32_t wrongInitiatorDesynchronization;
        /**
        * List of broadcast frames counter.
        */
        /**
         * Attribute 4: Counts received broadcast frames separately for each source MAC address.
         */
        gxArray broadcastFramesCounter; /*list<gxUint16PairUint32> */
        /**
        * Repetitions counter.
        */
        /**
         * Attribute 5: Counts repetition phases in which the device forwards a received frame as a
         * repeater. Several copies sent during one repetition phase count only once.
         */
        uint32_t repetitionsCounter;
        /**
        * Transmissions counter.
        */
        /**
         * Attribute 6: Counts transmission phases initiated by the device, including repetitions of its
         * own frame. Forwarding a received frame is counted separately as a repetition phase.
         */
        uint32_t transmissionsCounter;
        /**
        * CRC OK frames counter.
        */
        /**
         * Attribute 7: Counts received frames that passed their CRC integrity check.
         */
        uint32_t crcOkFramesCounter;
        /**
        * CRC NOK frames counter.
        */
        /**
         * Attribute 8: Counts received frames that failed their CRC integrity check.
         */
        uint32_t crcNOkFramesCounter;
    } gxFSKMacCounters;
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */

#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKMacSynchronizationTimeouts */
    /**
     * @brief S-FSK synchronisation timeouts.
     *
     * Configures when an S-FSK device selects an initiator or abandons an inactive or invalid
     * connection.
     *
     * Source: Gurux.Documenter/pages/S-FSK.synchronisation.timeouts.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. SearchInitiatorTimeout: Sets how many seconds the device searches before selecting the
     * initiator with the strongest signal. Zero disables this timed search feature.
     *
     * 3. SynchronizationConfirmationTimeout: Sets how many seconds a newly detected physical frame may
     * remain unconfirmed by a valid MAC frame before synchronisation is lost.
     *
     * 4. TimeOutNotAddressed: Sets how many minutes the device may remain without an individually
     * addressed message before returning to its unconfigured state.
     *
     * 5. TimeOutFrameNotOK: Sets how many seconds the device may remain without a correctly formed MAC
     * frame before losing frame synchronisation.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Search initiator timeout.
        */
        /**
         * Attribute 2: Sets how many seconds the device searches before selecting the initiator with the
         * strongest signal. Zero disables this timed search feature.
         */
        uint16_t searchInitiatorTimeout;
        /**
        * Synchronization confirmation timeout.
        */
        /**
         * Attribute 3: Sets how many seconds a newly detected physical frame may remain unconfirmed by a
         * valid MAC frame before synchronisation is lost.
         */
        uint16_t synchronizationConfirmationTimeout;
        /**
        * Time out not addressed.
        */
        /**
         * Attribute 4: Sets how many minutes the device may remain without an individually addressed
         * message before returning to its unconfigured state.
         */
        uint16_t timeOutNotAddressed;
        /**
        * Time out frame not OK.
        */
        /**
         * Attribute 5: Sets how many seconds the device may remain without a correctly formed MAC frame
         * before losing frame synchronisation.
         */
        uint16_t timeOutFrameNotOK;
    } gxSFSKMacSynchronizationTimeouts;
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */

#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.CGXDLMSSFSKPhyMacSetUp */
    /**
     * @brief S-FSK physical and MAC setup.
     *
     * Configures the radio frequency signalling used over the power line and the device's link layer
     * addressing and repeater behaviour.
     *
     * Source: Gurux.Documenter/pages/S-FSK.physical.and.MAC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. InitiatorElectricalPhase: Identifies the mains electrical phase used by the initiator.
     *
     * 3. DeltaElectricalPhase: Shows the electrical phase difference between this device and its
     * initiator.
     *
     * 4. MaxReceivingGain: Limits the amplification used when receiving power line signals.
     *
     * 5. MaxTransmittingGain: Limits the signal gain used when transmitting onto the power line.
     *
     * 6. SearchInitiatorThreshold: Sets the received signal level that allows a sufficiently strong
     * initiator to be selected promptly.
     *
     * 7. Frequency: Sets the two signalling frequencies used for mark and space symbols.
     *
     * 8. MacAddress: Contains the individual MAC address used to select this device.
     *
     * 9. MacGroupAddresses: Lists group MAC addresses for which this device accepts traffic.
     *
     * 10. Repeater: Controls whether the device may act as a repeater, including automatic repeater
     * selection where supported.
     *
     * 11. RepeaterStatus: Reports whether the device is currently acting as a repeater.
     *
     * 12. MinDeltaCredit: Records the smallest difference between initial and remaining forwarding
     * credit seen in valid addressed frames. It helps indicate the repetition distance from the
     * sender.
     *
     * 13. InitiatorMacAddress: Contains the MAC address of the initiator used for synchronisation.
     *
     * 14. SynchronizationLocked: Reports whether the device is locked to its initiator for
     * synchronisation.
     *
     * 15. TransmissionSpeed: Selects the bit rate used for S-FSK transmissions.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Initiator electrical phase.
        */
        /**
         * Attribute 2: Identifies the mains electrical phase used by the initiator.
         */
        DLMS_INITIATOR_ELECTRICAL_PHASE initiatorElectricalPhase;

        /**
        * Delta electrical phase.
        */
        /**
         * Attribute 3: Shows the electrical phase difference between this device and its initiator.
         */
        DLMS_DELTA_ELECTRICAL_PHASE deltaElectricalPhase;

        /**
        * Corresponds to the maximum allowed gain bound to be used by the server
        * system in the receiving mode. The default unit is dB.
        */
        /**
         * Attribute 4: Limits the amplification used when receiving power line signals.
         */
        unsigned char maxReceivingGain;
        /**
        * Corresponds to the maximum attenuation bound to be used by the server
        * system in the transmitting mode.The default unit is dB.
        */
        /**
         * Attribute 5: Limits the signal gain used when transmitting onto the power line.
         */
        unsigned char maxTransmittingGain;
        /**
        * Intelligent search initiator process. If the value of the initiator
        * signal is above the value of this attribute, a fast synchronization
        * process is possible.
        */
        /**
         * Attribute 6: Sets the received signal level that allows a sufficiently strong initiator to be
         * selected promptly.
         */
        unsigned char searchInitiatorThreshold;
        /**
        * Mark frequency required for S-FSK modulation.
        */
        uint32_t markFrequency;
        /**
        * Space frequency required for S-FSK modulation.
        */
        uint32_t spaceFrequency;
        /**
        * Mac Address.
        */
        /**
         * Attribute 8: Contains the individual MAC address used to select this device.
         */
        uint16_t macAddress;

        /**
        * MAC group addresses.
        */
        /**
         * Attribute 9: Lists group MAC addresses for which this device accepts traffic.
         */
        gxArray macGroupAddresses; /*List<uint16_t> */
        /**
        * Specifies are all frames repeated.
        */
        /**
         * Attribute 10: Controls whether the device may act as a repeater, including automatic repeater
         * selection where supported.
         */
        DLMS_REPEATER repeater;
        /**
        * Repeater status.
        */
        /**
         * Attribute 11: Reports whether the device is currently acting as a repeater.
         */
        unsigned char repeaterStatus;
        /**
        * Min delta credit.
        */
        /**
         * Attribute 12: Records the smallest difference between initial and remaining forwarding credit
         * seen in valid addressed frames. It helps indicate the repetition distance from the sender.
         */
        unsigned char minDeltaCredit;

        /**
        * Initiator MAC address.
        */
        /**
         * Attribute 13: Contains the MAC address of the initiator used for synchronisation.
         */
        uint16_t initiatorMacAddress;

        /**
        * Synchronization locked/unlocked state.
        */
        /**
         * Attribute 14: Reports whether the device is locked to its initiator for synchronisation.
         */
        unsigned char synchronizationLocked;
        /**
        * Transmission speed supported by the physical device.
        */
        /**
         * Attribute 15: Selects the bit rate used for S-FSK transmissions.
         */
        DLMS_BAUD_RATE transmissionSpeed;
    } gxSFSKPhyMacSetUp;
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */

#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    /**
     * IEC 61334-4-32 LLC Setup, COSEM class 55, version 0 or 1.
     * Initialize with cosem_init2/INIT_OBJECT; maxFrameLength defaults to 134.
     * Attribute 1 is the logical name; attribute 2 is the maximum LLC frame
     * length in octets, encoded as unsigned 16-bit. Version 1 also owns the
     * reply status list when DLMS_IEC_61334_REPLY_STATUS_LIST is enabled. No methods.
     * Access is nonblocking and requires caller synchronization. obj_clear
     * releases common object/access state; no transport is opened or closed.
     */
    typedef struct
    {
        /** Common class, logical name, version and access metadata. */
        gxObject base;
        /** Attribute 2: maximum frame length in octets; default 134. */
        uint16_t maxFrameLength;
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST)
        /** Attribute 3: pairs of LSAP selector and waiting LSDU length. */
        dlmsVARIANT replyStatusList;
#endif
    } gxIec61334432LlcSetup;
#endif /*DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP */

#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        /*Reporting system list */
        unsigned char name[MAX_REPORTING_SYSTEM_ITEM_LENGTH];
        uint16_t size;
    } gxReportingSystemItem;
#endif /*DLMS_IGNORE_MALLOC */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKReportingSystemList */
    /**
     * @brief S-FSK reporting system list.
     *
     * Lists S-FSK systems that have reported their presence and are still waiting to be registered.
     *
     * Source: Gurux.Documenter/pages/S-FSK.reporting.system.list.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. ReportingSystemList: Contains the system titles of devices that have sent discovery reports
     * but have not yet been registered. New reports appear first, and registration removes the
     * corresponding device from the list.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Contains the system titles of the server systems which have made a
        * DiscoverReport request and which have not already been registered.
        */
        /**
         * Attribute 2: Contains the system titles of devices that have sent discovery reports but have not
         * yet been registered. New reports appear first, and registration removes the corresponding device
         * from the list.
         */
        gxArray reportingSystemList;
    } gxSFSKReportingSystemList;
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */

#ifndef DLMS_IGNORE_LTE_MONITORING

    /*/ <summary> */
    /*/ Lte coverage enhancement. */
    /*/ </summary> */
    typedef enum
    {
        /* CE Mode A in LTE Cat M1 and CE Level 0 in NB-Iot. */
        DLMS_LTE_COVERAGE_ENHANCEMENT_LEVEL0 = 0,
        /* CE Mode B in LTE Cat M1 and CE Level 1 in NB-Iot. */
        DLMS_LTE_COVERAGE_ENHANCEMENT_LEVEL1,
        /* CE Level 2 in NB-Iot. */
        DLMS_LTE_COVERAGE_ENHANCEMENT_LEVEL2
    } DLMS_LTE_COVERAGE_ENHANCEMENT;

    /* Network parameters for the LTE network */
    typedef struct
    {
        /* T3402 timer in seconds. */
        uint16_t t3402;

        /* T3412 timer in seconds. */
        uint16_t t3412;

        /* T3412ext2 timer in seconds. */
        uint32_t t3412ext2;

        /* Power saving mode active timer timer in 0,01 seconds. */
        uint16_t t3324;

        /* Extended idle mode DRX cycle timer in 0,01 seconds. */
        uint32_t teDRX;

        /* DRX paging time window timer in seconds. */
        uint16_t tPTW;

        /* The minimum required Rx level in the cell in dBm. */
        signed char qRxlevMin;

        /* The minimum required Rx level in enhanced coverage CE Mode A. */
        signed char qRxlevMinCE;

        /* The minimum required Rx level in enhanced coverage CE Mode B. */
        signed char qRxLevMinCE1;
    } gxLteNetworkParameters;

    /* Quality of service of the LTE network. */
    typedef struct
    {
        /* Signal quality. */
        signed char signalQuality;

        /* Signal level. */
        signed char signalLevel;

        /* Signal to noise ratio. */
        signed char signalToNoiseRatio;

        /* Coverage enhancement. */
        DLMS_LTE_COVERAGE_ENHANCEMENT coverageEnhancement;
    } gxLteQualityOfService;

    /* Online help: */
    /* https://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSLteMonitoring */
    /**
     * @brief LTE monitoring.
     *
     * This object reports LTE network timers and radio service quality.
     *
     * This object reports LTE network parameters and radio service quality, including LTE Cat M1 and
     * narrowband IoT operation.
     *
     * Source: Gurux.Documenter/pages/LTE.monitoring.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Quality of service (version 0): Reports network timers T3402 and T3412, received signal
     * quality RSRQ, received signal strength RSRP and the minimum required reception level qRxlevMin.
     *
     * 2. Network parameters (version 1): Reports network timers and parameters for power saving,
     * extended paging and coverage, including T3402, T3412 extended, T3324, extended DRX, paging time
     * window and qRxlevMin.
     *
     * 3. Quality of service (version 1): Reports radio quality RSRQ, received signal level RSRP,
     * signal-to-noise information and the coverage enhancement mode.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-2; version 1: attributes 1-3). Use the version-specific descriptions above where
     * provided.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /* Network parameters for the LTE network. */
        /**
         * Attribute 2: Reports network timers and parameters for power saving, extended paging and
         * coverage, including T3402, T3412 extended, T3324, extended DRX, paging time window and
         * qRxlevMin.
         */
        gxLteNetworkParameters networkParameters;

        /* Quality of service of the LTE network. */
        /**
         * Attribute 2 (Quality of service (version 0)): Reports network timers T3402 and T3412, received
         * signal quality RSRQ, received signal strength RSRP and the minimum required reception level
         * qRxlevMin. Attribute 3 (Quality of service (version 1)): Reports radio quality RSRQ, received
         * signal level RSRP, signal-to-noise information and the coverage enhancement mode.
         */
        gxLteQualityOfService qualityOfService;
    } gxLteMonitoring;
#endif /*DLMS_IGNORE_LTE_MONITORING */

#ifndef DLMS_IGNORE_NTP_SETUP

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        /* Authentication id. */
        uint32_t id;
        /* The size of the authentication key. */
        uint16_t size;
        /* Authentication key. */
        unsigned char key[MAX_AUTHENTICATION_KEY_LENGTH];
    } gxNtpKey;
#endif /*DLMS_IGNORE_SERVER */

    /* Online help: */
    /* https://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSNtpSetup */
    /**
     * @brief Network time setup.
     *
     * This object configures time synchronization with an NTP server. It defines the server endpoint
     * and any authentication needed to trust its time responses.
     *
     * Source: Gurux.Documenter/pages/NTP.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Activated: Enables or disables NTP time synchronization.
     *
     * 3. Server address: Identifies the time server by a resolvable host name or a textual IPv4 or
     * IPv6 address.
     *
     * 4. Port: Sets the server's UDP port. The usual NTP port is 123.
     *
     * 5. Authentication: Selects no authentication, shared secret authentication or the supported
     * autokey mechanism.
     *
     * 6. Keys: Lists shared authentication keys and their identifiers for shared secret operation.
     *
     * 7. Client key: Holds the server public key used by the supported IFF autokey authentication
     * scheme.
     *
     * @par COSEM actions
     * 1. Synchronize: Requests time synchronization; the server application supplies the
     * synchronization operation.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Add authentication key: Adds a key to the NTP key list.
     *
     * Parameter: structure { id: unsigned 32-bit key identifier, key: octet-string key material }.
     *
     * 3. Delete authentication key: Deletes an NTP key by identifier.
     *
     * Parameter: id: unsigned 32-bit key identifier.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /*Is NTP time synchronisation active.*/
        /**
         * Attribute 2: Enables or disables NTP time synchronization.
         */
        unsigned char activated;

        /*NTP server address.*/
        /**
         * Attribute 3: Identifies the time server by a resolvable host name or a textual IPv4 or IPv6
         * address.
         */
        gxByteBuffer serverAddress;

        /*UDP port related to this protocol.*/
        /**
         * Attribute 4: Sets the server's UDP port. The usual NTP port is 123.
         */
        uint16_t port;

        /*The authentication mode.*/
        /**
         * Attribute 5: Selects no authentication, shared secret authentication or the supported autokey
         * mechanism.
         */
        DLMS_NTP_AUTHENTICATION_METHOD authentication;

        /*Symmetric keys for authentication.*/
        /**
         * Attribute 6: Lists shared authentication keys and their identifiers for shared secret operation.
         */
        gxArray keys;

        /*Client key(NTP server public key).*/
        /**
         * Attribute 7: Holds the server public key used by the supported IFF autokey authentication
         * scheme.
         */
        gxByteBuffer clientKey;
    } gxNtpSetup;
#endif /*DLMS_IGNORE_NTP_SETUP */

#ifdef DLMS_ITALIAN_STANDARD

    /** Recurring holiday masks for the Italian tariff plan (UNI/TS 11291-11-2:2017, Table I.4). */
    typedef enum
    {
        /** No holidays enabled. */
        DLMS_WEEKLY_ACTIVATION_NONE = 0,
        /** January 1. */
        DLMS_WEEKLY_ACTIVATION_JANUARY_1 = 1 << 0,
        /** January 6. */
        DLMS_WEEKLY_ACTIVATION_JANUARY_6 = 1 << 1,
        /** Easter Monday. */
        DLMS_WEEKLY_ACTIVATION_EASTER_MONDAY = 1 << 2,
        /** April 25. */
        DLMS_WEEKLY_ACTIVATION_APRIL_25 = 1 << 3,
        /** May 1. */
        DLMS_WEEKLY_ACTIVATION_MAY_1 = 1 << 4,
        /** June 2. */
        DLMS_WEEKLY_ACTIVATION_JUNE_2 = 1 << 5,
        /** August 15. */
        DLMS_WEEKLY_ACTIVATION_AUGUST_15 = 1 << 6,
        /** November 1. */
        DLMS_WEEKLY_ACTIVATION_NOVEMBER_1 = 1 << 7,
        /** December 8. */
        DLMS_WEEKLY_ACTIVATION_DECEMBER_8 = 1 << 8,
        /** December 25. */
        DLMS_WEEKLY_ACTIVATION_DECEMBER_25 = 1 << 9,
        /** December 26. */
        DLMS_WEEKLY_ACTIVATION_DECEMBER_26 = 1 << 10
    } DLMS_WEEKLY_ACTIVATION;

    /*
    The default tariff.
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef enum
    {
        /* Not active. */
        DLMS_DEFAULT_TARIFF_BAND_NONE = 0,
        /* Tariff band 1. */
        DLMS_DEFAULT_TARIFF_BAND_TARIFF_BAND_1,
        /* Tariff band 2. */
        DLMS_DEFAULT_TARIFF_BAND_TARIFF_BAND_2,
        /* Tariff band 3. */
        DLMS_DEFAULT_TARIFF_BAND_TARIFF_BAND_3
    } DLMS_DEFAULT_TARIFF_BAND;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef struct
    {
        /* Start hour of the interval. */
        unsigned char startHour;
        /* Tariff used in the current interval */
        DLMS_DEFAULT_TARIFF_BAND intervalTariff;
        /* Is interval used. */
        unsigned char useInterval;
    } gxInterval;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef struct
    {
        /* Day of month when the season will become active. */
        unsigned char dayOfMonth;
        /* Month of the year when the season will become active. */
        unsigned char month;
        /* Working day intervals. */
        gxInterval workingDayIntervals[5];
        /* Saturday intervals. */
        gxInterval saturdayIntervals[5];
        /* Saturday intervals. */
        gxInterval holidayIntervals[5];
    } gxBandDescriptor;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    typedef struct
    {
        /* Is tariff plan enabled. */
        unsigned char defaultTariffBand;
        /* Winter season. */
        gxBandDescriptor winterSeason;
        /* Summer season. */
        gxBandDescriptor summerSeason;
        /** 16-bit recurring holiday string, B0 first. Empty selects no holidays. */
        bitArray weeklyActivation;
        /* Seasons. */
#ifdef DLMS_IGNORE_MALLOC
        gxArray specialDays; /*UInt16[] */
#else
        variantArray specialDays; /*UInt16[] */
#endif /*DLMS_IGNORE_MALLOC */
    } gxPlan;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTariffPlan
    */
    /**
     * @brief Tariff plan.
     *
     * A tariff plan holds a tariff-switching program with its activation settings. The plan describes
     * the periods and day rules used by the supported device tariff scheme.
     *
     * Source: Gurux.Documenter/pages/Tariff.plan.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Calendar name: Names the tariff calendar or program.
     *
     * 3. Enabled: Shows whether the tariff plan is enabled.
     *
     * 4. Plan: Contains the default tariff band, winter and summer season settings, weekly activation
     * rules and special days. Each season provides separate intervals for working days, Saturdays and
     * holidays.
     *
     * 5. Activation time: Sets the date and time at which the tariff plan is activated.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;

        /* Calendar Name. */
        /**
         * Attribute 2: Names the tariff calendar or program.
         */
        gxByteBuffer calendarName;
        /*Is tariff plan enabled. */
        /**
         * Attribute 3: Shows whether the tariff plan is enabled.
         */
        unsigned char enabled;
        /* Tariff plan. */
        /**
         * Attribute 4: Contains the default tariff band, winter and summer season settings, weekly
         * activation rules and special days. Each season provides separate intervals for working days,
         * Saturdays and holidays.
         */
        gxPlan plan;
        /* Activation date and time. */
        /**
         * Attribute 5: Sets the date and time at which the tariff plan is activated.
         */
        gxtime activationTime;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char activationOctets;
#endif
    } gxTariffPlan;

#endif /*DLMS_ITALIAN_STANDARD */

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

    /*Clear byte buffer list. */
    int obj_clearByteBufferList(
        gxArray *list);

#ifndef DLMS_IGNORE_COAP_SETUP
    typedef enum
    {
        DLMS_COAP_TRANSPORT_MODE_RELIABLE = 1,
        DLMS_COAP_TRANSPORT_MODE_UNRELIABLE = 2,
        DLMS_COAP_TRANSPORT_MODE_RELIABLE_UNRELIABLE = 3
    } DLMS_COAP_TRANSPORT_MODE;

    /** COSEM CoAPSetup (class 152), version 0. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: udpReference. */
        unsigned char udpReference[6];
        /** Attribute 3: ackTimeout. */
        uint16_t ackTimeout;
        /** Attribute 4: ackRandomFactor. */
        uint16_t ackRandomFactor;
        /** Attribute 5: maxRetransmit. */
        uint16_t maxRetransmit;
        /** Attribute 6: nStart. */
        uint16_t nStart;
        /** Attribute 7: delayAckTimeout. */
        uint16_t delayAckTimeout;
        /** Attribute 8: exponentialBackOff. */
        uint16_t exponentialBackOff;
        /** Attribute 9: probingRate. */
        uint16_t probingRate;
        /** Attribute 10: coAPUriPath. */
        gxByteBuffer coAPUriPath;
        /** Attribute 11: transportMode. */
        unsigned char transportMode;
        /** Attribute 12: wrapperVersion. */
        dlmsVARIANT wrapperVersion;
        /** Attribute 13: tokenLength. */
        unsigned char tokenLength;
    } gxCoAPSetup;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    /** COSEM CoAPDiagnostic (class 153), version 0. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: messagesCounter, in protocol field order. */
        struct
        {
            uint32_t tx;
            uint32_t rx;
            uint32_t txResend;
            uint32_t txReset;
            uint32_t rxReset;
            uint32_t txAck;
            uint32_t rxAck;
            uint32_t rxDrop;
            uint32_t txNonPiggybacked;
            uint32_t maxRtxExceeded;
        } messagesCounter;
        /** Attribute 3: requestResponseCounter, in protocol field order. */
        struct
        {
            uint32_t rxRequests;
            uint32_t txRequests;
            uint32_t rxResponse;
            uint32_t txResponse;
            uint32_t txClientError;
            uint32_t rxClientError;
            uint32_t txServerError;
            uint32_t rxServerError;
        } requestResponseCounter;
        /** Attribute 4: btCounter, in protocol field order. */
        struct
        {
            uint32_t blockWiseTransferStarted;
            uint32_t blockWiseTransferCompleted;
            uint32_t blockWiseTransferTimeout;
        } btCounter;
        /** Attribute 5: last counter capture identifier and timestamp. */
        struct
        {
            unsigned char attributeId;
            gxtime timeStamp;
        } captureTime;
    } gxCoAPDiagnostic;
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    typedef enum
    {
        DLMS_MEASUREMENT_TRIGGER_ORIGIN_REMOTE = 0,
        DLMS_MEASUREMENT_TRIGGER_ORIGIN_LOCAL_SCRIPT = 1
    } DLMS_MEASUREMENT_TRIGGER_ORIGIN;

    typedef struct
    {
        unsigned char origin;
        uint16_t cause;
    } gxMeasurementTriggerSource;
    /** COSEM class 66. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2: untagged, big-endian numeric samples. */
        gxByteBuffer waveformData;
        /* Attribute 3. */
        uint64_t triggerTime;
        /* Attribute 4. */
        gxMeasurementTriggerSource triggerSource;
        /* Attribute 5. */
        unsigned char status;
        /* Attribute 6. */
        uint32_t samplingRate;
        /* Attribute 7. */
        uint32_t numberOfSamplesBeforeTrigger;
        /* Attribute 8. */
        uint32_t numberOfSamplesAfterTrigger;
        /* Attribute 9. */
        signed char scaler;
        unsigned char unit;
        /* Compact-array sample type; defaults to signed 16-bit integers. */
        DLMS_DATA_TYPE waveformDataType;
    } gxMeasurementDataMonitoring;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    typedef enum
    {
        DLMS_SENSOR_OUTPUT_TYPE_NOT_SPECIFIED = 0,
        DLMS_SENSOR_OUTPUT_TYPE_CURRENT_4_TO_20_MA = 1,
        DLMS_SENSOR_OUTPUT_TYPE_CURRENT_0_TO_20_MA = 2,
        DLMS_SENSOR_OUTPUT_TYPE_VOLTAGE_0_TO_5_V = 3,
        DLMS_SENSOR_OUTPUT_TYPE_VOLTAGE_0_TO_10_V = 4,
        DLMS_SENSOR_OUTPUT_TYPE_PT100 = 5,
        DLMS_SENSOR_OUTPUT_TYPE_PT500 = 6,
        DLMS_SENSOR_OUTPUT_TYPE_PT1000 = 7,
        DLMS_SENSOR_OUTPUT_TYPE_HART = 8,
        DLMS_SENSOR_OUTPUT_TYPE_MANUFACTURER_SPECIFIC = 128
    } DLMS_SENSOR_OUTPUT_TYPE;

    typedef enum
    {
        DLMS_SENSOR_SEALING_METHOD_NONE = 0,
        DLMS_SENSOR_SEALING_METHOD_MECHANICAL = 1,
        DLMS_SENSOR_SEALING_METHOD_ELECTRONIC = 2,
        DLMS_SENSOR_SEALING_METHOD_SOFTWARE = 3
    } DLMS_SENSOR_SEALING_METHOD;

    typedef struct
    {
        unsigned char logicalName[6];
        uint16_t scriptSelector;
    } gxSensorActionItem;
    typedef struct
    {
        gxSensorActionItem actionUp;
        gxSensorActionItem actionDown;
    } gxSensorActionSet;
    typedef struct
    {
        uint16_t objectType;
        unsigned char logicalName[6];
        signed char attributeIndex;
    } gxSensorProcessedValue;
    /** COSEM class 67. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2. */
        gxByteBuffer serialNumber;
        /* Attribute 3. */
        gxByteBuffer metrologicalIdentification;
        /* Attribute 4. */
        unsigned char outputType;
        /* Attribute 5. */
        gxByteBuffer adjustmentMethod;
        /* Attribute 6. */
        unsigned char sealingMethod;
        /* Attribute 7. */
        dlmsVARIANT rawValue;
        /* Attribute 8. */
        signed char scaler;
        unsigned char unit;
        /* Attribute 9. */
        dlmsVARIANT status;
        /* Attribute 10. */
        gxtime captureTime;
        /* Attribute 11. */
        dlmsVARIANT rawValueThresholds;
        /* Attribute 12. */
        gxArray rawValueActions;
        /* Attribute 13. */
        gxSensorProcessedValue processedValue;
        /* Attribute 14. */
        dlmsVARIANT processedValueThresholds;
        /* Attribute 15. */
        gxArray processedValueActions;
        dlmsVARIANT defaultRawValue;
    } gxSensorManager;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    typedef struct
    {
        uint32_t issuerId;
        uint64_t decoderReferenceNumber;
        unsigned char panCheckDigit;
    } gxMeterPrimaryAccountNumber;
    /** COSEM class 116. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2. */
        gxMeterPrimaryAccountNumber meterPan;
        /* Attribute 3. */
        gxByteBuffer commodity;
        /* Attribute 4. */
        gxByteBuffer tokenCarrierTypes;
        /* Attribute 5. */
        unsigned char encryptionAlgorithm;
        /* Attribute 6. */
        uint32_t supplyGroupCode;
        /* Attribute 7. */
        unsigned char tariffIndex;
        /* Attribute 8. */
        unsigned char keyRevisionNumber;
        /* Attribute 9. */
        unsigned char keyType;
        /* Attribute 10. */
        unsigned char keyExpiryNumber;
        /* Attribute 11. */
        unsigned char kctSupported;
        /* Attribute 12. */
        gxByteBuffer stsCertificate;
    } gxIEC6205541Attributes;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    typedef struct
    {
        unsigned char certificateEntity;
        gxByteBuffer serialNumber;
        gxByteBuffer issuer;
        gxByteBuffer subject;
    } gxAttestationCertificate;
    /** COSEM class 170. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2. */
        gxByteBuffer attestationToken;
        /* Attribute 3. */
        gxArray certificates;
        /* Attribute 4. */
        gxByteBuffer qualificationDeclaration;
    } gxAttestation;
#endif /*DLMS_IGNORE_ATTESTATION */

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
#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    typedef struct
    {
        gxObject base;
        unsigned char nodeId;
        unsigned char subnetId;
        gxByteBuffer domainId;
        gxByteBuffer programId;
        gxByteBuffer uniqueNodeId;
        unsigned char domainIdStorage[3];
        unsigned char programIdStorage[8];
        unsigned char uniqueNodeIdStorage[6];
    } gxIsoIec14908Identification;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    typedef struct
    {
        gxObject base;
        uint16_t inactivityTimeout;
    } gxIsoIec14908ProtocolSetup;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    typedef struct
    {
        gxObject base;
        uint16_t transmissionErrors;
        uint16_t transmitTxFailure;
        uint16_t transmitTxRetries;
        uint16_t receiveTxFull;
        uint16_t lostMessages;
        uint16_t missedMessages;
        uint16_t layer2Received;
        uint16_t layer3Received;
        uint32_t messagesReceived;
        uint32_t messagesValidated;
        uint32_t resetDefaults[10];
    } gxIsoIec14908Status;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        unsigned char plcSignalQualityStatus;
        unsigned char comModuleState;
        unsigned char receivedMessageStatus;
        uint16_t noReceiveBuffer;
        uint16_t transmitNoData;
        uint16_t backlogOverflows;
        uint16_t lateAck;
        uint16_t frequencyInvalid;
        uint32_t resetDefaults[5];
    } gxIsoIec14908Diagnostic;
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    typedef struct
    {
        gxObject base;
        uint64_t groupId;
        uint64_t secondaryGroupId;
        uint64_t stationId;
        uint64_t parentStationId;
        unsigned char repeaterStatus;
        unsigned char encryptionMode;
        gxByteBuffer initialEncryptionKey;
        unsigned char rtsCts;
        unsigned char initialEncryptionKeyStorage[16];
    } gxHsplcMacSetup;
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    typedef struct
    {
        gxObject base;
        uint64_t cpasAddress;
        uint16_t cpasEtherType;
        uint64_t masterStationCpasAddress;
    } gxHsplcCpasSetup;
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    typedef struct
    {
        gxObject base;
        unsigned char ipHeaderCompType;
        uint16_t ipAliveTime;
    } gxHsplcIpSsasSetup;
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    typedef struct
    {
        gxObject base;
        uint64_t masterStationId;
    } gxHsplcHdlcSsasSetup;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    typedef struct
    {
        gxObject base;
        uint32_t macRetryCountRf;
        uint32_t macMultipleRetryCountRf;
        uint32_t macTxFailCountRf;
        uint32_t macTxSuccessCountRf;
        uint32_t macFcsErrorCountRf;
        uint32_t macSecurityFailureCountRf;
        uint32_t macDuplicateFrameCountRf;
        uint32_t macRxSuccessCountRf;
    } gxG3PlcHybridRfMacLayerCounters;
#endif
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

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        gxByteBuffer systemDescription;
        signed char interfaceNumber;
        gxArray interfaceTable;
        gxArray neighbourTableInformation;
        gxArray transmissionInformation;
    } gxWiSunDiagnostic;
    void gxnet_initWiSunDiagnostic(gxWiSunDiagnostic *object);
    void gxnet_clearWiSunDiagnostic(gxWiSunDiagnostic *object);
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        unsigned char rplInstanceId;
        unsigned char dodagVersionNumber;
        int16_t dodagRank;
        unsigned char grounded;
        unsigned char modeOfOperation;
        unsigned char dodagPreference;
        unsigned char dodagDestinationAdvertisementTriggerSequenceNumber;
        gxByteBuffer dodagId;
    } gxRplDiagnostic;
    void gxnet_initRplDiagnostic(gxRplDiagnostic *object);
    void gxnet_clearRplDiagnostic(gxRplDiagnostic *object);
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        unsigned char proactiveForwarding;
        unsigned char z;
        unsigned char timeUnit;
        uint16_t seedEntryLifetime;
        unsigned char dataMessageK;
        uint16_t dataMessageMinimumInterval;
        unsigned char dataMessageMaximumInterval;
        uint16_t dataMessageTimerExpirations;
        unsigned char controlMessageK;
        uint16_t controlMessageMinimumInterval;
        unsigned char controlMessageMaximumInterval;
        uint16_t controlMessageTimerExpirations;
    } gxMplDiagnostic;
    void gxnet_initMplDiagnostic(gxMplDiagnostic *object);
    void gxnet_clearMplDiagnostic(gxMplDiagnostic *object);
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    typedef struct
    {
        gxObject base;
        uint16_t maximumIncomingTransferSize;
        uint16_t maximumOutgoingTransferSize;
        gxByteBuffer protocolAddress;
        uint16_t closeTunnelTimeout;
#ifdef DLMS_IGNORE_MALLOC
        unsigned char protocolAddressStorage[6];
#endif
    } gxZigBeeTunnelSetup;
    int gxnet_initZigBeeTunnelSetup(gxZigBeeTunnelSetup *object);
    void gxnet_clearZigBeeTunnelSetup(gxZigBeeTunnelSetup *object);
#endif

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

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    typedef struct
    {
        gxObject base;
        unsigned char lpwanReference[6];
        gxArray compressionDecompressionRules;
        gxSchcFragmentationParameters fragmentationReassemblyParameters;
    } gxSchcLpwanSetup;
    void gxnet_initSchcLpwanSetup(gxSchcLpwanSetup *object);
    void gxnet_clearSchcLpwanSetup(gxSchcLpwanSetup *object);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        uint32_t packetsTxCounter;
        uint32_t packetsRxCounter;
        uint32_t fragmentsTxCounter;
        uint32_t fragmentsRxCounter;
        uint32_t ackTxCounter;
        uint32_t ackRxCounter;
    } gxSchcLpwanDiagnostic;
    void gxnet_initSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object);
    void gxnet_clearSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object);
#endif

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

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        unsigned char internalErrorCode;
        uint32_t outFramesUnconfirmedCounter;
        uint32_t outFramesConfirmedCounter;
        uint32_t inFramesUnconfirmedCounter;
        uint32_t inFramesConfirmedCounter;
        uint32_t inMacCommandCounter;
        uint32_t inMacAnswerErrorCounter;
        uint32_t inMacIgnoredCounter;
        signed char packetErrorRate;
        signed char meanRssiRx1;
        signed char meanSnrRx1;
        signed char meanRssiRx2;
        signed char meanSnrRx2;
    } gxLoRaWanDiagnostic;
    void gxnet_initLoRaWanDiagnostic(gxLoRaWanDiagnostic *object);
    void gxnet_clearLoRaWanDiagnostic(gxLoRaWanDiagnostic *object);
#endif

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

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    typedef enum
    {
        DLMS_PROTECTION_MODE_LOCKED = 0,
        DLMS_PROTECTION_MODE_LOCKED_ON_FAILED_ATTEMPTS = 1,
        DLMS_PROTECTION_MODE_UNLOCKED = 2
    } DLMS_PROTECTION_MODE;

    typedef enum
    {
        DLMS_PROTECTION_STATUS_UNLOCKED = 0,
        DLMS_PROTECTION_STATUS_TEMPORARILY_LOCKED = 1,
        DLMS_PROTECTION_STATUS_LOCKED = 2
    } DLMS_PROTECTION_STATUS;

    /** Communication-port protection, class 124. Action 1 resets failed attempts. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: protectionMode. */
        unsigned char protectionMode;
        /** Attribute 3: allowedFailedAttempts. */
        uint16_t allowedFailedAttempts;
        /** Attribute 4: initialLockoutTime. */
        uint32_t initialLockoutTime;
        /** Attribute 5: steepnessFactor. */
        unsigned char steepnessFactor;
        /** Attribute 6: maxLockoutTime. */
        uint32_t maxLockoutTime;
        /** Attribute 7: port. */
        gxByteBuffer port;
        /** Attribute 8: protectionStatus. */
        unsigned char protectionStatus;
        /** Attribute 9: failedAttempts. */
        uint32_t failedAttempts;
        /** Attribute 10: cumulativeFailedAttempts. */
        uint32_t cumulativeFailedAttempts;
        /* Backing storage for the optional zero- or six-octet port reference. */
        unsigned char portStorage[6];
    } gxCommunicationPortProtection;

#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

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
