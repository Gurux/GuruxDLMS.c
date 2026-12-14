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

#include "../include/gxmem.h"
#include "../include/dlmssettings.h"
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#include <stdio.h>
#endif

/* Server sender frame sequence starting number. */
static const unsigned char SERVER_START_SENDER_FRAME_SEQUENCE = 0x1E;
/* Server receiver frame sequence starting number. */
static const unsigned char SERVER_START_RECEIVER_FRAME_SEQUENCE = 0xFE;
/* Client sender frame sequence starting number. */
static const unsigned char CLIENT_START_SENDER_FRAME_SEQUENCE = 0xFE;
/* Client receiver frame sequence starting number. */
static const unsigned char CLIENT_START_RCEIVER_FRAME_SEQUENCE = 0xE;

/*Initialize server. */
void svr_init(dlmsServerSettings *settings,
              unsigned char useLogicalNameReferencing,
              DLMS_INTERFACE_TYPE interfaceType, uint16_t frameSize,
              uint16_t pduSize, unsigned char *frameBuffer,
              uint16_t frameBufferSize, unsigned char *pduBuffer,
              uint16_t pduBufferSize)
{
    svr_init2(settings, useLogicalNameReferencing, interfaceType, frameBuffer,
              frameBufferSize, pduBuffer, pduBufferSize, pduBuffer,
              pduBufferSize);
    settings->base.maxInfoRX = settings->base.maxInfoTX = frameSize;
    settings->base.maxServerPDUSize = pduSize;
}

void svr_init2(dlmsServerSettings *settings,
               unsigned char useLogicalNameReferencing,
               DLMS_INTERFACE_TYPE interfaceType, unsigned char *frameBuffer,
               uint16_t frameSize, unsigned char *receivePduBuffer,
               uint16_t receivePduSize, unsigned char *sendPduBuffer,
               uint16_t sendPduSize)
{
    cl_init(&settings->base, useLogicalNameReferencing, 0, 0,
            DLMS_AUTHENTICATION_NONE, NULL, interfaceType);
    settings->base.proposedConformance |= DLMS_CONFORMANCE_GENERAL_PROTECTION;
    bb_attach(&settings->receivedData, frameBuffer, 0, frameSize);
    reply_init(&settings->info);
    bb_attach(&settings->info.data, receivePduBuffer, 0, receivePduSize);
    BYTE_BUFFER_INIT(&settings->sendPdu);
    if (receivePduBuffer != sendPduBuffer)
    {
        bb_attach(&settings->sendPdu, sendPduBuffer, 0, sendPduSize);
    }
    settings->base.maxServerPDUSize = receivePduSize;
    settings->base.server = 1;
    settings->initialized = 0;
    trans_init(&settings->transaction);
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    settings->wrapper = NULL;
#endif /* DLMS_IGNORE_TCP_UDP_SETUP */
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    settings->hdlc = NULL;
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
    settings->localPortSetup = NULL;
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */
#ifndef DLMS_IGNORE_CLOCK
    settings->defaultClock = NULL;
#endif /*DLMS_IGNORE_CLOCK */
    settings->dataReceived = 0;
    settings->frameReceived = 0;
    resetFrameSequence(&settings->base);
    settings->pushClientAddress = 0;
}

