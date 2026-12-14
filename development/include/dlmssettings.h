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

#ifndef DLMS_SETTINGS_H
#define DLMS_SETTINGS_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "enums.h"
#include "variant.h"
#include "objectarray.h"
#include "message.h"
#include "gxvalueeventargs.h"
#include "replydata.h"
#include "ciphering.h"

#ifndef DLMS_IGNORE_PLC

    typedef struct
    {
        unsigned char responseProbability;
        uint16_t allowedTimeSlots;
        unsigned char discoverReportInitialCredit;
        unsigned char icEqualCredit;
    } gxPlcRegister;

    /* PLC communication settings. */
    typedef struct
    {
        gxByteBuffer systemTitle;

        /**
         * Initial credit (IC) tells how many times the frame must be repeated.
         * Maximum value is 7.
         */
        unsigned char initialCredit;
        /**
         * The current credit (CC) initial value equal to IC and automatically
         * decremented by the MAC layer after each repetition. Maximum value is 7.
         */
        unsigned char currentCredit;

        /**
         * Delta credit (DC) is used by the system management application entity
         * (SMAE) of the Client for credit management, while it has no meaning for a
         * Server or a REPEATER. It represents the difference(IC-CC) of the last
         * communication originated by the system identified by the DA address to
         * the system identified by the SA address. Maximum value is 3.
         */
        unsigned char deltaCredit;
        /**
         * Source MAC address.
         */
        uint16_t macSourceAddress;
        /**
         * Destination MAC address.
         */
        uint16_t macDestinationAddress;
        /**
         * Response probability.
         */
        unsigned char responseProbability;
        /**
         * Allowed time slots.
         */
        uint16_t allowedTimeSlots;
        /**
         * Server saves client system title.
         */
        gxByteBuffer clientSystemTitle;
    } gxPlcSettings;
