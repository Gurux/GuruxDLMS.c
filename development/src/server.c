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
#ifndef DLMS_IGNORE_SERVER

/* GX_PRUNED_CIPHERING: shared server paths also support plain associations. */
#ifdef DLMS_IGNORE_HIGH_GMAC
#define GX_PRUNING_SECURITY(settings) DLMS_SECURITY_NONE
#define GX_PRUNING_BROADCAST(settings) 0
#define GX_PRUNING_ERROR_COMMAND(settings) DLMS_COMMAND_NONE
#else
#define GX_PRUNING_SECURITY(settings) ((settings)->base.cipher.security)
#define GX_PRUNING_BROADCAST(settings) ((settings)->base.cipher.broadcast)
#define GX_PRUNING_ERROR_COMMAND(settings)                                                                             \
    ((settings)->info.encryptedCommand == DLMS_COMMAND_GENERAL_CIPHERING ? DLMS_COMMAND_GENERAL_CIPHERING              \
                                                                         : DLMS_COMMAND_NONE)
#endif
/* GX_GENERATOR_SN_READ_BUFFER_FIX GX_GENERATOR_SN_METHOD_ACCESS_FIX
 * GX_GENERATOR_SN_ERROR_INDEX_FIX GX_GENERATOR_SN_CIPHER_GUARD
 * GX_GENERATOR_PUSH_TYPE_GUARD GX_GENERATOR_HDLC_TYPE_GUARD: supplied by the
 * pinned upstream snapshot. */

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#if _MSC_VER > 1400
#include <stdlib.h>
#include <crtdbg.h>
#endif
#endif
#include "../include/gxmem.h"
#include "../include/apdu.h"
#include "../include/server.h"
#include "../include/dlms.h"
#include "../include/cosem.h"
#include "../include/enums.h"
#include "../include/gxset.h"
#include "../include/gxget.h"
#include "../include/gxinvoke.h"
#include "../include/gxserializer.h"
#include "../include/notify.h"

typedef struct
{
    /**
     * Is attribute index or action index
     */
    unsigned char action;

    /**
     * Attribute index.
     */
    unsigned char index;

    /**
     * COSEM object.
     */
    gxObject *item;
} gxSNInfo;

/*Is interface type HDLC or HDLC with mode E. */
#define IS_HDLC(interfaceType)                                                                                         \
    (interfaceType == DLMS_INTERFACE_TYPE_HDLC || interfaceType == DLMS_INTERFACE_TYPE_HDLC_WITH_MODE_E)

/* Remember protection on service blocks, independently of the current
 * packet. Link-level HDLC continuations send already protected bytes. */
static void svr_startLnTransaction(dlmsServerSettings *settings, DLMS_COMMAND command)
{
    settings->transaction.command = command;
#ifndef DLMS_IGNORE_HIGH_GMAC
    settings->transaction.signedRequest = settings->info.encryptedCommand == DLMS_COMMAND_GENERAL_SIGNING;
    settings->transaction.signedResponse =
        settings->transaction.signedRequest || settings->base.signResponse || settings->base.cipher.generalSigning;
#endif
}

/* Preflight response protection before invoking a service or advancing a
 * block. The parser sets GENERAL_SIGNING only after verification. */
static int svr_prepareSigning(dlmsServerSettings *settings, DLMS_COMMAND command, gxByteBuffer *data)
{
#ifndef DLMS_IGNORE_HIGH_GMAC
    unsigned char sign = settings->base.signResponse || settings->base.cipher.generalSigning ||
                         settings->info.encryptedCommand == DLMS_COMMAND_GENERAL_SIGNING;
    if (!settings->base.useLogicalNameReferencing)
    {
        return 0;
    }
    if (command == DLMS_COMMAND_READ_REQUEST || command == DLMS_COMMAND_WRITE_REQUEST)
    {
        /* SN block handlers share the transaction buffers. They cannot
         * continue an LN exchange with a signing obligation. */
        return (settings->transaction.command != DLMS_COMMAND_NONE &&
                (settings->transaction.signedRequest || settings->transaction.signedResponse))
                   ? DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR
                   : 0;
    }
    if (settings->transaction.command != DLMS_COMMAND_NONE && bb_available(data) != 0 &&
        ((command == DLMS_COMMAND_GET_REQUEST && data->data[data->position] == DLMS_GET_COMMAND_TYPE_NEXT_DATA_BLOCK) ||
         (command == DLMS_COMMAND_SET_REQUEST && data->data[data->position] == DLMS_SET_COMMAND_TYPE_WITH_DATABLOCK)))
    {
        if ((settings->transaction.signedRequest && settings->info.encryptedCommand != DLMS_COMMAND_GENERAL_SIGNING) ||
            (settings->transaction.command != command &&
             (settings->transaction.signedRequest || settings->transaction.signedResponse)))
        {
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
        sign |= settings->transaction.signedResponse;
    }
    if (sign)
    {
        if (dlms_checkResponseSigning(&settings->base) != 0)
        {
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
        settings->base.signResponse = 1;
    }
#else
    (void)settings;
    (void)command;
    (void)data;
#endif
    return 0;
}

/* Access callback values use enumerations in Association LN versions 1/2,
 * and operation/protection flags in version 3. SN always uses enumerations. */
static unsigned char svr_checkAccess(dlmsServerSettings *settings, unsigned char access, unsigned char operation,
                                     unsigned char method)
{
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION == 3
    if (settings->base.useLogicalNameReferencing)
    {
        unsigned char requestSecurity, responseSecurity;
        if ((access & operation) != operation || (method && (access & 2) != 0))
        {
            return 0;
        }
        requestSecurity = (unsigned char)((access & 0x0C) << 2);
        responseSecurity = (unsigned char)((access & 0x60) >> 1);
#ifndef DLMS_IGNORE_HIGH_GMAC
        /* When GeneralSigning contains GCM, the decoder has already checked
         * that its security control matches the configured GCM mode. */
        if ((requestSecurity != 0 && (settings->info.encryptedCommand == DLMS_COMMAND_NONE ||
                                      (GX_PRUNING_SECURITY(settings) & requestSecurity) != requestSecurity)) ||
            (GX_PRUNING_SECURITY(settings) & responseSecurity) != responseSecurity)
        {
            return 0;
        }
        if ((access & DLMS_ACCESS_MODE3_DIGITALLY_SIGNED_REQUEST) != 0 &&
            settings->info.encryptedCommand != DLMS_COMMAND_GENERAL_SIGNING)
        {
            return 0;
        }
        if ((access & DLMS_ACCESS_MODE3_DIGITALLY_SIGNED_RESPONSE) != 0)
        {
            if (dlms_checkResponseSigning(&settings->base) != 0)
            {
                return 0;
            }
            settings->base.signResponse = 1;
        }
#else
        if (requestSecurity != 0 || responseSecurity != 0 ||
            (access & (DLMS_ACCESS_MODE3_DIGITALLY_SIGNED_REQUEST | DLMS_ACCESS_MODE3_DIGITALLY_SIGNED_RESPONSE)) != 0)
        {
            return 0;
        }
#endif
        return 1;
    }
#endif
    {
        unsigned char authenticated = settings->base.authentication != DLMS_AUTHENTICATION_NONE;
#ifndef DLMS_IGNORE_HIGH_GMAC
        authenticated |= settings->info.encryptedCommand != DLMS_COMMAND_NONE &&
                         (GX_PRUNING_SECURITY(settings) & DLMS_SECURITY_AUTHENTICATION) != 0;
#endif
        if (method)
        {
            return access == DLMS_METHOD_ACCESS_MODE_ACCESS ||
                   (access == DLMS_METHOD_ACCESS_MODE_AUTHENTICATED_ACCESS && authenticated);
        }
        if (access >= DLMS_ACCESS_MODE_AUTHENTICATED_READ && access <= DLMS_ACCESS_MODE_AUTHENTICATED_READ_WRITE)
        {
            if (!authenticated)
            {
                return 0;
            }
            access -= 3;
        }
        return access <= DLMS_ACCESS_MODE_READ_WRITE && (access & operation) == operation;
    }
}

static unsigned char svr_hasAttributeAccess(dlmsServerSettings *settings, gxObject *object, unsigned char index,
                                            unsigned char operation)
{
    if ((object->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME ||
         object->objectType == DLMS_OBJECT_TYPE_PUSH_SETUP) &&
        (index < 1 || index > obj_attributeCount(object)))
    {
        return 0;
    }
    return svr_checkAccess(settings, (unsigned char)svr_getAttributeAccess(&settings->base, object, index), operation,
                           0);
}

static unsigned char svr_hasMethodAccess(dlmsServerSettings *settings, gxObject *object, unsigned char index)
{
    if ((object->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME ||
         object->objectType == DLMS_OBJECT_TYPE_PUSH_SETUP) &&
        (index < 1 || index > obj_methodCount(object)))
    {
        return 0;
    }
    return svr_checkAccess(settings, (unsigned char)svr_getMethodAccess(&settings->base, object, index), 1, 1);
}

#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
/**
 * Handle an SN read using caller-owned request/response storage.
 * @param settings Initialized server and its current transaction state.
 * @param data Request bytes, replaced by the response on successful handling.
 * @return Zero for a generated response (including protocol errors), otherwise
 * a DLMS error code. Empty item lists are rejected with READ_WRITE_DENIED.
 * Uses configured server allocation and callbacks; serialize calls per session.
 */
int svr_handleReadRequest(dlmsServerSettings *settings, gxByteBuffer *data);

/**
 * Handle an SN write using caller-owned request/response storage.
 * @param settings Initialized server and its connection state.
 * @param data Request bytes, replaced by the response on successful handling.
 * @return Zero for a generated response (including protocol errors), otherwise
 * a DLMS error code. Empty lists are denied; connection errors stop processing.
 * Each item is either an attribute write or a method call. Callbacks receive
 * only their matching group; handled methods are not invoked again. Callback
 * errors are returned at the corresponding item position in the response.
 * Allocated events are released before return. Uses configured callbacks;
 * serialize calls per session. No new transport blocking or timeouts are added.
 */
int svr_handleWriteRequest(dlmsServerSettings *settings, gxByteBuffer *data);
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */

#if !defined(DLMS_IGNORE_MALLOC)
/*Copy association view. */
static void svr_copyAssociationView(objectArray *target, objectArray *source)
{
    uint16_t cnt = 0, pos;
    oa_empty(target);
    oa_capacity(target, source->size);
    for (pos = 0; pos != source->size; ++pos)
    {
        if (source->data[pos]->objectType != DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME &&
            source->data[pos]->objectType != DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME)
        {
            target->data[cnt] = source->data[pos];
            ++cnt;
        }
    }
    target->size = cnt;
}
#endif /*!defined(DLMS_IGNORE_MALLOC) */

int sr_initialize(gxServerReply *sr, unsigned char *data, uint16_t dataSize, gxByteBuffer *reply)
{
    /*Received data from the client.*/
    sr->data = data;
    /*Data size.*/
    sr->dataSize = dataSize;
    /*Server reply for the client.*/
    sr->reply = reply;
    /*Is GBT streaming in progress.*/
    sr->moreData = DLMS_DATA_REQUEST_TYPES_NONE;
    /*GBT Message count to send.*/
    sr->gbtCount = 0;
    /*HDLC window count to send.*/
    sr->hdlcWindowCount = 0;
    /*Received command.*/
    sr->command = DLMS_COMMAND_NONE;
#ifndef DLMS_IGNORE_IEC
    /*Baudrate is changed when optical probe is used.*/
    sr->newBaudRate = 0;
#endif /*DLMS_IGNORE_IEC */
    return 0;
}

int svr_initialize(dlmsServerSettings *settings)
{
    uint16_t pos;
    int ret;
    gxObject *associationObject = NULL, *it;
    settings->initialized = 1;
    if (settings->base.maxPduSize < 64)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &it)) != 0)
        {
            return ret;
        }
        if (memcmp(it->logicalName, EMPTY_LN, sizeof(EMPTY_LN)) == 0)
        {
            /*Invalid Logical Name. */
            return DLMS_ERROR_CODE_INVALID_LOGICAL_NAME;
        }
        if (it->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME && !settings->base.useLogicalNameReferencing)
        {
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
            objectArray *list = &((gxAssociationShortName *)it)->objectList;
            if (list->size == 0)
            {
                svr_copyAssociationView(list, &settings->base.objects);
            }
            associationObject = it;
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
        }
        else if (it->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME &&
                 settings->base.useLogicalNameReferencing)
        {
#if !defined(DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME) && !defined(DLMS_IGNORE_MALLOC)
            gxAssociationLogicalName *ln = (gxAssociationLogicalName *)it;
            objectArray *list = &ln->objectList;
            if (list->size == 0)
            {
                svr_copyAssociationView(list, &settings->base.objects);
            }
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
            associationObject = it;
        }
    }
    if (associationObject == NULL)
    {
#ifndef DLMS_IGNORE_MALLOC
        objectArray *list;
        if (settings->base.useLogicalNameReferencing)
        {
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
            gxAssociationLogicalName *ln;
            if ((ret = cosem_createObject(DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME, (gxObject **)&ln)) != 0)
            {
                return ret;
            }
            list = &((gxAssociationLogicalName *)ln)->objectList;
            oa_push(&settings->base.objects, (gxObject *)ln);
            /*Add object to released objects list. */
            ret = oa_push(&settings->base.releasedObjects, (gxObject *)ln);
            oa_copy(list, &settings->base.objects);
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
        }
        else
        {
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
            gxAssociationShortName *it2;
            if ((ret = cosem_createObject(DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME, (gxObject **)&it2)) != 0)
            {
                return ret;
            }
            list = &((gxAssociationShortName *)it2)->objectList;
            oa_push(&settings->base.objects, (gxObject *)it2);
            oa_copy(list, &settings->base.objects);
            /*Add object to released objects list. */
            ret = oa_push(&settings->base.releasedObjects, (gxObject *)it2);
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
        }
#else
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif /*DLMS_IGNORE_MALLOC */
    }
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
    /* Arrange items by Short Name. */
    if (!settings->base.useLogicalNameReferencing)
    {
        return svr_updateShortNames(settings, 0);
    }
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
    return 0;
}

#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
int svr_updateShortNames(dlmsServerSettings *settings, unsigned char force)
{
    gxObject *it;
    uint16_t sn = 0xA0;
    uint16_t pos;
    int ret;
    unsigned char offset, count;
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, (gxObject **)&it)) != 0)
        {
            return ret;
        }
        if (it->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME ||
            it->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME)
        {
            continue;
        }
        /* Generate Short Name if not given. */
        if (force != 0 || it->shortName == 0)
        {
            it->shortName = sn;
            /* Add method index addresses. */
            if ((ret = dlms_getActionInfo((DLMS_OBJECT_TYPE)it->objectType, &offset, &count)) != 0)
            {
                return ret;
            }
            /* Newer class versions can extend beyond the legacy method range. */
            if (count != 0 && offset + 8 * count > 8 * obj_attributeCount(it))
            {
                sn += offset + (8 * count);
            }
            else
            {
                /* If there are no methods. */
                /* Add attribute index addresses. */
                sn += (uint16_t)(8 * obj_attributeCount(it));
            }
        }
        else
        {
            sn = (uint16_t)(it->shortName + (8 * obj_attributeCount(it)));
        }
    }
    return 0;
}
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */

static void svr_setInitialize(dlmsServerSettings *settings)
{
    settings->base.protocolVersion = 0;
#ifndef DLMS_IGNORE_HIGH_GMAC
#ifndef DLMS_IGNORE_MALLOC
    if (settings->base.cipher.dedicatedKey != NULL)
    {
        bb_clear(settings->base.cipher.dedicatedKey);
        gxfree(settings->base.cipher.dedicatedKey);
        settings->base.cipher.dedicatedKey = NULL;
    }
#else
    memset(settings->base.cipher.dedicatedKey, 0, 16);
#endif /*DLMS_IGNORE_MALLOC */
    memset(settings->base.sourceSystemTitle, 0, sizeof(settings->base.sourceSystemTitle));
#endif /*DLMS_IGNORE_HIGH_GMAC */
    trans_clear(&settings->transaction);
    settings->base.blockIndex = 1;
    settings->base.connected = DLMS_CONNECTION_STATE_NONE;
    settings->base.authentication = DLMS_AUTHENTICATION_NONE;
    settings->base.isAuthenticationRequired = 0;
#ifndef DLMS_IGNORE_HIGH_GMAC
    settings->base.cipher.security = DLMS_SECURITY_NONE;
#endif /*DLMS_IGNORE_HIGH_GMAC */
    bb_clear(&settings->base.ctoSChallenge);
    bb_clear(&settings->base.stoCChallenge);
}

void svr_reset(dlmsServerSettings *settings)
{
    svr_setInitialize(settings);
    resetFrameSequence(&settings->base);
    reply_clear2(&settings->info, 0);
    settings->base.serverAddress = 0;
    settings->base.clientAddress = 0;
    settings->dataReceived = 0;
    settings->frameReceived = 0;
}

static int svr_generateExceptionResponse(dlmsSettings *settings, DLMS_EXCEPTION_STATE_ERROR state, int error,
                                         gxByteBuffer *data)
{
    int ret;
    if (error == DLMS_ERROR_CODE_INVALID_COMMAND)
    {
        state = DLMS_EXCEPTION_STATE_ERROR_SERVICE_NOT_ALLOWED;
    }
    if ((ret = bb_setUInt8(data, DLMS_COMMAND_EXCEPTION_RESPONSE)) == 0 && (ret = bb_setUInt8(data, state)) == 0)
    {
        if (error == DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL)
        {
            if ((ret = bb_setUInt8(data, DLMS_EXCEPTION_SERVICE_ERROR_INVOCATION_COUNTER_ERROR)) == 0)
            {
#ifdef DLMS_COSEM_INVOCATION_COUNTER_SIZE64
                ret = bb_setUInt64(data, *settings->expectedInvocationCounter);
#else
                ret = bb_setUInt32(data, *settings->expectedInvocationCounter);
#endif /* DLMS_COSEM_INVOCATION_COUNTER_SIZE64 */
            }
        }
        else if (error == DLMS_ERROR_CODE_INVALID_COMMAND)
        {
            ret = bb_setUInt8(data, DLMS_EXCEPTION_SERVICE_ERROR_SERVICE_NOT_SUPPORTED);
        }
        else
        {
            ret = bb_setUInt8(data, DLMS_EXCEPTION_SERVICE_ERROR_DECIPHERING_ERROR);
        }
    }
#ifndef DLMS_IGNORE_HDLC
    if (ret == 0 && IS_HDLC(settings->interfaceType))
    {
        ret = dlms_addLLCBytes(settings, data);
    }
#endif /*DLMS_IGNORE_HDLC */
    return ret;
}

/* Discard provisional authentication without closing an established HDLC link. */
static void svr_clearAarqAuthentication(dlmsServerSettings *settings)
{
    settings->base.connected &= ~DLMS_CONNECTION_STATE_DLMS;
    settings->base.authentication = DLMS_AUTHENTICATION_NONE;
    settings->base.negotiatedConformance = DLMS_CONFORMANCE_NONE;
    bb_empty(&settings->base.password);
    bb_empty(&settings->base.ctoSChallenge);
    bb_empty(&settings->base.stoCChallenge);
#ifndef DLMS_IGNORE_HIGH_GMAC
    settings->base.cipher.security = DLMS_SECURITY_NONE;
#endif
#ifndef DLMS_IGNORE_HIGH_GMAC
#ifndef DLMS_IGNORE_MALLOC
    if (settings->base.cipher.dedicatedKey != NULL)
    {
        bb_clear(settings->base.cipher.dedicatedKey);
        gxfree(settings->base.cipher.dedicatedKey);
        settings->base.cipher.dedicatedKey = NULL;
    }
#else
    memset(settings->base.cipher.dedicatedKey, 0, sizeof(settings->base.cipher.dedicatedKey));
#endif
#endif
    memset(settings->base.sourceSystemTitle, 0, sizeof(settings->base.sourceSystemTitle));
}

/**
 * Parse an AARQ and generate an AARE response.
 *
 * Rejected requests leave the DLMS connection inactive. Accepted HLS requests
 * leave the association pending until authentication completes.
 * @param settings Server state and communication buffers.
 * @param data Request buffer, replaced with the AARE on successful generation.
 * @return Zero if an AARE was generated, including a rejection, or an error code.
 */
static int svr_HandleAarqRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    DLMS_ASSOCIATION_RESULT result;
    unsigned char diagnostic;
    unsigned char command = 0;
    int ret;
    unsigned char ERROR_BUFF[4];
    gxByteBuffer error;
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    gxAssociationLogicalName *association = NULL;
#endif
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    /* Retire only this session's active/pending AA before parsing changes its
     * lookup context. A fresh session may share the same configured objects. */
    if (settings->base.useLogicalNameReferencing &&
        ((settings->base.connected & DLMS_CONNECTION_STATE_DLMS) != 0 ||
         settings->base.authentication > DLMS_AUTHENTICATION_LOW))
    {
        gxValueEventArg e;
        ve_init(&e);
        oa_findByLN(&settings->base.objects, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME,
                    DEFAULT_ASSOCIATION, (gxObject **)&association);
        if (association == NULL)
        {
            svr_findObject(&settings->base, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME,
                           0, (unsigned char *)DEFAULT_ASSOCIATION, &e);
            association = (gxAssociationLogicalName *)e.target;
        }
        if (association != NULL)
        {
            association->associationStatus = DLMS_ASSOCIATION_STATUS_NON_ASSOCIATED;
        }
        association = NULL;
    }
#endif
    BB_ATTACH(error, ERROR_BUFF, 0);
    settings->base.serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
    svr_clearAarqAuthentication(settings);

    /* Reset settings for wrapper and PDU. */
    if (settings->base.interfaceType == DLMS_INTERFACE_TYPE_WRAPPER ||
        settings->base.interfaceType == DLMS_INTERFACE_TYPE_PDU)
    {
        svr_setInitialize(settings);
    }
#ifndef DLMS_IGNORE_HIGH_GMAC
    else
    {
        /* A new AARQ always starts a new association. The old association and its authentication level must not survive. */
    }
#endif
    /*If client is not called SNRM. */
#ifndef DLMS_IGNORE_HDLC
    if (IS_HDLC(settings->base.interfaceType) && (settings->base.connected & DLMS_CONNECTION_STATE_HDLC) == 0)
    {
        return DLMS_ERROR_CODE_REJECTED;
    }
#endif /*DLMS_IGNORE_HDLC */
    ret = apdu_parsePDU(&settings->base, data, &result, &diagnostic, &command);
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    /* Resolve the association using the parsed client and authentication.
     * Authorization remains inactive until an accepted AARE is generated. */
    if (ret == 0 && settings->base.useLogicalNameReferencing)
    {
        ret = oa_findByLN(&settings->base.objects, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME, DEFAULT_ASSOCIATION,
                          (gxObject **)&association);
        if (ret != 0)
        {
            svr_clearAarqAuthentication(settings);
            return ret;
        }
        if (association == NULL)
        {
            gxValueEventArg e;
            ve_init(&e);
            svr_findObject(&settings->base, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME, 0, (unsigned char*) DEFAULT_ASSOCIATION, &e);
            association = (gxAssociationLogicalName *)e.target;
        }
        if (association != NULL)
        {
            association->associationStatus = DLMS_ASSOCIATION_STATUS_NON_ASSOCIATED;
        }
        else if (result == DLMS_ASSOCIATION_RESULT_ACCEPTED && diagnostic == DLMS_SOURCE_DIAGNOSTIC_NONE)
        {
            /* The application could not resolve a current association for
             * this partner/mechanism. Do not accept an unbound AA merely
             * because the authentication callback permits public access. */
            result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
            diagnostic = settings->base.authentication == DLMS_AUTHENTICATION_NONE
                ? DLMS_SOURCE_DIAGNOSTIC_AUTHENTICATION_MECHANISM_NAME_REQUIRED
                : DLMS_SOURCE_DIAGNOSTIC_AUTHENTICATION_MECHANISM_NAME_NOT_RECOGNISED;
        }
    }
#endif
#ifdef DLMS_DEBUG
    svr_notifyTrace(GET_STR_FROM_EEPROM("parsePDU"), ret);
#endif /*DLMS_DEBUG */
    bb_clear(data);
    if (ret == DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL || ret == DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR ||
        ret == DLMS_ERROR_CODE_INVALID_SECURITY_SUITE)
    {
        svr_clearAarqAuthentication(settings);
        return ret;
    }
    else if (ret == 0 && result == DLMS_ASSOCIATION_RESULT_ACCEPTED)
    {
        if (settings->base.dlmsVersionNumber < 6)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid DLMS version number."), DLMS_INITIATE_DLMS_VERSION_TOO_LOW);
#endif /*DLMS_DEBUG */
            result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
            diagnostic = DLMS_SOURCE_DIAGNOSTIC_NO_REASON_GIVEN;
            bb_setUInt8(&error, 0xE);
            bb_setUInt8(&error, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR);
            bb_setUInt8(&error, DLMS_SERVICE_ERROR_INITIATE);
            bb_setUInt8(&error, DLMS_INITIATE_DLMS_VERSION_TOO_LOW);
            settings->base.dlmsVersionNumber = 6;
        }
        else if (settings->base.maxPduSize < 64)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("Max PDU size is too short."), DLMS_INITIATE_PDU_SIZE_TOOSHORT);
#endif /*DLMS_DEBUG */
            result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
            diagnostic = DLMS_SOURCE_DIAGNOSTIC_NO_REASON_GIVEN;
            bb_setUInt8(&error, 0xE);
            bb_setUInt8(&error, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR);
            bb_setUInt8(&error, DLMS_SERVICE_ERROR_INITIATE);
            bb_setUInt8(&error, DLMS_INITIATE_PDU_SIZE_TOOSHORT);
            settings->base.maxPduSize = 64;
        }
        else if (settings->base.negotiatedConformance == 0)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid negotiated conformance."),
                            DLMS_INITIATE_INCOMPATIBLE_CONFORMANCE);
#endif /*DLMS_DEBUG */
            result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
            diagnostic = DLMS_SOURCE_DIAGNOSTIC_NO_REASON_GIVEN;
            bb_setUInt8(&error, 0xE);
            bb_setUInt8(&error, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR);
            bb_setUInt8(&error, DLMS_SERVICE_ERROR_INITIATE);
            bb_setUInt8(&error, DLMS_INITIATE_INCOMPATIBLE_CONFORMANCE);
        }
        else if (diagnostic != DLMS_SOURCE_DIAGNOSTIC_NONE)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("Connection rejected."), -1);
#endif /*DLMS_DEBUG */
            result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
            diagnostic = DLMS_SOURCE_DIAGNOSTIC_APPLICATION_CONTEXT_NAME_NOT_SUPPORTED;
        }
        else
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("svr_validateAuthentication."), 0);
#endif /*DLMS_DEBUG */
            diagnostic = svr_validateAuthentication(settings, settings->base.authentication, &settings->base.password);
            if (diagnostic != DLMS_SOURCE_DIAGNOSTIC_NONE)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("Connection rejected."), -1);
#endif /*DLMS_DEBUG */
                svr_invalidConnection(settings);
                result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
            }
            else if (settings->base.authentication > DLMS_AUTHENTICATION_LOW)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("High authentication is used."), 0);
#endif /*DLMS_DEBUG */
                /* If High authentication is used. */
                result = DLMS_ASSOCIATION_RESULT_ACCEPTED;
                diagnostic = DLMS_SOURCE_DIAGNOSTIC_AUTHENTICATION_REQUIRED;
            }
        }
        /* Generate AARE packet. */
        if (result == DLMS_ASSOCIATION_RESULT_ACCEPTED && settings->base.authentication > DLMS_AUTHENTICATION_LOW &&
            settings->base.customChallenges == 0)
        {
            /* If High authentication is used. */
            if ((ret = dlms_generateChallenge(settings->base.authentication, &settings->base.stoCChallenge)) != 0)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("generateChallenge "), ret);
#endif /*DLMS_DEBUG */
                bb_clear(&error);
                svr_clearAarqAuthentication(settings);
                return ret;
            }
            if (settings->base.useLogicalNameReferencing)
            {
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
                gxAssociationLogicalName *it;
                unsigned char ln[] = {0, 0, 40, 0, 0, 255};
                if ((ret = oa_findByLN(&settings->base.objects, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME, ln,
                                       (gxObject **)&it)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("oa_findByLN "), ret);
#endif /*DLMS_DEBUG */
                    svr_clearAarqAuthentication(settings);
                    return ret;
                }
                if (it == NULL)
                {
                    gxValueEventArg e;
                    ve_init(&e);
                    svr_findObject(&settings->base, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME, 0, ln, &e);
                    it = (gxAssociationLogicalName *)e.target;
                }
                if (it != NULL)
                {
#ifndef DLMS_IGNORE_HIGH_GMAC
                    if (GX_PRUNING_SECURITY(settings) == DLMS_SECURITY_NONE)
#endif /*DLMS_IGNORE_HIGH_GMAC */
                    {
                        it->applicationContextName.contextId = DLMS_APPLICATION_CONTEXT_NAME_LOGICAL_NAME;
                    }
#ifndef DLMS_IGNORE_HIGH_GMAC
                    else
                    {
                        it->applicationContextName.contextId =
                            DLMS_APPLICATION_CONTEXT_NAME_LOGICAL_NAME_WITH_CIPHERING;
                    }
#endif /*DLMS_IGNORE_HIGH_GMAC */
                    it->authenticationMechanismName.mechanismId = settings->base.authentication;
                    if (it->userList.size != 0)
                    {
                        unsigned char found = 0;
                        uint16_t pos;
#ifndef DLMS_IGNORE_MALLOC
                        gxKey2 *user;
#else
                        gxUser *user;
#endif /*DLMS_IGNORE_MALLOC */
                        /*If user list is used and the client is not send the user ID. */
                        if (settings->base.userId != -1)
                        {
                            for (pos = 0; pos != it->userList.size; ++pos)
                            {
#ifndef DLMS_IGNORE_MALLOC
                                if ((ret = arr_getByIndex(&it->userList, pos, (void **)&user)) != 0)
                                {
                                    break;
                                }
                                if (user->key == settings->base.userId)
                                {
                                    found = 1;
                                    break;
                                }
#else
                                if ((ret = arr_getByIndex(&it->userList, pos, (void **)&user, sizeof(gxUser))) != 0)
                                {
                                    break;
                                }
                                if (user->id == settings->base.userId)
                                {
                                    found = 1;
                                    break;
                                }
#endif /*DLMS_IGNORE_MALLOC */
                            }
                        }
                        if (!found)
                        {
#ifdef DLMS_DEBUG
                            svr_notifyTrace(GET_STR_FROM_EEPROM("Permanent rejected."), -1);
#endif /*DLMS_DEBUG */
                            result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
                            diagnostic = DLMS_SOURCE_DIAGNOSTIC_NO_REASON_GIVEN;
                            bb_setUInt8(&error, 0xE);
                            bb_setUInt8(&error, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR);
                            bb_setUInt8(&error, DLMS_SERVICE_ERROR_INITIATE);
                            bb_setUInt8(&error, DLMS_INITIATE_OTHER);
                        }
                    }
                }
                else
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("Association logical name not found. "), -1);
#endif /*DLMS_DEBUG */
                }
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
            }
        }
        else if (result == DLMS_ASSOCIATION_RESULT_ACCEPTED)
        {
            if (settings->base.useLogicalNameReferencing)
            {
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
                gxAssociationLogicalName *it;
                unsigned char ln[] = {0, 0, 40, 0, 0, 255};
                if ((ret = oa_findByLN(&settings->base.objects, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME, ln,
                                       (gxObject **)&it)) != 0)
                {
                    svr_clearAarqAuthentication(settings);
                    return ret;
                }
                if (it == NULL)
                {
                    gxValueEventArg e;
                    ve_init(&e);
                    svr_findObject(&settings->base, DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME, 0, ln, &e);
                    it = (gxAssociationLogicalName *)e.target;
                }
                if (it != NULL)
                {
#ifndef DLMS_IGNORE_HIGH_GMAC
                    if (GX_PRUNING_SECURITY(settings) == DLMS_SECURITY_NONE)
#endif /*DLMS_IGNORE_HIGH_GMAC */
                    {
                        it->applicationContextName.contextId = DLMS_APPLICATION_CONTEXT_NAME_LOGICAL_NAME;
                    }
#ifndef DLMS_IGNORE_HIGH_GMAC
                    else
                    {
                        it->applicationContextName.contextId =
                            DLMS_APPLICATION_CONTEXT_NAME_LOGICAL_NAME_WITH_CIPHERING;
                    }
#endif /*DLMS_IGNORE_HIGH_GMAC */
                    it->authenticationMechanismName.mechanismId = settings->base.authentication;
                }
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
            }
        }
    }
    else if (diagnostic == DLMS_SOURCE_DIAGNOSTIC_NONE)
    {
#ifdef DLMS_DEBUG
        svr_notifyTrace(GET_STR_FROM_EEPROM("Permanent rejected."), -1);
#endif /*DLMS_DEBUG */
        result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
        diagnostic = DLMS_SOURCE_DIAGNOSTIC_NO_REASON_GIVEN;
        bb_setUInt8(&error, 0xE);
        bb_setUInt8(&error, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR);
        bb_setUInt8(&error, DLMS_SERVICE_ERROR_INITIATE);
        bb_setUInt8(&error, DLMS_INITIATE_OTHER);
    }
    if (ret != 0 || result != DLMS_ASSOCIATION_RESULT_ACCEPTED)
    {
        settings->base.connected &= ~DLMS_CONNECTION_STATE_DLMS;
    }