/*Initialize client. */
void cl_init(dlmsSettings *settings, unsigned char useLogicalNameReferencing,
             uint16_t clientAddress, uint32_t serverAddress,
             DLMS_AUTHENTICATION authentication, const char *password,
             DLMS_INTERFACE_TYPE interfaceType)
{
    settings->autoIncreaseInvokeID = 0;
    settings->qualityOfService = 0;
    settings->protocolVersion = 0;
#ifndef DLMS_IGNORE_MALLOC
    settings->preEstablishedSystemTitle = NULL;
#else
    memset(settings->preEstablishedSystemTitle, 0, 8);
#endif /*DLMS_IGNORE_MALLOC */
    settings->blockIndex = 1;
    settings->clientAddress = clientAddress;
    settings->serverAddress = serverAddress;
    settings->dlmsVersionNumber = 6;
    settings->useLogicalNameReferencing = useLogicalNameReferencing;
    settings->interfaceType = interfaceType;
    settings->authentication = authentication;
    BYTE_BUFFER_INIT(&settings->password);
    bb_addString(&settings->password, password);
    memset(settings->sourceSystemTitle, 0, sizeof(settings->sourceSystemTitle));
#ifdef DLMS_IGNORE_MALLOC
    memset(settings->kek, 0, sizeof(settings->kek));
#else
    BYTE_BUFFER_INIT(&settings->kek);
#endif /*DLMS_IGNORE_MALLOC */
    settings->maxServerPDUSize = 1024;
    settings->maxPduSize = 0xFFFF;
    settings->server = 0;
    if (useLogicalNameReferencing)
    {
        settings->proposedConformance =
            (DLMS_CONFORMANCE)(DLMS_CONFORMANCE_BLOCK_TRANSFER_WITH_ACTION |
                               DLMS_CONFORMANCE_BLOCK_TRANSFER_WITH_SET_OR_WRITE |
                               DLMS_CONFORMANCE_BLOCK_TRANSFER_WITH_GET_OR_READ |
                               DLMS_CONFORMANCE_SET |
                               DLMS_CONFORMANCE_SELECTIVE_ACCESS |
                               DLMS_CONFORMANCE_ACTION |
                               DLMS_CONFORMANCE_MULTIPLE_REFERENCES |
                               DLMS_CONFORMANCE_GET |
                               DLMS_CONFORMANCE_GENERAL_PROTECTION);
    }
    else
    {
        settings->proposedConformance =
            (DLMS_CONFORMANCE)(DLMS_CONFORMANCE_INFORMATION_REPORT |
                               DLMS_CONFORMANCE_READ |
                               DLMS_CONFORMANCE_UN_CONFIRMED_WRITE |
                               DLMS_CONFORMANCE_WRITE |
                               DLMS_CONFORMANCE_PARAMETERIZED_ACCESS |
                               DLMS_CONFORMANCE_MULTIPLE_REFERENCES);
    }
    settings->longInvokeID = 0;
    settings->maxInfoTX = settings->maxInfoRX = 0x80;
    settings->windowSizeTX = settings->windowSizeRX = 1;
    settings->connected = DLMS_CONNECTION_STATE_NONE;
    oa_init(&settings->objects);
    settings->connected = DLMS_CONNECTION_STATE_NONE;
    settings->customChallenges = 0;
#ifdef DLMS_WELMEC
    settings->welmecExecutionScope = 0;
#endif
    settings->invokeID = 1;
    BYTE_BUFFER_INIT(&settings->ctoSChallenge);
    BYTE_BUFFER_INIT(&settings->stoCChallenge);
    settings->priority = DLMS_PRIORITY_HIGH;
    settings->serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
#ifndef DLMS_IGNORE_HIGH_GMAC
    cip_init(&settings->cipher);
    settings->clientSigningAccess = 0;
    BB_ATTACH(settings->signingReplies, settings->signingReplyStorage, 0);
    settings->ordinarySigningReplyTail = 0;
    settings->signResponse = 0;
    settings->signingTransactionIdSize = 0;
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
    settings->cipher.privateKey = NULL;
    settings->cipher.TransactionId = NULL;
    pub_init(&settings->cipher.PublicKey);
#endif
#ifndef DLMS_IGNORE_SECURITY_SETUP
    settings->securityContext = NULL;
    memset(settings->securityContextClientSystemTitle, 0,
           sizeof(settings->securityContextClientSystemTitle));
#endif
#ifndef DLMS_IGNORE_GENERAL_CIPHERING
    memset(&settings->receivedGeneralCiphering, 0,
           sizeof(settings->receivedGeneralCiphering));
    settings->receivedGeneralCipheringActive = 0;
#ifdef DLMS_IGNORE_MALLOC
    bb_attach(&settings->generalCipheringKek, settings->kek, 0,
              sizeof(settings->kek));
    settings->cipher.generalCipheringKek = &settings->generalCipheringKek;
#else
    settings->cipher.generalCipheringKek = &settings->kek;
#endif
#endif
#endif /*DLMS_IGNORE_HIGH_GMAC */
    settings->userId = -1;
    resetFrameSequence(settings);
    settings->serializedPdu = NULL;
    oa_init(&settings->releasedObjects);
    settings->expectedSecurityPolicy = 0xFF;
    settings->expectedSecuritySuite = 0xFF;
    settings->expectedInvocationCounter = NULL;
    settings->expectedClientSystemTitle = NULL;
#ifndef DLMS_IGNORE_PLC
    plc_reset(settings);
#endif /*DLMS_IGNORE_PLC */
    oa_init(&settings->internalObjects);
}