#endif /*DLMS_IGNORE_PLC */

    /**
     * Per-session protocol, object-view and cryptographic state, initialized by cl_init.
     * Objects and buffers follow their individual ownership rules; do not make a shallow copy to
     * create another owner. Security Setup and receive-counter bindings are borrowed, while the
     * selected peer title is copied into session storage. Mutating a different Security Setup does
     * not implicitly replace this session's active cipher material. Serialize all access to a shared
     * session; callbacks and interrupt handlers must not concurrently mutate it.
     */
    typedef struct
    {
        /* Is custom challenges used. If custom challenge is used new challenge is */
        /* not generated if it is Set. This is for debugging purposes. */
        unsigned char customChallenges;
#ifdef DLMS_WELMEC
        /* Per-server autonomous execution domain. Zero outside scoped work. */
        unsigned char welmecExecutionScope;
#endif

        /* Client to server challenge. */
        gxByteBuffer ctoSChallenge;

        /* Server to Client challenge. */
        gxByteBuffer stoCChallenge;

        unsigned char sourceSystemTitle[8];

        /* Invoke ID. */
        unsigned char invokeID;

        /*Long Invoke ID. */
        int longInvokeID;

        /* Priority. */
        DLMS_PRIORITY priority;

        /* Service class. */
        DLMS_SERVICE_CLASS serviceClass;

        /* Client address. */
        uint16_t clientAddress;
        /*Server address. */
        uint32_t serverAddress;
        unsigned char useLogicalNameReferencing;
        DLMS_INTERFACE_TYPE interfaceType;
        DLMS_AUTHENTICATION authentication;
        gxByteBuffer password;
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer kek;
#else
#ifdef DLMS_SECURITY_SUITE_2
    unsigned char kek[32];
#else
    unsigned char kek[16];
#endif
#endif /*DLMS_IGNORE_MALLOC */
        /**
        * DLMS version number.
        */
        unsigned char dlmsVersionNumber;

        /**
        * Max PDU size used in communicating.
        */
        uint16_t maxPduSize;

        /**
        * The PDU size proposed by the client.
        */
        uint16_t clientPduSize;

        /**
        * Max PDU size that server uses. Client can ask anything, but server will decide.
        */
        uint16_t maxServerPDUSize;

        /**
        * HDLC sender frame sequence number.
        */
        unsigned char senderFrame;

        /**
        * HDLC receiver block sequence number.
        * With server HDLC checks enabled, bit 0 marks a reset link that has
        * not accepted an I-frame. It is never transmitted. Accepted I-frames
        * clear this marker; supervisory frames preserve it.
        */
        unsigned char receiverFrame;
        unsigned char server;
        unsigned char isAuthenticationRequired;

        /* The client side defines which services the client wants to use. */
        /* The server side defines available services. */
        DLMS_CONFORMANCE proposedConformance;

        /* Defines the services agreed upon between the client and the server,  */
        /* based on the client's needs and the server's capabilities. */
        DLMS_CONFORMANCE negotiatedConformance;

        /* On the server side defines what conformances the client proposed. */
        /* This information is needed with secure release. */
        DLMS_CONFORMANCE clientProposedConformance;

        /*Used max info TX. */
        uint16_t maxInfoTX;
        /*Used max info RX. */
        uint16_t maxInfoRX;
        /*Used max window size in TX. */
        unsigned char windowSizeTX;
        /*Used max window size in RX. */
        unsigned char windowSizeRX;

        /* Initialize PDU size that is restored after the connection is closed. */
        uint16_t initializePduSize;
        /*Initialized max info TX. */
        uint16_t initializeMaxInfoTX;
        /*Initialized max info RX. */
        uint16_t initializeMaxInfoRX;
        /*Initialized max window size in TX. */
        unsigned char initializeWindowSizeTX;
        /*Initialized max window size in RX. */
        unsigned char initializeWindowSizeRX;
#ifndef DLMS_IGNORE_PLC
        /*PLC settings. */
        gxPlcSettings plcSettings;
#endif /*DLMS_IGNORE_PLC */

        /*List of internal COSEM objects. */
        /*Objects in this list are not added to assocaition view. */
        /*Objects can be used to save internal data. */
        objectArray internalObjects;

        /*List of COSEM objects. */
        objectArray objects;

        /* Block packet index. */
        uint32_t blockIndex;
        /*Is connected to the meter. */
        DLMS_CONNECTION_STATE connected;

#ifndef DLMS_IGNORE_HIGH_GMAC
        ciphering cipher;
#ifndef DLMS_IGNORE_SECURITY_SETUP
        /* Borrowed active security context. Key changes to another Security
         * Setup must not overwrite this session's cipher material. */
        gxSecuritySetup *securityContext;
#endif
#ifndef DLMS_IGNORE_GENERAL_CIPHERING
        /* Last successfully validated general-ciphering envelope. */
        gxGeneralCiphering receivedGeneralCiphering;
        unsigned char receivedGeneralCipheringActive;
#ifdef DLMS_IGNORE_MALLOC
        /* Descriptor for the existing fixed KEK storage. */
        gxByteBuffer generalCipheringKek;
#endif
#endif
#endif /*DLMS_IGNORE_HIGH_GMAC */

        int16_t userId;

        /**
        *  Protocol version.
        */
        unsigned char protocolVersion;

        unsigned char qualityOfService;
        /*Pre-established Application Associations system title. */

#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer *preEstablishedSystemTitle;
#else
    unsigned char preEstablishedSystemTitle[8];
#endif /*DLMS_IGNORE_MALLOC */

        /*Client serializes data to this PDU when malloc is not used or heap size is limited. */
        gxByteBuffer *serializedPdu;
        /*Auto increase Invoke ID. */
        unsigned char autoIncreaseInvokeID;
        /*Client adds objects that are not found from the association view here so they are released when client is clear. */
        objectArray releasedObjects;

        /*/////////////////////////////////////////////////////////////////////// */
        /* Expected security suite. */
        /* If Expected security suite is set client can't connect with other security suite. */
        unsigned char expectedSecuritySuite;
        /*/////////////////////////////////////////////////////////////////////// */
        /* Expected security policy. */
        /* If Expected security policy is set client can't connect with other security policies. */
        unsigned char expectedSecurityPolicy;
        /*/////////////////////////////////////////////////////////////////////// */
        /* Expected Invocation(Frame) counter value. */
        /* Expected Invocation counter is not check if value is zero. */
#ifdef DLMS_COSEM_INVOCATION_COUNTER_SIZE64
        uint64_t *expectedInvocationCounter;
#else
    uint32_t *expectedInvocationCounter;
#endif /*DLMS_COSEM_INVOCATION_COUNTER_SIZE64 */
        /*/////////////////////////////////////////////////////////////////////// */
        /* Expected client system title. */
        unsigned char *expectedClientSystemTitle;
#if !defined(DLMS_IGNORE_HIGH_GMAC) && !defined(DLMS_IGNORE_SECURITY_SETUP)
        /* Session-owned peer binding, independent of mutable setup objects. */
        unsigned char securityContextClientSystemTitle[8];
#endif
#ifndef DLMS_IGNORE_HIGH_GMAC
        /** Per-request response signing obligation; cleared for each new received APDU. */
        unsigned char signResponse;
        /** Signing requirements for the current client request and block continuations. */
        unsigned char clientSigningAccess;
        /**
         * Ordered response requirements for client requests. GET/SET/ACTION records
         * use three bytes (access flags, response service, eight-bit invoke ID).
         * ACCESS uses six bytes to retain its full 32-bit invoke ID. Static callers
         * attach at least six bytes before issuing protected ACCESS requests, and
         * more for a pipeline. The three-byte inline storage retains its ABI/layout.
         * cl_clear releases owned storage; attached storage remains caller-owned.
         */
        gxByteBuffer signingReplies;
        /** Inline storage for one outstanding GET/SET/ACTION operation. */
        unsigned char signingReplyStorage[3];
        /** Extra ordinary requests beyond attached queue capacity, in transmission order. */
        uint32_t ordinarySigningReplyTail;
        /** Signed transaction identifier echoed in server responses, length zero to eight. */
        unsigned char signingTransactionId[8];
        unsigned char signingTransactionIdSize;
#endif
    } dlmsSettings;