#ifndef DLMS_IGNORE_HDLC
    if (IS_HDLC(settings->base.interfaceType))
    {
        dlms_addLLCBytes(&settings->base, data);
    }
#endif /*DLMS_IGNORE_HDLC */
    ret = apdu_generateAARE(&settings->base, data, result, diagnostic, &error, NULL, command);
#ifdef DLMS_DEBUG
    svr_notifyTrace(GET_STR_FROM_EEPROM("apdu_generateAARE."), ret);
#endif /*DLMS_DEBUG */
    bb_clear(&error);
    /* Generating a rejection AARE also returns zero. The association result
     * must authorize the connection or the pending HLS exchange. */
    if (ret == 0 && result == DLMS_ASSOCIATION_RESULT_ACCEPTED)
    {
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
        if (association != NULL)
        {
            association->associationStatus = settings->base.authentication > DLMS_AUTHENTICATION_LOW
                                                 ? DLMS_ASSOCIATION_STATUS_ASSOCIATION_PENDING
                                                 : DLMS_ASSOCIATION_STATUS_ASSOCIATED;
        }
#endif
        if (settings->base.authentication <= DLMS_AUTHENTICATION_LOW)
        {
            settings->base.connected |= DLMS_CONNECTION_STATE_DLMS;
            svr_connected(settings);
        }
    }
    else
    {
        /* The parsed mechanism/challenges are needed to encode the AARE, but
         * cannot authorize a pending HLS action after a rejection or failure. */
        svr_clearAarqAuthentication(settings);
    }
    return ret;
}

/**
 * Parse SNRM Request. If server do not accept client empty byte array is
 * returned.
 *
 * @return Returns returned UA packet.
 */
static int svr_handleSnrmRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    int ret;
    unsigned char len;
    uint16_t clientAddress;
    uint32_t serverAddress;
#ifndef DLMS_IGNORE_HIGH_GMAC
    DLMS_SECURITY security;
#endif
    /*Initialize default settings. */
    settings->base.serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    if (settings->hdlc != NULL)
    {
        settings->base.maxInfoRX = settings->hdlc->maximumInfoLengthReceive;
        settings->base.maxInfoTX = settings->hdlc->maximumInfoLengthTransmit;
        settings->base.windowSizeRX = settings->hdlc->windowSizeReceive;
        settings->base.windowSizeTX = settings->hdlc->windowSizeTransmit;
    }
    else
#endif
    {
        settings->base.maxInfoRX = DEFAULT_MAX_INFO_RX;
        settings->base.maxInfoTX = DEFAULT_MAX_INFO_TX;
        settings->base.windowSizeRX = DEFAULT_MAX_WINDOW_SIZE_RX;
        settings->base.windowSizeTX = DEFAULT_MAX_WINDOW_SIZE_TX;
    }
    if ((ret = dlms_parseSnrmUaResponse(&settings->base, data)) != 0)
    {
        return ret;
    }
    bb_clear(data);
#ifndef DLMS_IGNORE_HIGH_GMAC
    security = settings->base.cipher.security;
#endif
    serverAddress = settings->base.serverAddress;
    clientAddress = settings->base.clientAddress;
    svr_reset(settings);
#ifndef DLMS_IGNORE_HIGH_GMAC
    settings->base.cipher.security = security;
#endif
    settings->base.serverAddress = serverAddress;
    settings->base.clientAddress = clientAddress;
    bb_setUInt8(data, 0x81); /* FromatID */
    bb_setUInt8(data, 0x80); /* GroupID */
    bb_setUInt8(data, 0);    /* Length */
    bb_setUInt8(data, HDLC_INFO_MAX_INFO_TX);
    dlms_appendHdlcParameter(data, settings->base.maxInfoTX);

    bb_setUInt8(data, HDLC_INFO_MAX_INFO_RX);
    dlms_appendHdlcParameter(data, settings->base.maxInfoRX);

    bb_setUInt8(data, HDLC_INFO_WINDOW_SIZE_TX);
    bb_setUInt8(data, 4);
    bb_setUInt32(data, settings->base.windowSizeTX);

    bb_setUInt8(data, HDLC_INFO_WINDOW_SIZE_RX);
    bb_setUInt8(data, 4);
    bb_setUInt32(data, settings->base.windowSizeRX);

    len = (unsigned char)(data->size - 3);
    /* Update length. */
    bb_setUInt8ByIndex(data, 2, len);
    return 0;
}

/**
 * Generates disconnect request.
 *
 * @return Disconnect request.
 */
static int svr_generateDisconnectRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    int ret, len;
    /*Initialize default settings. */
    settings->base.serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
    if (settings->base.interfaceType == DLMS_INTERFACE_TYPE_WRAPPER)
    {
        bb_setUInt8(data, 0x63);
        ret = bb_setUInt8(data, 0x0);
    }
    else
    {
        bb_setUInt8(data, 0x81); /* FromatID */
        bb_setUInt8(data, 0x80); /* GroupID */
        bb_setUInt8(data, 0);    /* Length */

        bb_setUInt8(data, HDLC_INFO_MAX_INFO_TX);
        dlms_appendHdlcParameter(data, settings->base.maxInfoTX);

        bb_setUInt8(data, HDLC_INFO_MAX_INFO_RX);
        dlms_appendHdlcParameter(data, settings->base.maxInfoRX);

        bb_setUInt8(data, HDLC_INFO_WINDOW_SIZE_TX);
        bb_setUInt8(data, 4);
        bb_setUInt32(data, settings->base.windowSizeTX);

        bb_setUInt8(data, HDLC_INFO_WINDOW_SIZE_RX);
        bb_setUInt8(data, 4);
        bb_setUInt32(data, settings->base.windowSizeRX);

        len = data->size - 3;
        /* Update length. */
        ret = bb_setUInt8ByIndex(data, 2, (unsigned char)len);
    }
    return ret;
}

/*Add PDU to frame. */
static int dlms_addFrame(dlmsSettings *settings, DLMS_COMMAND command, gxByteBuffer *data, gxByteBuffer *reply)
{
    int ret;
    switch (settings->interfaceType)
    {
#ifndef DLMS_IGNORE_HDLC
    case DLMS_INTERFACE_TYPE_HDLC:
    case DLMS_INTERFACE_TYPE_HDLC_WITH_MODE_E:
    {
        unsigned char frame = 0;
        if (command == DLMS_COMMAND_UA)
        {
            frame = (unsigned char)DLMS_COMMAND_UA;
        }
        if ((ret = dlms_getHdlcFrame(settings, frame, data, reply)) != 0)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("getHdlcFrame failed. "), ret);
#endif /*DLMS_DEBUG */
        }
    }
    break;
#endif /*DLMS_IGNORE_HDLC */
#ifndef DLMS_IGNORE_WRAPPER
    case DLMS_INTERFACE_TYPE_WRAPPER:
        if ((ret = dlms_getWrapperFrame(settings, command, data, reply)) != 0)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("dlms_getWrapperFrame failed. "), ret);
#endif /*DLMS_DEBUG */
        }
        break;
#endif /*DLMS_IGNORE_WRAPPER */
#ifndef DLMS_IGNORE_PLC
    case DLMS_INTERFACE_TYPE_PLC:
    case DLMS_INTERFACE_TYPE_PLC_HDLC:
        ret = dlms_getMacFrame(settings, 0, 0, data, reply);
        break;
#endif /*DLMS_IGNORE_PLC */
    case DLMS_INTERFACE_TYPE_PDU:
        ret = bb_set2(reply, data, 0, bb_size(data));
        break;
    default:
#ifdef DLMS_DEBUG
        svr_notifyTrace(GET_STR_FROM_EEPROM("Unknown frame type. "), -1);
#endif /*DLMS_DEBUG */
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

static int svr_reportError(dlmsServerSettings *settings, DLMS_COMMAND command, DLMS_ERROR_CODE error,
                           gxByteBuffer *reply)
{
    int ret;
    DLMS_COMMAND cmd;
    gxByteBuffer data;
    switch (command)
    {
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
    case DLMS_COMMAND_READ_REQUEST:
        cmd = DLMS_COMMAND_READ_RESPONSE;
        break;
    case DLMS_COMMAND_WRITE_REQUEST:
        cmd = DLMS_COMMAND_WRITE_RESPONSE;
        break;
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
    case DLMS_COMMAND_GET_REQUEST:
        cmd = DLMS_COMMAND_GET_RESPONSE;
        break;
    case DLMS_COMMAND_SET_REQUEST:
        cmd = DLMS_COMMAND_SET_RESPONSE;
        break;
    case DLMS_COMMAND_METHOD_REQUEST:
        cmd = DLMS_COMMAND_METHOD_RESPONSE;
        break;
    default:
        if (settings->info.encryptedCommand != 0)
        {
            /*Do nothing if ciphered content is invalid. */
            return 0;
        }
        else
        {
            /* Return HW error and close connection. */
            cmd = DLMS_COMMAND_NONE;
        }
        break;
    }
    BYTE_BUFFER_INIT(&data);
    if (settings->base.useLogicalNameReferencing)
    {
        gxLNParameters p;
        params_initLN(&p, &settings->base, 0, cmd, 1, NULL, NULL, error, GX_PRUNING_ERROR_COMMAND(settings), 0, 0);
        ret = dlms_getLNPdu(&p, &data);
        if (ret != 0)
        {
            bb_clear(&data);
            return ret;
        }
    }
    else
    {
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
        gxSNParameters p;
        gxByteBuffer bb;
        BYTE_BUFFER_INIT(&bb);
        bb_setUInt8(&bb, error);
        params_initSN(&p, &settings->base, cmd, 1, 1, NULL, &bb, settings->info.encryptedCommand);
        p.lastBlock = 1;
        ret = dlms_getSNPdu(&p, &data);
        bb_clear(&bb);
        if (ret != 0)
        {
            bb_clear(&data);
            return ret;
        }
#else
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
    }
    ret = dlms_addFrame(&settings->base, command, &data, reply);
    bb_clear(&data);
    return ret;
}