#ifndef DLMS_IGNORE_HIGH_GMAC
unsigned char settings_isRequestSecuritySatisfied(const dlmsSettings *settings,
                                                  DLMS_SECURITY security)
{
    unsigned int required = (unsigned int)settings->expectedSecurityPolicy << 4;
    if (settings->expectedSecurityPolicy == 0xFF)
    {
        return 1;
    }
#ifndef DLMS_IGNORE_SECURITY_SETUP
    if (settings->securityContext != NULL &&
        settings->securityContext->base.version == 1)
    {
        return ((unsigned int)security & required) == required;
    }
#endif
    return (unsigned int)security == required;
}
#endif
#if !defined(DLMS_IGNORE_HIGH_GMAC) && !defined(DLMS_IGNORE_SECURITY_SETUP)
int settings_setSecurityContext(dlmsSettings *settings, gxSecuritySetup *setup,
                                uint32_t transmitCounter,
                                gxSecurityInvocationCounter *minimumRx)
{
    unsigned int size;
    unsigned char peerTitle[8], peerBound;
    int changed;
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer staged[4], *destinations[4], *sources[4];
    unsigned int pos;
    int ret = 0;
#endif
    if (settings == NULL || setup == NULL || minimumRx == NULL ||
        setup->base.objectType != DLMS_OBJECT_TYPE_SECURITY_SETUP ||
        setup->base.version > 1 || (unsigned int)setup->securitySuite > 2 ||
        (setup->base.version == 0 && setup->securitySuite != 0) ||
        (setup->base.version == 0
             ? (unsigned int)setup->securityPolicy > 3
             : ((unsigned int)setup->securityPolicy &
                ~(setup->securitySuite == DLMS_SECURITY_SUITE_V0 ? 0x6Cu
                                                                 : 0xFCu)) !=
                   0) ||
        setup->serverSystemTitle.size != 8 ||
        setup->serverSystemTitle.data == NULL ||
        (setup->clientSystemTitle.size != 0 &&
         setup->clientSystemTitle.size != 8) ||
        (setup->clientSystemTitle.size == 8 &&
         setup->clientSystemTitle.data == NULL))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    peerBound = setup->clientSystemTitle.size == 8;
    if (peerBound)
    {
        memcpy(peerTitle, setup->clientSystemTitle.data, sizeof(peerTitle));
    }
    size = setup->securitySuite == 2 ? 32 : 16;
    changed = settings->securityContext != setup ||
              settings->cipher.suite != setup->securitySuite;
#ifndef DLMS_IGNORE_MALLOC
    if (setup->guek.size != size || setup->gbek.size != size ||
        setup->gak.size != size || setup->guek.data == NULL ||
        setup->gbek.data == NULL || setup->gak.data == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (settings->securityContext != NULL &&
        (settings->cipher.systemTitle.size != 8 ||
         settings->cipher.systemTitle.data == NULL ||
         memcmp(settings->cipher.systemTitle.data, setup->serverSystemTitle.data,
                8) != 0))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    destinations[0] = &settings->cipher.blockCipherKey;
    destinations[1] = &settings->cipher.broadcastBlockCipherKey;
    destinations[2] = &settings->cipher.authenticationKey;
    destinations[3] = &settings->cipher.systemTitle;
    sources[0] = &setup->guek;
    sources[1] = &setup->gbek;
    sources[2] = &setup->gak;
    sources[3] = &setup->serverSystemTitle;
    for (pos = 0; pos != 4; ++pos)
    {
        BYTE_BUFFER_INIT(&staged[pos]);
    }
    for (pos = 0; pos != 4; ++pos)
    {
        if (bb_isAttached(destinations[pos]) &&
            bb_getCapacity(destinations[pos]) < sources[pos]->size)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        if ((ret = bb_set(&staged[pos], sources[pos]->data, sources[pos]->size)) !=
            0)
        {
            break;
        }
    }
    if (ret != 0)
    {
        for (pos = 0; pos != 4; ++pos)
        {
            bb_clear(&staged[pos]);
        }
        return ret;
    }
    for (pos = 0; pos != 4; ++pos)
    {
        if (bb_isAttached(destinations[pos]))
        {
            memcpy(destinations[pos]->data, staged[pos].data, staged[pos].size);
            destinations[pos]->size = staged[pos].size;
            destinations[pos]->position = 0;
            bb_clear(&staged[pos]);
        }
        else
        {
            bb_clear(destinations[pos]);
            *destinations[pos] = staged[pos];
        }
    }
#else
    if (settings->securityContext != NULL &&
        memcmp(settings->cipher.systemTitle, setup->serverSystemTitle.data, 8) !=
            0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    memset(settings->cipher.blockCipherKey, 0,
           sizeof(settings->cipher.blockCipherKey));
    memset(settings->cipher.broadcastBlockCipherKey, 0,
           sizeof(settings->cipher.broadcastBlockCipherKey));
    memset(settings->cipher.authenticationKey, 0,
           sizeof(settings->cipher.authenticationKey));
    memcpy(settings->cipher.blockCipherKey, setup->guek, size);
    memcpy(settings->cipher.broadcastBlockCipherKey, setup->gbek, size);
    memcpy(settings->cipher.authenticationKey, setup->gak, size);
    memcpy(settings->cipher.systemTitle, setup->serverSystemTitle.data, 8);
#endif
    if (changed)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (settings->cipher.dedicatedKey != NULL)
        {
            bb_clear(settings->cipher.dedicatedKey);
            gxfree(settings->cipher.dedicatedKey);
            settings->cipher.dedicatedKey = NULL;
        }
#else
        memset(settings->cipher.dedicatedKey, 0,
               sizeof(settings->cipher.dedicatedKey));
#endif
        settings->clientSigningAccess = 0;
        bb_empty(&settings->signingReplies);
        settings->ordinarySigningReplyTail = 0;
        settings->signResponse = 0;
        settings->signingTransactionIdSize = 0;
        settings->cipher.generalCiphering = NULL;
        settings->cipher.generalCipheringKeys = NULL;
        settings->cipher.generalCipheringKeyResolver = NULL;
        settings->cipher.generalCipheringKeyContext = NULL;
#ifndef DLMS_IGNORE_GENERAL_CIPHERING
        settings->receivedGeneralCipheringActive = 0;
        memset(&settings->receivedGeneralCiphering, 0,
               sizeof(settings->receivedGeneralCiphering));
#endif
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        settings->cipher.privateKey = NULL;
        settings->cipher.TransactionId = NULL;
        pub_clear(&settings->cipher.PublicKey);
#endif
    }
    settings->cipher.suite = setup->securitySuite;
    settings->cipher.securityPolicy = setup->securityPolicy;
    settings->cipher.invocationCounter = transmitCounter;
    settings->expectedSecuritySuite = (unsigned char)setup->securitySuite;
    /* APDU checks use the legacy 0..3 request GCM security value. */
    settings->expectedSecurityPolicy =
        setup->base.version == 0
            ? (unsigned char)setup->securityPolicy
            : (unsigned char)(((unsigned int)setup->securityPolicy & 0x0Cu) >> 2);
    settings->expectedInvocationCounter = minimumRx;
    if (peerBound)
    {
        memcpy(settings->securityContextClientSystemTitle, peerTitle,
               sizeof(peerTitle));
    }
    else
    {
        memset(settings->securityContextClientSystemTitle, 0,
               sizeof(settings->securityContextClientSystemTitle));
    }
    settings->expectedClientSystemTitle =
        peerBound ? settings->securityContextClientSystemTitle : NULL;
    settings->securityContext = setup;
    return 0;
}
#endif

int settings_setKeyEncryptionKey(dlmsSettings *settings,
                                 const unsigned char *key, uint16_t size)
{
    unsigned char candidate[32];
    volatile unsigned char *erase = candidate;
    unsigned int pos;
    int ret = 0;
    if (settings == NULL || (size != 0 && size != 16 && size != 32) ||
        (size != 0 && key == NULL))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (size > sizeof(settings->kek))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    if (size != 0)
    {
        memcpy(candidate, key, size);
    }
#ifndef DLMS_IGNORE_MALLOC
    if (bb_isAttached(&settings->kek))
    {
        if (size > bb_getCapacity(&settings->kek))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        else
        {
            volatile unsigned char *previous = settings->kek.data;
            for (pos = 0; pos != settings->kek.size; ++pos)
            {
                previous[pos] = 0;
            }
            bb_empty(&settings->kek);
            if (size != 0)
            {
                ret = bb_set(&settings->kek, candidate, size);
            }
        }
    }
    else
    {
        gxByteBuffer replacement;
        BYTE_BUFFER_INIT(&replacement);
        if (size != 0)
        {
            ret = bb_set(&replacement, candidate, size);
        }
        if (ret == 0)
        {
            volatile unsigned char *previous = settings->kek.data;
            for (pos = 0; pos != bb_getCapacity(&settings->kek); ++pos)
            {
                previous[pos] = 0;
            }
            bb_clear(&settings->kek);
            settings->kek = replacement;
        }
        else
        {
            bb_clear(&replacement);
        }
    }
#else
    memset(settings->kek, 0, sizeof(settings->kek));
    if (size != 0)
    {
        memcpy(settings->kek, candidate, size);
    }
#if !defined(DLMS_IGNORE_HIGH_GMAC) && !defined(DLMS_IGNORE_GENERAL_CIPHERING)
    bb_attach(&settings->generalCipheringKek, settings->kek, size,
              sizeof(settings->kek));
    settings->cipher.generalCipheringKek = &settings->generalCipheringKek;
#endif
#endif
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_IGNORE_HIGH_GMAC) && \
    !defined(DLMS_IGNORE_GENERAL_CIPHERING)
    if (ret == 0)
    {
        settings->cipher.generalCipheringKek = &settings->kek;
    }
#endif
    for (pos = 0; pos != sizeof(candidate); ++pos)
    {
        erase[pos] = 0;
    }
    return ret;
}