#ifndef DLMS_IGNORE_HIGH_GMAC
    /* Active v1 contexts require at least the request GCM policy bits; v0 and
     * unbound sessions retain exact legacy matching. Signing and response policy are
     * application responsibilities. 0xFF delegates this check to the caller. */
    /**
     * Check incoming GCM protection against the session's required request policy.
     * @param settings Non-NULL initialized session.
     * @param security Incoming authentication/encryption protection mode.
     * @return Nonzero if accepted; zero for an unsatisfied policy.
     * @note Active version-1 contexts require at least the requested GCM bits; older/unbound
     * contexts use exact matching. expectedSecurityPolicy 0xFF delegates enforcement to the caller.
     * This check does not enforce digital signatures or response protection.
     */
    unsigned char settings_isRequestSecuritySatisfied(const dlmsSettings *settings,
                                                      DLMS_SECURITY security);
#endif
#if !defined(DLMS_IGNORE_HIGH_GMAC) && !defined(DLMS_IGNORE_SECURITY_SETUP)
#ifdef DLMS_COSEM_INVOCATION_COUNTER_SIZE64
    typedef uint64_t gxSecurityInvocationCounter;
#else
    typedef uint32_t gxSecurityInvocationCounter;
#endif
    /* Select the server session security context. All material is validated
     * and staged before replacing any live cipher state. setup and minimumRx
     * remain application-owned. Counter durability belongs to the application
     * and must precede protected transmission. All selected contexts must use
     * the same eight-byte server system title. The shared master KEK remains
     * unchanged. Refreshing the same context and suite preserves session keys;
     * switching contexts discards dedicated and general signing/agreement state.
     * An empty client title allows initial association before peer binding;
     * otherwise its length must be eight. The peer title is copied into session
     * storage. The selected setup must outlive the session. Version 1 projects
     * request authentication/encryption bits into the legacy APDU GCM check;
     * the complete mask is retained in cipher.securityPolicy. Signing and
     * response requirements require application policy enforcement. Suite 0
     * cannot select signing requirements. A subsequent active-context policy
     * action refreshes the GCM check unless the application set it to 0xFF. */
    /**
     * Select and stage a server session's borrowed Security Setup context.
     * @param settings Initialized session; serialize changes with all request and cipher operations.
     * @param setup Application-owned Security Setup that must outlive the selected session.
     * Its server title must contain eight bytes; its client title must contain zero or eight bytes.
     * @param transmitCounter Initial outgoing invocation counter; application must persist counter state
     * before protected transmission to prevent counter reuse.
     * @param minimumRx Application-owned minimum-receive-counter storage, retained by the session
     * and valid until its counter binding is cleared or replaced.
     * @return Zero on success, INVALID_PARAMETER for invalid/unsupported material, or an allocation error.
     * Validation and staging failures leave the live cipher state unchanged.
     * @note Cipher keys are copied; setup and minimumRx are not adopted. Re-selecting the same setup
     * and suite preserves session keys. Switching contexts discards dedicated and general signing/
     * agreement state. All selected contexts must use the same eight-byte server system title.
     * The master KEK is unchanged. Signing and response policy enforcement remain application responsibilities.
     */
    int settings_setSecurityContext(dlmsSettings *settings, gxSecuritySetup *setup,
                                    uint32_t transmitCounter, gxSecurityInvocationCounter *minimumRx);