#ifndef DLMS_IGNORE_SET
static int svr_handleSetRequest2(dlmsServerSettings *settings, gxByteBuffer *data, unsigned char type,
                                 gxLNParameters *p)
{
    gxValueEventArg *e;
    gxValueEventCollection list;
    int ret;
    DLMS_OBJECT_TYPE ci;
    unsigned char ch;
    uint16_t tmp;
    unsigned char *ln = NULL;
#ifdef DLMS_IGNORE_MALLOC
    list = settings->transaction.targets;
    e = &list.data[0];
    ve_clear(e);
    list.size = 1;
#else
    e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
    ve_init(e);
    vec_init(&list);
    vec_push(&list, e);
#endif /*DLMS_IGNORE_MALLOC */

    if ((ret = bb_getUInt16(data, &tmp)) != 0)
    {
        vec_clear(&list);
        return ret;
    }
    ci = (DLMS_OBJECT_TYPE)tmp;
    if (bb_available(data) < 6)
    {
        vec_clear(&list);
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ln = data->data + data->position;
    data->position += 6;
    /* Attribute index. */
    if ((ret = bb_getUInt8(data, &e->index)) != 0)
    {
        vec_clear(&list);
        return ret;
    }
    /* Get Access Selection. */
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        vec_clear(&list);
        return ret;
    }
    if (type == DLMS_SET_COMMAND_TYPE_FIRST_DATABLOCK)
    {
        uint32_t blockNumber;
        uint16_t size;
        if ((ret = bb_getUInt8(data, &ch)) != 0)
        {
            vec_clear(&list);
            return ret;
        }
        p->multipleBlocks = ch == 0;
        ret = bb_getUInt32(data, &blockNumber);
        if (ret != 0)
        {
            vec_clear(&list);
            return ret;
        }
        if (blockNumber != settings->base.blockIndex)
        {
            vec_clear(&list);
            return DLMS_ERROR_CODE_DATA_BLOCK_NUMBER_INVALID;
        }
        ++settings->base.blockIndex;
        if (hlp_getObjectCount2(data, &size) != 0)
        {
            vec_clear(&list);
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        /*If received date is not what expected. */
        if (size != data->size - data->position)
        {
            vec_clear(&list);
            return DLMS_ERROR_CODE_DATA_BLOCK_UNAVAILABLE;
        }
    }
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    e->value.byteArr = data;
    e->value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
#else
    if (!p->multipleBlocks)
    {
        gxDataInfo di;
        di_init(&di);
        resetBlockIndex(&settings->base);
        ret = dlms_getData(data, &di, &e->value);
        /* A complete SET must not dispatch a partially decoded variant. */
        if (ret == 0 && !di.complete)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
#endif /*!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) \
        */
    if (ret == 0)
    {
        if ((ret = oa_findByLN(&settings->base.objects, ci, ln, &e->target)) == 0)
        {
            if (e->target == NULL)
            {
                ret = svr_findObject(&settings->base, ci, 0, ln, e);
            }
            if (ret == 0)
            {
                /* If target is unknown. */
                if (e->target == NULL)
                {
                    /* Device reports a undefined object. */
                    ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
                }
                else
                {
                    /* If write is denied. */
                    if (!(e->action ? svr_hasMethodAccess(settings, e->target, e->index)
                                    : svr_hasAttributeAccess(settings, e->target, e->index, DLMS_ACCESS_MODE_WRITE)))
                    {
                        /*Read Write denied. */
                        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
                    }
                    else
                    {
#ifdef DLMS_WRITE_MULTIPLE_DATABLOCKS
                        if (type == DLMS_SET_COMMAND_TYPE_FIRST_DATABLOCK &&
                            (ret = svr_clearPartialPDU(&settings->base, e->target, e->index)) != 0)
                        {
                            vec_clear(&list);
                            return ret;
                        }
                        ret = svr_storePartialPDU(&settings->base, e->target, e->index, data);
                        if (ret == DLMS_ERROR_CODE_FALSE)
                        {
#ifdef DLMS_IGNORE_MALLOC
                            settings->transaction.targets.size = 1;
                            bb_clear(data);
#else
                            bb_clear(&settings->transaction.data);
                            vec_clear(&settings->transaction.targets);
                            settings->transaction.targets = list;
                            var_clear(&e->value);
#endif /*DLMS_IGNORE_MALLOC */
#ifndef DLMS_IGNORE_MALLOC
                            bb_clear(data);
#endif /*DLMS_IGNORE_MALLOC */
                            svr_startLnTransaction(settings, DLMS_COMMAND_SET_REQUEST);
                            return DLMS_ERROR_CODE_OK;
                        }
                        ret = 0;
#endif /*DLMS_WRITE_MULTIPLE_DATABLOCKS */
                        svr_preWrite(&settings->base, &list);
                        if (p->multipleBlocks)
                        {
#ifdef DLMS_IGNORE_MALLOC
                            settings->transaction.targets.size = 1;
#else
                            bb_clear(&settings->transaction.data);
                            vec_clear(&settings->transaction.targets);
                            settings->transaction.targets = list;
                            var_clear(&e->value);
                            vec_init(&list);
                            if (!bb_isAttached(data))
                            {
                                ret = bb_set2(&settings->transaction.data, data, data->position,
                                              data->size - data->position);
                            }
#endif /*DLMS_IGNORE_MALLOC */
                            svr_startLnTransaction(settings, DLMS_COMMAND_SET_REQUEST);
                        }
                        if (ret == 0)
                        {
                            if (e->error != 0)
                            {
                                ret = e->error;
                            }
                            else if (!e->handled && !p->multipleBlocks)
                            {
                                ret = cosem_setValue(&settings->base, e);
                                if (ret != 0 && e->error == 0)
                                {
                                    e->error = ret;
                                }
                                svr_postWrite(&settings->base, &list);
                                if (e->error != 0)
                                {
                                    ret = e->error;
                                }
                            }
                        }
                    }
                }
            }
        }
        if (type == DLMS_SET_COMMAND_TYPE_NORMAL)
        {
            bb_clear(data);
        }
    }
#ifndef DLMS_IGNORE_MALLOC
    vec_clear(&list);
#endif /*DLMS_IGNORE_MALLOC */
    return ret;
}

static int svr_getTarget(dlmsServerSettings *settings, gxByteBuffer *data, gxByteBuffer *status, gxValueEventArg *e,
                         unsigned char seek)
{
    int ret;
    DLMS_OBJECT_TYPE ci;
    unsigned char ch;
    uint16_t tmp;
    unsigned char *ln = NULL;
    if ((ret = bb_getUInt16(data, &tmp)) != 0)
    {
        return ret;
    }
    ci = (DLMS_OBJECT_TYPE)tmp;
    if (bb_available(data) < 6)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ln = data->data + data->position;
    data->position += 6;
    /* Attribute index. */
    if ((ret = bb_getUInt8(data, &e->index)) == 0 &&
        /* Get Access Selection. */
        (ret = bb_getUInt8(data, &ch)) == 0)
    {
        if ((ret = oa_findByLN(&settings->base.objects, ci, ln, &e->target)) == 0)
        {
            if (e->target == NULL)
            {
                ret = svr_findObject(&settings->base, ci, 0, ln, e);
            }
            if (!seek)
            {
                if (ret == 0)
                {
                    /* If target is unknown. */
                    if (e->target == NULL)
                    {
                        /* Device reports a undefined object. */
                        bb_setUInt8(status, DLMS_ERROR_CODE_UNAVAILABLE_OBJECT);
                    }
                    else
                    {
                        /* If write is denied. */
                        if (!(e->action
                                  ? svr_hasMethodAccess(settings, e->target, e->index)
                                  : svr_hasAttributeAccess(settings, e->target, e->index, DLMS_ACCESS_MODE_WRITE)))
                        {
                            /*Read Write denied. */
                            bb_setUInt8(status, DLMS_ERROR_CODE_READ_WRITE_DENIED);
                        }
                        else
                        {
                            bb_setUInt8(status, DLMS_ERROR_CODE_OK);
                        }
                    }
                }
                else
                {
                    bb_setUInt8(status, DLMS_ERROR_CODE_UNAVAILABLE_OBJECT);
                }
            }
        }
    }
    return ret;
}

static int svr_handleSetRequestWithList(dlmsServerSettings *settings, gxByteBuffer *data, gxLNParameters *p)
{
    gxValueEventArg *e;
    gxValueEventCollection list;
    int ret;
    unsigned char ch;
    uint16_t pos, count, targetPos, tmp;
    gxByteBuffer status;
#ifdef DLMS_IGNORE_MALLOC
    unsigned char STATUS_BUFF[20];
#endif
    BYTE_BUFFER_INIT(&status);
#ifdef DLMS_IGNORE_MALLOC
    bb_attach(&status, STATUS_BUFF, 0, sizeof(STATUS_BUFF));
    list = settings->transaction.targets;
    list.size = 1;
    e = &list.data[0];
    ve_clear(e);
#else
    if ((ret = bb_capacity(&status, 10)) != 0)
    {
        return ret;
    }
    vec_init(&list);
    e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
    ve_init(e);
    vec_push(&list, e);
#endif /*DLMS_IGNORE_MALLOC     */
    if ((ret = hlp_getObjectCount2(data, &count)) == 0)
    {
        targetPos = (uint16_t)data->position;
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = svr_getTarget(settings, data, &status, e, 0)) != 0)
            {
                break;
            }
        }
        if (ret == 0 && (ret = hlp_getObjectCount2(data, &count)) == 0)
        {
            gxDataInfo di;
            for (pos = 0; pos != count; ++pos)
            {
                di_init(&di);
                resetBlockIndex(&settings->base);
                tmp = (uint16_t)data->position;
                /*Target must seek from the byte buffer. */
                data->position = targetPos;
                ret = svr_getTarget(settings, data, &status, e, 1);
                targetPos = (uint16_t)data->position;
                data->position = tmp;
                if (ret != 0)
                {
                    break;
                }
                /* Drop the previous item's value before parsing: a referenced
                 * value would otherwise be written through its pointer. */
                var_clear(&e->value);
                if ((e->value.vt & DLMS_DATA_TYPE_BYREF) != 0)
                {
                    e->value.llVal = 0;
                    e->value.pVal = NULL;
                    e->value.vt = DLMS_DATA_TYPE_NONE;
                }
                if ((ret = dlms_getData(data, &di, &e->value)) != 0)
                {
                    bb_setUInt8ByIndex(&status, pos, ret);
                }
                else if (!di.complete)
                {
                    /* The next item's boundary is unknown. */
                    ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                    break;
                }
                if (bb_getUInt8(&status, &ch) != 0 || ch != 0)
                {
                    continue;
                }
                /*Objects are invoked one at the time when malloc is not used. */
                /*This must be done because octet-strings cause problems. */
                svr_preWrite(&settings->base, &list);
                if (p->multipleBlocks)
                {
#ifdef DLMS_IGNORE_MALLOC
                    settings->transaction.targets.size = 1;
#else
                    bb_clear(&settings->transaction.data);
                    vec_clear(&settings->transaction.targets);
                    settings->transaction.targets = list;
                    var_clear(&e->value);
                    vec_init(&list);
                    if (!bb_isAttached(data))
                    {
                        ret = bb_set2(&settings->transaction.data, data, data->position, data->size - data->position);
                    }
#endif /*DLMS_IGNORE_MALLOC */
                    svr_startLnTransaction(settings, DLMS_COMMAND_SET_REQUEST);
                }
                if (ret == 0)
                {
                    if (e->error != 0)
                    {
                        bb_setUInt8ByIndex(&status, pos, e->error);
                    }
                    else if (!e->handled && !p->multipleBlocks)
                    {
                        ret = cosem_setValue(&settings->base, e);
                        if (ret != 0 && e->error == 0)
                        {
                            e->error = ret;
                            bb_setUInt8ByIndex(&status, pos, ret);
                        }
                        svr_postWrite(&settings->base, &list);
                        if (e->error != 0)
                        {
                            bb_setUInt8ByIndex(&status, pos, e->error);
                        }
                    }
                }
#ifndef DLMS_IGNORE_MALLOC
                var_clear(&e->value);
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
#ifndef DLMS_IGNORE_MALLOC
    vec_clear(&list);
#endif /*DLMS_IGNORE_MALLOC */
    bb_clear(data);
    p->status = 0xFF;
    hlp_setObjectCount(status.size, data);
    for (pos = 0; pos != status.size; ++pos)
    {
        bb_setUInt8(data, status.data[pos]);
    }
    bb_clear(&status);
    p->requestType = DLMS_SET_RESPONSE_TYPE_WITH_LIST;
    return ret;
}
#endif /*DLMS_IGNORE_SET */

#if !defined(DLMS_IGNORE_MALLOC) || defined(DLMS_WRITE_MULTIPLE_DATABLOCKS)
static int svr_hanleSetRequestWithDataBlock(dlmsServerSettings *settings, gxByteBuffer *data, gxLNParameters *p)
{
    int ret;
    uint32_t blockNumber;
    uint16_t size;
    unsigned char ch;
#ifdef DLMS_WRITE_MULTIPLE_DATABLOCKS
    gxValueEventArg *e;
#endif
    /* A continuation must never use stale targets from another service. */
    if (settings->transaction.command != DLMS_COMMAND_SET_REQUEST ||
        settings->transaction.targets.size != 1 || settings->transaction.targets.data == NULL)
    {
        return DLMS_ERROR_CODE_NO_LONG_SET_OR_WRITE_IN_PROGRESS;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (vec_getCapacity(&settings->transaction.targets) < 1 ||
        settings->transaction.targets.data[0].target == NULL)
#else
    if (settings->transaction.targets.data[0] == NULL ||
        settings->transaction.targets.data[0]->target == NULL)
#endif
    {
        return DLMS_ERROR_CODE_NO_LONG_SET_OR_WRITE_IN_PROGRESS;
    }
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
    p->multipleBlocks = ch == 0;
    if ((ret = bb_getUInt32(data, &blockNumber)) == 0)
    {
        if (blockNumber != settings->base.blockIndex)
        {
            ret = DLMS_ERROR_CODE_DATA_BLOCK_NUMBER_INVALID;
        }
        else
        {
            ++settings->base.blockIndex;
            if (hlp_getObjectCount2(data, &size) != 0)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else if (size != data->size - data->position)
            {
                ret = DLMS_ERROR_CODE_DATA_BLOCK_UNAVAILABLE;
            }
#ifdef DLMS_WRITE_MULTIPLE_DATABLOCKS
#ifdef DLMS_IGNORE_MALLOC
            e = &settings->transaction.targets.data[0];
#else
            ret = vec_getByIndex(&settings->transaction.targets, 0, &e);
#endif /*DLMS_IGNORE_MALLOC */
            if (ret == 0)
            {
#ifdef DLMS_WRITE_MULTIPLE_DATABLOCKS
                ret = svr_storePartialPDU(&settings->base, e->target, e->index, data);
                if (ret == DLMS_ERROR_CODE_FALSE)
#endif /*DLMS_WRITE_MULTIPLE_DATABLOCKS */
                {
#ifndef DLMS_IGNORE_MALLOC
                    bb_clear(data);
#endif /*DLMS_IGNORE_MALLOC */
#ifdef DLMS_WRITE_MULTIPLE_DATABLOCKS
                    ret = svr_getCompletePDU(&settings->base, e->target, e->index, data);
#ifdef DLMS_IGNORE_MALLOC
                    bb_clear(data);
#endif /*DLMS_IGNORE_MALLOC */
#endif /*DLMS_WRITE_MULTIPLE_DATABLOCKS */
                    if (ret == DLMS_ERROR_CODE_OK)
                    {
                        ret = cosem_setValue(&settings->base, e);
                    }
                    else if (ret == DLMS_ERROR_CODE_FALSE)
                    {
                        ret = DLMS_ERROR_CODE_OK;
                    }
                }
                /* If all data is received. */
                if (!p->multipleBlocks)
                {
                    trans_clear(&settings->transaction);
                    resetBlockIndex(&settings->base);
                }
                p->multipleBlocks = 1;
                return ret;
            }
#endif /*DLMS_WRITE_MULTIPLE_DATABLOCKS */
#if !defined(DLMS_IGNORE_MALLOC)
            if (ret == 0 &&
                (ret = bb_set2(&settings->transaction.data, data, data->position, data->size - data->position)) == 0)
            {
                /* If all data is received. */
                if (!p->multipleBlocks)
                {
                    gxDataInfo di;
                    gxValueEventArg *e = settings->transaction.targets.data[0];
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
                    gxByteBuffer *encoded = &settings->transaction.data;
                    uint32_t start = encoded->position;
                    /* The first block borrowed its input PDU. Decode the
                     * assembled value into a fresh, owned variant. */
                    var_init(&e->value);
#endif
                    di_init(&di);
                    ret = dlms_getData(&settings->transaction.data, &di, &e->value);
                    if (ret != 0)
                    {
                        return ret;
                    }
                    if (!di.complete)
                    {
                        trans_clear(&settings->transaction);
                        return DLMS_ERROR_CODE_UNMATCH_TYPE;
                    }
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
                    if (bb_available(encoded) != 0)
                    {
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                    var_clear(&e->value);
                    encoded->position = start;
                    e->value.byteArr = encoded;
                    e->value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
#endif
                    svr_preWrite(&settings->base, &settings->transaction.targets);
                    if (e->error != DLMS_ERROR_CODE_OK)
                    {
                        ret = e->error;
                    }
                    else if (!e->handled)
                    {
                        ret = cosem_setValue(&settings->base, e);
                        if (ret != 0 && e->error == DLMS_ERROR_CODE_OK)
                        {
                            e->error = ret;
                        }
                        svr_postWrite(&settings->base, &settings->transaction.targets);
                        if (e->error != DLMS_ERROR_CODE_OK)
                        {
                            ret = e->error;
                        }
                    }
                    trans_clear(&settings->transaction);
                    resetBlockIndex(&settings->base);
                }
            }
#endif /*!defined(DLMS_IGNORE_MALLOC) */
        }
    }
    p->multipleBlocks = 1;
    return ret;
}
#endif /*!defined(DLMS_IGNORE_MALLOC) || \
          defined(DLMS_WRITE_MULTIPLE_DATABLOCKS) */

/**
 * Generate confirmed service error.
 *
 * @param service
 *            Confirmed service error.
 * @param type
 *            Service error.
 * @param code
 *            code
 * @return
 */
static int svr_generateConfirmedServiceError(dlmsServerSettings *settings, DLMS_CONFIRMED_SERVICE_ERROR service,
                                             DLMS_SERVICE_ERROR type, unsigned char code, gxByteBuffer *data)
{
    bb_clear(data);
#ifndef DLMS_IGNORE_HDLC
    if (IS_HDLC(settings->base.interfaceType))
    {
        dlms_addLLCBytes(&settings->base, data);
    }
#endif /*DLMS_IGNORE_HDLC */
    bb_setUInt8(data, DLMS_COMMAND_CONFIRMED_SERVICE_ERROR);
    bb_setUInt8(data, service);
    bb_setUInt8(data, type);
    bb_setUInt8(data, code);
    return 0;
}

#ifndef DLMS_IGNORE_SET
static int svr_handleSetRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    gxLNParameters p;
    unsigned char invokeId, type;
    int ret;
    /* Get type. */
    if ((ret = bb_getUInt8(data, &type)) != 0)
    {
        return ret;
    }
    /* Get invoke ID and priority. */
    if ((ret = bb_getUInt8(data, &invokeId)) != 0)
    {
        return ret;
    }
    updateInvokeId(settings, invokeId);
    params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_SET_RESPONSE, type, NULL, data, 0,
                  settings->info.encryptedCommand, 0, 0);
    switch (type)
    {
    case DLMS_SET_COMMAND_TYPE_NORMAL:
    case DLMS_SET_COMMAND_TYPE_FIRST_DATABLOCK:
        ret = svr_handleSetRequest2(settings, data, type, &p);
        break;
    case DLMS_SET_COMMAND_TYPE_WITH_DATABLOCK:
#if defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_WRITE_MULTIPLE_DATABLOCKS)
        /*All data must fit to one PDU at the moment if malloc is not used. */
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
#else
        /* Set Request With Data Block */
        ret = svr_hanleSetRequestWithDataBlock(settings, data, &p);
#endif /*defined(DLMS_IGNORE_MALLOC) && \
          !defined(DLMS_WRITE_MULTIPLE_DATABLOCKS) */
        break;
    case DLMS_SET_COMMAND_TYPE_WITH_LIST:
        ret = svr_handleSetRequestWithList(settings, data, &p);
        break;
    default:
        p.requestType = 1;
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    if (ret != 0)
    {
        /* Access Error : Device reports Read-Write denied. */
        bb_clear(data);
        resetBlockIndex(&settings->base);
        /*If error is DLMS error code. */
        if (ret > 0 && ret <= DLMS_ERROR_CODE_OTHER_REASON)
        {
            p.status = ret;
        }
        else
        {
            p.status = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
        p.multipleBlocks = 0;
        p.requestType = 1;
    }
    else if (GX_PRUNING_BROADCAST(settings))
    {
        /*ACK is not send with broadcast. */
        return bb_clear(data);
    }
    return dlms_getLNPdu(&p, data);
}

#endif /*DLMS_IGNORE_SET */

/* Keep a serialized scalar snapshot separate from the response workspace. This
 * is the same transaction model used by the managed implementation; a static
 * server attaches bounded storage to transaction.data before serving reads. */
static unsigned char svr_snapshotOverlaps(gxByteBuffer *snapshot, gxByteBuffer *workspace)
{
    uintptr_t a = (uintptr_t)snapshot->data, b = (uintptr_t)workspace->data;
    if (snapshot->data == NULL || workspace->data == NULL || bb_getCapacity(snapshot) == 0 ||
        bb_getCapacity(workspace) == 0)
    {
        return 0;
    }
    return a <= b ? b - a < bb_getCapacity(snapshot) : a - b < bb_getCapacity(workspace);
}

#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
/* serialized == 2 denotes an immutable GBT APDU snapshot. Its first two bytes
 * retain the peer's last request block number for stable retransmissions. */
static int svr_gbtBlock(dlmsServerSettings *settings, gxByteBuffer *reply, unsigned char repeat)
{
    gxByteBuffer payload;
    gxByteBuffer *snapshot = &settings->transaction.data;
    uint16_t consumed, acknowledged;
    uint32_t offset;
    int ret;
    uint16_t limit = settings->base.maxPduSize;
    if (snapshot->size < 2 || settings->base.maxPduSize < 10 || settings->base.blockIndex > 65535UL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifndef DLMS_IGNORE_HDLC
    if (dlms_useHdlc(settings->base.interfaceType))
    {
        if (settings->base.maxInfoTX < 16)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (limit > settings->base.maxInfoTX - 6u)
        {
            limit = (uint16_t)(settings->base.maxInfoTX - 6u);
        }
    }
#endif
    acknowledged = (uint16_t)(((uint16_t)snapshot->data[0] << 8) | snapshot->data[1]);
    bb_attach(&payload, snapshot->data + 2, snapshot->size - 2, snapshot->size - 2);
    offset = repeat ? (settings->base.blockIndex - 1) * (limit - 9UL) : (uint32_t)snapshot->position - 2u;
    ret = dlms_getGbtBlock(&settings->base, &payload, offset, (uint16_t)settings->base.blockIndex, acknowledged, reply,
                           &consumed);
    if (ret == 0 && !repeat)
    {
        snapshot->position += consumed;
    }
    return ret;
}
static int svr_beginGbt(dlmsServerSettings *settings, gxByteBuffer *encoded, gxByteBuffer *reply)
{
    gxByteBuffer *snapshot = &settings->transaction.data;
    unsigned char prefix[2];
    int ret;
    if (encoded != snapshot)
    {
        if (svr_snapshotOverlaps(snapshot, encoded))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        bb_empty(snapshot);
        if ((ret = bb_set(snapshot, encoded->data, encoded->size)) != 0)
        {
            return ret;
        }
    }
#ifndef DLMS_IGNORE_HDLC
    if (dlms_useHdlc(settings->base.interfaceType) && snapshot->size != 0)
    {
        if (snapshot->size < 3)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        memmove(snapshot->data, snapshot->data + 3, snapshot->size - 3);
        snapshot->size -= 3;
    }
#endif
    prefix[0] = (unsigned char)(settings->info.blockNumber >> 8);
    prefix[1] = (unsigned char)settings->info.blockNumber;
    if ((ret = bb_insert(prefix, 2, snapshot, 0)) != 0)
    {
        return ret;
    }
    snapshot->position = 2;
    settings->transaction.serialized = 2;
    settings->transaction.command = DLMS_COMMAND_GENERAL_BLOCK_TRANSFER;
    settings->base.blockIndex = 1;
    return svr_gbtBlock(settings, reply, 0);
}
static int svr_gbtAcknowledgement(dlmsServerSettings *settings, gxByteBuffer *reply)
{
    uint16_t acknowledged = settings->info.blockNumberAck;
    if (settings->transaction.command != DLMS_COMMAND_GENERAL_BLOCK_TRANSFER || settings->transaction.serialized != 2)
    {
        return DLMS_ERROR_CODE_NO_LONG_GET_OR_READ_IN_PROGRESS;
    }
    if (acknowledged == settings->base.blockIndex)
    {
        if (settings->transaction.data.position == settings->transaction.data.size)
        {
            trans_clear(&settings->transaction);
            resetBlockIndex(&settings->base);
            bb_empty(reply);
            return 0;
        }
        ++settings->base.blockIndex;
        return svr_gbtBlock(settings, reply, 0);
    }
    if ((uint32_t)acknowledged + 1 == settings->base.blockIndex)
    {
        return svr_gbtBlock(settings, reply, 1);
    }
    return DLMS_ERROR_CODE_DATA_BLOCK_NUMBER_INVALID;
}

#endif
static int svr_serializedGetBlock(dlmsServerSettings *settings, gxByteBuffer *data, unsigned char invokeId)
{
    gxLNParameters p;
    gxByteBuffer empty;
    uint16_t budget;
    uint32_t remaining, count, position;
    int ret;
    BYTE_BUFFER_INIT(&empty);
    if ((ret = dlms_pduAvailable(&settings->base, &empty, &budget)) != 0 || budget == 0)
    {
        return ret != 0 ? ret : DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    position = settings->transaction.data.position;
    remaining = bb_available(&settings->transaction.data);
    count = remaining < budget ? remaining : budget;
    bb_empty(data);
    if ((ret = bb_set2(data, &settings->transaction.data, position, count)) != 0)
    {
        return ret;
    }
    params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_GET_RESPONSE, 2, NULL, data, DLMS_ERROR_CODE_OK,
                  settings->info.encryptedCommand, 1, count == remaining);
    ret = dlms_getLNPdu(&p, data);
    if (ret == 0)
    {
        settings->transaction.data.position = position + count;
        if (count == remaining)
        {
            trans_clear(&settings->transaction);
            resetBlockIndex(&settings->base);
        }
    }
    return ret;
}

static int svr_getRequestNormal(dlmsServerSettings *settings, gxByteBuffer *data, unsigned char invokeId)
{
    gxValueEventCollection *arr;
    uint16_t ci;
    gxValueEventArg *e;
    unsigned char index;
    int ret;
    unsigned char *ln;
    DLMS_ERROR_CODE status = DLMS_ERROR_CODE_OK;
    if (settings->transaction.serialized)
    {
        trans_clear(&settings->transaction);
    }
    resetBlockIndex(&settings->base);
    /* CI */
    if ((ret = bb_getUInt16(data, &ci)) != 0)
    {
        return ret;
    }
    if (bb_available(data) < 6)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ln = data->data + data->position;
    data->position += 6;
    /* Attribute Id */
    if ((ret = bb_getUInt8(data, &index)) != 0)
    {
        return ret;
    }
    if (index < 1)
    {
        /*Attribute0 Supported With Get is not supported. */
        return DLMS_ERROR_CODE_INVALID_COMMAND;
    }
    {

#ifdef DLMS_IGNORE_MALLOC
        arr = &settings->transaction.targets;
        if (arr->capacity == 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        e = &arr->data[0];
        ve_clear(e);
        arr->size = 1;
        e->value.byteArr = data;
        e->value.vt = DLMS_DATA_TYPE_OCTET_STRING;
#else
        gxValueEventCollection list;
        e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
        ve_init(e);
        e->value.byteArr = data;
        e->value.vt = DLMS_DATA_TYPE_OCTET_STRING;
        e->index = index;
        vec_init(&list);
        vec_push(&list, e);
        arr = &list;
#endif /*DLMS_IGNORE_MALLOC */
        e->index = index;
        /* Access selection */
        {
            unsigned char selection;
            if ((ret = bb_getUInt8(data, &selection)) != 0)
            {
#ifdef DLMS_IGNORE_MALLOC
                vec_clear(arr);
#endif /*DLMS_IGNORE_MALLOC */
                return ret;
            }
            if (selection != 0)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = bb_getUInt8(data, &e->selector)) != 0)
                {
                    vec_clear(arr);
                    return ret;
                }
                e->parameters.byteArr = data;
                e->parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
#else
                gxDataInfo di;
                di_init(&di);
                if ((ret = bb_getUInt8(data, &e->selector)) != 0 ||
                    (ret = dlms_getData(data, &di, &e->parameters)) != 0)
                {
                    vec_clear(arr);
                    return ret;
                }
                bb_clear(data);
#endif /*DLMS_IGNORE_MALLOC */
            }
            else
            {
                bb_clear(data);
            }
            ret = oa_findByLN(&settings->base.objects, (DLMS_OBJECT_TYPE)ci, ln, &e->target);
            if (ret != 0)
            {
                bb_clear(data);
#ifdef DLMS_IGNORE_MALLOC
                vec_clear(arr);
#endif /*DLMS_IGNORE_MALLOC */
                return ret;
            }
            if (e->target == NULL)
            {
                ret = svr_findObject(&settings->base, (DLMS_OBJECT_TYPE)ci, 0, ln, e);
            }
            if (e->target == NULL)
            {
                /* Access Error : Read write error must return  */
                /* or CTT APPL_DATA_LN_N1 sub test 2 fails. */
                status = DLMS_ERROR_CODE_READ_WRITE_DENIED;
            }
            else
            {
                if (!svr_hasAttributeAccess(settings, e->target, index, DLMS_ACCESS_MODE_READ))
                {
                    status = DLMS_ERROR_CODE_READ_WRITE_DENIED;
                }
                else
                {
                    /*Handle default Association LN read as a special case. */
                    if (ci == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME && index == 1 &&
                        memcmp(DEFAULT_ASSOCIATION, ln, 6) == 0)
                    {
                        e->byteArray = 1;
                        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                            (ret = bb_setUInt8(data, 6)) != 0 || (ret = bb_set(data, DEFAULT_ASSOCIATION, 6)) != 0)
                        {
#ifdef DLMS_IGNORE_MALLOC
                            vec_clear(arr);
#endif /*DLMS_IGNORE_MALLOC */
                            return ret;
                        }
                    }
                    else
                    {
                        svr_preRead(&settings->base, arr);
                        if (!e->handled)
                        {
                            if ((ret = cosem_getValue(&settings->base, e)) != 0)
                            {
                                status = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            }
                            svr_postRead(&settings->base, arr);
                        }
                    }
                    if (status == 0)
                    {
                        status = e->error;
                    }
                    if (status == 0)
                    {
#ifdef DLMS_IGNORE_MALLOC
                        if (e->value.vt != DLMS_DATA_TYPE_OCTET_STRING)
                        {
                            if ((ret = dlms_setData(data, e->value.vt, &e->value)) != 0)
                            {
                                status = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            }
                        }
#else
                        if (!e->byteArray)
                        {
                            if ((ret = dlms_setData(data, e->value.vt, &e->value)) != 0)
                            {
                                status = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            }
                        }
                        else if (!bb_isAttached(e->value.byteArr))
                        {
                            if ((ret = bb_set2(data, e->value.byteArr, 0, e->value.byteArr->size)) != 0)
                            {
                                status = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            }
                            var_clear(&e->value);
                        }
#endif /*DLMS_IGNORE_MALLOC */
                    }
                    else if (status != 0)
                    {
                        bb_clear(data);
                    }
                }
            }
            /*PDU is used for serialization. Set data type to none so size is not
             * changed. */
            if (e->byteArray || (e->value.vt == DLMS_DATA_TYPE_OCTET_STRING && bb_isAttached(e->value.byteArr)))
            {
                e->value.vt = DLMS_DATA_TYPE_NONE;
            }
            {
                unsigned char moreData = e->transactionEndIndex > e->transactionStartIndex;
                if (status == 0 && !moreData &&
                    (settings->base.negotiatedConformance & DLMS_CONFORMANCE_BLOCK_TRANSFER_WITH_GET_OR_READ) != 0 &&
                    (settings->base.negotiatedConformance & GX_DLMS_GBT_CONFORMANCE) == 0)
                {
                    gxByteBuffer empty;
                    uint16_t budget;
                    BYTE_BUFFER_INIT(&empty);
                    ret = dlms_pduAvailable(&settings->base, &empty, &budget);
                    if (ret == 0 && data->size > budget)
                    {
                        /* The snapshot must not alias either receive/send PDU workspace. */
                        if (svr_snapshotOverlaps(&settings->transaction.data, data) ||
                            svr_snapshotOverlaps(&settings->transaction.data, &settings->info.data) ||
                            svr_snapshotOverlaps(&settings->transaction.data, &settings->sendPdu) ||
                            svr_snapshotOverlaps(&settings->transaction.data, &settings->receivedData))
                        {
                            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                        }
                        else
                        {
                            bb_empty(&settings->transaction.data);
                            ret = bb_set2(&settings->transaction.data, data, 0, data->size);
                        }
                        if (ret == 0)
                        {
                            settings->transaction.data.position = 0;
                            settings->transaction.serialized = 1;
                            svr_startLnTransaction(settings, DLMS_COMMAND_GET_REQUEST);
                            e->transaction = 1;
                            ret = svr_serializedGetBlock(settings, data, invokeId);
                            if (ret == 0)
                            {
#ifndef DLMS_IGNORE_MALLOC
                                vec_clear(&settings->transaction.targets);
                                settings->transaction.targets = list;
                                vec_init(&list);
#endif
                            }
                            else
                            {
                                trans_clear(&settings->transaction);
                            }
                        }
#ifndef DLMS_IGNORE_MALLOC
                        vec_clear(arr);
#endif
                        return ret;
                    }
                }
                {
                    gxLNParameters p;
                    params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_GET_RESPONSE, 1, NULL, data, status,
                                  settings->info.encryptedCommand, moreData, !moreData);
                    ret = dlms_getLNPdu(&p, data);
                    if (e->transactionStartIndex != e->transactionEndIndex || data->size > settings->base.maxPduSize
#ifdef DLMS_IGNORE_MALLOC
                        || ((settings->base.interfaceType == DLMS_INTERFACE_TYPE_HDLC ||
                             settings->base.interfaceType == DLMS_INTERFACE_TYPE_HDLC_WITH_MODE_E) &&
                            data->size > settings->base.maxInfoTX)
#endif /*DLMS_IGNORE_MALLOC */
                    )
                    {
#ifndef DLMS_IGNORE_MALLOC
                        trans_clear(&settings->transaction);
                        settings->transaction.targets = list;
                        vec_init(&list);
                        if (!bb_isAttached(data))
                        {
                            ret =
                                bb_set2(&settings->transaction.data, data, data->position, data->size - data->position);
                        }
#endif /*DLMS_IGNORE_MALLOC */
                        e->transaction = 1;
                        svr_startLnTransaction(settings, DLMS_COMMAND_GET_REQUEST);
                    }
#ifndef DLMS_IGNORE_MALLOC
                    vec_clear(arr);
#endif /*DLMS_IGNORE_MALLOC */
                    return ret;
                }
            }
        }
    }
}

static int svr_getRequestNextDataBlock(dlmsServerSettings *settings, gxByteBuffer *data, unsigned char invokeId)
{
    gxValueEventArg *e;
    gxLNParameters p;
    unsigned char moreData;
    int ret;
    uint32_t index, pos;
#ifdef DLMS_IGNORE_MALLOC
    gxByteBuffer parameter_view;
    gxValueEventCollection args;
    unsigned char borrowed_parameters;
#endif
    /* Get block index. */
    if ((ret = bb_getUInt32(data, &index)) != 0)
    {
        return ret;
    }
    bb_clear(data);
    if (index != settings->base.blockIndex)
    {
        params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_GET_RESPONSE, 2, NULL, NULL,
                      DLMS_ERROR_CODE_DATA_BLOCK_NUMBER_INVALID, settings->info.encryptedCommand, 0, 0);
        return dlms_getLNPdu(&p, data);
    }
    else
    {
        ++settings->base.blockIndex;
        if (settings->transaction.command == DLMS_COMMAND_GET_REQUEST && settings->transaction.serialized)
        {
            return svr_serializedGetBlock(settings, data, invokeId);
        }
        params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_GET_RESPONSE, 2, NULL, data, DLMS_ERROR_CODE_OK,
                      settings->info.encryptedCommand, 1, 1);
        /* If transaction is not in progress. */
        if (settings->transaction.command == DLMS_COMMAND_NONE)
        {
            p.status = DLMS_ERROR_CODE_NO_LONG_GET_OR_READ_IN_PROGRESS;
        }
        else
        {
#ifndef DLMS_IGNORE_MALLOC
            bb_set2(data, &settings->transaction.data, 0, settings->transaction.data.size);
            bb_clear(&settings->transaction.data);
#endif /*DLMS_IGNORE_MALLOC */
            moreData = 0;
            /* If there is multiple blocks on the buffer. */
            /* This might happen when Max PDU size is very small. */
            if (data->size < settings->base.maxPduSize)
            {
                for (pos = 0; pos != settings->transaction.targets.size; ++pos)
                {
                    if ((ret = vec_getByIndex(&settings->transaction.targets, pos, &e)) != 0)
                    {
                        break;
                    }
                    e->value.byteArr = data;
                    e->value.vt = DLMS_DATA_TYPE_OCTET_STRING;
#ifdef DLMS_IGNORE_MALLOC
                    borrowed_parameters = e->parameters.vt == DLMS_DATA_TYPE_NONE &&
                        e->parameters.size != 0;
                    if (borrowed_parameters)
                    {
                        bb_attach(&parameter_view, (unsigned char *)e->parameters.pVal,
                                  e->parameters.size, e->parameters.size);
                        e->parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
                        e->parameters.byteArr = &parameter_view;
                    }
                    vec_attach(&args, e, 1, 1);
                    svr_preRead(&settings->base, &args);
#else
                    svr_preRead(&settings->base, &settings->transaction.targets);
#endif
                    if (!e->handled)
                    {
                        if ((ret = cosem_getValue(&settings->base, e)) != 0)
                        {
                            p.status = DLMS_ERROR_CODE_HARDWARE_FAULT;
                        }
#ifdef DLMS_IGNORE_MALLOC
                        svr_postRead(&settings->base, &args);
#else
                        svr_postRead(&settings->base, &settings->transaction.targets);
#endif
                    }
#ifdef DLMS_IGNORE_MALLOC
                    if (borrowed_parameters)
                    {
                        e->parameters.vt = DLMS_DATA_TYPE_NONE;
                        e->parameters.pVal = parameter_view.data;
                        e->parameters.size = (uint16_t)parameter_view.size;
                    }
#endif
                    moreData |= e->transactionStartIndex != e->transactionEndIndex;
                    /* Add data. */
                    if (e->byteArray)
                    {
                        e->value.vt = DLMS_DATA_TYPE_NONE;
                    }
                    else
                    {
                        if ((ret = dlms_setData(data, e->value.vt, &e->value)) != 0)
                        {
                            break;
                        }
                        var_clear(&e->value);
                    }
                }
                p.lastBlock = !moreData;
            }
            ret = dlms_getLNPdu(&p, data);
            if (ret != 0 || !p.lastBlock)
            {
                /*Append data to transaction data if buffer is not static. */
#ifndef DLMS_IGNORE_MALLOC
                if (!bb_isAttached(data))
                {
                    bb_set2(&settings->transaction.data, data, data->position, data->size - data->position);
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
            else
            {
                trans_clear(&settings->transaction);
                resetBlockIndex(&settings->base);
            }
        }
    }
    return ret;
}

static int svr_getRequestWithList(dlmsServerSettings *settings, gxByteBuffer *data, unsigned char invokeId)
{
    int ret = 0;
    gxValueEventCollection *arr;
    gxValueEventArg *e;
    DLMS_OBJECT_TYPE ci;
    gxLNParameters p;
    unsigned char attributeIndex;
    uint16_t id;
    uint16_t pos, cnt;
    unsigned char *ln;
#ifdef DLMS_IGNORE_MALLOC
    gxByteBuffer parameter_view;
    unsigned char borrowed_parameters;
    /* The attached-storage flag is not part of the event capacity. */
    if (hlp_getObjectCount2(data, &cnt) != 0 || cnt > vec_getCapacity(&settings->transaction.targets))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    arr = &settings->transaction.targets;
    trans_clear(&settings->transaction);
    resetBlockIndex(&settings->base);
    arr->size = (unsigned char)cnt;
    bb_empty(&settings->transaction.data);
#else
    gxValueEventCollection list;
    if (hlp_getObjectCount2(data, &cnt) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    vec_init(&list);
    arr = &list;
#endif /*DLMS_IGNORE_MALLOC */

    for (pos = 0; pos != cnt; ++pos)
    {
        if ((ret = bb_getUInt16(data, &id)) != 0)
        {
            break;
        }
        ci = (DLMS_OBJECT_TYPE)id;
        if (bb_available(data) < 6)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        ln = data->data + data->position;
        data->position += 6;
        if ((ret = bb_getUInt8(data, &attributeIndex)) != 0)
        {
            break;
        }
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = vec_getByIndex(arr, pos, &e)) != 0)
        {
            break;
        }
        ve_clear(e);
        var_init(&e->parameters);
#else
        e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
        ve_init(e);
        vec_push(&list, e);
#endif /*DLMS_IGNORE_MALLOC */
        e->index = attributeIndex;
        if ((ret = oa_findByLN(&settings->base.objects, ci, ln, &e->target)) != 0)
        {
            break;
        }
        if (e->target == NULL)
        {
            ret = svr_findObject(&settings->base, ci, 0, ln, e);
        }
        if (e->target == NULL)
        {
            /* Access Error : Device reports a undefined object. */
            e->error = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
        }
        else
        {
            if (!svr_hasAttributeAccess(settings, e->target, attributeIndex, DLMS_ACCESS_MODE_READ))
            {
                /* Read Write denied. */
                e->error = DLMS_ERROR_CODE_READ_WRITE_DENIED;
            }
        }
        /* Consume every descriptor, including denied or unknown targets. */
        {
            /* AccessSelection */
            unsigned char selection;
            if ((ret = bb_getUInt8(data, &selection)) != 0)
            {
                break;
            }
            if (selection != 0)
            {
#ifdef DLMS_IGNORE_MALLOC
                uint32_t start, offset, length;
                if ((ret = bb_getUInt8(data, &e->selector)) != 0)
                {
                    break;
                }
                start = data->position;
                if ((ret = cosem_skipVariant(data)) != 0)
                {
                    break;
                }
                if (e->error != 0)
                {
                    e->selector = 0;
                    continue;
                }
                /* Parameter bytes must survive response serialization and later blocks. */
                if (svr_snapshotOverlaps(&settings->transaction.data, data) ||
                    svr_snapshotOverlaps(&settings->transaction.data, &settings->info.data) ||
                    svr_snapshotOverlaps(&settings->transaction.data, &settings->sendPdu) ||
                    svr_snapshotOverlaps(&settings->transaction.data, &settings->receivedData))
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                length = data->position - start;
                offset = settings->transaction.data.size;
                if (length > 0xFFFFUL)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                if ((ret = bb_set(&settings->transaction.data, data->data + start, length)) != 0)
                {
                    break;
                }
                /* NONE with nonzero size is an internal encoded slice. Unlike
                 * BYREF variants it is fully reset by ordinary event cleanup. */
                e->parameters.vt = DLMS_DATA_TYPE_NONE;
                e->parameters.pVal = settings->transaction.data.data + offset;
                e->parameters.size = (uint16_t)length;
                e->parameters.capacity = (uint16_t)length;
#else
                gxDataInfo di;
                di_init(&di);
                if ((ret = bb_getUInt8(data, &e->selector)) != 0)
                {
                    break;
                }
                if ((ret = dlms_getData(data, &di, &e->parameters)) != 0)
                {
                    break;
                }
#endif
            }
        }
    }
    if (ret != 0)
    {
        /* Reject incomplete descriptors before replacing the request buffer or
         * dispatching any of the previously decoded read operations. */
        vec_clear(arr);
        return ret;
    }
    bb_clear(data);
    hlp_setObjectCount(cnt, data);
    {
        unsigned char moreData = 0;
        gxValueEventCollection args;
        vec_init(&args);
#ifndef DLMS_IGNORE_MALLOC
        vec_capacity(&args, 1);
#endif /*DLMS_IGNORE_MALLOC */
        for (pos = 0; pos != arr->size; ++pos)
        {
            if ((ret = vec_getByIndex(arr, pos, &e)) != 0)
            {
                break;
            }
#ifdef DLMS_IGNORE_MALLOC
            vec_attach(&args, e, 1, 1);
            /* Present the usual encoded byte-buffer view only during dispatch;
             * retain the stable raw slice, never a pointer to this stack view. */
            borrowed_parameters = e->parameters.vt == DLMS_DATA_TYPE_NONE &&
                e->parameters.size != 0;
            if (borrowed_parameters)
            {
                bb_attach(&parameter_view, (unsigned char *)e->parameters.pVal,
                          e->parameters.size, e->parameters.size);
                e->parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
                e->parameters.byteArr = &parameter_view;
            }
            e->value.byteArr = data;
            e->value.vt = DLMS_DATA_TYPE_OCTET_STRING;
#else
            args.size = 0;
            args.position = 0;
            vec_push(&args, e);
#endif /*DLMS_IGNORE_MALLOC */
            {

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) ||                                                                            \
    (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
                uint32_t pos2 = data->size;
#else
                uint16_t pos2 = data->size;
#endif
                if (e->error == 0)
                {
                    bb_setUInt8(data, (unsigned char)e->error);
                    svr_preRead(&settings->base, &args);
                    if (e->error != 0)
                    {
                        /*Remove OK. It's replaced with the error code. */
                        --data->size;
                    }
                    else if (!e->handled)
                    {
                        if ((ret = cosem_getValue(&settings->base, e)) != 0)
                        {
                            if (e->error != 0)
                            {
                                /*Remove OK. It's replaced with the error code. */
                                --data->size;
                            }
                            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            bb_setUInt8ByIndex(data, pos2, (unsigned char)e->error);
                        }
                        svr_postRead(&settings->base, &args);
                    }
                }
#ifdef DLMS_IGNORE_MALLOC
                if (borrowed_parameters)
                {
                    e->parameters.vt = DLMS_DATA_TYPE_NONE;
                    e->parameters.pVal = parameter_view.data;
                    e->parameters.size = (uint16_t)parameter_view.size;
                }
#endif
                if (e->error == 0)
                {
#ifdef DLMS_IGNORE_MALLOC
                    if (e->value.vt != DLMS_DATA_TYPE_OCTET_STRING)
                    {
                        if ((ret = dlms_setData(data, e->value.vt, &e->value)) != 0)
                        {
                            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            bb_setUInt8ByIndex(data, pos2, (unsigned char)e->error);
                        }
                    }
#else
                    if (!e->byteArray)
                    {
                        if ((ret = dlms_setData(data, e->value.vt, &e->value)) != 0)
                        {
                            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            bb_setUInt8ByIndex(data, pos2, (unsigned char)e->error);
                        }
                    }
                    else if (!bb_isAttached(e->value.byteArr))
                    {
                        if ((ret = bb_set2(data, e->value.byteArr, 0, e->value.byteArr->size)) != 0)
                        {
                            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
                            bb_setUInt8ByIndex(data, pos2, (unsigned char)e->error);
                        }
                        var_clear(&e->value);
                    }
#endif
                }
                else
                {
                    bb_setUInt8(data, 1);
                    bb_setUInt8(data, (unsigned char)e->error);
                }
                /*PDU is used for serialization. Set data type to none so size is not
                 * changed. */
                if (e->byteArray || (e->value.vt == DLMS_DATA_TYPE_OCTET_STRING && bb_isAttached(e->value.byteArr)))
                {
                    e->value.vt = DLMS_DATA_TYPE_NONE;
                }
                if (e->transactionStartIndex != e->transactionEndIndex)
                {
                    e->transaction = 1;
                    moreData = 1;
#ifndef DLMS_IGNORE_MALLOC
                    trans_clear(&settings->transaction);
                    settings->transaction.targets = list;
                    var_clear(&e->value);
                    vec_init(&list);
                    if (!bb_isAttached(data))
                    {
                        bb_set2(&settings->transaction.data, data, data->position, data->size - data->position);
                    }
#endif /*DLMS_IGNORE_MALLOC */
                }
            }
        }
        if (moreData)
        {
            svr_startLnTransaction(settings, DLMS_COMMAND_GET_REQUEST);
        }
        params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_GET_RESPONSE, 3, NULL, data, 0xFF,
                      settings->info.encryptedCommand, moreData, !moreData);
        ret = dlms_getLNPdu(&p, data);
#ifndef DLMS_IGNORE_MALLOC
        vec_empty(&args);
        vec_clear(&list);
#endif /*DLMS_IGNORE_MALLOC */
        return ret;
    }
}

#ifndef DLMS_IGNORE_GENERAL_BLOCK_TRANSFER
static int svr_handleGbtGet(dlmsServerSettings *settings, gxByteBuffer *request, unsigned char type,
                            unsigned char invoke);
#endif
static int svr_handleGetRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    int ret;
    DLMS_GET_COMMAND_TYPE type;
    unsigned char invokeId, ch;
    /* Get type. */
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
    type = (DLMS_GET_COMMAND_TYPE)ch;
    /* Get invoke ID and priority. */
    if ((ret = bb_getUInt8(data, &invokeId)) != 0)
    {
        return ret;
    }
    updateInvokeId(settings, invokeId);
#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
    if ((settings->base.negotiatedConformance & GX_DLMS_GBT_CONFORMANCE) != 0 &&
        (type == DLMS_GET_COMMAND_TYPE_NORMAL || type == DLMS_GET_COMMAND_TYPE_WITH_LIST))
    {
        return svr_handleGbtGet(settings, data, (unsigned char)type, invokeId);
    }