void cl_clear(dlmsSettings *settings)
{
    settings->protocolVersion = 0;
#ifndef DLMS_IGNORE_MALLOC
    if (settings->preEstablishedSystemTitle != NULL)
    {
        bb_clear(settings->preEstablishedSystemTitle);
        gxfree(settings->preEstablishedSystemTitle);
        settings->preEstablishedSystemTitle = NULL;
    }
#else
    memset(settings->preEstablishedSystemTitle, 0, 8);
#endif /*DLMS_IGNORE_MALLOC */
    memset(settings->sourceSystemTitle, 0, sizeof(settings->sourceSystemTitle));
    bb_clear(&settings->password);
#ifdef DLMS_IGNORE_MALLOC
    memset(settings->kek, 0, sizeof(settings->kek));
#else
    bb_clear(&settings->kek);
#endif /*DLMS_IGNORE_MALLOC */
    oa_clear(&settings->objects, !settings->server);
    settings->connected = DLMS_CONNECTION_STATE_NONE;
    settings->customChallenges = 0;
    settings->invokeID = 1;
    bb_clear(&settings->ctoSChallenge);
    bb_clear(&settings->stoCChallenge);
    settings->priority = DLMS_PRIORITY_HIGH;
    settings->serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
#ifndef DLMS_IGNORE_HIGH_GMAC
    cip_clear(&settings->cipher);
    settings->signResponse = 0;
    settings->clientSigningAccess = 0;
    bb_clear(&settings->signingReplies);
    settings->ordinarySigningReplyTail = 0;
    settings->signingTransactionIdSize = 0;
#ifndef DLMS_IGNORE_SECURITY_SETUP
    settings->securityContext = NULL;
    memset(settings->securityContextClientSystemTitle, 0,
           sizeof(settings->securityContextClientSystemTitle));
#endif
#endif /*DLMS_IGNORE_HIGH_GMAC */
    settings->maxPduSize = 0xFFFF;
    settings->userId = -1;
    oa_clear(&settings->releasedObjects, 1);
    oa_clear(&settings->internalObjects, 0);
    resetFrameSequence(settings);
    settings->expectedInvocationCounter = NULL;
    settings->expectedClientSystemTitle = NULL;
}