#endif

    /**
     * Server state for a multi-block operation and any serialized GET snapshot.
     * Initialize with trans_init and release with trans_clear. The data buffer owns heap storage
     * unless explicitly attached; static large-value GET snapshots require caller-provided capacity.
     * Targets identify the ongoing operation and are not an independent session.
     */
    typedef struct
    {
        /**
        * Executed command.
        */
        DLMS_COMMAND command;

        /**
         * Targets.
         */
        gxValueEventCollection targets;

        /**
         * Extra serialized data from PDU. Attach application storage for static
         * large-value GET snapshots and no-malloc GET-with-list selective-access
         * parameters; malloc builds grow it automatically. For a static list,
         * capacity must hold the sum of encoded parameter lengths. Storage must
         * not overlap receive, send or frame buffers and must outlive the
         * transaction. Insufficient capacity rejects the list before read hooks.
         * ACCESS and GBT additionally use this buffer for the complete encoded
         * response/protected APDU. Static capacity must include its protection
         * overhead and two bytes of GBT metadata. GBT snapshots remain immutable
         * until acknowledgement, cancellation, reset, or a new operation.
         */
        gxByteBuffer data;
        /** Internal serialized state: zero for event processing, one for a GET
         * snapshot, two for an immutable GBT snapshot. Initialize with trans_init.
         */
        unsigned char serialized;
#ifndef DLMS_IGNORE_HIGH_GMAC
        /** The initial operation arrived in a verified GeneralSigning envelope. */
        unsigned char signedRequest;
        /** The initial response must be signed, including on later blocks. */
        unsigned char signedResponse;
#endif
    } gxLongTransaction;

    /**
     * Server session and its frame, PDU and transaction workspaces.
     * Initialize with svr_init or svr_init2, configure objects, then call svr_initialize.
     * The send PDU can be separate from the receive PDU; a NULL sendPdu.data means that the
     * receive PDU is shared. Attached buffers and configured setup objects remain application-owned
     * and must outlive the server. Calls and synchronous callbacks require exclusive access to this instance.
     */
    typedef struct
    {
        dlmsSettings base;

        gxReplyData info;
        /**
        * Received data frame.
        */
        gxByteBuffer receivedData;

        /* Separate response PDU workspace. data is NULL when the receive PDU is shared. */
        gxByteBuffer sendPdu;

        /**
        * Long get or read transaction information.
        */
        gxLongTransaction transaction;

        /**
        * Is server initialized.
        */
        unsigned char initialized;
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
        gxIecHdlcSetup *hdlc;
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
        gxLocalPortSetup *localPortSetup;
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */

#ifndef DLMS_IGNORE_TCP_UDP_SETUP
        gxTcpUdpSetup *wrapper;
#endif /*DLMS_IGNORE_TCP_UDP_SETUP */
#ifndef DLMS_IGNORE_CLOCK
        gxClock *defaultClock;
#endif /*DLMS_IGNORE_CLOCK */

        /*Time when last frame was received. HDLC framing is using this. */
        uint32_t dataReceived;
        /*Time when last byte was received. HDLC framing is using this. */
        uint32_t frameReceived;
        /*Server is using push client address when sending push messages. Client address is used if PushAddress is zero. */
        uint16_t pushClientAddress;
#ifndef DLMS_IGNORE_IEC
        /*Flag ID is used when server is operating using optical probe.*/
        unsigned char flagId[3];
#endif /*DLMS_IGNORE_IEC */
    } dlmsServerSettings;

    /*Initialize server. */
    /**
     * Initialize a server using one shared receive/response PDU workspace.
     * @param settings Server storage; release previously owned resources before reinitializing.
     * @param useLogicalNameReferencing Nonzero selects logical-name referencing.
     * @param interfaceType Protocol framing interface; this function opens no transport.
     * @param frameSize Initial HDLC maximum information field length for both directions.
     * @param pduSize Initial server PDU limit.
     * @param frameBuffer Caller-owned frame accumulation storage.
     * @param frameBufferSize Frame storage capacity in bytes, including framing overhead.
     * @param pduBuffer Caller-owned shared PDU workspace, large enough for request and response processing.
     * @param pduBufferSize PDU storage capacity in bytes; all supplied buffers must outlive the server.
     * @note This void initializer does not report attachment failures. Use valid non-NULL buffers
     * with representable capacities; configure objects and call svr_initialize before serving requests.
     */
    void svr_init(
        dlmsServerSettings *settings,
        unsigned char useLogicalNameReferencing,
        DLMS_INTERFACE_TYPE interfaceType,
        /*Max frame size. */
        uint16_t frameSize,
        /*Max PDU size. */
        uint16_t pduSize,
        /*Buffer where received frames are saved. */
        unsigned char *frameBuffer,
        /*Size of frame buffer. */
        uint16_t frameBufferSize,
        /*PDU Buffer. */
        unsigned char *pduBuffer,
        /*Size of PDU buffer. */
        uint16_t pduBufferSize);

    /*Initialize server. */
    /**
     * Initialize a server with shared or separate PDU workspaces.
     * @param settings Server storage; release previously owned resources before reinitializing.
     * @param useLogicalNameReferencing Nonzero selects logical-name referencing.
     * @param interfaceType Protocol framing interface; no transport is opened.
     * @param frameBuffer Caller-owned frame accumulation storage, valid for the server lifetime.
     * @param frameSize Frame storage capacity in bytes, including framing overhead; configure HDLC limits separately.
     * @param receivePduBuffer Caller-owned receive PDU storage, valid for the server lifetime.
     * @param receivePduSize Receive capacity in bytes; also becomes the initial maxServerPDUSize.
     * @param sendPduBuffer Caller-owned in-place request/response workspace, valid for the server lifetime.
     * It may equal receivePduBuffer only when their capacities match; otherwise they must not overlap.
     * @param sendPduSize Send workspace capacity in bytes, sufficient for request processing and its response.
     * @note The initializer does not report attachment failures. Supply valid non-NULL storage and
     * representable capacities. Configure objects and call svr_initialize before serving requests.
     */
    void svr_init2(
        dlmsServerSettings *settings,
        unsigned char useLogicalNameReferencing,
        DLMS_INTERFACE_TYPE interfaceType,
        /*Received frame storage. A separate reply descriptor may share this storage. */
        unsigned char *frameBuffer,
        /*Frame buffer capacity, including framing overhead. HDLC limits are set separately. */
        uint16_t frameSize,
        /*Receive PDU storage. All supplied buffers must outlive the server. */
        unsigned char *receivePduBuffer,
        /*Size of receive PDU buffer. */
        uint16_t receivePduSize,
        /*In-place request/response workspace; must hold both a request and its response. */
        /*May equal receivePduBuffer (capacities must then match). Otherwise must not overlap it. */
        unsigned char *sendPduBuffer,
        /*Capacity of send workspace. maxServerPDUSize defaults to receivePduSize. */
        uint16_t sendPduSize);

    /*Initialize client. */
    void cl_init(
        dlmsSettings *settings,
        unsigned char useLogicalNameReferencing,
        uint16_t clientAddress,
        uint32_t serverAddress,
        DLMS_AUTHENTICATION authentication,
        const char *password,
        DLMS_INTERFACE_TYPE interfaceType);

    /*Clear DLMS settings. */
    /**
     * Release client/session resources and clear the active security binding.
     * @param settings Initialized settings.
     * @note In malloc builds client object structures are freed; server object structures are retained
     * but their contents are cleared. releasedObjects are freed, internalObjects contents are cleared,
     * and the preEstablishedSystemTitle descriptor is freed. Borrowed security-context/counter pointers
     * are cleared without freeing their application-owned targets. No transport is closed.
     */
    void cl_clear(
        dlmsSettings *settings);

    /* Explicitly provision or clear (size 0) the KEK. Empty static storage is
       not an implicitly provisioned zero key. Accepts AES-128/256 when storage
       supports it; invalid requests preserve the current key. */
    /**
     * Copy, replace or explicitly clear the session's key-encryption key.
     * @param settings Initialized settings.
     * @param key Readable key bytes; may be NULL only when size is zero. Bytes are copied before replacement.
     * @param size Key length in bytes: 16 or 32, or zero to clear provisioning. Static storage must support the length.
     * @return Zero on success, INVALID_PARAMETER for invalid input or unsupported static length,
     * or OUTOFMEMORY for insufficient attached capacity or allocation failure.
     * @note Invalid requests preserve the existing key. Caller retains key storage ownership;
     * empty static storage does not implicitly provision an all-zero key. Synchronize with cipher use.
     */
    int settings_setKeyEncryptionKey(dlmsSettings *settings,
                                     const unsigned char *key, uint16_t size);

    /**
     * Clear the server send workspace and common session settings.
     * @param settings Initialized server settings.
     * @note Attached buffers remain caller-owned. This calls cl_clear but does not clear the
     * separate receivedData, info or transaction members; clean those members as their ownership requires.
     * No transport is closed.
     */
    void svr_clear(
        dlmsServerSettings *settings);