#endif
    /* GetRequest normal */
    if (type == DLMS_GET_COMMAND_TYPE_NORMAL)
    {
        ret = svr_getRequestNormal(settings, data, invokeId);
        if (ret == DLMS_ERROR_CODE_INVALID_COMMAND)
        {
            return ret;
        }
    }
    else if (type == DLMS_GET_COMMAND_TYPE_NEXT_DATA_BLOCK)
    {
        /* Get request for next data block */
        ret = svr_getRequestNextDataBlock(settings, data, invokeId);
    }
    else if (type == DLMS_GET_COMMAND_TYPE_WITH_LIST)
    {
        if ((settings->base.negotiatedConformance & DLMS_CONFORMANCE_MULTIPLE_REFERENCES) == 0)
        {
            return DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        /* Get request with a list. */
        ret = svr_getRequestWithList(settings, data, invokeId);
    }
    else
    {
        bb_clear(data);
        /*Set service class or T_APPL_DATA_LN_N1 subtest #2 fails. */
        settings->base.serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        type = DLMS_GET_COMMAND_TYPE_NORMAL;
    }
    if (ret != 0)
    {
        /*If error is not DLMS error code. */
        if (!(ret > 0 && ret <= DLMS_ERROR_CODE_OTHER_REASON))
        {
            /* Access Error : Device reports Read-Write denied. */
            ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
        {
            gxLNParameters p;
            params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_GET_RESPONSE, type, NULL, data, ret,
                          settings->info.encryptedCommand, 0, 0);
            bb_clear(data);
            ret = dlms_getLNPdu(&p, data);
        }
    }
    return ret;
}

#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
/**
 * Find Short Name object.
 *
 * @param sn
 */
static int svr_findSNObject(dlmsServerSettings *settings, int sn, gxSNInfo *i)
{
    uint16_t pos;
    int ret;
    gxObject *it;
    unsigned char offset, count;
    i->action = 0;
    i->item = NULL;
    i->index = 0;

    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &it)) != 0)
        {
            return ret;
        }
        if (sn >= it->shortName)
        {
            /* If attribute is accessed. */
            if (sn < it->shortName + obj_attributeCount(it) * 8)
            {
                i->action = 0;
                i->item = it;
                i->index = (unsigned char)(((sn - it->shortName) / 8) + 1);
                break;
            }
            else
            {
                /* If method is accessed. */
                dlms_getActionInfo((DLMS_OBJECT_TYPE)it->objectType, &offset, &count);
                if (sn < it->shortName + offset + (8 * count))
                {
                    i->item = it;
                    i->action = 1;
                    i->index = (unsigned char)((sn - it->shortName - offset) / 8 + 1);
                    break;
                }
            }
        }
    }
    if (i->item == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}