void svr_clear(dlmsServerSettings *settings)
{
    bb_clear(&settings->sendPdu);
    cl_clear(&settings->base);
}

#ifndef DLMS_IGNORE_PLC
void plc_reset(dlmsSettings *settings)
{
    settings->plcSettings.initialCredit = 7;
    settings->plcSettings.currentCredit = 7;
    settings->plcSettings.deltaCredit = 0;
    /*New device addresses are used. */
    if (settings->interfaceType == DLMS_INTERFACE_TYPE_PLC)
    {
        if (settings->server)
        {
            settings->plcSettings.macSourceAddress = DLMS_PLC_SOURCE_ADDRESS_NEW;
            settings->plcSettings.macDestinationAddress =
                DLMS_PLC_SOURCE_ADDRESS_INITIATOR;
        }
        else
        {
            settings->plcSettings.macSourceAddress =
                DLMS_PLC_SOURCE_ADDRESS_INITIATOR;
            settings->plcSettings.macDestinationAddress =
                DLMS_PLC_DESTINATION_ADDRESS_ALL_PHYSICAL;
        }
        settings->plcSettings.allowedTimeSlots = 10;
    }
    else
    {
        if (settings->server)
        {
            settings->plcSettings.macSourceAddress = DLMS_PLC_SOURCE_ADDRESS_NEW;
            settings->plcSettings.macDestinationAddress =
                DLMS_PLC_HDLC_SOURCE_ADDRESS_INITIATOR;
        }
        else
        {
            settings->plcSettings.macSourceAddress =
                DLMS_PLC_HDLC_SOURCE_ADDRESS_INITIATOR;
            settings->plcSettings.macDestinationAddress =
                DLMS_PLC_DESTINATION_ADDRESS_ALL_PHYSICAL;
        }
        settings->plcSettings.allowedTimeSlots = 0x14;
    }
    settings->plcSettings.responseProbability = 100;
}
#endif /*DLMS_IGNORE_PLC */