#ifndef DLMS_IGNORE_PLC
    /* Set default values for PLC. */
    void plc_reset(
        dlmsSettings *settings);
#endif /*DLMS_IGNORE_PLC */

    /*Reset block index. */
    void resetBlockIndex(
        dlmsSettings *settings);

    void resetFrameSequence(
        dlmsSettings *settings);

#ifndef DLMS_IGNORE_HDLC_CHECK
    unsigned char checkFrame(
        dlmsSettings *settings,
        unsigned char frame);
#endif /*DLMS_IGNORE_HDLC_CHECK */

    void updateInvokeId(
        dlmsServerSettings *settings, unsigned char value);

    /* Increase receiver sequence. */
    /* */
    /* value: Frame value. */
    /* Increased receiver frame sequence. */
    unsigned char increaseReceiverSequence(
        unsigned char value);

    /* Increase sender sequence. */
    /* */
    /* value : Frame value. */
    /* Increased sender frame sequence. */
    unsigned char increaseSendSequence(
        unsigned char value);

    unsigned char getNextSend(
        dlmsSettings *settings, unsigned char first);

    unsigned char getReceiverReady(
        dlmsSettings *settings);

    unsigned char getKeepAlive(
        dlmsSettings *settings);

#ifndef DLMS_IGNORE_HIGH_GMAC
    unsigned char isCiphered(
        ciphering *cipher);
#endif /*DLMS_IGNORE_HIGH_GMAC */

    /**
     * Initialize an empty long-transaction snapshot and target collection.
     * @param trans Transaction storage; release previous resources before reinitializing.
     * @note No snapshot allocation is performed. Static large-value GET users attach snapshot storage to data.
     */
    void trans_init(gxLongTransaction *trans);

    /**
     * Release owned long-transaction snapshot and event resources and reset command state.
     * @param trans Initialized transaction. Attached snapshot storage is retained by bb_clear.
     */
    void trans_clear(gxLongTransaction *trans);

#ifdef __cplusplus
}
#endif

#endif /*DLMS_SETTINGS_H */
