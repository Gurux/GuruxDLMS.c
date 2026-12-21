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

/** @file gxpushsetup.h
 * @brief COSEM gxPushSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPUSHSETUP_H
#define GURUX_COSEM_GXPUSHSETUP_H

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
     * Capture descriptors have 4, 5 and 6 fields in versions 0, 1 and 2-3.
     * Version 1 adds restrictions, version 2 adds columns and version 3 requires 32-bit entry indices.
     * DLMS_PUSH_SETUP_VERSION selects the maximum supported version.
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
#if DLMS_PUSH_SETUP_VERSION >= 1
        /** Sparse encoded capture restrictions and columns. Attach writable storage
         * before SET on static targets. Each non-default descriptor needs four
         * bytes plus its AXDR restriction and optional columns. Owned by this object. */
        gxByteBuffer captureOptions;
#endif
    } gxPushSetup;
#endif /*DLMS_IGNORE_PUSH_SETUP */

#endif /* GURUX_COSEM_GXPUSHSETUP_H */