void resetBlockIndex(dlmsSettings *settings)
{
    settings->blockIndex = 1;
}

void resetFrameSequence(dlmsSettings *settings)
{
    if (settings->server)
    {
        settings->senderFrame = SERVER_START_SENDER_FRAME_SEQUENCE;
        settings->receiverFrame = SERVER_START_RECEIVER_FRAME_SEQUENCE;
#ifndef DLMS_IGNORE_HDLC_CHECK
        /* No I-frame has been accepted; accepted controls always clear bit 0. */
        settings->receiverFrame |= 1;
#endif
    }
    else
    {
        settings->senderFrame = CLIENT_START_SENDER_FRAME_SEQUENCE;
        settings->receiverFrame = CLIENT_START_RCEIVER_FRAME_SEQUENCE;
    }
}

unsigned char increaseReceiverSequence(unsigned char value)
{
    return ((value + 0x20) | 0x10 | (value & 0xE));
}

/* Increase sender sequence. */
/* */
/* @param value */
/*            Frame value. */
/* Increased sender frame sequence. */
unsigned char increaseSendSequence(unsigned char value)
{
    return (unsigned char)((value & 0xF0) | ((value + 0x2) & 0xE));
}

#ifndef DLMS_IGNORE_HDLC_CHECK
unsigned char checkFrame(dlmsSettings *settings, unsigned char frame)
{
    /*If notify */
    if (frame == 0x13)
    {
        return 1;
    }
    /* If U frame. */
    if ((frame & 0x3) == 3)
    {
        if (frame == 0x93)
        {
            unsigned char isEcho =
                !settings->server && frame == 0x93 &&
                (settings->senderFrame == 0x10 || settings->senderFrame == 0xfe) &&
                settings->receiverFrame == 0xE;
            resetFrameSequence(settings);
            return !isEcho;
        }
        if (frame == 0x73 && !settings->server)
        {
            return settings->senderFrame == 0xFE && settings->receiverFrame == 0xE;
        }
        return 1;
    }
    /* If S -frame */
    if ((frame & 0x1) == 1)
    {
        /*If echo. */
        if (frame == (settings->senderFrame & 0xF1))
        {
            return 0;
        }
        settings->receiverFrame = increaseReceiverSequence(settings->receiverFrame);
        return 1;
    }
    /*Handle I-frame. */
    {
        unsigned char expected;
        if ((settings->senderFrame & 0x1) == 0)
        {
            expected = increaseReceiverSequence(
                increaseSendSequence(settings->receiverFrame));
            if (frame == expected)
            {
                settings->receiverFrame = frame;
                return 1;
            }
            /*If the final bit is not set. */
            if (frame == (expected & ~0x10) && settings->windowSizeRX != 1)
            {
                settings->receiverFrame = frame;
                return 1;
            }
            /*If Final bit is not set for the previous message. */
            if ((settings->receiverFrame & 0x10) == 0 &&
                settings->windowSizeRX != 1)
            {
                expected = (unsigned char)(0x10 | increaseSendSequence(
                                                      settings->receiverFrame));
                if (frame == expected)
                {
                    settings->receiverFrame = frame;
                    return 1;
                }
                /*If the final bit is not set. */
                if (frame == (expected & ~0x10))
                {
                    settings->receiverFrame = frame;
                    return 1;
                }
            }
        }
        /*If answer for RR. */
        else
        {
            expected = increaseSendSequence(settings->receiverFrame);
            if (frame == expected)
            {
                settings->receiverFrame = frame;
                return 1;
            }
            if (frame == (expected & ~0x10))
            {
                settings->receiverFrame = frame;
                return 1;
            }
            if (settings->windowSizeRX != 1)
            {
                /*If HDLC window size is bigger than one. */
                if (frame == (expected | 0x10))
                {
                    settings->receiverFrame = frame;
                    return 1;
                }
            }
        }
        /*Pre-established connections needs this. */
        if ((!settings->server &&
             settings->receiverFrame == SERVER_START_RECEIVER_FRAME_SEQUENCE) ||
            (settings->server &&
             settings->receiverFrame == CLIENT_START_RCEIVER_FRAME_SEQUENCE))
        {
            settings->receiverFrame = frame;
            return 1;
        }
#if defined(_WIN32) || defined(_WIN64) || \
    defined(__linux__) /*If Windows or Linux */
        printf("Invalid frame %X. Expected %X.\r\n", frame, expected);
#endif
        return 0;
    }
}
#endif /*DLMS_IGNORE_HDLC_CHECK */