static int svr_handleRead(dlmsServerSettings *settings, DLMS_VARIABLE_ACCESS_SPECIFICATION type, gxByteBuffer *data,
                          gxValueEventCollection *list)
{
    gxSNInfo info;
    gxValueEventArg *e;
    int ret;
    gxDataInfo di;
    uint16_t sn;
    di_init(&di);
    if ((ret = bb_getUInt16(data, &sn)) != 0)
    {
        return ret;
    }
    if ((ret = svr_findSNObject(settings, sn, &info)) != 0)
    {
        return ret;
    }

#ifdef DLMS_IGNORE_MALLOC
    if (settings->transaction.targets.capacity < 1)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    list = &settings->transaction.targets;
    list->size = 1;
    e = &list->data[0];
    ve_clear(e);
#else
    e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
    if (e == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ve_init(e);
    if ((ret = vec_push(list, e)) != 0)
    {
        gxfree(e);
        return ret;
    }
#endif /*DLMS_IGNORE_MALLOC */
    e->target = info.item;
    e->index = info.index;
    e->action = info.action;
    if (type == DLMS_VARIABLE_ACCESS_SPECIFICATION_PARAMETERISED_ACCESS)
    {
        if ((ret = bb_getUInt8(data, &e->selector)) != 0)
        {
            return ret;
        }
        if ((ret = dlms_getData(data, &di, &e->parameters)) != 0)
        {
            return ret;
        }
    }
    if (!(info.action ? svr_hasMethodAccess(settings, info.item, info.index)
                      : svr_hasAttributeAccess(settings, info.item, info.index, DLMS_ACCESS_MODE_READ)))
    {
        e->error = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        e->handled = 1;
    }
    return ret;
}
#endif /*#ifdef !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */

/**
 * Get data for Read command.
 *
 * @param settings
 *            DLMS settings.
 * @param list
 *            received objects.
 * @param data
 *            Data as byte array.
 * @param type
 *            Response type.
 */
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
static int svr_getReadData(dlmsServerSettings *settings, gxValueEventCollection *list, gxByteBuffer *data,
                           DLMS_SINGLE_READ_RESPONSE *type, unsigned char *multipleBlocks)
{
    int ret;
    gxValueEventArg *e;
    uint32_t pos;
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) ||                                                                            \
    (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    uint32_t statusindex;
#else
    uint16_t statusindex;
#endif
    unsigned char first = 1;
    *type = DLMS_SINGLE_READ_RESPONSE_DATA;
    for (pos = 0; pos != list->size; ++pos)
    {
        if ((ret = vec_getByIndex(list, pos, &e)) != 0)
        {
            break;
        }
        statusindex = data->size;
        if (!e->handled)
        {
            if (e->action)
            {
                if ((ret = cosem_invoke(settings, e)) != 0)
                {
                    e->error = (DLMS_ERROR_CODE)ret;
                }
            }
            else
            {
                if ((ret = cosem_getValue(&settings->base, e)) != 0)
                {
                    e->error = (DLMS_ERROR_CODE)ret;
                }
            }
        }
        if (e->error == DLMS_ERROR_CODE_OK)
        {
            if (!first && list->size != 1)
            {
                bb_insertUInt8(data, statusindex, DLMS_SINGLE_READ_RESPONSE_DATA);
            }
            if (e->byteArray)
            {
                if (e->value.byteArr != data)
                {
                    ret = bb_set2(data, e->value.byteArr, 0, e->value.byteArr->size);
                    var_clear(&e->value);
                    if (ret != 0)
                    {
                        return ret;
                    }
                }
                else
                {
                    e->value.vt = DLMS_DATA_TYPE_NONE;
                }
            }
            else
            {
                if ((ret = dlms_setData(data, e->value.vt, &e->value)) != 0)
                {
                    var_clear(&e->value);
                    break;
                }
            }
        }
        else
        {
            if (!first && list->size != 1)
            {
                bb_insertUInt8(data, statusindex, DLMS_SINGLE_READ_RESPONSE_DATA_ACCESS_ERROR);
            }
            bb_insertUInt8(data, statusindex + ((!first && list->size != 1) ? 1 : 0), e->error);
            *type = DLMS_SINGLE_READ_RESPONSE_DATA_ACCESS_ERROR;
        }
        var_clear(&e->value);
        first = 0;
        *multipleBlocks |= e->transactionEndIndex != e->transactionStartIndex;
        e->transaction = *multipleBlocks;
    }
    return 0;
}
#endif
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
static int svr_returnSNError(dlmsServerSettings *settings, DLMS_COMMAND cmd, DLMS_ERROR_CODE error, gxByteBuffer *data)
{
    int ret;
    gxByteBuffer bb;
    gxSNParameters p;
    BYTE_BUFFER_INIT(&bb);
    if ((ret = bb_setUInt8(&bb, error)) != 0)
    {
        bb_clear(&bb);
        return ret;
    }
    /* The response replaces the request, including any unread bytes. */
    bb_empty(data);
    params_initSN(&p, &settings->base, cmd, 1, DLMS_SINGLE_READ_RESPONSE_DATA_ACCESS_ERROR, &bb, NULL,
                  settings->info.encryptedCommand);
    ret = dlms_getSNPdu(&p, data);
    bb_clear(&bb);
    resetBlockIndex(&settings->base);
    return ret;
}

/* The request has been decoded. Reuse its PDU for a single list read so
 * both the callback and the getter observe the negotiated block boundary. */
static void svr_prepareSNRead(gxValueEventCollection *list, gxByteBuffer *data)
{
    gxValueEventArg *e;
    bb_clear(data);
    if (list->size == 1 && vec_getByIndex(list, 0, &e) == 0 &&
        !e->action && e->index == 2 && e->target != NULL &&
        (e->target->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME ||
         e->target->objectType == DLMS_OBJECT_TYPE_PROFILE_GENERIC) &&
        e->value.vt == DLMS_DATA_TYPE_NONE)
    {
        e->value.byteArr = data;
        e->value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
    }
}

static int svr_handleReadBlockNumberAccess(dlmsServerSettings *settings, gxByteBuffer *data)
{
    gxSNParameters p;
    gxValueEventArg *e;
    uint16_t pos, blockNumber;
    unsigned char lastBlock = 1;
    int ret;
    unsigned char multipleBlocks = 0;
    if ((ret = bb_getUInt16(data, &blockNumber)) != 0)
    {
        return ret;
    }
    /* A block-number request resumes an existing read, never a new operation. */
    if (settings->transaction.command != DLMS_COMMAND_READ_REQUEST ||
        settings->transaction.targets.size == 0 || settings->transaction.targets.data == NULL)
    {
        return svr_returnSNError(settings, DLMS_COMMAND_READ_RESPONSE,
            DLMS_ERROR_CODE_NO_LONG_GET_OR_READ_IN_PROGRESS, data);
    }
    if (blockNumber != settings->base.blockIndex)
    {
        gxByteBuffer bb;
        BYTE_BUFFER_INIT(&bb);
        bb_setUInt8(&bb, DLMS_ERROR_CODE_DATA_BLOCK_NUMBER_INVALID);
        params_initSN(&p, &settings->base, DLMS_COMMAND_READ_RESPONSE, 1, DLMS_SINGLE_READ_RESPONSE_DATA_ACCESS_ERROR,
                      &bb, NULL, settings->info.encryptedCommand);
        ret = dlms_getSNPdu(&p, data);
        resetBlockIndex(&settings->base);
        bb_clear(&bb);
        return ret;
    }
    {
        gxValueEventCollection reads;
        gxValueEventCollection actions;
        vec_init(&reads);
        vec_init(&actions);
        for (pos = 0; pos != settings->transaction.targets.size; ++pos)
        {
            if ((ret = vec_getByIndex(&settings->transaction.targets, pos, &e)) != 0)
            {
                break;
            }
            if (e->action)
            {
                vec_push(&actions, e);
            }
            else
            {
                vec_push(&reads, e);
            }
        }
        if (ret == 0)
        {
            DLMS_SINGLE_READ_RESPONSE requestType;
            svr_prepareSNRead(&settings->transaction.targets, data);
            if (reads.size != 0)
            {
                svr_preRead(&settings->base, &reads);
            }

            if (actions.size != 0)
            {
                svr_preAction(&settings->base, &actions);
            }
            ret = svr_getReadData(settings, &settings->transaction.targets, data, &requestType, &multipleBlocks);
            if (reads.size != 0)
            {
                svr_postRead(&settings->base, &reads);
            }
            if (actions.size != 0)
            {
                svr_postAction(&settings->base, &actions);
            }
            if (lastBlock)
            {
                lastBlock = e->transactionStartIndex == e->transactionEndIndex;
            }
        }
        vec_empty(&reads);
        vec_empty(&actions);
        if (ret == 0)
        {
            ++settings->base.blockIndex;
            params_initSN(&p, &settings->base, DLMS_COMMAND_READ_RESPONSE, 1,
                          DLMS_SINGLE_READ_RESPONSE_DATA_BLOCK_RESULT, NULL, data, settings->info.encryptedCommand);
            p.multipleBlocks = 1;
            p.lastBlock = lastBlock;
            ret = dlms_getSNPdu(&p, data);
            /* If all data is sent. */
            if (p.lastBlock && settings->transaction.data.size == settings->transaction.data.position)
            {
                trans_clear(&settings->transaction);
                resetBlockIndex(&settings->base);
            }
            else
            {
                bb_trim(&settings->transaction.data);
            }
        }
        return ret;
    }
}

static int svr_handleReadDataBlockAccess(dlmsServerSettings *settings, DLMS_COMMAND command, gxByteBuffer *data,
                                         int cnt)
{
    gxSNParameters p;
    int ret;
    uint16_t size;
    uint16_t blockNumber;
    unsigned char isLast, ch;
    unsigned char count = 1, type = DLMS_DATA_TYPE_OCTET_STRING;
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
    isLast = ch != 0;
    if ((ret = bb_getUInt16(data, &blockNumber)) != 0)
    {
        return ret;
    }
    if (blockNumber != settings->base.blockIndex)
    {
        gxByteBuffer bb;
        BYTE_BUFFER_INIT(&bb);
        bb_setUInt8(&bb, DLMS_ERROR_CODE_DATA_BLOCK_NUMBER_INVALID);
        params_initSN(&p, &settings->base, command, 1, DLMS_SINGLE_READ_RESPONSE_DATA_ACCESS_ERROR, &bb, NULL,
                      settings->info.encryptedCommand);
        ret = dlms_getSNPdu(&p, data);
        resetBlockIndex(&settings->base);
        bb_clear(&bb);
        return ret;
    }
    if (command == DLMS_COMMAND_WRITE_RESPONSE)
    {
        if ((ret = bb_getUInt8(data, &count)) != 0 || (ret = bb_getUInt8(data, &type)) != 0)
        {
            return ret;
        }
    }
    if (hlp_getObjectCount2(data, &size) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (count != 1 || type != DLMS_DATA_TYPE_OCTET_STRING || size != data->size - data->position)
    {
        gxByteBuffer bb;
        BYTE_BUFFER_INIT(&bb);
        bb_setUInt8(&bb, DLMS_ERROR_CODE_DATA_BLOCK_UNAVAILABLE);
        params_initSN(&p, &settings->base, command, cnt, DLMS_SINGLE_READ_RESPONSE_DATA_ACCESS_ERROR, &bb, NULL,
                      settings->info.encryptedCommand);
        ret = dlms_getSNPdu(&p, data);
        bb_clear(&bb);
        resetBlockIndex(&settings->base);
        return ret;
    }
    settings->transaction.command = command;
    bb_set2(&settings->transaction.data, data, data->position, data->size - data->position);
    if (!isLast)
    {
        gxByteBuffer bb;
        BYTE_BUFFER_INIT(&bb);
        bb_setUInt16(&bb, blockNumber);
        ++settings->base.blockIndex;
        if (command == DLMS_COMMAND_READ_RESPONSE)
        {
            type = DLMS_SINGLE_READ_RESPONSE_BLOCK_NUMBER;
        }
        else
        {
            type = DLMS_SINGLE_WRITE_RESPONSE_BLOCK_NUMBER;
        }
        params_initSN(&p, &settings->base, command, cnt, type, NULL, &bb, settings->info.encryptedCommand);
        ret = dlms_getSNPdu(&p, data);
        bb_clear(&bb);
    }
    else
    {
        data->position = data->size = 0;
        bb_set2(data, &settings->transaction.data, settings->transaction.data.position,
                settings->transaction.data.size - settings->transaction.data.position);
        trans_clear(&settings->transaction);
        if (command == DLMS_COMMAND_READ_RESPONSE)
        {
            ret = svr_handleReadRequest(settings, data);
        }
        else
        {
            ret = svr_handleWriteRequest(settings, data);
        }
        resetBlockIndex(&settings->base);
    }
    return ret;
}

/**
 * Handle an SN read using caller-owned request/response storage.
 * @param settings Initialized server and its current transaction state.
 * @param data Request bytes, replaced by the response on successful handling.
 * @return Zero for a generated response (including protocol errors), otherwise
 * a DLMS error code. Empty item lists are rejected with READ_WRITE_DENIED.
 * Uses configured server allocation and callbacks; serialize calls per session.
 */
int svr_handleReadRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    DLMS_SINGLE_READ_RESPONSE requestType;
    gxSNParameters p;
    int ret = 0;
    unsigned char ch, multipleBlocks = 0;
    uint16_t pos, cnt = 0;
    DLMS_VARIABLE_ACCESS_SPECIFICATION type;
    gxValueEventCollection list;
    /* If get next frame. */
    if (data->size == 0)
    {
        if (settings->transaction.command != DLMS_COMMAND_NONE)
        {
            return 0;
        }
        list = settings->transaction.targets;
    }
    else
    {
        vec_init(&list);
        if (hlp_getObjectCount2(data, &cnt) != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        for (pos = 0; pos != cnt; ++pos)
        {
            if ((ret = bb_getUInt8(data, &ch)) != 0)
            {
                break;
            }
            type = (DLMS_VARIABLE_ACCESS_SPECIFICATION)ch;
            switch (type)
            {
            case DLMS_VARIABLE_ACCESS_SPECIFICATION_VARIABLE_NAME:
            case DLMS_VARIABLE_ACCESS_SPECIFICATION_PARAMETERISED_ACCESS:
                ret = svr_handleRead(settings, type, data, &list);
                break;
            case DLMS_VARIABLE_ACCESS_SPECIFICATION_BLOCK_NUMBER_ACCESS:
                vec_clear(&list);
                return svr_handleReadBlockNumberAccess(settings, data);
            case DLMS_VARIABLE_ACCESS_SPECIFICATION_READ_DATA_BLOCK_ACCESS:
                vec_clear(&list);
                return svr_handleReadDataBlockAccess(settings, DLMS_COMMAND_READ_RESPONSE, data, cnt);
            default:
                vec_clear(&list);
                return svr_returnSNError(settings, DLMS_COMMAND_READ_RESPONSE, DLMS_ERROR_CODE_READ_WRITE_DENIED, data);
            }
        }
        if (ret == 0)
        {
            if (list.size != 0)
            {
                svr_prepareSNRead(&list, data);
                svr_preRead(&settings->base, &list);
            }
        }
    }
    if (ret == 0 && list.size == 0)
    {
        if (data->size != 0)
        {
            vec_clear(&list);
        }
        return svr_returnSNError(settings, DLMS_COMMAND_READ_RESPONSE,
            DLMS_ERROR_CODE_READ_WRITE_DENIED, data);
    }
    if (ret == 0)
    {
        ret = svr_getReadData(settings, &list, data, &requestType, &multipleBlocks);
        if (ret == 0)
        {
            if (list.size != 0)
            {
                svr_postRead(&settings->base, &list);
            }
            params_initSN(&p, &settings->base, DLMS_COMMAND_READ_RESPONSE, cnt, requestType, NULL, data,
                          settings->info.encryptedCommand);
            p.multipleBlocks = multipleBlocks;
            p.lastBlock = list.data[0]->transactionStartIndex == list.data[0]->transactionEndIndex;
            ret = dlms_getSNPdu(&p, data);
            if (ret == 0)
            {
                if (list.data[0]->transactionStartIndex != list.data[0]->transactionEndIndex)
                {
                    settings->transaction.targets = list;
                    vec_init(&list);
                    settings->transaction.command = DLMS_COMMAND_READ_REQUEST;
                    if (!bb_isAttached(data))
                    {
                        bb_set2(&settings->transaction.data, data, data->position, data->size - data->position);
                    }
                }
            }
        }
    }
    vec_clear(&list);
    return ret;
}

int svr_handleWriteRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    gxSNParameters p;
    int ret = 0;
    gxValueEventArg *e = NULL;
    unsigned char ch;
    unsigned char writesStarted = 0, actionsStarted = 0;
    uint16_t sn;
    uint16_t cnt, pos;
    gxDataInfo di;
    gxSNInfo i;
    gxValueEventCollection list;
    gxValueEventCollection writes;
    gxValueEventCollection actions;
    DLMS_VARIABLE_ACCESS_SPECIFICATION type;
    gxByteBuffer results;
    /* Get object count. */
    if (hlp_getObjectCount2(data, &cnt) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (cnt == 0)
    {
        return svr_returnSNError(settings, DLMS_COMMAND_WRITE_RESPONSE,
            DLMS_ERROR_CODE_READ_WRITE_DENIED, data);
    }
    BYTE_BUFFER_INIT(&results);
    if ((ret = bb_capacity(&results, cnt)) == 0)
    {
        vec_init(&list);
        vec_init(&writes);
        vec_init(&actions);
        for (pos = 0; pos != cnt; ++pos)
        {
            if ((ret = bb_getUInt8(data, &ch)) != 0)
            {
                break;
            }
            type = (DLMS_VARIABLE_ACCESS_SPECIFICATION)ch;
            switch (type)
            {
            case DLMS_VARIABLE_ACCESS_SPECIFICATION_VARIABLE_NAME:
                if ((ret = bb_getUInt16(data, &sn)) != 0)
                {
                    break;
                }
                if ((ret = svr_findSNObject(settings, sn, &i)) != 0)
                {
                    break;
                }
                e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
                if (e == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    goto write_cleanup;
                }
                ve_init(e);
                e->target = i.item;
                e->index = i.index;
                e->action = i.action;
                if ((ret = vec_push(&list, e)) != 0)
                {
                    gxfree(e);
                    goto write_cleanup;
                }
                ret = e->action ? vec_push(&actions, e) : vec_push(&writes, e);
                if (ret != 0)
                {
                    goto write_cleanup;
                }
                /* Return error if connection is not established. */
                if (!settings->info.preEstablished && (settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0 &&
                    (!e->action || e->target->shortName != 0xFA00 || e->index != 8))
                {
                    ret = svr_generateConfirmedServiceError(settings, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR,
                                                            DLMS_SERVICE_ERROR_SERVICE, DLMS_SERVICE_UNSUPPORTED, data);
                    goto write_cleanup;
                }
                /* If target is unknown. */
                if (i.item == NULL)
                {
                    /* Device reports a undefined object. */
                    bb_setUInt8(&results, DLMS_ERROR_CODE_UNDEFINED_OBJECT);
                }
                else
                {
                    bb_setUInt8(&results, DLMS_ERROR_CODE_OK);
                }
                break;
            case DLMS_VARIABLE_ACCESS_SPECIFICATION_WRITE_DATA_BLOCK_ACCESS:
                /* Return error if connection is not established. */
                if (!settings->info.preEstablished && (settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0)
                {
                    ret = svr_generateConfirmedServiceError(settings, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR,
                                                            DLMS_SERVICE_ERROR_SERVICE, DLMS_SERVICE_UNSUPPORTED, data);
                    goto write_cleanup;
                }
                bb_clear(&results);
                vec_empty(&writes);
                vec_empty(&actions);
                vec_clear(&list);
                return svr_handleReadDataBlockAccess(settings, DLMS_COMMAND_WRITE_RESPONSE, data, cnt);
            default:
                /* Device reports a HW error. */
                ret = DLMS_ERROR_CODE_HARDWARE_FAULT;
            }
        }
        /* Get data count. */
        if (hlp_getObjectCount2(data, &cnt) != 0)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            cnt = 0;
        }
        di_init(&di);
        for (pos = 0; pos != cnt; ++pos)
        {
            if ((ret = bb_getUInt8ByIndex(&results, pos, &ch)) != 0)
            {
                break;
            }
            if (ch == 0)
            {
                /* If object has found. */
                if ((ret = vec_getByIndex(&list, pos, &e)) != 0)
                {
                    break;
                }
                if (e->action)
                {
                    if ((ret = dlms_getData(data, &di, &e->parameters)) != 0)
                    {
                        break;
                    }
                }
                else if ((ret = dlms_getData(data, &di, &e->value)) != 0 || !di.complete)
                {
                    if (ret == 0)
                    {
                        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
                    }
                    break;
                }
                di_init(&di);
                /* If write is denied. */
                if (!(e->action ? svr_hasMethodAccess(settings, e->target, e->index)
                                : svr_hasAttributeAccess(settings, e->target, e->index, DLMS_ACCESS_MODE_WRITE)))
                {
                    bb_setUInt8ByIndex(&results, pos, DLMS_ERROR_CODE_READ_WRITE_DENIED);
                }
                else
                {
                    if (!e->action)
                    {
                        if (!writesStarted)
                        {
                            writesStarted = 1;
                            svr_preWrite(&settings->base, &writes);
                        }
                        if (e->error != 0)
                        {
                            bb_setUInt8ByIndex(&results, pos, e->error);
                        }
                        else if (!e->handled)
                        {
                            if ((ret = cosem_setValue(&settings->base, e)) != 0)
                            {
                                e->error = ret;
                                break;
                            }
                        }
                    }
                    else
                    {
                        if (!actionsStarted)
                        {
                            actionsStarted = 1;
                            svr_preAction(&settings->base, &actions);
                        }
                        if (e->error != 0)
                        {
                            bb_setUInt8ByIndex(&results, pos, e->error);
                            continue;
                        }
                        if (!e->handled)
                        {
                            ret = cosem_invoke(settings, e);
                        }
                        /* If High level authentication fails. */
                        if (e->target != NULL && e->target->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME &&
                            e->index == 1)
                        {
                            if ((settings->base.connected & DLMS_CONNECTION_STATE_DLMS) != 0)
                            {
                                svr_connected(settings);
                            }
                            else
                            {
                                svr_invalidConnection(settings);
                            }
                        }
                        if (ret != 0)
                        {
                            break;
                        }
                    }
                }
            }
        }
        if (ret != 0)
        {
            /* Add parameters error code. */
            if (ret > 0 && ret < DLMS_ERROR_CODE_OTHER_REASON + 1)
            {
                bb_setUInt8ByIndex(&results, pos, ret);
            }
            else
            {
                bb_setUInt8ByIndex(&results, pos, DLMS_ERROR_CODE_READ_WRITE_DENIED);
            }
        }
        if (ret != 0)
        {
            uint16_t gx_settings_pending;
            if (pos < list.size && vec_getByIndex(&list, pos, &e) == 0 && e->error == 0)
            {
                e->error = ret > 0 && ret <= DLMS_ERROR_CODE_OTHER_REASON ? ret : DLMS_ERROR_CODE_READ_WRITE_DENIED;
            }
            for (gx_settings_pending = pos + 1; gx_settings_pending < list.size; ++gx_settings_pending)
            {
                if (vec_getByIndex(&list, gx_settings_pending, &e) == 0)
                {
                    e->error = DLMS_ERROR_CODE_TEMPORARY_FAILURE;
                    e->handled = 1;
                }
            }
        }
        /* Finish each callback group even when its last item is not last in
         * the request. Both collections borrow events owned by list. */
        if (actionsStarted)
        {
            svr_postAction(&settings->base, &actions);
        }
        if (writesStarted)
        {
            svr_postWrite(&settings->base, &writes);
        }
        {
            uint16_t gx_settings_pos;
            for (gx_settings_pos = 0; gx_settings_pos < list.size; ++gx_settings_pos)
            {
                if (vec_getByIndex(&list, gx_settings_pos, &e) == 0 && e->error != 0)
                {
                    bb_setUInt8ByIndex(&results, gx_settings_pos, e->error);
                }
            }
        }
        {
            gxByteBuffer bb;
            BYTE_BUFFER_INIT(&bb);
            if ((ret = bb_capacity(&bb, 2 * cnt)) == 0)
            {
                for (pos = 0; pos != cnt; ++pos)
                {
                    if ((ret = bb_getUInt8(&results, &ch)) != 0)
                    {
                        break;
                    }
                    /* If meter returns error. */
                    if (ch != 0)
                    {
                        bb_setUInt8(&bb, 1);
                    }
                    bb_setUInt8(&bb, ch);
                }
                params_initSN(&p, &settings->base, DLMS_COMMAND_WRITE_RESPONSE, cnt, 0xFF, &bb, NULL,
                              settings->info.encryptedCommand);
                p.lastBlock = e == NULL || e->transactionStartIndex == e->transactionEndIndex;
                bb_empty(data);
                ret = dlms_getSNPdu(&p, data);
                bb_clear(&bb);
            }
        }
write_cleanup:
        /* Alias collections do not own events; list owns and releases them. */
        vec_empty(&writes);
        vec_empty(&actions);
        vec_clear(&list);
    }
    bb_clear(&results);
    return ret;
}
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */

#ifndef DLMS_IGNORE_ACTION
/**
 * Handle action request.
 *
 * @param reply
 *            Received data from the client.
 * @return Reply.
 */
static int svr_handleMethodRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    DLMS_OBJECT_TYPE ci;
    gxValueEventArg *e;
    unsigned char *ln;
    int error = DLMS_ERROR_CODE_OK;
    int ret;
    unsigned char invokeId, ch, id;
    uint16_t tmp;
    gxValueEventCollection *list;
#ifndef DLMS_IGNORE_MALLOC
    gxValueEventCollection arr;
#endif /*DLMS_IGNORE_MALLOC */
    /* Get type. */
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
    /* Get invoke ID and priority. */
    if ((ret = bb_getUInt8(data, &invokeId)) != 0)
    {
        return ret;
    }
    updateInvokeId(settings, invokeId);
    /* CI */
    if ((ret = bb_getUInt16(data, &tmp)) != 0)
    {
        return ret;
    }
    ci = (DLMS_OBJECT_TYPE)tmp;
    if (bb_available(data) < 6)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ln = data->data + data->position;
    data->position += 6;
    /* Attribute */
    if ((ret = bb_getUInt8(data, &id)) != 0)
    {
        return ret;
    }
    /* HLS needs Association LN method 1 before the DLMS connection is active.
     * All other client actions require an established association. Check before
     * decoding parameters, looking up objects or calling application hooks. */
    if (!settings->info.preEstablished && (settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0 &&
        !(settings->base.authentication > DLMS_AUTHENTICATION_LOW &&
          ci == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME && id == 1))
    {
        return DLMS_ERROR_CODE_INVALID_COMMAND;
    }
    /* Only the HLS reply may precede negotiation of the ACTION service. */
    if (!settings->info.preEstablished && (settings->base.negotiatedConformance & DLMS_CONFORMANCE_ACTION) == 0 &&
        !(settings->base.authentication > DLMS_AUTHENTICATION_LOW &&
          (settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0 &&
          ci == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME && id == 1))
    {
        return DLMS_ERROR_CODE_INVALID_COMMAND;
    }
    /* Get parameters. */
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (settings->transaction.targets.capacity < 1)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    list = &settings->transaction.targets;
    list->size = 1;
    e = &list->data[0];
    ve_clear(e);
    e->value.byteArr = data;
    e->value.vt = DLMS_DATA_TYPE_OCTET_STRING;
#else
    list = &arr;
    vec_init(list);
    e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
    if (e == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ve_init(e);
    if ((ret = vec_push(list, e)) != 0)
    {
        gxfree(e);
        return ret;
    }
#endif /*DLMS_IGNORE_MALLOC */
    e->index = id;
    if (ch != 0)
    {
        gxDataInfo di;
#ifdef DLMS_IGNORE_MALLOC
        e->parameters.byteArr = data;
        e->parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
#endif /*DLMS_IGNORE_MALLOC */

        di_init(&di);
        if ((ret = dlms_getData(data, &di, &e->parameters)) != 0)
        {
#ifndef DLMS_IGNORE_MALLOC
            bb_clear(data);
            vec_clear(&arr);
#endif /*DLMS_IGNORE_MALLOC */
            return ret;
        }
    }
    if (ci == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME && id == 1)
    {
        /*If Association Logical Name object is accessed, it must be handled by
         * server. */
        e->target = NULL;
    }
    else
    {
        if ((ret = oa_findByLN(&settings->base.objects, ci, ln, &e->target)) != 0)
        {
#ifndef DLMS_IGNORE_MALLOC
            bb_clear(data);
            vec_clear(&arr);
#endif /*DLMS_IGNORE_MALLOC */
            return ret;
        }
    }
    if (e->target == NULL)
    {
        ret = svr_findObject(&settings->base, ci, 0, ln, e);
    }
#ifndef DLMS_IGNORE_MALLOC
    bb_clear(data);
#endif /*DLMS_IGNORE_MALLOC */
    if (e->target == NULL)
    {
        error = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
    }
    else
    {
#if !defined(DLMS_ITALIAN_STANDARD)
        /*In Italian standard reply_to_HLS_authentication can be called without
         * access rights. */
        if (!(ci == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME && id == 1) &&
            !svr_hasMethodAccess(settings, e->target, id))
#else
        if (!svr_hasMethodAccess(settings, e->target, id))
#endif /*defined(DLMS_ITALIAN_STANDARD) */
        {
            e->error = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
        else
        {
            svr_preAction(&settings->base, list);
            if (e->handled && e->target->objectType == DLMS_OBJECT_TYPE_IMAGE_TRANSFER)
            {
                svr_postAction(&settings->base, list);
            }
            if (!e->handled && e->error == 0)
            {
                if ((ret = cosem_invoke(settings, e)) != 0)
                {
                    e->error = (DLMS_ERROR_CODE)ret;
                    ret = 0;
                }
                svr_postAction(&settings->base, list);
            }
        }
#ifdef DLMS_IGNORE_MALLOC
        if (data->position == data->size)
        {
            bb_clear(data);
            var_clear(&e->value);
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (GX_PRUNING_BROADCAST(settings))
        {
            /*ACK is not send with broadcast. */
            return bb_clear(data);
        }
        /* Set default action reply if not given. */
        if (e->error == DLMS_ERROR_CODE_OK && (e->byteArray || e->value.vt != DLMS_DATA_TYPE_NONE))
        {
            if (/* Add return parameters */
                (ret = bb_insertUInt8(data, 0, 0)) != 0 ||
                /*Add parameters error code. */
                (ret = bb_insertUInt8(data, 0, 1)) != 0)
            {
                error = DLMS_ERROR_CODE_HARDWARE_FAULT;
            }
            if (e->byteArray)
            {
                if (!bb_isAttached(e->value.byteArr) && e->value.vt == DLMS_DATA_TYPE_OCTET_STRING)
                {
                    if ((ret = bb_set2(data, e->value.byteArr, 0, bb_size(e->value.byteArr))) != 0)
                    {
                        error = DLMS_ERROR_CODE_HARDWARE_FAULT;
                    }
                    var_clear(&e->value);
                }
                else
                {
                    e->value.vt = DLMS_DATA_TYPE_NONE;
                }
            }
            else
            {
                if ((ret = dlms_setData(data, e->value.vt, &e->value)) != 0)
                {
                    error = DLMS_ERROR_CODE_HARDWARE_FAULT;
                }
            }
        }
        else
        {
            /* Add parameters error code. */
            if (e->error >= 0 && e->error < DLMS_ERROR_CODE_OTHER_REASON + 1)
            {
                error = e->error;
            }
            else
            {
                error = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
            bb_clear(data);
            bb_setUInt8(data, 0);
        }
    }
    if (ret == 0)
    {
        gxLNParameters p;
        params_initLN(&p, &settings->base, invokeId, DLMS_COMMAND_METHOD_RESPONSE, 1, NULL, data, error,
                      settings->info.encryptedCommand, 0, 0);
        ret = dlms_getLNPdu(&p, data);
        /* If High level authentication fails. */
        if (e->target != NULL && e->target->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME && id == 1)
        {
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
            if (((gxAssociationLogicalName *)e->target)->associationStatus == DLMS_ASSOCIATION_STATUS_ASSOCIATED)
            {
                settings->base.connected |= DLMS_CONNECTION_STATE_DLMS;
                svr_connected(settings);
            }
            else
            {
                svr_invalidConnection(settings);
                settings->base.connected &= ~DLMS_CONNECTION_STATE_DLMS;
            }
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
        }
#if !defined(DLMS_IGNORE_SECURITY_SETUP) && !defined(DLMS_IGNORE_HIGH_GMAC)
        /*If security setup keys are changed. */
        if (e->target != NULL && e->target->objectType == DLMS_OBJECT_TYPE_SECURITY_SETUP && id == 2 &&
            settings->base.securityContext == (gxSecuritySetup *)e->target)
        {
#ifdef DLMS_IGNORE_MALLOC
            memcpy(settings->base.cipher.authenticationKey, ((gxSecuritySetup *)e->target)->gak, 32);
            memcpy(settings->base.cipher.blockCipherKey, ((gxSecuritySetup *)e->target)->guek, 32);
            memcpy(settings->base.cipher.broadcastBlockCipherKey, ((gxSecuritySetup *)e->target)->gbek, 32);
#else
            if (((gxSecuritySetup *)e->target)->gak.size != 0)
            {
                bb_clear(&settings->base.cipher.authenticationKey);
                bb_set(&settings->base.cipher.authenticationKey, ((gxSecuritySetup *)e->target)->gak.data,
                       ((gxSecuritySetup *)e->target)->gak.size);
            }
            if (((gxSecuritySetup *)e->target)->guek.size != 0)
            {
                bb_clear(&settings->base.cipher.blockCipherKey);
                bb_set(&settings->base.cipher.blockCipherKey, ((gxSecuritySetup *)e->target)->guek.data,
                       ((gxSecuritySetup *)e->target)->guek.size);
            }
            if (((gxSecuritySetup *)e->target)->gbek.size != 0)
            {
                bb_clear(&settings->base.cipher.broadcastBlockCipherKey);
                bb_set(&settings->base.cipher.broadcastBlockCipherKey, ((gxSecuritySetup *)e->target)->gbek.data,
                       ((gxSecuritySetup *)e->target)->gbek.size);
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
#endif /*DLMS_IGNORE_SECURITY_SETUP */
    }
#ifndef DLMS_IGNORE_MALLOC
    vec_clear(&arr);
#endif /*DLMS_IGNORE_MALLOC */
    return ret;
}
#endif /*DLMS_IGNORE_ACTION */

/**
 * Handles release request.
 *
 * @param settings
 *            DLMS settings.
 * @param data
 *            Received data.
 */
static int svr_handleReleaseRequest(dlmsServerSettings *settings, gxByteBuffer *data)
{
    int ret;
    unsigned char ch, ch2, len;
    gxByteBuffer tmp;
    /*Initialize default settings. */
    settings->base.serviceClass = DLMS_SERVICE_CLASS_CONFIRMED;
    /*Get len. */
    if ((ret = bb_getUInt8(data, &len)) != 0 || (ret = bb_getUInt8(data, &ch)) != 0 ||
        (ret = bb_getUInt8(data, &ch)) != 0 ||
        /*Get reason. */
        (ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
    {
#ifdef DLMS_IGNORE_MALLOC
        unsigned char offset;
#endif
        unsigned char userInfo = len != 3;
        if (!userInfo && GX_PRUNING_SECURITY(settings) != DLMS_SECURITY_NONE)
        {
            bb_clear(data);
            /*Return an error if client try to make release without ciphering. */
            /*SYMSEC_REL_N1 subtest #1. */
            return DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        if (userInfo)
        {
            /* get User Information. Tag 0xBE */
            if ((ret = bb_getUInt8(data, &ch2)) != 0 ||
                ch2 != (BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED | (unsigned char)PDU_TYPE_USER_INFORMATION))
            {
                bb_clear(data);
                return DLMS_ERROR_CODE_INVALID_COMMAND;
            }
            if ((ret = apdu_verifyUserInformation(&settings->base, data)) != 0)
            {
                bb_clear(data);
                return DLMS_ERROR_CODE_INVALID_COMMAND;
            }
        }
        bb_clear(data);

#ifdef DLMS_IGNORE_MALLOC
        offset = IS_HDLC(settings->base.interfaceType) ? 12 : 9;
        bb_attach(&tmp, data->data + offset, 0, bb_getCapacity(data) - offset);
#else
        BYTE_BUFFER_INIT(&tmp);
#endif /*DLMS_IGNORE_MALLOC */
        if (!(userInfo && (ret = apdu_getUserInformation(&settings->base, &tmp, 0)) != 0))
        {
#ifndef DLMS_IGNORE_HDLC
            if (IS_HDLC(settings->base.interfaceType))
            {
                dlms_addLLCBytes(&settings->base, data);
            }
#endif /*DLMS_IGNORE_HDLC */
            if ((ret = bb_setUInt8(data, 0x63)) == 0 &&
                /*Len. */
                (ret = bb_setUInt8(data, (unsigned char)(tmp.size + 3))) == 0 && (ret = bb_setUInt8(data, 0x80)) == 0 &&
                (ret = bb_setUInt8(data, 0x01)) == 0 &&
                /*Reason */
                (ret = bb_setUInt8(data, ch)) == 0)
            {
                if (tmp.size != 0)
                {
                    if ((ret = bb_setUInt8(data, 0xBE)) == 0 &&
                        (ret = bb_setUInt8(data, (unsigned char)(tmp.size + 1))) == 0 &&
                        (ret = bb_setUInt8(data, 4)) == 0 && (ret = bb_setUInt8(data, (unsigned char)tmp.size)) == 0)
                    {
#ifndef DLMS_IGNORE_MALLOC
                        ret = bb_set(data, tmp.data, tmp.size);
#else
                        data->size += tmp.size;
#endif /*DLMS_IGNORE_MALLOC */
                    }
                }
            }
        }
        return 0;
    }
}

#ifndef DLMS_IGNORE_PLC
/** Keep optional PLC builders private even when no current server path uses them.
 * GNU-compatible compilers support a function-local unused annotation; other
 * supported compilers retain ordinary C90 static linkage.
 */
#if defined(__GNUC__) || defined(__clang__)
#define GX_SVR_UNUSED __attribute__((unused))
#else
#define GX_SVR_UNUSED
#endif
static int GX_SVR_UNUSED svr_registerRequest(dlmsSettings *settings, gxByteBuffer *initiatorSystemTitle,
                                             gxByteBuffer *systemTitle, gxByteBuffer *data)
{
    gxByteBuffer bb;
    BYTE_BUFFER_INIT(&bb);
    bb_setUInt8(&bb, DLMS_COMMAND_REGISTER_REQUEST);
    bb_set(&bb, initiatorSystemTitle->data, initiatorSystemTitle->size);
    /* LEN */
    bb_setUInt8(&bb, 0x1);
    bb_set(&bb, systemTitle->data, systemTitle->size);
    /* MAC address. */
    bb_setUInt16(&bb, settings->plcSettings.macSourceAddress);
    {
        int ret;
        int val = settings->plcSettings.initialCredit << 5;
        val |= settings->plcSettings.currentCredit << 2;
        val |= settings->plcSettings.deltaCredit & 0x3;
        {
            int clientAddress = settings->clientAddress;
            int serverAddress = settings->serverAddress;
            int macSourceAddress = settings->plcSettings.macSourceAddress;
            int macTargetAddress = settings->plcSettings.macDestinationAddress;
            /* 10.4.6.4 Source and destination APs and addresses of CI-PDUs */
            /* Client address is No-station in discoverReport. */
            if (settings->interfaceType == DLMS_INTERFACE_TYPE_PLC_HDLC)
            {
                settings->plcSettings.initialCredit = 0;
                settings->plcSettings.currentCredit = 0;
                settings->plcSettings.macSourceAddress = 0xC01;
                settings->plcSettings.macDestinationAddress = 0xFFF;
                settings->clientAddress = 0x66;
                /* All-station */
                settings->serverAddress = 0x33FF;
            }
            else
            {
                settings->clientAddress = 1;
                settings->serverAddress = 0;
                settings->plcSettings.macSourceAddress = 0xC00;
                settings->plcSettings.macDestinationAddress = 0xFFF;
            }
            ret = dlms_getMacFrame(settings, 0x13, val, &bb, data);
            settings->clientAddress = clientAddress;
            settings->serverAddress = serverAddress;
            settings->plcSettings.macSourceAddress = macSourceAddress;
            settings->plcSettings.macDestinationAddress = macTargetAddress;
            return ret;
        }
    }
}

static int svr_parseRegisterRequest(dlmsSettings *settings, gxByteBuffer *value)
{
    int ret;
    unsigned char pos, count;
    /* Get System title. */
    bb_get(value, settings->plcSettings.systemTitle.data, settings->plcSettings.systemTitle.size);
    if ((ret = bb_getUInt8(value, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            /* MAC address. */
            if ((ret = bb_get(value, settings->plcSettings.systemTitle.data, settings->plcSettings.systemTitle.size)) !=
                    0 ||
                (ret = bb_getUInt16(value, &settings->plcSettings.macSourceAddress)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

static int svr_parseDiscoverRequest(gxByteBuffer *value, gxPlcRegister *reg)
{
    int ret;
    if ((ret = bb_getUInt8(value, &reg->responseProbability)) != 0 ||
        (ret = bb_getUInt16(value, &reg->allowedTimeSlots)) != 0 ||
        (ret = bb_getUInt8(value, &reg->discoverReportInitialCredit)) != 0 ||
        (ret = bb_getUInt8(value, &reg->icEqualCredit)) != 0)
    {
    }
    return 0;
}

static int GX_SVR_UNUSED dlms_pingRequest(dlmsSettings *settings, gxByteBuffer *systemTitle, gxByteBuffer *data)
{
    int ret;
    gxByteBuffer bb;
    BYTE_BUFFER_INIT(&bb);
    /* Control byte. */
    if ((ret = bb_setUInt8(&bb, DLMS_COMMAND_PING_REQUEST)) != 0 ||
        (ret = bb_set(&bb, systemTitle->data, systemTitle->size)) != 0 ||
        (ret = dlms_getMacFrame(settings, 0x13, 0, &bb, data)) != 0)
    {
        bb_clear(&bb);
    }
    return ret;
}

static int GX_SVR_UNUSED dlm_parsePing(gxByteBuffer *data, gxByteBuffer *value)
{
    bb_clear(data);
    return bb_set(value, data->data + data->position + 1, 6);
}

static int GX_SVR_UNUSED dlms_repeaterCallRequest(dlmsSettings *settings, gxByteBuffer *data)
{
    int ret;
    gxByteBuffer bb;
    BYTE_BUFFER_INIT(&bb);
    /* Control byte. */
    if ((ret = bb_setUInt8(&bb, DLMS_COMMAND_REPEAT_CALL_REQUEST)) != 0 ||
        /* MaxAdrMac. */
        (ret = bb_setUInt16(&bb, 0x63)) != 0 ||
        /* Nb_Tslot_For_New */
        (ret = bb_setUInt8(&bb, 0)) != 0 ||
        /* Reception-Threshold default value */
        (ret = bb_setUInt8(&bb, 0)) != 0 || (ret = dlms_getMacFrame(settings, 0x13, 0xFC, &bb, data)) != 0)
    {
    }
    bb_clear(&bb);
    return ret;
}

static int svr_discoverReport(dlmsSettings *settings, gxByteBuffer *systemTitle, unsigned char newMeter,
                              gxByteBuffer *data)
{
    (void)systemTitle;
    if (settings->interfaceType != DLMS_INTERFACE_TYPE_PLC && settings->interfaceType != DLMS_INTERFACE_TYPE_PLC_HDLC)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    {
        gxByteBuffer bb;
        BYTE_BUFFER_INIT(&bb);
        {
            int ret;
            unsigned char alarmDescription;
            if (settings->interfaceType == DLMS_INTERFACE_TYPE_PLC)
            {
                alarmDescription = (newMeter ? 1 : 0x82);
            }
            else
            {
                alarmDescription = 0;
            }
            if (settings->interfaceType == DLMS_INTERFACE_TYPE_PLC_HDLC)
            {
                ret = dlms_addLLCBytes(settings, &bb);
            }
            bb_setUInt8(&bb, DLMS_COMMAND_DISCOVER_REPORT);
            bb_setUInt8(&bb, 1);
            bb_set(&bb, settings->plcSettings.systemTitle.data, settings->plcSettings.systemTitle.size);
            if (alarmDescription != 0)
            {
                bb_setUInt8(&bb, 1);
            }
            bb_setUInt8(&bb, alarmDescription);
            {
                int clientAddress = settings->clientAddress;
                int serverAddress = settings->serverAddress;
                int macSourceAddress = settings->plcSettings.macSourceAddress;
                int macTargetAddress = settings->plcSettings.macDestinationAddress;
                /* 10.4.6.4 Source and destination APs and addresses of CI-PDUs */
                /* Client address is No-station in discoverReport. */
                if (settings->interfaceType == DLMS_INTERFACE_TYPE_PLC_HDLC)
                {
                    settings->plcSettings.macDestinationAddress = DLMS_PLC_HDLC_SOURCE_ADDRESS_INITIATOR;
                }
                else
                {
                    settings->clientAddress = 0;
                    settings->serverAddress = 0xFD;
                }
                ret = dlms_getMacFrame(settings, 0x13, 0, &bb, data);
                /*Restore original values. */
                settings->clientAddress = clientAddress;
                settings->serverAddress = serverAddress;
                settings->plcSettings.macSourceAddress = macSourceAddress;
                settings->plcSettings.macDestinationAddress = macTargetAddress;
                return ret;
            }
        }
    }
}

#endif /*DLMS_IGNORE_PLC */

#if !defined(DLMS_IGNORE_ACCESS) || !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
/* Access service ported from GXDLMSLNCommandHandler.HandleAccessRequest.
 * SET/ACTION execute through the standard C callbacks, rather than success
 * placeholders.
 */
#ifndef DLMS_ACCESS_MAX_ITEMS
#define DLMS_ACCESS_MAX_ITEMS 16
#endif
typedef struct
{
    unsigned char kind;
    unsigned char index;
    unsigned char selector;
    unsigned char checked;
    uint16_t class_id;
    unsigned char ln[6];
    dlmsVARIANT input;
    unsigned char *encodedInput;
    uint16_t encodedInputSize;
} access_operation;

/* AXDR counts must not wrap through the vendor's uint16_t count API. */
static int svr_access_count(gxByteBuffer *input, uint16_t *count)
{
    unsigned char first, octets, value;
    uint32_t total = 0;
    int ret;
    if ((ret = bb_getUInt8(input, &first)) != 0)
    {
        return ret;
    }
    if (first < 0x80)
    {
        *count = first;
        return 0;
    }
    octets = first & 0x7F;
    if (octets == 0 || octets > 4)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    while (octets-- != 0)
    {
        if ((ret = bb_getUInt8(input, &value)) != 0)
        {
            return ret;
        }
        total = (total << 8) | value;
    }
    if (total > 65535)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    *count = (uint16_t)total;
    return 0;
}
/* Bound recursive AXDR before the vendor decoder allocates or enters callbacks.
 */
static int svr_access_scan_value(gxByteBuffer *input, unsigned int depth)
{
    uint16_t pending[13], count, bytes;
    unsigned char type, level = 0;
    int ret;
    if (depth != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    pending[0] = 1;
    for (;;)
    {
        if (pending[level] == 0)
        {
            if (level == 0)
            {
                return 0;
            }
            --level;
            continue;
        }
        --pending[level];
        if ((ret = bb_getUInt8(input, &type)) != 0)
        {
            return ret;
        }
        switch (type)
        {
        case 0:
            continue;
        case 1:
        case 2:
            if (level == 12 || (ret = svr_access_count(input, &count)) != 0 || count > 1024)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            pending[++level] = count;
            continue;
        case 3:
        case 15:
        case 17:
        case 22:
            bytes = 1;
            break;
        case 16:
        case 18:
            bytes = 2;
            break;
        case 5:
        case 6:
        case 23:
        case 27:
            bytes = 4;
            break;
        case 20:
        case 21:
        case 24:
            bytes = 8;
            break;
        case 25:
            bytes = 12;
            break;
        case 26:
            bytes = 5;
            break;
        case 4:
        case 9:
        case 10:
        case 12:
            if ((ret = svr_access_count(input, &count)) != 0)
            {
                return ret;
            }
            bytes = type == 4 ? (uint16_t)(((uint32_t)count + 7) / 8) : count;
            break;
        default:
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (bb_available(input) < bytes)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        input->position += bytes;
    }
}

/* ACCESS has no GET-next continuation. Reserve space for its headers, result
 * statuses and the active protection before permitting an operation. */
#if !defined(DLMS_IGNORE_ACCESS)
static unsigned char svr_access_data_limit(dlmsServerSettings *settings, uint16_t count, uint32_t *limit)
{
    uint16_t available = settings->base.maxPduSize;
    uint32_t overhead = 12u + 2u * count;
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (settings->base.signResponse || settings->base.cipher.generalSigning)
    {
        gxByteBuffer empty;
        BYTE_BUFFER_INIT(&empty);
        if (dlms_pduAvailable(&settings->base, &empty, &available) != 0)
        {
            return 0;
        }
    }
    else if (GX_PRUNING_SECURITY(settings) != DLMS_SECURITY_NONE)
    {
        overhead += 40u;
    }
#endif
    if (available < overhead + count)
    {
        return 0;
    }
    *limit = available - overhead;
    return 1;
}
#endif


/* Discover all response protection obligations before executing any item. */
#if !defined(DLMS_IGNORE_ACCESS)
static unsigned char svr_access_check_operation(dlmsServerSettings *settings, access_operation *op)
{
    gxValueEventArg event;
    unsigned char allowed = 0;
    int ret;
    ve_init(&event);
    event.index = op->index;
    event.action = op->kind == 3;
    ret = oa_findByLN(&settings->base.objects, (DLMS_OBJECT_TYPE)op->class_id, op->ln, &event.target);
    if (ret == 0 && event.target == NULL)
    {
        ret = svr_findObject(&settings->base, (DLMS_OBJECT_TYPE)op->class_id, 0, op->ln, &event);
    }
    if (ret == 0 && event.target != NULL && op->index != 0)
    {
        allowed = op->kind == 3
                      ? svr_hasMethodAccess(settings, event.target, op->index)
                      : svr_hasAttributeAccess(settings, event.target, op->index,
                                               op->kind == 1 ? DLMS_ACCESS_MODE_READ : DLMS_ACCESS_MODE_WRITE);
    }
#ifdef DLMS_IGNORE_SET
    if (op->kind == 2)
    {
        allowed = 0;
    }
#endif
#ifdef DLMS_IGNORE_ACTION
    if (op->kind == 3)
    {
        allowed = 0;
    }
#endif
    event.error = event.target == NULL ? DLMS_ERROR_CODE_UNAVAILABLE_OBJECT
                  : allowed            ? DLMS_ERROR_CODE_OK
                                       : DLMS_ERROR_CODE_READ_WRITE_DENIED;
    allowed = (unsigned char)event.error;
    ve_clear(&event);
    return allowed;
}
#endif


/* One event per operation. In static builds encoded input and output views are
 * borrowed synchronously, and are detached before event cleanup. */
static int svr_access_run_operation(dlmsServerSettings *settings, access_operation *op, gxByteBuffer *values,
                                    unsigned char *status, uint32_t *data_limit, uint16_t count, uint16_t remaining)
{
    gxValueEventArg event;
    gxValueEventCollection args;
    gxByteBuffer output, encoded;
#ifndef DLMS_IGNORE_MALLOC
    gxValueEventArg *events[1];
#endif
    uint32_t start = values->size;
    uint16_t maximum = settings->base.maxPduSize;
    int ret = 0;
    unsigned char allowed;
    (void)count;
    ve_init(&event);
    BYTE_BUFFER_INIT(&output);
    bb_attach(&encoded, op->encodedInput, op->encodedInputSize, op->encodedInputSize);
#ifdef DLMS_IGNORE_MALLOC
    vec_attach(&args, &event, 1, 1);
    if (values->size + remaining >= *data_limit)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    bb_attach(&output, values->data + values->size, 0, *data_limit - values->size - remaining);
#else
    events[0] = &event;
    vec_init(&args);
    args.data = events;
    args.size = 1;
    args.capacity = 0x81;
#endif
    if (op->checked)
    {
        event.error = (DLMS_ERROR_CODE)*status;
    }
    event.index = op->index;
    event.action = op->kind == 3;
    event.skipMaxPduSize = (settings->base.negotiatedConformance & GX_DLMS_GBT_CONFORMANCE) != 0;
    ret = oa_findByLN(&settings->base.objects, (DLMS_OBJECT_TYPE)op->class_id, op->ln, &event.target);
    if (ret == 0 && event.target == NULL)
    {
        ret = svr_findObject(&settings->base, (DLMS_OBJECT_TYPE)op->class_id, 0, op->ln, &event);
    }
    if (ret == 0 && event.target == NULL)
    {
        event.error = DLMS_ERROR_CODE_UNAVAILABLE_OBJECT;
    }
    if (ret == 0 && event.error == 0 && op->index == 0)
    {
        event.error = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if (ret == 0 && event.error == 0 && !op->checked)
    {
        allowed = op->kind == 3
                      ? svr_hasMethodAccess(settings, event.target, op->index)
                      : svr_hasAttributeAccess(settings, event.target, op->index,
                                               op->kind == 1 ? DLMS_ACCESS_MODE_READ : DLMS_ACCESS_MODE_WRITE);
#ifdef DLMS_IGNORE_SET
        if (op->kind == 2)
        {
            allowed = 0;
        }
#endif
#ifdef DLMS_IGNORE_ACTION
        if (op->kind == 3)
        {
            allowed = 0;
        }
#endif
        if (!allowed)
        {
            event.error = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
    }
    if (ret == 0 && event.error == 0)
    {
        if (event.skipMaxPduSize)
        {
#ifdef DLMS_IGNORE_MALLOC
            settings->base.maxPduSize = (uint16_t)bb_getCapacity(&output);
#else
            /* skipMaxPduSize controls incremental getters; retain a modest
             * initial allocation instead of reserving a 64 KiB PDU. */
            settings->base.maxPduSize = maximum;
#endif
        }
        if (op->kind == 1)
        {
            event.value.vt = DLMS_DATA_TYPE_OCTET_STRING;
            event.value.byteArr = &output;
            event.selector = op->selector;
            if (op->selector != 0)
            {
#ifdef DLMS_IGNORE_MALLOC
                event.parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
                event.parameters.byteArr = &encoded;
#else
                gxDataInfo selection;
                di_init(&selection);
                ret = dlms_getData(&encoded, &selection, &event.parameters);
#endif
            }
            if (ret == 0)
            {
                svr_preRead(&settings->base, &args);
            }
            if (ret == 0 && event.error == 0 && !event.handled)
            {
                ret = cosem_getValue(&settings->base, &event);
            }
            svr_postRead(&settings->base, &args);
            if (event.transactionStartIndex != event.transactionEndIndex && event.error == 0)
            {
                event.error = DLMS_ERROR_CODE_READ_WRITE_DENIED;
            }
        }
        else if (op->kind == 2)
        {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
            event.value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
            event.value.byteArr = &encoded;
#else
            ret = var_copy(&event.value, &op->input);
#endif
            if (ret == 0)
            {
                svr_preWrite(&settings->base, &args);
            }
            if (ret == 0 && event.error == 0 && !event.handled)
            {
                ret = cosem_setValue(&settings->base, &event);
            }
            svr_postWrite(&settings->base, &args);
        }
        else
        {
#ifdef DLMS_IGNORE_MALLOC
            event.parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
            event.parameters.byteArr = &encoded;
            event.value.vt = DLMS_DATA_TYPE_OCTET_STRING;
            event.value.byteArr = &output;
#else
            ret = var_copy(&event.parameters, &op->input);
#endif
            if (ret == 0)
            {
                svr_preAction(&settings->base, &args);
            }
            if (ret == 0 && event.error == 0 && !event.handled)
            {
                ret = cosem_invoke(settings, &event);
            }
            svr_postAction(&settings->base, &args);
        }
        settings->base.maxPduSize = maximum;
    }
    if (ret != 0)
    {
        event.error =
            ret > 0 && ret <= DLMS_ERROR_CODE_OTHER_REASON ? (DLMS_ERROR_CODE)ret : DLMS_ERROR_CODE_OTHER_REASON;
    }
    *status = (unsigned char)event.error;
    ret = 0;
    if (op->kind == 3 && event.value.vt == DLMS_DATA_TYPE_OCTET_STRING && event.value.byteArr == &output &&
        output.size == 0)
    {
        var_init(&event.value);
    }
    if (event.error == 0 && op->kind != 2)
    {
        if (event.byteArray && event.value.byteArr != NULL)
        {
            if (event.value.byteArr == &output && output.data == values->data + start)
            {
                values->size += output.size;
            }
            else
            {
                ret = bb_set(values, event.value.byteArr->data, event.value.byteArr->size);
            }
        }
        else
        {
            ret = var_getBytes(&event.value, values);
        }
    }
    else
    {
        ret = bb_setUInt8(values, DLMS_DATA_TYPE_NONE);
    }
    if (ret != 0 || values->size > *data_limit - remaining)
    {
        values->size = start;
        *status = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        ret = bb_setUInt8(values, DLMS_DATA_TYPE_NONE);
    }
    if (event.value.byteArr == &output || event.value.byteArr == &encoded)
    {
        var_init(&event.value);
    }
    if (event.parameters.byteArr == &encoded)
    {
        var_init(&event.parameters);
    }
    ve_clear(&event);
    bb_clear(&output);
    return ret;
}

/* The request remains immutable while the response snapshot is built. No array
 * of variants or persistent pointers into a replaceable RX PDU is required. */
#if !defined(DLMS_IGNORE_ACCESS)
int svr_handleAccessRequest(dlmsServerSettings *settings, gxByteBuffer *request)
{
    access_operation operation;
    gxByteBuffer descriptors, inputs, scan;
    gxByteBuffer *body = &settings->transaction.data;
    gxLNParameters parameters;
    gxDataInfo info;
    uint16_t date_size, count = 0, data_count, i, start;
    uint32_t invoke = 0, data_limit;
    unsigned char statuses[DLMS_ACCESS_MAX_ITEMS], gbt, stopped = 0;
    int ret = svr_prepareSigning(settings, DLMS_COMMAND_ACCESS_REQUEST, request);
    if (ret != 0)
    {
        return ret;
    }
    gbt = (settings->base.negotiatedConformance & GX_DLMS_GBT_CONFORMANCE) != 0;
    if (svr_snapshotOverlaps(body, request) || svr_snapshotOverlaps(body, &settings->info.data) ||
        svr_snapshotOverlaps(body, &settings->sendPdu) || svr_snapshotOverlaps(body, &settings->receivedData))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    scan = *request;
    if (bb_available(&scan) > settings->base.maxServerPDUSize || (ret = bb_getUInt32(&scan, &invoke)) != 0 ||
        (ret = svr_access_count(&scan, &date_size)) != 0)
    {
        return ret == 0 ? DLMS_ERROR_CODE_INVALID_PARAMETER : ret;
    }
    if ((date_size != 0 && date_size != 4 && date_size != 5 && date_size != 12) || bb_available(&scan) < date_size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    scan.position += date_size;
    if ((ret = svr_access_count(&scan, &count)) != 0)
    {
        return ret;
    }
    if (count == 0 || count > DLMS_ACCESS_MAX_ITEMS)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    descriptors = scan;
    for (i = 0; i != count; ++i)
    {
        unsigned char kind;
        if (bb_available(&scan) < 10 || (ret = bb_getUInt8(&scan, &kind)) != 0 || kind < 1 || kind > 3)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        scan.position += 9;
    }
    if ((ret = svr_access_count(&scan, &data_count)) != 0 || data_count != count)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    inputs = scan;
    for (i = 0; i != count; ++i)
    {
        unsigned char kind = descriptors.data[descriptors.position + 10u * i];
        if (bb_available(&scan) == 0 || (kind == 1 && scan.data[scan.position] != DLMS_DATA_TYPE_NONE) ||
            (ret = svr_access_scan_value(&scan, 0)) != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    if (scan.position != scan.size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    scan = descriptors;
    for (i = 0; i != count; ++i)
    {
        memset(&operation, 0, sizeof(operation));
        if ((ret = bb_getUInt8(&scan, &operation.kind)) != 0 || (ret = bb_getUInt16(&scan, &operation.class_id)) != 0 ||
            (ret = bb_get(&scan, operation.ln, 6)) != 0 || (ret = bb_getUInt8(&scan, &operation.index)) != 0)
        {
            return ret;
        }
        /* Attribute zero on Data returns both attributes. Check both rights
         * before doing any work, including any response signing requirements. */
        if (operation.kind == 1 && operation.class_id == DLMS_OBJECT_TYPE_DATA && operation.index == 0)
        {
            operation.index = 1;
            statuses[i] = svr_access_check_operation(settings, &operation);
            if (statuses[i] == 0)
            {
                operation.index = 2;
                statuses[i] = svr_access_check_operation(settings, &operation);
            }
        }
        else
        {
            statuses[i] = svr_access_check_operation(settings, &operation);
        }
    }
    if (settings->transaction.command != DLMS_COMMAND_NONE)
    {
        trans_clear(&settings->transaction);
    }
    bb_empty(body);
#ifndef DLMS_IGNORE_MALLOC
    if ((ret = bb_capacity(body, settings->base.maxPduSize)) != 0)
    {
        return ret;
    }
#endif
    if (gbt)
    {
        uint16_t overhead = 32;
#ifndef DLMS_IGNORE_HIGH_GMAC
        gxByteBuffer empty;
        uint16_t available;
        uint16_t old = settings->base.maxPduSize;
        BYTE_BUFFER_INIT(&empty);
        settings->base.maxPduSize = 65535;
        ret = dlms_pduAvailable(&settings->base, &empty, &available);
        settings->base.maxPduSize = old;
        if (ret != 0)
        {
            return ret;
        }
        overhead = (uint16_t)(65535u - available + 32u);
#endif
#ifdef DLMS_IGNORE_MALLOC
        if (bb_getCapacity(body) <= (uint32_t)(overhead + 3u * count))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        data_limit = bb_getCapacity(body) - overhead - 2u * count;
#else
        data_limit = 65535u - overhead - 2u * count;
#endif
    }
    else if (!svr_access_data_limit(settings, count, &data_limit))
    {
        return DLMS_ERROR_CODE_INVALID_COMMAND;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (bb_getCapacity(body) < data_limit + 2u * count + 12u)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
#endif
    settings->base.longInvokeID = invoke & 0xFFFFFF;
    settings->base.serviceClass =
        (invoke & 0x40000000UL) != 0 ? DLMS_SERVICE_CLASS_CONFIRMED : DLMS_SERVICE_CLASS_UN_CONFIRMED;
    settings->base.priority = (invoke & 0x80000000UL) != 0 ? DLMS_PRIORITY_HIGH : DLMS_PRIORITY_NORMAL;
    if ((invoke & 0x10000000UL) != 0)
    {
        if (data_limit < 2u + 11u * count)
        {
            return DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        if ((ret = bb_setUInt8(body, 1)) != 0 || (ret = hlp_setObjectCount(count, body)) != 0 ||
            (ret = bb_set(body, descriptors.data + descriptors.position, 10u * count)) != 0)
        {
            return ret;
        }
    }
    else if ((ret = bb_setUInt8(body, 0)) != 0)
    {
        return ret;
    }
    if ((ret = hlp_setObjectCount(count, body)) != 0)
    {
        return ret;
    }
    for (i = 0; ret == 0 && i != count; ++i)
    {
        memset(&operation, 0, sizeof(operation));
        operation.checked = 1;
        var_init(&operation.input);
        if ((ret = bb_getUInt8(&descriptors, &operation.kind)) != 0 ||
            (ret = bb_getUInt16(&descriptors, &operation.class_id)) != 0 ||
            (ret = bb_get(&descriptors, operation.ln, 6)) != 0 ||
            (ret = bb_getUInt8(&descriptors, &operation.index)) != 0)
        {
            break;
        }
        start = (uint16_t)inputs.position;
        ret = svr_access_scan_value(&inputs, 0);
        operation.encodedInput = inputs.data + start;
        operation.encodedInputSize = (uint16_t)(inputs.position - start);
#ifndef DLMS_IGNORE_MALLOC
        scan = inputs;
        scan.position = start;
        di_init(&info);
        if (ret == 0)
        {
            ret = dlms_getData(&scan, &info, &operation.input);
        }
#else
        (void)info;
#endif
        if (ret == 0 && stopped)
        {
            statuses[i] = DLMS_ERROR_CODE_READ_WRITE_DENIED;
            ret = bb_setUInt8(body, DLMS_DATA_TYPE_NONE);
        }
        else if (ret == 0 && statuses[i] == 0 && operation.kind == 1 &&
                 operation.class_id == DLMS_OBJECT_TYPE_DATA && operation.index == 0)
        {
            uint32_t previous = body->size;
            if (body->size + 11u + count - i > data_limit)
            {
                statuses[i] = DLMS_ERROR_CODE_READ_WRITE_DENIED;
            }
            else if ((ret = bb_setUInt8(body, DLMS_DATA_TYPE_STRUCTURE)) == 0 &&
                     (ret = bb_setUInt8(body, 2)) == 0 &&
                     (ret = bb_setUInt8(body, DLMS_DATA_TYPE_OCTET_STRING)) == 0 &&
                     (ret = bb_setUInt8(body, 6)) == 0 && (ret = bb_set(body, operation.ln, 6)) == 0)
            {
                operation.index = 2;
                ret = svr_access_run_operation(settings, &operation, body, &statuses[i], &data_limit, count,
                                               (uint16_t)(count - i - 1));
            }
            if (ret == 0 && statuses[i] != 0)
            {
                body->size = previous;
                ret = bb_setUInt8(body, DLMS_DATA_TYPE_NONE);
            }
        }
        else if (ret == 0)
        {
            ret = svr_access_run_operation(settings, &operation, body, &statuses[i], &data_limit, count,
                                           (uint16_t)(count - i - 1));
        }
        if ((invoke & 0x20000000UL) != 0 && statuses[i] != 0)
        {
            stopped = 1;
        }
        var_clear(&operation.input);
    }
    if (ret == 0 && settings->base.serviceClass == DLMS_SERVICE_CLASS_UN_CONFIRMED)
    {
        bb_empty(body);
#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
        if (gbt && settings->info.blockNumber != 0)
        {
            return svr_beginGbt(settings, body, request);
        }
#endif
        bb_empty(request);
        return 0;
    }
    if (ret == 0)
    {
        ret = hlp_setObjectCount(count, body);
    }
    for (i = 0; ret == 0 && i != count; ++i)
    {
        unsigned char kind = descriptors.data[descriptors.position - 10u * count + 10u * i];
        if ((ret = bb_setUInt8(body, kind)) == 0)
        {
            ret = bb_setUInt8(body, statuses[i]);
        }
    }
    if (ret == 0)
    {
        params_initLN(&parameters, &settings->base, invoke, DLMS_COMMAND_ACCESS_RESPONSE, 0xFF, NULL, body, 0xFF,
                      settings->info.encryptedCommand, 0, 1);
        ret = dlms_getLNPdu(&parameters, body);
        if (ret == 0 && !gbt && body->size > settings->base.maxPduSize)
        {
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
        if (ret == 0 && gbt && (body->size > settings->base.maxPduSize || settings->info.blockNumber != 0))
        {
            return svr_beginGbt(settings, body, request);
        }
#endif
        if (ret == 0)
        {
            bb_empty(request);
            ret = bb_set(request, body->data, body->size);
        }
    }
    bb_empty(body);
    return ret;
}
#endif


#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
static int svr_gbtGetDescriptor(gxByteBuffer *input, access_operation *operation)
{
    unsigned char selection;
    uint32_t start;
    int ret;
    memset(operation, 0, sizeof(*operation));
    operation->kind = 1;
    if ((ret = bb_getUInt16(input, &operation->class_id)) != 0 || (ret = bb_get(input, operation->ln, 6)) != 0 ||
        (ret = bb_getUInt8(input, &operation->index)) != 0 || (ret = bb_getUInt8(input, &selection)) != 0)
    {
        return ret;
    }
    if (selection != 0)
    {
        if ((ret = bb_getUInt8(input, &operation->selector)) != 0)
        {
            return ret;
        }
        start = input->position;
        if ((ret = svr_access_scan_value(input, 0)) != 0)
        {
            return ret;
        }
        operation->encodedInput = input->data + start;
        operation->encodedInputSize = (uint16_t)(input->position - start);
    }
    return 0;
}
#endif

#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
static int svr_handleGbtGet(dlmsServerSettings *settings, gxByteBuffer *request, unsigned char type,
                            unsigned char invoke)
{
    gxByteBuffer scan = *request, descriptors;
    gxByteBuffer *body = &settings->transaction.data;
    access_operation operation;
    gxLNParameters p;
    uint16_t count = 1, i;
    uint32_t limit, start;
    unsigned char status = 0;
    int ret;
    if (svr_snapshotOverlaps(body, request) || svr_snapshotOverlaps(body, &settings->info.data) ||
        svr_snapshotOverlaps(body, &settings->sendPdu) || svr_snapshotOverlaps(body, &settings->receivedData))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (type == DLMS_GET_COMMAND_TYPE_WITH_LIST && ((ret = svr_access_count(&scan, &count)) != 0 || count == 0))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    descriptors = scan;
    for (i = 0; i != count; ++i)
    {
        if ((ret = svr_gbtGetDescriptor(&scan, &operation)) != 0)
        {
            return ret;
        }
    }
    if (scan.position != scan.size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (settings->transaction.command != DLMS_COMMAND_NONE)
    {
        trans_clear(&settings->transaction);
    }
    bb_empty(body);
#ifdef DLMS_IGNORE_MALLOC
    if (bb_getCapacity(body) <= 256u + 3u * count)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    limit = bb_getCapacity(body) - 256u - 2u * count;
#else
    limit = 65000u - 2u * count;
    if ((ret = bb_capacity(body, settings->base.maxPduSize)) != 0)
    {
        return ret;
    }
#endif
    ret = 0;
    if (type == DLMS_GET_COMMAND_TYPE_WITH_LIST)
    {
        ret = hlp_setObjectCount(count, body);
    }
    for (i = 0; ret == 0 && i != count; ++i)
    {
        ret = svr_gbtGetDescriptor(&descriptors, &operation);
        start = body->size;
        if (ret == 0 && type == DLMS_GET_COMMAND_TYPE_WITH_LIST)
        {
            ret = bb_setUInt8(body, 0);
        }
        if (ret == 0)
        {
            ret =
                svr_access_run_operation(settings, &operation, body, &status, &limit, count, (uint16_t)(count - i - 1));
        }
        if (ret == 0 && status != 0)
        {
            body->size = start;
            if (type == DLMS_GET_COMMAND_TYPE_WITH_LIST)
            {
                if ((ret = bb_setUInt8(body, 1)) == 0)
                {
                    ret = bb_setUInt8(body, status);
                }
            }
        }
    }
    if (ret == 0)
    {
        params_initLN(&p, &settings->base, invoke, DLMS_COMMAND_GET_RESPONSE,
                      type == DLMS_GET_COMMAND_TYPE_WITH_LIST ? 3 : 1, NULL, body,
                      type == DLMS_GET_COMMAND_TYPE_WITH_LIST ? 0xFF : status, settings->info.encryptedCommand, 0, 1);
        ret = dlms_getLNPdu(&p, body);
        if (ret == 0 && (body->size > settings->base.maxPduSize || settings->info.blockNumber != 0))
        {
            return svr_beginGbt(settings, body, request);
        }
        if (ret == 0)
        {
            bb_empty(request);
            ret = bb_set(request, body->data, body->size);
        }
    }
    bb_empty(body);
    return ret;
}
#endif

#endif

#ifdef DLMS_IGNORE_ACCESS
int svr_handleAccessRequest(dlmsServerSettings *settings, gxByteBuffer *request)
{
    (void)settings;
    (void)request;
    return DLMS_ERROR_CODE_NOT_IMPLEMENTED;
}
#endif

/** Execute one service and frame its reply. HDLC continuation controls advance
 * only N(S); a new service response also acknowledges its incoming I-frame.
 */
static int svr_handleCommand(dlmsServerSettings *settings, DLMS_COMMAND cmd, gxByteBuffer *data, gxByteBuffer *reply)
{
    int ret = 0;
    unsigned char frame = 0;
    switch (cmd)
    {
#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
    case DLMS_COMMAND_GENERAL_BLOCK_TRANSFER:
        ret = svr_gbtAcknowledgement(settings, data);
        if (ret == 0 && data->size == 0)
        {
            return 0;
        }
        break;
#endif

#ifndef DLMS_IGNORE_PUSH_SETUP
    case DLMS_COMMAND_DATA_NOTIFICATION_CONFIRM:
    {
        gxObject *object;
        uint16_t pos;
        const gxtime *receivedAt = NULL;
#ifndef DLMS_IGNORE_HIGH_GMAC
        if (GX_PRUNING_SECURITY(settings) != DLMS_SECURITY_NONE && settings->info.encryptedCommand == DLMS_COMMAND_NONE)
        {
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
#endif
#ifndef DLMS_IGNORE_CLOCK
        if (settings->defaultClock != NULL)
        {
            receivedAt = &settings->defaultClock->time;
        }
#endif
        for (pos = 0; pos != settings->base.objects.size; ++pos)
        {
            if ((ret = oa_getByIndex(&settings->base.objects, pos, &object)) != 0)
            {
                return ret;
            }
            if (object->objectType == DLMS_OBJECT_TYPE_PUSH_SETUP &&
                notify_handlePushConfirmation((gxPushSetup *)object, &settings->info, receivedAt) == 0)
            {
                bb_clear(data);
                return 0;
            }
        }
        /*Unsolicited or duplicate ACKs are ignored without generating another ACK.
         */
        bb_clear(data);
        return 0;
    }
#endif
#if !defined(DLMS_IGNORE_ACCESS)
    case DLMS_COMMAND_ACCESS_REQUEST:
        if (!settings->base.useLogicalNameReferencing ||
            (!settings->info.preEstablished && ((settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0 ||
                                                (settings->base.negotiatedConformance & GX_DLMS_ACCESS_CONFORMANCE) == 0)))
        {
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        else if (GX_PRUNING_SECURITY(settings) > DLMS_SECURITY_NONE &&
                 settings->info.encryptedCommand == DLMS_COMMAND_NONE)
        {
            ret = DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
        else
        {
            ret = svr_handleAccessRequest(settings, data);
            if (ret == DLMS_ERROR_CODE_INVALID_PARAMETER)
            {
                ret = DLMS_ERROR_CODE_INVALID_COMMAND;
            }
            else if (ret == 0 && data->size == 0)
            {
#ifndef DLMS_IGNORE_HDLC
                if (dlms_useHdlc(settings->base.interfaceType))
                {
                    (void)getReceiverReady(&settings->base);
                }
#endif
                return 0;
            }
        }
        break;
#endif

#ifndef DLMS_IGNORE_SET
    case DLMS_COMMAND_SET_REQUEST:
        if ((ret = svr_prepareSigning(settings, cmd, data)) != 0)
        {
            break;
        }
        /*If connection is not established. */
        if (!settings->info.preEstablished && ((settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0 ||
                                               /*If service is not negotiated. */
                                               (settings->base.negotiatedConformance & DLMS_CONFORMANCE_SET) == 0))
        {
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        else if (GX_PRUNING_SECURITY(settings) > DLMS_SECURITY_NONE &&
                 settings->info.encryptedCommand == DLMS_COMMAND_NONE)
        {
            /*If client try to write value without ciphering. */
            ret = DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
        else
        {
            ret = svr_handleSetRequest(settings, data);
        }
        break;
#endif /*DLMS_IGNORE_SET */
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
    case DLMS_COMMAND_WRITE_REQUEST:
        if ((ret = svr_prepareSigning(settings, cmd, data)) != 0)
        {
            break;
        }
        if (GX_PRUNING_SECURITY(settings) > DLMS_SECURITY_NONE && settings->info.encryptedCommand == DLMS_COMMAND_NONE)
        {
            ret = DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
            break;
        }
        /*Connection establised is checked inside of the function because of HLS. */
        if ((settings->base.negotiatedConformance & DLMS_CONFORMANCE_WRITE) == 0)
        {
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        else
        {
            ret = svr_handleWriteRequest(settings, data);
        }
        break;
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
    case DLMS_COMMAND_GET_REQUEST:
        if ((ret = svr_prepareSigning(settings, cmd, data)) != 0)
        {
            break;
        }
        /*If connection is not established. */
        if (!settings->info.preEstablished && ((settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0 ||
                                               /*If service is not negotiated. */
                                               (settings->base.negotiatedConformance & DLMS_CONFORMANCE_GET) == 0))
        {
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        else if (GX_PRUNING_SECURITY(settings) > DLMS_SECURITY_NONE &&
                 settings->info.encryptedCommand == DLMS_COMMAND_NONE)
        {
            /*If client try to read value without ciphering. */
            ret = DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
        else
        {
            /*Check is client reading frames. */
            if (settings->transaction.command != DLMS_COMMAND_NONE && data->position == data->size)
            {
                data->position = 0;
            }
            else
            {
                ret = svr_handleGetRequest(settings, data);
            }
        }
        break;
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
    case DLMS_COMMAND_READ_REQUEST:
        if ((ret = svr_prepareSigning(settings, cmd, data)) != 0)
        {
            break;
        }
        if (GX_PRUNING_SECURITY(settings) > DLMS_SECURITY_NONE && settings->info.encryptedCommand == DLMS_COMMAND_NONE)
        {
            ret = DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
            break;
        }
        /*If connection is not established. */
        if (!settings->info.preEstablished && ((settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0 ||
                                               /*If service is not negotiated. */
                                               (settings->base.negotiatedConformance & DLMS_CONFORMANCE_READ) == 0))
        {
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        else
        {
            if (settings->transaction.command != DLMS_COMMAND_NONE && data->position == data->size)
            {
                data->position = 0;
            }
            else
            {
                ret = svr_handleReadRequest(settings, data);
            }
        }
        break;
#endif /*!defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
#ifndef DLMS_IGNORE_ACTION
    case DLMS_COMMAND_METHOD_REQUEST:
        if ((ret = svr_prepareSigning(settings, cmd, data)) != 0)
        {
            break;
        }
        /*Connection established is checked inside of the function because of HLS.
         */
        /*If service is not negotiated. */
        if (!settings->info.preEstablished && (settings->base.negotiatedConformance & DLMS_CONFORMANCE_ACTION) == 0 &&
            !(settings->base.authentication > DLMS_AUTHENTICATION_LOW &&
              (settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0))
        {
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        else if (GX_PRUNING_SECURITY(settings) > DLMS_SECURITY_NONE &&
                 settings->info.encryptedCommand == DLMS_COMMAND_NONE)
        {
            /*If client try to invoke action without ciphering. */
            ret = DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
        else
        {
            ret = svr_handleMethodRequest(settings, data);
            if (ret != 0)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("handleMethodRequest failed. "), ret);
#endif /*DLMS_DEBUG */
            }
        }
        break;
#endif /*DLMS_IGNORE_ACTION */
#ifndef DLMS_IGNORE_HDLC
    case DLMS_COMMAND_SNRM:
        if ((ret = svr_handleSnrmRequest(settings, data)) == 0)
        {
            settings->base.connected = DLMS_CONNECTION_STATE_HDLC;
            frame = DLMS_COMMAND_UA;
        }
        else
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("handleSnrmRequest failed. "), ret);
#endif /*DLMS_DEBUG */
        }
        break;
#endif /*DLMS_IGNORE_HDLC */
    case DLMS_COMMAND_AARQ:
        ret = svr_HandleAarqRequest(settings, data);
        if (ret != 0)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("HandleAarqRequest failed. "), ret);
#endif /*DLMS_DEBUG */
        }
        break;
    case DLMS_COMMAND_RELEASE_REQUEST:
        ret = svr_handleReleaseRequest(settings, data);
        if (ret == 0)
        {
            svr_disconnected(settings);
            settings->base.connected &= ~DLMS_CONNECTION_STATE_DLMS;
        }
        break;
#ifndef DLMS_IGNORE_HDLC
    case DLMS_COMMAND_DISC:
        ret = svr_generateDisconnectRequest(settings, data);
        if (settings->base.connected != DLMS_CONNECTION_STATE_NONE)
        {
            svr_disconnected(settings);
            settings->base.connected = DLMS_CONNECTION_STATE_NONE;
        }
        frame = DLMS_COMMAND_UA;
        break;
#endif /*DLMS_IGNORE_HDLC */
#ifndef DLMS_IGNORE_PLC
    case DLMS_COMMAND_DISCOVER_REQUEST:
    {
        gxPlcRegister r;
        svr_parseDiscoverRequest(data, &r);
        {
            unsigned char newMeter = settings->base.plcSettings.macSourceAddress == 0xFFE &&
                                     settings->base.plcSettings.macDestinationAddress == 0xFFF;
            return svr_discoverReport(&settings->base, &settings->base.plcSettings.systemTitle, newMeter, reply);
        }
    }
    case DLMS_COMMAND_REGISTER_REQUEST:
        svr_parseRegisterRequest(&settings->base, data);
        return svr_discoverReport(&settings->base, &settings->base.plcSettings.systemTitle, 0, reply);
    case DLMS_COMMAND_PING_REQUEST:
        break;
#endif /*DLMS_IGNORE_PLC */
    case DLMS_COMMAND_NONE:
#ifndef DLMS_IGNORE_HDLC
        /* An RR requests the remaining bytes, not a new application response.
         * Preserve the explicit control instead of dlms_addFrame's default. */
        data->position = 0;
        if (dlms_useHdlc(settings->base.interfaceType))
        {
            return dlms_getHdlcFrame(&settings->base, getNextSend(&settings->base, 0), data, reply);
        }
#endif
        break;
    default:
#ifdef DLMS_CUSTOM_PDU
        if ((ret = svr_handleCustomPDU(&settings->base, cmd, data)) != 0)
        {
            /*Invalid command. */
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("Unknown command. "), cmd);
#endif /*DLMS_DEBUG */
            ret = DLMS_ERROR_CODE_INVALID_COMMAND;
        }
        if (ret == DLMS_ERROR_CODE_INVALID_COMMAND)
        {
            bb_clear(data);
            if (settings->base.useLogicalNameReferencing)
            {
                ret = svr_generateExceptionResponse(&settings->base, DLMS_EXCEPTION_STATE_ERROR_SERVICE_NOT_ALLOWED,
                                                    DLMS_ERROR_CODE_INVALID_COMMAND, data);
            }
            else
            {
                ret = svr_generateConfirmedServiceError(settings, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR,
                                                        DLMS_SERVICE_ERROR_SERVICE, DLMS_SERVICE_UNSUPPORTED, data);
            }
        }
#else
        /*Invalid command. */
#ifdef DLMS_DEBUG
        svr_notifyTrace(GET_STR_FROM_EEPROM("Unknown command. "), cmd);
#endif /*DLMS_DEBUG */
        ret = DLMS_ERROR_CODE_INVALID_COMMAND;
    }
    if (ret == DLMS_ERROR_CODE_INVALID_COMMAND)
    {
        bb_clear(data);
        if (settings->base.useLogicalNameReferencing)
        {
            ret = svr_generateExceptionResponse(&settings->base, DLMS_EXCEPTION_STATE_ERROR_SERVICE_NOT_ALLOWED,
                                                DLMS_ERROR_CODE_INVALID_COMMAND, data);
        }
        else
        {
            ret = svr_generateConfirmedServiceError(settings, DLMS_CONFIRMED_SERVICE_ERROR_INITIATE_ERROR,
                                                    DLMS_SERVICE_ERROR_SERVICE, DLMS_SERVICE_UNSUPPORTED, data);
        }
#endif /*DLMS_CUSTOM_PDU */
    }
    if (ret == DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL || ret == DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR ||
        ret == DLMS_ERROR_CODE_INVALID_SECURITY_SUITE)
    {
        bb_clear(data);
        ret = svr_generateExceptionResponse(&settings->base, DLMS_EXCEPTION_STATE_ERROR_SERVICE_NOT_ALLOWED, ret, data);
        if (cmd == DLMS_COMMAND_AARQ)
        {
            /*Meter is asked to reset the settings after the reply message is
             * generated. */
            cmd = DLMS_COMMAND_RELEASE_REQUEST;
        }
    }
    if (ret != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    if ((settings->base.interfaceType == DLMS_INTERFACE_TYPE_HDLC ||
         settings->base.interfaceType == DLMS_INTERFACE_TYPE_HDLC_WITH_MODE_E) && settings->hdlc != NULL &&
        bb_available(data) > settings->hdlc->maximumInfoLengthTransmit)
    {
        settings->info.moreData |= DLMS_DATA_REQUEST_TYPES_FRAME;
    }
#endif

#if !defined(DLMS_IGNORE_GENERAL_BLOCK_TRANSFER)
    if ((settings->base.negotiatedConformance & GX_DLMS_GBT_CONFORMANCE) != 0 &&
        cmd != DLMS_COMMAND_GENERAL_BLOCK_TRANSFER && settings->transaction.serialized != 2 &&
        (data->size > settings->base.maxPduSize || settings->info.blockNumber != 0))
    {
        if ((ret = svr_beginGbt(settings, data, data)) != 0)
        {
            return ret;
        }
    }
#endif
    if (settings->base.serviceClass == DLMS_SERVICE_CLASS_CONFIRMED ||
        (settings->transaction.serialized == 2 && settings->transaction.data.size == 2))
    {
        /* An unconfirmed GBT service has a transport ACK, never an application reply.
         * Otherwise reply is not sent if serviceClass is DLMS_SERVICE_CLASS_UN_CONFIRMED. */
        ret = dlms_addFrame(&settings->base, frame, data, reply);
    }
    else
    {
        bb_clear(reply);
    }
    if (cmd == DLMS_COMMAND_DISC ||
        (settings->base.interfaceType == DLMS_INTERFACE_TYPE_WRAPPER && cmd == DLMS_COMMAND_RELEASE_REQUEST))
    {
        svr_reset(settings);
    }
#ifdef DLMS_DEBUG
    if (ret != 0)
    {
        svr_notifyTrace(GET_STR_FROM_EEPROM("svr_handleCommand"), ret);
    }
#endif /*DLMS_DEBUG */
    return ret;
}

int svr_handleRequest(dlmsServerSettings *settings, gxByteBuffer *data, gxByteBuffer *reply)
{
    if (data == NULL || data->data == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return svr_handleRequest2(settings, data->data, (uint16_t)bb_available(data), reply);
}

int svr_handleRequest3(dlmsServerSettings *settings, unsigned char data, gxByteBuffer *reply)
{
    return svr_handleRequest2(settings, &data, 1, reply);
}

int svr_handleRequest2(dlmsServerSettings *settings, unsigned char *buff, uint16_t size, gxByteBuffer *reply)
{
    gxServerReply sr;
    sr.data = buff;
    sr.dataSize = size;
    sr.reply = reply;
    return svr_handleRequest4(settings, &sr);
}

/* Find IEC frame.Sometimes there are extra bytes or multiple packets on the
 * data so they are removed.*/
static int svr_getIecPacket(dlmsServerSettings *settings)
{
    if (settings->receivedData.size < 5)
    {
        return DLMS_ERROR_CODE_FALSE;
    }
    {
        int ret;
        int pos;
        unsigned char ch;
        int eop = -1;
        int bop = -1;
        /*Find EOP. */
        for (pos = settings->receivedData.size - 2; pos != 2; --pos)
        {
            if ((ret = bb_getUInt8ByIndex(&settings->receivedData, pos, &ch) == 0) && ch == 0x0D &&
                (ret = bb_getUInt8ByIndex(&settings->receivedData, pos + 1, &ch) == 0) && ch == 0x0A)
            {
                eop = pos;
                break;
            }
            if (ret != 0)
            {
                break;
            }
        }
        if (eop == -1)
        {
            return DLMS_ERROR_CODE_FALSE;
        }
        /*Find BOP */
        for (pos = eop - 1; pos >= 0; --pos)
        {
            if ((ret = bb_getUInt8ByIndex(&settings->receivedData, pos, &ch) != 0))
            {
                break;
            }
            if (ch == 6 ||
                (pos + 2 < (int)settings->receivedData.size && ch == '/' &&
                 (ret = bb_getUInt8ByIndex(&settings->receivedData, pos + 1, &ch)) == 0 && ch == (unsigned char)'?' &&
                 (ret = bb_getUInt8ByIndex(&settings->receivedData, pos + 2, &ch)) == 0 && ch == (unsigned char)'!'))
            {
                bop = pos;
                break;
            }
        }
        if (bop == -1)
        {
            return DLMS_ERROR_CODE_FALSE;
        }
        settings->receivedData.position = bop;
        return ret;
    }
}

int svr_handleRequest4(dlmsServerSettings *settings, gxServerReply *sr)
{
    if (sr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    {
        int ret;
        unsigned char first;
        gxByteBuffer *pdu = settings->sendPdu.data != NULL && settings->sendPdu.data != settings->info.data.data
                                ? &settings->sendPdu
                                : &settings->info.data;
        /*The frame reply is independent of the PDU workspace. Never return a stale
         * frame. */
        bb_clear(sr->reply);
        if (sr->data == NULL || sr->dataSize == 0)
        {
            return 0;
        }
        if (!settings->initialized)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("Server not Initialized."), -1);
#endif /*DLMS_DEBUG */
            /*Server not Initialized. */
            return DLMS_ERROR_CODE_NOT_INITIALIZED;
        }
        /*Check frame using inter Charachter Timeout. */
#if !defined(DLMS_IGNORE_HDLC) || !defined(DLMS_IGNORE_IEC_HDLC_SETUP)
        if (IS_HDLC(settings->base.interfaceType) && settings->hdlc != NULL &&
            settings->hdlc->interCharachterTimeout != 0)
        {
            uint32_t now = time_elapsed();
            uint32_t elapsed = now - settings->frameReceived;
            /*If frame shoud be fully received. */
            if (elapsed >= settings->hdlc->interCharachterTimeout)
            {
                settings->receivedData.position = settings->receivedData.size = 0;
            }
            settings->frameReceived = now;
        }
#endif /*!defined(DLMS_IGNORE_HDLC) || !defined(DLMS_IGNORE_IEC_HDLC_SETUP) */
        if (bb_isAttached(&settings->receivedData) &&
            settings->receivedData.size + sr->dataSize > bb_getCapacity(&settings->receivedData))
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("svr_handleRequest2 bb_isAttached failed. "), -1);
#endif /*DLMS_DEBUG */
#ifndef DLMS_IGNORE_HDLC
            /*Send U-Frame Frame Reject if we have received more data that can fit to
             * one HDLC frame. */
            if (IS_HDLC(settings->base.interfaceType))
            {
                ret = dlms_getHdlcFrame(&settings->base, DLMS_COMMAND_REJECTED, NULL, sr->reply);
                settings->receivedData.position = settings->receivedData.size = 0;
                reply_clear2(&settings->info, 1);
            }
            else
            {
                ret = 0;
            }
#else
            ret = 0;
#endif /*DLMS_IGNORE_HDLC */
            return ret;
        }
        if (bb_set(&settings->receivedData, sr->data, sr->dataSize) != 0)
        {
            /*If client is sending junk data. */
            bb_clear(&settings->receivedData);
            return 0;
        }
        first = settings->base.serverAddress == 0 && settings->base.clientAddress == 0;
#if !defined(DLMS_IGNORE_IEC) && !defined(DLMS_IGNORE_IEC_LOCAL_PORT_SETUP)
        /*If using optical probe. */
        if (settings->base.interfaceType == DLMS_INTERFACE_TYPE_HDLC_WITH_MODE_E)
        {
            unsigned char ch;
            if (settings->base.connected == DLMS_CONNECTION_STATE_NONE)
            {
                /*If IEC packet not found or it's not fully received. */
                if (svr_getIecPacket(settings) != 0)
                {
                    return 0;
                }
                if (bb_getUInt8ByIndex(&settings->receivedData, settings->receivedData.position, &ch) != 0)
                {
                    return 0;
                }
                sr->newBaudRate = 0;
                if (ch == 6)
                {
                    /*User changes the baud rate. */
                    /*Only Mode E is allowed. */
                    if (bb_getUInt8ByIndex(&settings->receivedData, settings->receivedData.position + 1, &ch) != 0 ||
                        ch != 0x32 ||
                        bb_getUInt8ByIndex(&settings->receivedData, settings->receivedData.position + 3, &ch) != 0 ||
                        ch != 0x32)
                    {
                        return 0;
                    }
                    if (bb_getUInt8ByIndex(&settings->receivedData, settings->receivedData.position + 2, &ch) != 0)
                    {
                        return 0;
                    }
                    {
                        DLMS_BAUD_RATE baudrate = (DLMS_BAUD_RATE)ch - '0';
                        if (baudrate > settings->localPortSetup->proposedBaudrate)
                        {
                            baudrate = settings->localPortSetup->proposedBaudrate;
                        }
                        bb_clear(&settings->receivedData);
                        /*Return used baud rate. */
                        settings->base.connected = DLMS_CONNECTION_STATE_IEC;
                        /*"2" //(HDLC protocol procedure) (Binary mode) */
                        /*Set mode E. */
                        {
                            unsigned char tmp[] = {0x06,
                                                   /*"2" HDLC protocol procedure (Mode E) */
                                                   (unsigned char)'2',
                                                   /*Send Baud rate character */
                                                   0,
                                                   /*Mode control character */
                                                   (unsigned char)'2', 13, 10};
                            tmp[2] = (unsigned char)('0' + baudrate);
                            if ((ret = bb_set(sr->reply, tmp, sizeof(tmp))) != 0)
                            {
                                return 0;
                            }
                            /*Change the baud rate. */
                            sr->newBaudRate = 300 << (uint16_t)baudrate;
                        }
                    }
                }
                else if (bb_getUInt8ByIndex(&settings->receivedData, settings->receivedData.position, &ch) == 0 &&
                         ch == '/')
                {
                    gxByteBuffer meterAddress;
                    bb_attach(&meterAddress, settings->receivedData.data, settings->receivedData.position + 3,
                              bb_available(&settings->receivedData) - 5);
                    /*If meter address is wrong. */
                    if (bb_size(&meterAddress) != 0 &&
                        bb_compare(&settings->localPortSetup->deviceAddress, meterAddress.data, meterAddress.size) != 0)
                    {
                        bb_clear(&settings->receivedData);
                        return 0;
                    }
                    bb_clear(&settings->receivedData);
                    bb_clear(sr->reply);
                    if (bb_setUInt8(sr->reply, '/') != 0 ||
                        /*Add flag ID. */
                        bb_set(sr->reply, settings->flagId, 3) != 0 ||
                        /*Add proposed baud rate. */
                        bb_setUInt8(sr->reply, '0' + settings->localPortSetup->proposedBaudrate) != 0 ||
                        /*Add device address. */
                        bb_set(sr->reply, settings->localPortSetup->deviceAddress.data,
                               settings->localPortSetup->deviceAddress.size) != 0 ||
                        bb_setUInt8(sr->reply, '\r') != 0 || bb_setUInt8(sr->reply, '\n') != 0)
                    {
                        return 0;
                    }
                }
                return 0;
            }
        }
#endif /* !defined(DLMS_IGNORE_IEC) && \
          !defined(DLMS_IGNORE_IEC_LOCAL_PORT_SETUP) */
        if ((ret = dlms_getData2(&settings->base, &settings->receivedData, &settings->info, first)) != 0)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("svr_handleRequest2 dlms_getData2 failed. "), ret);
#endif /*DLMS_DEBUG */
            if (ret == DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL ||
                ret == DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR || ret == DLMS_ERROR_CODE_INVALID_SECURITY_SUITE ||
                ret == DLMS_ERROR_CODE_INVALID_TAG || ret == DLMS_ERROR_CODE_INVALID_COMMAND)
            {
                bb_clear(&settings->receivedData);
                bb_clear(sr->reply);
                reply_clear2(&settings->info, 1);
                {
                    gxByteBuffer data;
                    static unsigned char tmp[10];
                    bb_attach(&data, tmp, 0, sizeof(tmp));
                    if ((ret = svr_generateExceptionResponse(
                             &settings->base, DLMS_EXCEPTION_STATE_ERROR_SERVICE_UNKNOWN, ret, &data)) != 0)
                    {
                        return ret;
                    }
                    return dlms_addFrame(&settings->base, 0, &data, sr->reply);
                }
            }
            else if (ret == DLMS_ERROR_CODE_INVALID_SERVER_ADDRESS)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid server address. "), -1);
#endif /*DLMS_DEBUG */
                return 0;
            }
            else if (ret == DLMS_ERROR_CODE_INVALID_CLIENT_ADDRESS)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid client address. "), -1);
#endif /*DLMS_DEBUG */
                if (settings->info.preEstablished)
                {
                    svr_disconnected(settings);
                    svr_reset(settings);
                    first = 1;
                    settings->receivedData.position = 0;
                    if ((ret = dlms_getData2(&settings->base, &settings->receivedData, &settings->info, first)) != 0)
                    {
                        settings->receivedData.position = settings->receivedData.size = 0;
                        return ret;
                    }
                }
#ifndef DLMS_IGNORE_HDLC
                else if (IS_HDLC(settings->base.interfaceType) &&
                         (settings->base.connected & DLMS_CONNECTION_STATE_HDLC) != 0)
                {
                    ret = dlms_getHdlcFrame(&settings->base, DLMS_COMMAND_REJECTED, NULL, sr->reply);
                    settings->receivedData.position = settings->receivedData.size = 0;
                    return ret;
                }
#endif /*DLMS_IGNORE_HDLC */
                settings->receivedData.position = settings->receivedData.size = 0;
                reply_clear2(&settings->info, 1);
                return 0;
            }
            else if (ret == DLMS_ERROR_CODE_INVALID_FRAME_NUMBER)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid frame number. "), -1);
#endif /*DLMS_DEBUG */
#ifndef DLMS_IGNORE_HDLC
                if ((settings->base.connected & DLMS_CONNECTION_STATE_HDLC) != 0)
                {
                    settings->dataReceived = time_elapsed();
                    ret = dlms_getHdlcFrame(
                        &settings->base, (unsigned char)((settings->base.senderFrame & 0xE0) | 0x11), NULL, sr->reply);
                    settings->receivedData.position = settings->receivedData.size = 0;
                    return ret;
                }
#endif /*DLMS_IGNORE_HDLC */
                settings->receivedData.position = settings->receivedData.size = 0;
                reply_clear2(&settings->info, 1);
                return 0;
            }
            else
            {
#ifndef DLMS_IGNORE_HDLC
                if (ret != DLMS_ERROR_CODE_WRONG_CRC && IS_HDLC(settings->base.interfaceType) &&
                    (settings->base.connected & DLMS_CONNECTION_STATE_HDLC) != 0)
                {
                    ret = dlms_getHdlcFrame(&settings->base, DLMS_COMMAND_REJECTED, NULL, sr->reply);
                    settings->receivedData.position = settings->receivedData.size = 0;
                    return ret;
                }
#endif /*DLMS_IGNORE_HDLC */
                settings->receivedData.position = settings->receivedData.size = 0;
                reply_clear2(&settings->info, 1);
                return 0;
            }
        }
        /* If all data is not received yet. */
        if (!settings->info.complete)
        {
            return 0;
        }
        bb_clear(&settings->receivedData);
        if (settings->info.command == DLMS_COMMAND_DISC && (settings->base.connected & DLMS_CONNECTION_STATE_HDLC) == 0)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("Disconnecting from the meter. "), -1);
#endif /*DLMS_DEBUG */
#ifndef DLMS_IGNORE_HDLC
            ret = dlms_getHdlcFrame(&settings->base, DLMS_COMMAND_DISCONNECT_MODE, NULL, sr->reply);
#endif /*DLMS_IGNORE_HDLC */
            reply_clear2(&settings->info, 1);
            return ret;
        }

        if ((first || settings->info.command == DLMS_COMMAND_SNRM ||
             (settings->base.interfaceType == DLMS_INTERFACE_TYPE_WRAPPER &&
              settings->info.command == DLMS_COMMAND_AARQ)) &&
            settings->base.interfaceType != DLMS_INTERFACE_TYPE_PDU)
        {
#ifndef DLMS_IGNORE_HDLC
            if (IS_HDLC(settings->base.interfaceType) && settings->info.preEstablished)
            {
                svr_disconnected(settings);
            }
#endif /*DLMS_IGNORE_HDLC */
            /* Check is data send to this server. */
            if (settings->base.interfaceType == DLMS_INTERFACE_TYPE_WRAPPER &&
                settings->info.command == DLMS_COMMAND_AARQ)
            {
                if (!svr_isTarget(&settings->base, settings->base.serverAddress, settings->base.clientAddress))
                {
                    if ((settings->base.connected & DLMS_CONNECTION_STATE_DLMS) == 0)
                    {
                        settings->base.serverAddress = settings->base.clientAddress = 0;
                    }
                    reply_clear2(&settings->info, 1);
                    return 0;
                }
            }
#ifndef DLMS_IGNORE_HDLC
            if (IS_HDLC(settings->base.interfaceType))
            {
                settings->base.connected |= DLMS_CONNECTION_STATE_HDLC;
                svr_connected(settings);
            }
#endif /*DLMS_IGNORE_HDLC */
        }
        /* If client want next frame. */
#ifndef DLMS_IGNORE_HDLC
        if ((settings->info.moreData & DLMS_DATA_REQUEST_TYPES_FRAME) == DLMS_DATA_REQUEST_TYPES_FRAME)
        {
            settings->dataReceived = time_elapsed();
            return dlms_getHdlcFrame(&settings->base, getReceiverReady(&settings->base), NULL, sr->reply);
        }
#endif /*DLMS_IGNORE_HDLC */
        if ((settings->info.moreData & DLMS_DATA_REQUEST_TYPES_GBT) != 0)
        {
            unsigned char memory[12];
            gxByteBuffer ack;
            uint16_t consumed;
            bb_attach(&ack, memory, 0, sizeof(memory));
            ret = dlms_getGbtBlock(&settings->base, NULL, 0, 1, settings->info.blockNumber, &ack, &consumed);
            if (ret == 0)
            {
                ret = dlms_addFrame(&settings->base, 0, &ack, sr->reply);
            }
            settings->info.command = DLMS_COMMAND_NONE;
            settings->info.data.position = settings->info.data.size;
            return ret;
        }
        /* Update command if transaction and next frame is asked. */
        if (settings->info.command == DLMS_COMMAND_NONE)
        {
            if (settings->transaction.command != DLMS_COMMAND_NONE)
            {
                /*If client wants next PDU. */
                if (pdu->size == 0)
                {
                    settings->info.command = settings->transaction.command;
                }
                else
                {
                    pdu->position = 0;
#ifndef DLMS_IGNORE_HDLC
                    /*Return rest of frame. */
                    return dlms_getHdlcFrame(&settings->base, getNextSend(&settings->base, 0), pdu, sr->reply);
#endif /*DLMS_IGNORE_HDLC */
                }
            }
            else if (pdu->size == 0)
            {
                settings->dataReceived = time_elapsed();
#ifndef DLMS_IGNORE_HDLC
                return dlms_getHdlcFrame(&settings->base, getKeepAlive(&settings->base), NULL, sr->reply);
#endif /*DLMS_IGNORE_HDLC */
            }
        }
        /*Check inactivity timeout. */
#ifndef DLMS_IGNORE_HDLC
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
        if (IS_HDLC(settings->base.interfaceType) && settings->hdlc != NULL && settings->hdlc->inactivityTimeout != 0)
        {
            if (settings->info.command != DLMS_COMMAND_SNRM)
            {
                uint32_t elapsed = time_elapsed() - settings->dataReceived;
                elapsed /= 1000;
                /*If inactivity time out is elapsed. */
                if (elapsed >= settings->hdlc->inactivityTimeout)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("Inactivity timeout. "), 0);
#endif /*DLMS_DEBUG */
                    if (!settings->info.preEstablished)
                    {
                        if (settings->info.command == DLMS_COMMAND_DISC)
                        {
                            dlms_getHdlcFrame(&settings->base, DLMS_COMMAND_DISCONNECT_MODE, NULL, sr->reply);
                        }
                        svr_disconnected(settings);
                        svr_reset(settings);
                        return 0;
                    }
                    if ((settings->base.connected & DLMS_CONNECTION_STATE_HDLC) != 0)
                    {
                        svr_disconnected(settings);
                    }
                }
            }
        }
#endif /* DLMS_IGNORE_IEC_HDLC_SETUP */
#endif /*DLMS_IGNORE_HDLC */
#ifndef DLMS_IGNORE_WRAPPER
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
        if (settings->base.interfaceType == DLMS_INTERFACE_TYPE_WRAPPER && settings->wrapper != NULL &&
            settings->wrapper->inactivityTimeout != 0)
        {
            if (settings->info.command != DLMS_COMMAND_AARQ)
            {
                uint32_t elapsed = time_elapsed() - settings->dataReceived;
                elapsed /= 1000;
                /*If inactivity time out is elapsed. */
                if (elapsed >= settings->wrapper->inactivityTimeout)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("Inactivity timeout. "), 0);
#endif /*DLMS_DEBUG */
                    if (!settings->info.preEstablished)
                    {
                        svr_disconnected(settings);
                        svr_reset(settings);
                        return 0;
                    }
                    if ((settings->base.connected & DLMS_CONNECTION_STATE_HDLC) != 0)
                    {
                        svr_disconnected(settings);
                    }
                }
            }
        }
#endif /* DLMS_IGNORE_TCP_UDP_SETUP */
#endif /*DLMS_IGNORE_WRAPPER */
        if (pdu != &settings->info.data && settings->info.command != DLMS_COMMAND_NONE)
        {
            /*Command handlers replace their input with a response in place. */
            bb_clear(pdu);
            if ((ret = bb_set(pdu, settings->info.data.data, settings->info.data.size)) != 0)
            {
                reply_clear2(&settings->info, 1);
                return ret;
            }
            pdu->position = settings->info.data.position;
        }
        ret = svr_handleCommand(settings, settings->info.command, pdu, sr->reply);
        if (ret != 0)
        {
            bb_clear(sr->reply);
#ifndef DLMS_IGNORE_HDLC
            if (IS_HDLC(settings->base.interfaceType))
            {
                if (ret == DLMS_ERROR_CODE_REJECTED)
                {
                    ret = dlms_getHdlcFrame(&settings->base, DLMS_COMMAND_DISCONNECT_MODE, NULL, sr->reply);
                }
                else
                {
                    ret = dlms_getHdlcFrame(&settings->base, DLMS_COMMAND_REJECTED, NULL, sr->reply);
                }
                settings->receivedData.position = settings->receivedData.size = 0;
            }
            else
#endif /*DLMS_IGNORE_HDLC */
            {
                ret = svr_reportError(settings, settings->info.command, DLMS_ERROR_CODE_OTHER_REASON, sr->reply);
            }
        }
        {
            DLMS_COMMAND cmd = settings->info.command;
            DLMS_DATA_REQUEST_TYPES moreData = settings->info.moreData;
            if (pdu != &settings->info.data)
            {
                bb_clear(&settings->info.data);
            }
            reply_clear2(&settings->info, 0);
            /* Save command if there is more data available. */
            /* This is needed when Windows size is bigger than one. */
            if ((moreData & DLMS_DATA_REQUEST_TYPES_FRAME) != 0)
            {
                settings->transaction.command = cmd;
            }
            settings->dataReceived = time_elapsed();
            return ret;
        }
    }
}

int svr_handleInactivityTimeout(dlmsServerSettings *settings, uint32_t time, uint32_t *next)
{
    /*If connection is established. */
    if (settings->info.preEstablished || (settings->base.connected & DLMS_CONNECTION_STATE_DLMS) != 0)
    {
        /*Check inactivity timeout. */
        unsigned char inactivity = 0;
        /*Delay in seconds from last message. */
        uint32_t elapsed = (time_elapsed() - settings->dataReceived);
        elapsed /= 1000;
        {
            uint32_t timeout = 0xFFFFFFFF;
#ifndef DLMS_IGNORE_HDLC
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
            if (IS_HDLC(settings->base.interfaceType) && settings->hdlc != NULL &&
                settings->hdlc->inactivityTimeout != 0)
            {
                inactivity = !(elapsed < settings->hdlc->inactivityTimeout);
                timeout = settings->hdlc->inactivityTimeout - elapsed;
            }
#endif /* DLMS_IGNORE_IEC_HDLC_SETUP */
#endif /*DLMS_IGNORE_HDLC */
#ifndef DLMS_IGNORE_WRAPPER
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
            if (settings->base.interfaceType == DLMS_INTERFACE_TYPE_WRAPPER && settings->wrapper != NULL &&
                settings->wrapper->inactivityTimeout != 0)
            {
                inactivity = !(elapsed < settings->wrapper->inactivityTimeout);
                timeout = settings->wrapper->inactivityTimeout - elapsed;
            }
#endif /* DLMS_IGNORE_TCP_UDP_SETUP */
#endif /*DLMS_IGNORE_WRAPPER */
            /*If inactivity timeout is elapsed. */
            if (inactivity)
            {
                svr_disconnected(settings);
                svr_reset(settings);
            }
            else if (timeout != 0xFFFFFFFF)
            {
                if (*next > time + timeout)
                {
                    *next = time + timeout;
                }
            }
        }
    }
    return 0;
}

#ifndef DLMS_IGNORE_PUSH_SETUP

/*Returns true if push communication window is active. */
static unsigned char svr_isPushCommunicationWindowActive(gxPushSetup *object, uint32_t time)
{
    gxtime *s, *e;
#ifndef DLMS_IGNORE_MALLOC
    gxKey *k;
#else
    gxTimePair *k;
#endif /*DLMS_IGNORE_MALLOC */
    int ret = 0;
    int pos;
    if (object->communicationWindow.size == 0)
    {
        /*Push is send if communication window is empty. */
        return 1;
    }
    for (pos = 0; pos != object->communicationWindow.size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(&object->communicationWindow, pos, (void **)&k)) != 0)
        {
            break;
        }
        s = (gxtime *)k->key;
        e = (gxtime *)k->value;
#else
        if ((ret = arr_getByIndex(&object->communicationWindow, pos, (void **)&k, sizeof(gxTimePair))) != 0)
        {
            break;
        }
        s = &k->first;
        e = &k->second;
#endif /*DLMS_IGNORE_MALLOC      */
        if (time_compare2(s, time) != 1 && time_compare2(e, time) == 1)
        {
            /*If communication window is active. */
            return 1;
        }
    }
    /*Push window is not active. */
    return 0;
}
#endif /*DLMS_IGNORE_PUSH_SETUP */

#ifdef DLMS_WELMEC
int svr_checkObjectScope(dlmsSettings *settings, gxObject *target)
{
    GX_OBJECT_SCOPE scope;
    if (target == NULL)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if (settings->welmecExecutionScope == 0)
    {
        return 0;
    }
    scope = svr_getObjectScope(settings, target);
    if ((scope != GX_SCOPE_LEGALLY_RELEVANT && scope != GX_SCOPE_NON_RELEVANT) ||
        scope != settings->welmecExecutionScope)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return 0;
}

int svr_enterObjectScope(dlmsSettings *settings, gxObject *target, unsigned char *previous)
{
    GX_OBJECT_SCOPE scope;
    *previous = settings->welmecExecutionScope;
    if (*previous != 0)
    {
        return svr_checkObjectScope(settings, target);
    }
    if (target == NULL)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    scope = svr_getObjectScope(settings, target);
    if (scope != GX_SCOPE_LEGALLY_RELEVANT && scope != GX_SCOPE_NON_RELEVANT)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    settings->welmecExecutionScope = (unsigned char)scope;
    return 0;
}
#endif

static int svr_invoke(dlmsServerSettings *settings, unsigned char isAction, gxObject *target, unsigned char index,
                      dlmsVARIANT *value, uint32_t time, gxtime *start, gxtime *end, uint32_t *executed, uint32_t *next)
{
    unsigned char exec = start == NULL;
    int ret = 0;
    if (!exec)
    {
        /*Execute in exact time if end time is not given. */
        if (end == NULL)
        {
            /*Ignore deviation and status for single action script. */
            exec = *executed < time && time_compareWithDiff(start, time, 0) == 0;
        }
        else if (*executed < time)
        {
            exec = time_compare2(start, time) != 1 && time_compare2(end, time) != -1;
        }
#ifndef DLMS_IGNORE_PUSH_SETUP
        if (exec && target->objectType == DLMS_OBJECT_TYPE_PUSH_SETUP)
        {
            /*If communication window is not active */
            if (!svr_isPushCommunicationWindowActive((gxPushSetup *)target, time))
            {
                *executed = time;
                exec = 0;
            }
            /*Check that push message is not send yet in the given time window. */
            else if (*executed != 0)
            {
                if (time < time_getNextScheduledDate(*executed, start))
                {
                    exec = 0;
                }
            }
        }
#endif
    }
    if (exec)
    {
#ifdef DLMS_WELMEC
        unsigned char previousScope;
        if ((ret = svr_enterObjectScope(&settings->base, target, &previousScope)) != 0)
        {
            return ret;
        }
#endif
        *executed = time;
        {
            gxValueEventCollection args;
            gxValueEventArg *e;
#ifdef DLMS_IGNORE_MALLOC
            gxValueEventArg tmp[1];
            ve_init(&tmp[0]);
            vec_attach(&args, tmp, 1, 1);
            e = &tmp[0];
#else
            e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
            ve_init(e);
            vec_init(&args);
            vec_push(&args, e);
#endif /*DLMS_IGNORE_MALLOC */
            e->action = isAction;
            /* This dispatcher is entered by trusted server scheduling, not by
             * client METHOD/SET decoding. Preserve session authentication as-is. */
            e->internal = 1;
            e->target = target;
            e->index = index;
            if (value != NULL)
            {
                ret = var_copy(isAction ? &e->parameters : &e->value, value);
            }
            if (ret == 0 && isAction)
            {
                svr_preAction(&settings->base, &args);
                if (!e->handled && e->error == 0)
                {
                    ret = cosem_invoke(settings, e);
                    svr_postAction(&settings->base, &args);
                }
            }
            else if (ret == 0)
            {
                svr_preWrite(&settings->base, &args);
                if (!e->handled && e->error == 0)
                {
                    ret = cosem_setValue(&settings->base, e);
                    svr_postWrite(&settings->base, &args);
                }
            }
            if (ret == 0 && e->error != 0)
            {
                ret = e->error;
            }
#ifndef DLMS_IGNORE_MALLOC
            vec_clear(&args);
#endif /*DLMS_IGNORE_MALLOC */
#ifdef DLMS_WELMEC
            settings->base.welmecExecutionScope = previousScope;
#endif
            /*Increase time by one second so next scheduled date is retreaved. */
            ++time;
        }
    }
    if (start != NULL)
    {
        uint32_t tmp = time_getNextScheduledDate(time, start);
        if (tmp < *next)
        {
            *next = tmp;
        }
    }
    return ret;
}

#ifndef DLMS_IGNORE_PROFILE_GENERIC

static int svr_handleProfileGeneric(dlmsServerSettings *settings, gxProfileGeneric *object, uint32_t time,
                                    uint32_t *next)
{
    int ret = 0;
    if (object->capturePeriod != 0)
    {
        /*Get seconds. */
        uint32_t tm = time % 60L;
        /*Time where seconds part is zero. */
        uint32_t tm2 = time - tm;
        tm = time % object->capturePeriod;
        if (tm == 0)
        {
            if (*next == (uint32_t)-1 || *next > time + object->capturePeriod)
            {
                *next = time + object->capturePeriod;
            }
            ret = svr_invoke(settings, 1, (gxObject *)object, 2, NULL, time, NULL, NULL, &object->executedTime, next);
        }
        else if (tm2 + object->capturePeriod < *next)
        {
            tm = time - tm2;
            tm %= object->capturePeriod;
            {
                uint32_t offset = object->capturePeriod - tm;
                if (time + offset < *next)
                {
                    *next = time + offset;
                }
            }
        }
    }
    return ret;
}
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

#if !defined(DLMS_IGNORE_ACTION_SCHEDULE) && !defined(DLMS_IGNORE_OBJECT_POINTERS)

static int svr_handleSingleActionSchedule(dlmsServerSettings *settings, gxActionSchedule *object, uint32_t time,
                                          uint32_t *next)
{
    /*Execution time is saved in case there are multiple actions in one schedule.
     */
    /*If it's not returned only the first action is executed. */
    uint32_t originalExecutedTime = object->executedTime;
    gxtime *s;
    int ret = 0;
    int pos;
    for (pos = 0; pos != object->executionTime.size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(&object->executionTime, pos, (void **)&s)) != 0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(&object->executionTime, pos, (void **)&s, sizeof(gxtime))) != 0)
        {
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (object->executedScript != NULL)
        {
            gxScript *it;
            gxScriptAction *a;
            int posS;
            if (settings->defaultClock != NULL)
            {
                s->deviation = settings->defaultClock->timeZone;
                s->status = settings->defaultClock->status;
            }
            for (posS = 0; posS != object->executedScript->scripts.size; ++posS)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->executedScript->scripts, posS, (void **)&it, sizeof(gxScript))) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->executedScript->scripts, posS, (void **)&it)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if (it->id == object->executedScriptSelector)
                {
                    int posA;
                    for (posA = 0; posA != it->actions.size; ++posA)
                    {
#ifdef DLMS_IGNORE_MALLOC
                        if ((ret = arr_getByIndex(&it->actions, posA, (void **)&a, sizeof(gxScriptAction))) != 0)
                        {
                            break;
                        }
#else
                        if ((ret = arr_getByIndex(&it->actions, posA, (void **)&a)) != 0)
                        {
                            break;
                        }
#endif /*DLMS_IGNORE_MALLOC */
                        /*Execution time is returned in case there are multiple actions in
                         * one schedule. */
                        object->executedTime = originalExecutedTime;
                        if ((ret =
                                 svr_invoke(settings, a->type == DLMS_SCRIPT_ACTION_TYPE_EXECUTE, (gxObject *)a->target,
                                            a->index, &a->parameter, time, s, NULL, &object->executedTime, next)) != 0)
                        {
                            break;
                        }
                    }
                }
            }
        }
    }
    return ret;
}
#endif /*!defined(DLMS_IGNORE_ACTION_SCHEDULE) && \
          !defined(DLMS_IGNORE_OBJECT_POINTERS) */

#if !defined(DLMS_IGNORE_ACTIVITY_CALENDAR) && !defined(DLMS_IGNORE_OBJECT_POINTERS)

#ifndef DLMS_IGNORE_MALLOC
static unsigned char equal(gxByteBuffer *a, gxByteBuffer *b)
{
    if (a->size == b->size)
    {
        return memcmp(a->data, b->data, a->size) == 0;
    }
    return 0;
}

#endif /*DLMS_IGNORE_MALLOC */

static int svr_invokeScript(dlmsServerSettings *settings, gxArray *dayProfiles, uint16_t id, uint32_t time,
                            uint32_t *next)
{
    uint16_t pos, pos2;
    int ret = 0;
    gxDayProfile *dp;
    gxDayProfileAction *da;
    gxValueEventCollection args;
    gxValueEventArg *e;
#ifdef DLMS_IGNORE_MALLOC
    gxValueEventArg tmp[1];
    ve_init(&tmp[0]);
    vec_attach(&args, tmp, 1, 1);
    e = &tmp[0];
#else
    e = (gxValueEventArg *)gxmalloc(sizeof(gxValueEventArg));
    ve_init(e);
    vec_init(&args);
    vec_push(&args, e);
#endif /*DLMS_IGNORE_MALLOC */
    /* Calendar day-profile execution is autonomous, just like svr_invoke. */
    e->internal = 1;
    for (pos = 0; pos != dayProfiles->size; ++pos)
    {
        if ((ret = arr_getByIndex2(dayProfiles, pos, (void **)&dp, sizeof(gxDayProfile))) != 0)
        {
            break;
        }
        for (pos2 = 0; pos2 != dp->daySchedules.size; ++pos2)
        {
            if ((ret = arr_getByIndex2(&dp->daySchedules, pos2, (void **)&da, sizeof(gxDayProfileAction))) != 0)
            {
                break;
            }
            if (dp->dayId == id && time_compare2(&da->startTime, time) == 0)
            {
                e->target = da->script;
                e->index = 1;
                if ((ret = var_setUInt16(&e->parameters, da->scriptSelector)) != 0 ||
                    (ret = invoke_ScriptTable(settings, e)) != 0)
                {
                    break;
                }
            }
            /*Update next execution time. */
            {
                uint32_t tmp = time_getNextScheduledDate(time, &da->startTime);
                if (tmp < *next)
                {
                    *next = tmp;
                }
            }
        }
        if (ret != 0)
        {
            break;
        }
    }
#ifndef DLMS_IGNORE_MALLOC
    vec_clear(&args);
#endif /*DLMS_IGNORE_MALLOC */
    return ret;
}

int svr_handleActivityCalendar(dlmsServerSettings *settings, gxActivityCalendar *object, uint32_t time, uint32_t *next)
{
    gxSeasonProfile *sp;
    gxWeekProfile *wp;
    int pos, ret = 0;
    uint16_t pos2;
    gxtime tm;
    gxObject *obj;
    gxSpecialDay *sd;
    /*Check activate passive calendar time. */
    /*The activate passive calendar time is never execute if all the values are
     * ignored. */
    if ((object->time.skip & (DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY | DATETIME_SKIPS_HOUR |
                              DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND)) !=
        (DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY | DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE |
         DATETIME_SKIPS_SECOND))
    {
        uint32_t activation = time_getNextScheduledDate(time, &object->time);
        if (activation > time && activation < *next)
        {
            *next = activation;
        }
        if (time_compareWithDiff(&object->time, time, 0) == 0)
        {
            /*Executed time is not needed. */
            uint32_t executed;
            if ((ret = svr_invoke(settings, 1, (gxObject *)object, 1, NULL, time, NULL, NULL, &executed, next)) != 0)
            {
                /*Save inforation that invoke failed. */
            }
        }
    }

    /*Check that today is not a special day. */
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &obj)) != 0)
        {
            break;
        }
        if (obj->objectType == DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE)
        {
            for (pos2 = 0; pos2 != ((gxSpecialDaysTable *)obj)->entries.size; ++pos2)
            {
                if ((ret = arr_getByIndex2(&((gxSpecialDaysTable *)obj)->entries, pos2, (void **)&sd,
                                           sizeof(gxSpecialDay))) != 0)
                {
                    break;
                }
                if (time_compare2(&sd->date, time) == 0)
                {
                    /*Invoke day profile */
                    if ((ret = svr_invokeScript(settings, &object->dayProfileTableActive, sd->dayId, time, next)) != 0)
                    {
                        break;
                    }
                    return ret;
                }
            }
        }
    }
    if (object->seasonProfileActive.size != 0)
    {
        uint16_t activeSeason = object->seasonProfileActive.size - 1;
        gxtime *start = NULL;
        gxtime *end = NULL;
        /*Find active season. */
        for (pos = 0; pos != object->seasonProfileActive.size; ++pos)
        {
            if ((ret = arr_getByIndex2(&object->seasonProfileActive, pos, (void **)&sp, sizeof(gxSeasonProfile))) != 0)
            {
                break;
            }
            /*The season is never start if all the values are ignored. */
            if ((sp->start.skip & (DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY |
                                   DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND)) ==
                (DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY | DATETIME_SKIPS_HOUR |
                 DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND))
            {
                continue;
            }
            /*In season_start, wildcards are allowed. If all fields are wildcards, the
             * season will never start. */
            tm = sp->start;
            tm.deviation = GX_DATETIME_DEVIATION_UNSPECIFIED;
            tm.skip |= DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MS;
            if (time_compare2(&tm, time) != 1)
            {
                start = &sp->start;
                /*Reset end time. */
                end = NULL;
                activeSeason = pos;
            }
            else if (start != NULL && end == NULL)
            {
                end = &sp->start;
            }
        }
        if ((ret = arr_getByIndex2(&object->seasonProfileActive, activeSeason, (void **)&sp,
                                   sizeof(gxSeasonProfile))) == 0)
        {
            for (pos2 = 0; pos2 != object->weekProfileTableActive.size; ++pos2)
            {
                if ((ret = arr_getByIndex2(&object->weekProfileTableActive, pos2, (void **)&wp,
                                           sizeof(gxWeekProfile))) != 0)
                {
                    break;
                }
                /*If week name matches. */
#ifdef DLMS_IGNORE_MALLOC
                if (memcmp(&wp->name, &sp->weekName, sizeof(gxWeekProfileName)) == 0)
#else
                if (equal(&wp->name, &sp->weekName))
#endif /*DLMS_IGNORE_MALLOC */
                {
                    unsigned char dayId;
                    switch (time_dayOfWeek(time_getYears2(time), time_getMonths2(time), time_getDays2(time)))
                    {
                    case 7:
                        dayId = wp->sunday;
                        break;
                    case 1:
                        dayId = wp->monday;
                        break;
                    case 2:
                        dayId = wp->tuesday;
                        break;
                    case 3:
                        dayId = wp->wednesday;
                        break;
                    case 4:
                        dayId = wp->thursday;
                        break;
                    case 5:
                        dayId = wp->friday;
                        break;
                    case 6:
                        dayId = wp->saturday;
                        break;
                    default:
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                        break;
                    }
                    if (ret != 0)
                    {
                        break;
                    }
                    ret = svr_invokeScript(settings, &object->dayProfileTableActive, dayId, time, next);
                    /*If week name matches. */
                    break;
                }
                if (ret != 0)
                {
                    break;
                }
            }
        }
    }
    return ret;
}
#endif /*!defined(DLMS_IGNORE_ACTIVITY_CALENDAR) && \
          !defined(DLMS_IGNORE_OBJECT_POINTERS) */

#ifndef DLMS_IGNORE_AUTO_CONNECT
static int svr_handleAutoConnect(dlmsServerSettings *settings, gxAutoConnect *object, uint32_t time, uint32_t *next)
{
    gxtime *s, *e;
#ifndef DLMS_IGNORE_MALLOC
    gxKey *k;
#else
    gxTimePair *k;
#endif /*DLMS_IGNORE_MALLOC */
    int ret = 0;
    int pos;
    for (pos = 0; pos != object->callingWindow.size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(&object->callingWindow, pos, (void **)&k)) != 0)
        {
            break;
        }
        s = (gxtime *)k->key;
        e = (gxtime *)k->value;
#else
        if ((ret = arr_getByIndex(&object->callingWindow, pos, (void **)&k, sizeof(gxTimePair))) != 0)
        {
            break;
        }
        s = &k->first;
        e = &k->second;
#endif /*DLMS_IGNORE_MALLOC */
        if ((ret = svr_invoke(settings, 1, (gxObject *)object, 1, NULL, time, s, e, &object->executedTime, next)) != 0)
        {
            break;
        }
    }
    return ret;
}
#endif /*DLMS_IGNORE_AUTO_CONNECT */

static int svr_runObjects(dlmsServerSettings *settings, uint32_t time, uint32_t *next
#ifdef DLMS_WELMEC
                          ,
                          unsigned char scope
#endif /*DLMS_WELMEC */
)
{
    uint16_t pos;
    int ret = 0;
    gxObject *obj;
    *next = (uint32_t)-1;
#ifndef DLMS_IGNORE_PROFILE_GENERIC
    /*profile Generic objects. */
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &obj)) != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (obj->objectType == DLMS_OBJECT_TYPE_PROFILE_GENERIC
#ifdef DLMS_WELMEC
            && (scope == 0 || svr_getObjectScope(&settings->base, obj) == scope)
#endif /*DLMS_WELMEC */
        )
        {
#ifdef DLMS_WELMEC
            unsigned char previousScope;
            if (svr_enterObjectScope(&settings->base, obj, &previousScope) != 0)
            {
                continue;
            }
#endif
            svr_handleProfileGeneric(settings, (gxProfileGeneric *)obj, time, next);
#ifdef DLMS_WELMEC
            settings->base.welmecExecutionScope = previousScope;
#endif
        }
    }
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

#if !defined(DLMS_IGNORE_ACTION_SCHEDULE) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
    /*Single action schedules. */
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &obj)) != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (obj->objectType == DLMS_OBJECT_TYPE_ACTION_SCHEDULE
#ifdef DLMS_WELMEC
            && (scope == 0 || svr_getObjectScope(&settings->base, obj) == scope)
#endif /*DLMS_WELMEC */
        )
        {
#ifdef DLMS_WELMEC
            unsigned char previousScope;
            if (svr_enterObjectScope(&settings->base, obj, &previousScope) != 0)
            {
                continue;
            }
#endif
            svr_handleSingleActionSchedule(settings, (gxActionSchedule *)obj, time, next);
#ifdef DLMS_WELMEC
            settings->base.welmecExecutionScope = previousScope;
#endif
        }
    }
#endif /*!defined(DLMS_IGNORE_ACTION_SCHEDULE) && \
          !defined(DLMS_IGNORE_OBJECT_POINTERS) */

#if !defined(DLMS_IGNORE_ACTIVITY_CALENDAR) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
    /*Single activity calendars. */
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &obj)) != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (obj->objectType == DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR
#ifdef DLMS_WELMEC
            && (scope == 0 || svr_getObjectScope(&settings->base, obj) == scope)
#endif /*DLMS_WELMEC */
        )
        {
#ifdef DLMS_WELMEC
            unsigned char previousScope;
            if (svr_enterObjectScope(&settings->base, obj, &previousScope) != 0)
            {
                continue;
            }
#endif
            svr_handleActivityCalendar(settings, (gxActivityCalendar *)obj, time, next);
#ifdef DLMS_WELMEC
            settings->base.welmecExecutionScope = previousScope;
#endif
        }
    }
#endif /*!defined(DLMS_IGNORE_ACTIVITY_CALENDAR) && \
          !defined(DLMS_IGNORE_OBJECT_POINTERS) */
#ifndef DLMS_IGNORE_AUTO_CONNECT
    /*Get auto connect objects. */
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &obj)) != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (obj->objectType == DLMS_OBJECT_TYPE_AUTO_CONNECT
#ifdef DLMS_WELMEC
            && (scope == 0 || svr_getObjectScope(&settings->base, obj) == scope)
#endif /*DLMS_WELMEC */
        )
        {
/*Handle calling window execution times. Ignore errors. */
#ifdef DLMS_WELMEC
            unsigned char previousScope;
            if (svr_enterObjectScope(&settings->base, obj, &previousScope) != 0)
            {
                continue;
            }
#endif
            svr_handleAutoConnect(settings, (gxAutoConnect *)obj, time, next);
#ifdef DLMS_WELMEC
            settings->base.welmecExecutionScope = previousScope;
#endif
        }
    }
#endif /*DLMS_IGNORE_AUTO_CONNECT */
    return 0;
}

int svr_run(dlmsServerSettings *settings, uint32_t time, uint32_t *next)
{
    int ret = svr_runObjects(settings, time, next
#ifdef DLMS_WELMEC
                             ,
                             0
#endif /*DLMS_WELMEC */
    );
    if (ret != 0)
    {
        return ret;
    }
    return svr_handleInactivityTimeout(settings, time, next);
}

#ifdef DLMS_WELMEC
int svr_runSelected(dlmsServerSettings *settings, uint32_t time, GX_OBJECT_SCOPE scope, uint32_t *next)
{
    if (settings == NULL || next == NULL || (scope != GX_SCOPE_LEGALLY_RELEVANT && scope != GX_SCOPE_NON_RELEVANT))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    {
        unsigned char previous = settings->base.welmecExecutionScope;
        int ret;
        if (previous != 0 && previous != (unsigned char)scope)
        {
            return DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
        settings->base.welmecExecutionScope = (unsigned char)scope;
        ret = svr_runObjects(settings, time, next, (unsigned char)scope);
        settings->base.welmecExecutionScope = previous;
        return ret;
    }
}
#endif /*DLMS_WELMEC */

#ifndef DLMS_IGNORE_SERIALIZER
uint32_t svr_isChangedWithAction(DLMS_OBJECT_TYPE objectType, unsigned char methodIndex)
{
    uint32_t ret = 0;
    switch (objectType)
    {
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
        switch (methodIndex)
        {
        case 2:
            /*Secret. */
            ret = GET_ATTRIBUTE1(7);
            break;
        case 3:
        case 4:
            /*Object. */
            ret = GET_ATTRIBUTE1(2);
            break;
        case 5:
        case 6:
            /*User. */
            ret = GET_ATTRIBUTE1(10);
            break;
        default:
            break;
        }
        break;
    case DLMS_OBJECT_TYPE_SECURITY_SETUP:
        switch (methodIndex)
        {
        case 1:
            /*Activate Security policy. */
            ret = GET_ATTRIBUTE1(2);
            break;
        case 2:
            /*Key transfer.  */
            ret = GET_ATTRIBUTE1(7);
            break;
        case 4:
            /*Generate key pair.  */
            ret = GET_ATTRIBUTE1(6);
            break;
        case 6:
        case 8:
            /*Import or remove certificate. */
            ret = GET_ATTRIBUTE1(6);
            break;
        default:
            break;
        }
        break;
        /*SAP assignment is added or removed. */
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        ret = GET_ATTRIBUTE1(2);
        break;
        /*Connection state is changed. */
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        /*Register activation is changed. */
        ret = GET_ATTRIBUTE2(2, 3);
        break;
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        if (methodIndex == 1)
        {
            /*Register is assigned. */
            ret = GET_ATTRIBUTE1(2);
        }
        else
        {
            /*Mask is added. */
            ret = GET_ATTRIBUTE1(3);
        }
        break;
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        ret = GET_ATTRIBUTE1(2);
        break;
#ifndef DLMS_IGNORE_FUNCTION_CONTROL
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        switch (methodIndex)
        {
        case 1:
            /*Activation status changed. */
            ret = GET_ATTRIBUTE1(1);
            break;
        case 2:
        case 3:
            ret = GET_ATTRIBUTE2(1, 2);
            break;
        default:
            break;
        }
        break;
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */
#ifndef DLMS_IGNORE_NTP_SETUP
    case DLMS_OBJECT_TYPE_NTP_SETUP:
        switch (methodIndex)
        {
        case 2:
        case 3:
            ret = GET_ATTRIBUTE1(6);
            break;
        default:
            break;
        }
        break;
#endif /*DLMS_IGNORE_NTP_SETUP */
#ifndef DLMS_IGNORE_IP6_SETUP
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        switch (methodIndex)
        {
        case 1:
        case 2:
            ret = GET_ATTRIBUTE1(3);
            break;
        default:
            break;
        }
        break;
#endif /*DLMS_IGNORE_IP6_SETUP */
    default:
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SERIALIZER */

#if !defined(DLMS_IGNORE_REGISTER_MONITOR) || !defined(DLMS_IGNORE_LIMITER)
#include <float.h>

/* Reject non-numerical measurements before conversion. In particular NONE,
 * strings and non-finite floating values must never look like a power of zero. */
static int svr_supervision_number(dlmsVARIANT *value, double *number)
{
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((value->vt & DLMS_DATA_TYPE_BYREF) != 0 && value->pVal == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    switch (value->vt & ~DLMS_DATA_TYPE_BYREF)
    {
    case DLMS_DATA_TYPE_INT8: *number = (GX_GET_INT8((*value))); break;
    case DLMS_DATA_TYPE_UINT8: *number = (GX_GET_UINT8((*value))); break;
    case DLMS_DATA_TYPE_INT16: *number = (GX_GET_INT16((*value))); break;
    case DLMS_DATA_TYPE_UINT16: *number = (GX_GET_UINT16((*value))); break;
    case DLMS_DATA_TYPE_INT32: *number = (GX_GET_INT32((*value))); break;
    case DLMS_DATA_TYPE_UINT32: *number = (GX_GET_UINT32((*value))); break;
    case DLMS_DATA_TYPE_INT64: *number = (double)(GX_GET_INT64((*value))); break;
    case DLMS_DATA_TYPE_UINT64: *number = (double)(GX_GET_UINT64((*value))); break;
#ifndef DLMS_IGNORE_FLOAT32
    case DLMS_DATA_TYPE_FLOAT32: *number = (GX_GET_FLOAT((*value))); break;
#endif
#ifndef DLMS_IGNORE_FLOAT64
    case DLMS_DATA_TYPE_FLOAT64: *number = (GX_GET_DOUBLE((*value))); break;
#endif
    default: return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (*number != *number || *number > DBL_MAX || *number < -DBL_MAX)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return 0;
}

/* Preserve full-width integer comparisons; converting adjacent energy counts
 * above 2^53 to double would otherwise hide a threshold crossing. Inputs to
 * these comparison helpers have already passed numerical validation. */
static int svr_supervision_integer(dlmsVARIANT *value, uint64_t *magnitude, unsigned char *negative)
{
    int64_t signedValue;
    *negative = 0;
    switch (value->vt & ~DLMS_DATA_TYPE_BYREF)
    {
    case DLMS_DATA_TYPE_INT8: signedValue = (GX_GET_INT8((*value))); break;
    case DLMS_DATA_TYPE_INT16: signedValue = (GX_GET_INT16((*value))); break;
    case DLMS_DATA_TYPE_INT32: signedValue = (GX_GET_INT32((*value))); break;
    case DLMS_DATA_TYPE_INT64: signedValue = (GX_GET_INT64((*value))); break;
    case DLMS_DATA_TYPE_UINT8: *magnitude = (GX_GET_UINT8((*value))); return 1;
    case DLMS_DATA_TYPE_UINT16: *magnitude = (GX_GET_UINT16((*value))); return 1;
    case DLMS_DATA_TYPE_UINT32: *magnitude = (GX_GET_UINT32((*value))); return 1;
    case DLMS_DATA_TYPE_UINT64: *magnitude = (GX_GET_UINT64((*value))); return 1;
    default: return 0;
    }
    if (signedValue < 0)
    {
        *negative = 1;
        /* This also handles the most negative signed value without overflow. */
        *magnitude = (uint64_t)(-(signedValue + 1)) + 1;
    }
    else
    {
        *magnitude = (uint64_t)signedValue;
    }
    return 1;
}

static int svr_supervision_integer_float(uint64_t magnitude, unsigned char negative, double value)
{
    unsigned char otherNegative = (unsigned char)(value < 0);
    uint64_t integral;
    int result;
    if (negative != otherNegative)
    {
        return negative ? -1 : 1;
    }
    if (otherNegative)
    {
        value = -value;
    }
    /* Guard the conversion at 2^64. Below it, truncation is defined, and a
     * fractional part exists only where the integer part is exactly a double. */
    if (value >= 18446744073709551616.0)
    {
        result = -1;
    }
    else
    {
        integral = (uint64_t)value;
        result = magnitude < integral ? -1 : (magnitude > integral ? 1 : 0);
        if (result == 0 && value > (double)integral)
        {
            result = -1;
        }
    }
    return negative ? -result : result;
}

static int svr_supervision_compare(dlmsVARIANT *left, dlmsVARIANT *right)
{
    uint64_t a = 0, b = 0;
    unsigned char negativeA, negativeB;
    double x = 0, y = 0;
    int integerA, integerB, result;
    integerA = svr_supervision_integer(left, &a, &negativeA);
    integerB = svr_supervision_integer(right, &b, &negativeB);
    if (integerA && integerB)
    {
        if (negativeA != negativeB)
        {
            return negativeA ? -1 : 1;
        }
        result = a < b ? -1 : (a > b ? 1 : 0);
        return negativeA ? -result : result;
    }
    (void)svr_supervision_number(left, &x);
    (void)svr_supervision_number(right, &y);
    if (integerA)
    {
        return svr_supervision_integer_float(a, negativeA, y);
    }
    if (integerB)
    {
        return -svr_supervision_integer_float(b, negativeB, x);
    }
    return x < y ? -1 : (x > y ? 1 : 0);
}

/* A borrowed, one-event collection avoids heap allocation on each sample.
 * It must not be vec_clear'ed: its event and pointer storage are caller-owned. */
static void svr_supervision_arguments(gxValueEventCollection *args, gxValueEventArg *event,
                                     gxValueEventArg **reference)
{
    vec_init(args);
#ifdef DLMS_IGNORE_MALLOC
    vec_attach(args, event, 1, 1);
    (void)reference;
#else
    *reference = event;
    args->data = reference;
    args->capacity = 0x81;
    args->size = 1;
#endif
}

static int svr_supervision_read(dlmsServerSettings *settings, gxObject *target, signed char index,
                                gxValueEventArg *event)
{
    dlmsVARIANT snapshot;
    double number;
    int ret;
    if (target == NULL || index < 1)
    {
        return DLMS_ERROR_CODE_UNDEFINED_OBJECT;
    }
#ifdef DLMS_WELMEC
    if ((ret = svr_checkObjectScope(&settings->base, target)) != 0)
    {
        return ret;
    }
#endif
    event->target = target;
    event->index = index;
    event->action = 1; /* Ask the getter for a plain numerical variant. */
    event->internal = 1;
    ret = svr_read(&settings->base, event);
    if (ret == 0)
    {
        ret = svr_supervision_number(&event->value, &number);
        if (ret == 0 && (event->value.vt & DLMS_DATA_TYPE_BYREF) != 0)
        {
            /* Snapshot callback-owned scalar storage. Publication must not
             * replace an attached last-value pointer with this sample's pointer. */
            var_init(&snapshot);
            ret = var_copy(&snapshot, &event->value);
            if (ret == 0)
            {
                event->value = snapshot;
            }
        }
    }
    return ret;
}

static int svr_supervision_action(dlmsServerSettings *settings, gxActionItem *action)
{
    gxValueEventArg event;
    gxValueEventCollection args;
    gxValueEventArg *reference;
    gxObject *target;
    gxScript *script;
    uint16_t pos;
    int ret;
    /* A null script selector deliberately inhibits this action. */
    if (action->scriptSelector == 0)
    {
        return 0;
    }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
    target = NULL;
    ret = oa_findByLN(&settings->base.objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, action->logicalName, &target);
    if (ret != 0)
    {
        return ret;
    }
#else
    target = (gxObject *)action->script;
#endif
    if (target == NULL || target->objectType != DLMS_OBJECT_TYPE_SCRIPT_TABLE)
    {
        return DLMS_ERROR_CODE_UNDEFINED_OBJECT;
    }
    if (((gxScriptTable *)target)->scripts.size > arr_getCapacity(&((gxScriptTable *)target)->scripts) ||
        (((gxScriptTable *)target)->scripts.size != 0 && ((gxScriptTable *)target)->scripts.data == NULL))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    for (pos = 0; pos < ((gxScriptTable *)target)->scripts.size; ++pos)
    {
        ret = arr_getByIndex2(&((gxScriptTable *)target)->scripts, pos, (void **)&script, sizeof(gxScript));
        if (ret != 0)
        {
            return ret;
        }
        if (script == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (script->id == action->scriptSelector)
        {
            break;
        }
    }
    if (pos == ((gxScriptTable *)target)->scripts.size)
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
#ifdef DLMS_WELMEC
    if ((ret = svr_checkObjectScope(&settings->base, target)) != 0)
    {
        return ret;
    }
#endif
    ve_init(&event);
    event.target = target;
    event.index = 1;
    event.action = event.internal = 1;
    ret = var_setUInt16(&event.parameters, action->scriptSelector);
    svr_supervision_arguments(&args, &event, &reference);
    if (ret == 0)
    {
        svr_preAction(&settings->base, &args);
        ret = event.error;
        if (ret == 0 && !event.handled)
        {
            ret = invoke_ScriptTable(settings, &event);
            if (ret == 0)
            {
                svr_postAction(&settings->base, &args);
                ret = event.error;
            }
        }
    }
    ve_clear(&event);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_REGISTER_MONITOR
int svr_monitor(dlmsServerSettings *settings, gxRegisterMonitor *object)
{
    gxValueEventArg event;
    gxObject *target;
    dlmsVARIANT *threshold, *previous;
    gxActionSet *action;
    uint16_t pos;
    double current, boundary, last;
    int ret = 0, crossing, direction, lastDirection;
#ifdef DLMS_WELMEC
    unsigned char scope;
#endif
    if (settings == NULL || object == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (object->thresholds.size > va_getCapacity(&object->thresholds) ||
        object->lastValues.size > va_getCapacity(&object->lastValues) ||
        object->actions.size > arr_getCapacity(&object->actions) ||
        (object->thresholds.size != 0 && object->thresholds.data == NULL) ||
        (object->lastValues.size != 0 && object->lastValues.data == NULL) ||
        (object->actions.size != 0 && object->actions.data == NULL))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_WELMEC
    if ((ret = svr_enterObjectScope(&settings->base, &object->base, &scope)) != 0)
    {
        return ret;
    }
#endif
    ve_init(&event);
#ifdef DLMS_IGNORE_OBJECT_POINTERS
    target = NULL;
    ret = oa_findByLN(&settings->base.objects, object->monitoredValue.objectType,
                     object->monitoredValue.logicalName, &target);
#else
    target = object->monitoredValue.target;
#endif
    if (ret == 0)
    {
        ret = svr_supervision_read(settings, target, object->monitoredValue.attributeIndex, &event);
    }
    if (ret == 0)
    {
        ret = svr_supervision_number(&event.value, &current);
    }
    if (ret == 0 && (object->thresholds.size != object->actions.size ||
                     object->thresholds.size != object->lastValues.size))
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* Validate numerical inputs and publication storage before any action. */
    for (pos = 0; ret == 0 && pos < object->thresholds.size; ++pos)
    {
        if ((ret = va_getByIndex(&object->thresholds, pos, &threshold)) == 0 &&
            (ret = va_getByIndex(&object->lastValues, pos, &previous)) == 0)
        {
            if (previous == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else if ((ret = svr_supervision_number(threshold, &boundary)) == 0)
            {
                if (previous->vt != DLMS_DATA_TYPE_NONE)
                {
                    ret = svr_supervision_number(previous, &last);
                }
                if (ret == 0 && (previous->vt & DLMS_DATA_TYPE_BYREF) != 0 &&
                    (previous->vt & ~DLMS_DATA_TYPE_BYREF) != event.value.vt)
                {
                    /* var_copy cannot convert attached scalar storage. Reject
                     * it before the physical operation can be accepted. */
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
            }
        }
    }
    for (pos = 0; ret == 0 && pos < object->thresholds.size; ++pos)
    {
        ret = va_getByIndex(&object->thresholds, pos, &threshold);
        if (ret == 0)
        {
            ret = va_getByIndex(&object->lastValues, pos, &previous);
        }
        if (ret != 0)
        {
            break;
        }
        ret = svr_supervision_number(threshold, &boundary);
        last = boundary;
        if (previous->vt != DLMS_DATA_TYPE_NONE)
        {
            ret = svr_supervision_number(previous, &last);
        }
        direction = svr_supervision_compare(&event.value, threshold);
        lastDirection = previous->vt == DLMS_DATA_TYPE_NONE ? 0 : svr_supervision_compare(previous, threshold);
        crossing = (direction < 0 && (previous->vt == DLMS_DATA_TYPE_NONE || lastDirection > 0)) ||
                   (direction > 0 && (previous->vt == DLMS_DATA_TYPE_NONE || lastDirection < 0));
        if (ret == 0 && crossing)
        {
            ret = arr_getByIndex2(&object->actions, pos, (void **)&action, sizeof(gxActionSet));
            if (ret == 0 && action == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if (ret == 0)
            {
                ret = svr_supervision_action(settings, direction < 0 ? &action->actionDown : &action->actionUp);
            }
            if (ret == 0)
            {
                /* A failed action leaves the crossing available for retry. */
                ret = var_copy(previous, &event.value);
            }
        }
    }
    ve_clear(&event);
#ifdef DLMS_WELMEC
    settings->base.welmecExecutionScope = scope;
#endif
    return ret;
}

int svr_monitorAll(dlmsServerSettings *settings)
{
    int ret = 0, pos;
    gxObject *obj;
    /*Single activity calendars. */
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &obj)) != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        if (obj->objectType == DLMS_OBJECT_TYPE_REGISTER_MONITOR)
        {
            if ((ret = svr_monitor(settings, (gxRegisterMonitor *)obj)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}
#endif /*DLMS_IGNORE_REGISTER_MONITOR */

#ifndef DLMS_IGNORE_LIMITER

/* Recompute emergency membership before choosing this sample's threshold.
 * Subtraction avoids overflowing activation + duration near the epoch limit. */
static int svr_limiter_emergency(gxLimiter *object, uint32_t now, unsigned char *active)
{
    uint32_t start;
    uint16_t pos;
    int ret;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    uint16_t *id;
#else
    dlmsVARIANT *id;
#endif
    if ((object->emergencyProfileGroupIDs.size != 0 && object->emergencyProfileGroupIDs.data == NULL) ||
        object->emergencyProfileGroupIDs.size > (object->emergencyProfileGroupIDs.capacity & 0x7FFF))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    *active = 0;
    start = time_toUnixTime2(&object->emergencyProfile.activationTime);
    if (object->emergencyProfile.duration == 0 || now < start ||
        now - start >= object->emergencyProfile.duration)
    {
        return 0;
    }
    for (pos = 0; pos < object->emergencyProfileGroupIDs.size; ++pos)
    {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        ret = arr_getByIndex2(&object->emergencyProfileGroupIDs, pos, (void **)&id, sizeof(uint16_t));
#else
        ret = va_getByIndex(&object->emergencyProfileGroupIDs, pos, &id);
#endif
        if (ret != 0)
        {
            return ret;
        }
        if (id == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if (*id == object->emergencyProfile.id)
#else
        if ((id->vt & ~DLMS_DATA_TYPE_BYREF) != DLMS_DATA_TYPE_UINT16 ||
            ((id->vt & DLMS_DATA_TYPE_BYREF) != 0 && id->pVal == NULL))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((GX_GET_UINT16((*id))) == object->emergencyProfile.id)
#endif
        {
            *active = 1;
        }
    }
    return 0;
}

int svr_limiter(dlmsServerSettings *settings, gxLimiter *object, uint32_t now)
{
    gxValueEventArg event;
    dlmsVARIANT thresholdSnapshot;
    dlmsVARIANT *threshold;
    double current, boundary;
    unsigned char active, over;
    uint32_t duration;
    int ret, direction;
#ifdef DLMS_WELMEC
    unsigned char scope;
#endif
    if (settings == NULL || object == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_WELMEC
    if ((ret = svr_enterObjectScope(&settings->base, &object->base, &scope)) != 0)
    {
        return ret;
    }
#endif
    ve_init(&event);
    ret = svr_supervision_read(settings, object->monitoredValue, object->selectedAttributeIndex, &event);
    if (ret == 0)
    {
        ret = svr_supervision_number(&event.value, &current);
    }
    if (ret == 0)
    {
        ret = svr_limiter_emergency(object, now, &active);
    }
    if (ret == 0)
    {
        threshold = active ? &object->thresholdEmergency : &object->thresholdNormal;
        ret = svr_supervision_number(threshold, &boundary);
        if (ret == 0)
        {
            var_init(&thresholdSnapshot);
            ret = var_copy(&thresholdSnapshot, threshold);
            if (ret == 0 && (object->thresholdActive.vt & DLMS_DATA_TYPE_BYREF) != 0 &&
                (object->thresholdActive.pVal == NULL ||
                 (object->thresholdActive.vt & ~DLMS_DATA_TYPE_BYREF) != thresholdSnapshot.vt))
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if (ret == 0)
            {
                ret = var_copy(&object->thresholdActive, &thresholdSnapshot);
            }
            var_clear(&thresholdSnapshot);
        }
        if (ret == 0)
        {
            object->emergencyProfileActive = active;
            direction = svr_supervision_compare(&event.value, threshold);
            if (direction == 0)
            {
                /* Equality breaks a sustained over/under interval. */
                object->activationTime = now;
                object->overThreshold |= 0x40;
            }
            else
            {
                over = (unsigned char)(direction > 0);
                duration = over ? object->minOverThresholdDuration : object->minUnderThresholdDuration;
                if (object->activationTime == 0)
                {
                    /* Preserve the established startup baseline: do not switch
                     * a load solely because the library was restarted. */
                    object->activationTime = now;
                    object->overThreshold = (unsigned char)(0x80 | over);
                }
                else
                {
                    if (over != (object->overThreshold & 1) || (object->overThreshold & 0x40) != 0)
                    {
                        object->activationTime = now;
                        object->overThreshold = over;
                    }
                    else if (now < object->activationTime)
                    {
                        /* Wall-clock corrections cannot satisfy a duration. */
                        object->activationTime = now;
                    }
                    if ((object->overThreshold & 0x80) == 0 &&
                        now - object->activationTime >= duration)
                    {
                        ret = svr_supervision_action(settings, over ? &object->actionOverThreshold : &object->actionUnderThreshold);
                        if (ret == 0)
                        {
                            object->overThreshold = (unsigned char)(0x80 | over);
                        }
                    }
                }
            }
        }
    }
    ve_clear(&event);
#ifdef DLMS_WELMEC
    settings->base.welmecExecutionScope = scope;
#endif
    return ret;
}

int svr_limiterAll(dlmsServerSettings *settings, uint32_t now)
{
    int ret = 0, pos;
    gxObject *obj;
    for (pos = 0; pos != settings->base.objects.size; ++pos)
    {
        if ((ret = oa_getByIndex(&settings->base.objects, pos, &obj)) != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        if (obj->objectType == DLMS_OBJECT_TYPE_LIMITER)
        {
            if ((ret = svr_limiter(settings, (gxLimiter *)obj, now)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}
#endif /*DLMS_IGNORE_LIMITER */

#endif /*DLMS_IGNORE_SERVER */