unsigned char getNextSend(dlmsSettings *settings, unsigned char first)
{
    if (first)
    {
        settings->senderFrame = increaseReceiverSequence(
            increaseSendSequence((unsigned char)settings->senderFrame));
    }
    else
    {
        settings->senderFrame =
            increaseSendSequence((unsigned char)settings->senderFrame);
    }
    return (unsigned char)settings->senderFrame;
}

unsigned char getReceiverReady(dlmsSettings *settings)
{
    settings->senderFrame =
        increaseReceiverSequence((unsigned char)(settings->senderFrame | 1));
    return (unsigned char)(settings->senderFrame & 0xF1);
}

unsigned char getKeepAlive(dlmsSettings *settings)
{
    settings->senderFrame = (unsigned char)(settings->senderFrame | 1);
    return (unsigned char)(settings->senderFrame & 0xF1);
}

#ifndef DLMS_IGNORE_HIGH_GMAC
unsigned char isCiphered(ciphering *cipher)
{
    return cipher->security != DLMS_SECURITY_NONE;
}
#endif /*DLMS_IGNORE_HIGH_GMAC */

void trans_init(gxLongTransaction *trans)
{
    trans->command = DLMS_COMMAND_NONE;
    trans->serialized = 0;
#ifndef DLMS_IGNORE_HIGH_GMAC
    trans->signedRequest = trans->signedResponse = 0;
#endif
    BYTE_BUFFER_INIT(&trans->data);
    vec_init(&trans->targets);
}

void trans_clear(gxLongTransaction *trans)
{
    trans->command = DLMS_COMMAND_NONE;
    trans->serialized = 0;
#ifndef DLMS_IGNORE_HIGH_GMAC
    trans->signedRequest = trans->signedResponse = 0;
#endif
    bb_clear(&trans->data);
    vec_clear(&trans->targets);
}

void updateInvokeId(dlmsServerSettings *settings, unsigned char value)
{
    if ((value & 0x80) != 0)
    {
        settings->base.priority = DLMS_PRIORITY_HIGH;
    }
    else
    {
        settings->base.priority = DLMS_PRIORITY_NORMAL;
    }
    if ((value & 0x40) != 0)
    {
        settings->base.serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
    }
    else
    {
        settings->base.serviceClass = DLMS_SERVICE_CLASS_UN_CONFIRMED;
    }
    settings->base.invokeID = (unsigned char)(value & 0xF);
}
