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
#include "../include/gxignore.h"
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif
#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif

#include "../include/notify.h"
#include "../include/cosem.h"
#include "../include/gxset.h"
#include "../include/serverevents.h"
#include "../include/server.h"

#ifndef DLMS_IGNORE_NOTIFY
#ifdef DLMS_IGNORE_MALLOC
/* Static LN framing expects its descriptor bytes in serializedPdu already.
 * Support both a separate application body and a view of that workspace. */
static int notify_prepareBody(dlmsSettings *settings, gxByteBuffer *body)
{
    gxByteBuffer *workspace = settings->serializedPdu;
    int ret;
    if (workspace == NULL || body == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (workspace->data == body->data)
    {
        workspace->size = body->size;
        workspace->position = body->position;
        return 0;
    }
    bb_empty(workspace);
    ret = bb_set(workspace, body->data + body->position, bb_available(body));
    return ret;
}
#endif

int notify_getData(dlmsSettings *settings, gxByteBuffer *reply,
                   gxReplyData *data)
{
    return dlms_getData2(settings, reply, data, 0);
}
#endif /* DLMS_IGNORE_NOTIFY */

/* Traverse encoded collection items without allocating a variant tree. */
static int notify_skipItem(gxByteBuffer *data, unsigned int depth)
{
    unsigned char type;
    uint16_t count, pos;
    uint32_t length;
    int ret, width;
    if (depth > 16 || bb_getUInt8(data, &type) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (type == DLMS_DATA_TYPE_ARRAY || type == DLMS_DATA_TYPE_STRUCTURE)
    {
        ret = hlp_getObjectCount2(data, &count);
        if (ret != 0)
        {
            return ret;
        }
        for (pos = 0; pos < count; ++pos)
        {
            ret = notify_skipItem(data, depth + 1);
            if (ret != 0)
            {
                return ret;
            }
        }
        return 0;
    }
    if (type == DLMS_DATA_TYPE_STRING || type == DLMS_DATA_TYPE_STRING_UTF8 ||
        type == DLMS_DATA_TYPE_OCTET_STRING || type == DLMS_DATA_TYPE_BIT_STRING)
    {
        ret = hlp_getObjectCount2(data, &count);
        if (ret != 0)
        {
            return ret;
        }
        length = type == DLMS_DATA_TYPE_BIT_STRING ? ((uint32_t)count + 7) / 8 : count;
    }
    else
    {
        width = hlp_getDataTypeSize((DLMS_DATA_TYPE)type);
        if (width < 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        length = (uint32_t)width;
    }
    if (data->position > data->size ||
        length > (uint32_t)(data->size - data->position))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    data->position += length;
    return 0;
}

static int notify_selectItem(gxByteBuffer *data, uint32_t offset, uint16_t index)
{
    uint32_t begin, end;
    uint16_t count, pos;
    unsigned char type;
    int ret;
    data->position = offset;
    if (bb_getUInt8(data, &type) != 0 ||
        (type != DLMS_DATA_TYPE_ARRAY && type != DLMS_DATA_TYPE_STRUCTURE))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = hlp_getObjectCount2(data, &count);
    if (ret != 0 || index > count)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    begin = end = data->position;
    for (pos = 0; pos < count; ++pos)
    {
        if (pos == index - 1)
        {
            begin = data->position;
        }
        ret = notify_skipItem(data, 0);
        if (ret != 0)
        {
            return ret;
        }
        if (pos == index - 1)
        {
            end = data->position;
        }
    }
    if (data->position != data->size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    memmove(data->data + offset, data->data + begin, end - begin);
    data->size = offset + end - begin;
    return 0;
}

/* Append a single sample without allocating a callback collection or a second
 * serialization buffer. The destination is borrowed by the event. Roll back
 * its logical extent on failure; no partial sample may become a Push body. */
int notify_addData2(dlmsSettings *settings, gxObject *obj, unsigned char index,
                              uint16_t dataIndex, gxByteBuffer *buff)
{
    int ret;
    gxValueEventArg e;
    uint32_t size, position;
    if (settings == NULL || obj == NULL || index == 0 || buff == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    size = buff->size;
    position = buff->position;
    ve_init(&e);
    e.target = obj;
    e.index = index;
    e.dataIndex = dataIndex;
    e.internal = settings->server != 0;
    e.value.byteArr = buff;
    e.value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
    e.byteArray = 1;
#ifndef DLMS_IGNORE_SERVER
    if (settings->server)
    {
        ret = svr_read(settings, &e);
    }
    else
#endif
    {
        ret = cosem_getValue(settings, &e);
    }
    if (ret == 0)
    {
        if (e.byteArray && (e.value.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_OCTET_STRING)
        {
            if (e.value.byteArr == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else if (e.value.byteArr != buff)
            {
                buff->size = size;
                ret = bb_set(buff, e.value.byteArr->data, e.value.byteArr->size);
            }
        }
        else
        {
            /* A postRead callback may replace an already encoded value. */
            buff->size = size;
            ret = dlms_setData(buff, e.value.vt, &e.value);
        }
    }
    if (ret == 0 && dataIndex != 0 && !e.handled && obj->objectType != DLMS_OBJECT_TYPE_PROFILE_GENERIC)
    {
        ret = notify_selectItem(buff, size, dataIndex);
    }
    if ((e.value.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_OCTET_STRING && e.value.byteArr == buff)
    {
        var_init(&e.value);
    }
    ve_clear(&e);
    if (ret != 0)
    {
        buff->size = size;
    }
    buff->position = position;
    return ret;
}

#ifndef DLMS_IGNORE_NOTIFY
int notify_addData(dlmsSettings *settings, gxObject *obj, unsigned char index,
                   gxByteBuffer *buff)
{
    return notify_addData2(settings, obj, index, 0, buff);
}

int notify_generateDataNotificationMessages2(dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
                                             uint32_t time,
#else
                                             struct tm *time,
#endif /* DLMS_USE_EPOCH_TIME */
                                             gxByteBuffer *data,
                                             message *messages)
{
    int ret;
    if (settings == NULL || data == NULL || messages == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_IGNORE_MALLOC
    if ((ret = notify_prepareBody(settings, data)) != 0)
    {
        return ret;
    }
#endif
    if (settings->useLogicalNameReferencing)
    {
        gxLNParameters p;
        params_initLN(&p, settings, 0, DLMS_COMMAND_DATA_NOTIFICATION, 0, data,
                      NULL, 0xff, DLMS_COMMAND_NONE, 0, 0);
        p.time = time;
        ret = dlms_getLnMessages(&p, messages);
    }
    else
    {
#if !defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && !defined(DLMS_IGNORE_MALLOC)
        gxSNParameters p;
        params_initSN(&p, settings, DLMS_COMMAND_DATA_NOTIFICATION, 1, 0, data,
                      NULL, DLMS_COMMAND_NONE);
        ret = dlms_getSnMessages(&p, messages);
#else
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif /*! defined(DLMS_IGNORE_ASSOCIATION_SHORT_NAME) && \
          !defined(DLMS_IGNORE_MALLOC) */
    }
    return ret;
}

int notify_generateDataNotificationMessages(dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
                                            uint32_t date,
#else
                                            struct tm *date,
#endif /* DLMS_USE_EPOCH_TIME */
                                            gxArray *objects,
                                            message *messages)
{
    int ret = 0;
    uint16_t pos;
    gxListItem *it;
    gxByteBuffer buff;
    if (settings == NULL || objects == NULL || messages == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (settings->serializedPdu == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    bb_clear(settings->serializedPdu);
    buff = *settings->serializedPdu;
#else
    BYTE_BUFFER_INIT(&buff);
#endif
    mes_clear(messages);
    ret = bb_setUInt8(&buff, DLMS_DATA_TYPE_STRUCTURE);
    if (ret == 0)
    {
        ret = hlp_setObjectCount(objects->size, &buff);
    }
    for (pos = 0; ret == 0 && pos != objects->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(objects, pos, (void **)&it,
                                  sizeof(gxListItem))) != 0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(objects, pos, (void **)&it)) != 0)
        {
            break;
        }
#endif /* DLMS_IGNORE_MALLOC */

        if ((ret = notify_addData(settings, it->key, it->value, &buff)) != 0)
        {
            break;
        }
    }
    if (ret == 0)
    {
#ifdef DLMS_IGNORE_MALLOC
        settings->serializedPdu->size = buff.size;
        settings->serializedPdu->position = buff.position;
#endif
        ret = notify_generateDataNotificationMessages2(settings, date, &buff,
                                                        messages);
    }
#ifndef DLMS_IGNORE_MALLOC
    bb_clear(&buff);
#endif
    if (ret != 0)
    {
        mes_clear(messages);
    }
    return ret;
}

/* Sends Event Notification Request. */
int notify_generateEventNotificationMessages(dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
                                             uint32_t time,
#else
                                             struct tm *time,
#endif /* DLMS_USE_EPOCH_TIME */
                                             gxListItem *item,
                                             variantArray *data,
                                             gxByteBuffer *pdu,
                                             message *messages)
{
    int ret;
    uint16_t pos;
    dlmsVARIANT *it;
    if (settings == NULL || item == NULL || item->key == NULL || item->value == 0 || pdu == NULL || messages == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    mes_clear(messages);
    if ((ret = bb_setUInt16(pdu, item->key->objectType)) != 0 ||
        (ret = bb_set(pdu, item->key->logicalName, 6)) != 0 ||
        (ret = bb_setUInt8(pdu, item->value)) != 0)
    {
        return ret;
    }
    if (data == NULL)
    {
        if ((ret = notify_addData(settings, item->key, item->value, pdu)) != 0)
        {
            return ret;
        }
    }
    else
    {
        if ((ret = bb_setUInt8(pdu, DLMS_DATA_TYPE_ARRAY)) == 0 &&
            (ret = hlp_setObjectCount(data->size, pdu)) == 0)
        {
            for (pos = 0; pos != data->size; ++pos)
            {
                if ((ret = va_getByIndex(data, pos, &it)) != 0 ||
                    (ret = dlms_setData(pdu, it->vt, it)) != 0)
                {
                    break;
                }
            }
        }
    }
    if (ret == 0)
    {
        gxLNParameters p;
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = notify_prepareBody(settings, pdu)) != 0)
        {
            return ret;
        }
#endif
        params_initLN(&p, settings, 0, DLMS_COMMAND_EVENT_NOTIFICATION, 0, pdu,
                      NULL, 0xff, DLMS_COMMAND_NONE, 0, 0);
        p.time = time;
        ret = dlms_getLnMessages(&p, messages);
    }
    return ret;
}

/* Sends Event Notification Request. */
int notify_generateEventNotificationMessages2(dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
                                              uint32_t time,
#else
                                              struct tm *time,
#endif /* DLMS_USE_EPOCH_TIME */
                                              gxListItem *item,
                                              gxByteBuffer *data,
                                              gxByteBuffer *pdu,
                                              message *messages)
{
    int ret;
    if (settings == NULL || item == NULL || item->key == NULL || item->value == 0 || data == NULL || pdu == NULL || messages == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    mes_clear(messages);
    if ((ret = bb_setUInt16(pdu, item->key->objectType)) != 0 ||
        (ret = bb_set(pdu, item->key->logicalName, 6)) != 0 ||
        (ret = bb_setUInt8(pdu, item->value)) != 0)
    {
        return ret;
    }
    ret = bb_set2(pdu, data, data->position, bb_available(data));
    if (ret == 0)
    {
        gxLNParameters p;
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = notify_prepareBody(settings, pdu)) != 0)
        {
            return ret;
        }
#endif
        params_initLN(&p, settings, 0, DLMS_COMMAND_EVENT_NOTIFICATION, 0, pdu,
                      NULL, 0xff, DLMS_COMMAND_NONE, 0, 0);
        p.time = time;
        ret = dlms_getLnMessages(&p, messages);
    }
    return ret;
}

#ifndef DLMS_IGNORE_PUSH_SETUP

static unsigned char notify_pushActive(gxPushSetup *push)
{
    return push->delivery.awaitingSendResult ||
           push->delivery.status == DLMS_PUSH_STATUS_SEND ||
           push->delivery.status == DLMS_PUSH_STATUS_GENERATED ||
           push->delivery.status == DLMS_PUSH_STATUS_WAITING ||
           push->delivery.status == DLMS_PUSH_STATUS_RETRY_WAIT;
}

int notify_attachPushBuffer(gxPushSetup *push, unsigned char *buffer,
                            uint16_t capacity)
{
    gxByteBuffer data;
    int ret;
    if (push == NULL || notify_pushActive(push) ||
        (buffer == push->delivery.data.data && buffer != NULL &&
         !bb_isAttached(&push->delivery.data)))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_attach(&data, buffer, 0, capacity)) != 0)
    {
        return ret;
    }
    bb_clear(&push->delivery.data);
    push->delivery.data = data;
    push->delivery.bodyReady = 0;
    return 0;
}

static void notify_configurePush(gxPushSetup *push, uint32_t now,
                                 uint32_t timeout, unsigned char managed)
{
    gxByteBuffer data = push->delivery.data;
    memset(&push->delivery, 0, sizeof(push->delivery));
    data.position = data.size = 0;
    push->delivery.data = data;
    push->delivery.status = DLMS_PUSH_STATUS_SEND;
    push->delivery.managed = managed;
    push->delivery.ackTimeout = timeout;
    push->delivery.nextAttempt = now;
#if DLMS_PUSH_SETUP_VERSION >= 2
    push->delivery.operation =
        push->base.version < 2 ? DLMS_PUSH_OPERATION_METHOD_UNCONFIRMED_FAILURE
                               : push->pushOperationMethod;
    push->delivery.retries = managed ? push->numberOfRetries : 0;
    push->delivery.delayMin = push->base.version < 2 ? push->repetitionDelay
                                                     : push->repetitionDelay2.min;
    push->delivery.delayExponent =
        push->base.version < 2 ? 100 : push->repetitionDelay2.exponent;
    push->delivery.delayMax = push->base.version < 2 ? push->repetitionDelay
                                                     : push->repetitionDelay2.max;
#else
    push->delivery.operation = DLMS_PUSH_OPERATION_METHOD_UNCONFIRMED_FAILURE;
    push->delivery.retries = managed ? push->numberOfRetries : 0;
    push->delivery.delayMin = push->repetitionDelay;
    push->delivery.delayExponent = 100;
    push->delivery.delayMax = push->repetitionDelay;
#endif
    push->confirmationPending = 0;
    push->pendingInvokeId = 0;
}

int notify_startPush(gxPushSetup *push, uint32_t now, uint32_t ackTimeout)
{
    if (push == NULL || push->base.version > DLMS_PUSH_SETUP_VERSION ||
        notify_pushActive(push) || ackTimeout > 0x7FFFFFFF
#if DLMS_PUSH_SETUP_VERSION >= 2
        ||
        (push->base.version >= 2 &&
         (push->pushOperationMethod > DLMS_PUSH_OPERATION_METHOD_CONFIRMED ||
          push->repetitionDelay2.max < push->repetitionDelay2.min ||
          (push->pushOperationMethod !=
               DLMS_PUSH_OPERATION_METHOD_UNCONFIRMED_FAILURE &&
           ackTimeout == 0)))
#endif
        )
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (push->delivery.data.data == NULL ||
        bb_getCapacity(&push->delivery.data) == 0)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
#endif
    notify_configurePush(push, now, ackTimeout, 1);
    return 0;
}

static void notify_retryPush(gxPushSetup *push, uint32_t now)
{
    gxPushDelivery *state = &push->delivery;
    uint16_t n;
    uint32_t delay;
    double calculated = state->delayMin;
    if (state->attempts > state->retries)
    {
        state->status = DLMS_PUSH_STATUS_FAILED;
        push->confirmationPending = 0;
        return;
    }
    for (n = 1; n < state->attempts; ++n)
    {
        /* Multiply the bounded delay before division so exact integer percentage */
        /* results (for example 100 * 110 / 100) do not gain a rounding second. */
        calculated = calculated * state->delayExponent / 100.0;
        if (calculated >= state->delayMax)
        {
            calculated = state->delayMax;
        }
        if (calculated > 0 && calculated < 1 && state->delayExponent < 100)
        {
            calculated = 1;
            break;
        }
    }
    delay = (uint32_t)calculated;
    if (delay < calculated)
    {
        ++delay;
    }
    state->status = DLMS_PUSH_STATUS_RETRY_WAIT;
    state->waitStarted = now;
    state->nextAttempt = now + delay;
}

int notify_pushSendResult(gxPushSetup *push, uint32_t now,
                          unsigned char success)
{
    gxPushDelivery *state;
    if (push == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    state = &push->delivery;
    /* A late send callback must not revive an operation completed by an earlier
     * ACK. */
    if (state->status == DLMS_PUSH_STATUS_COMPLETED)
    {
        if (state->awaitingSendResult)
        {
            ++state->attempts;
            state->lastSendSucceeded = success != 0;
            state->awaitingSendResult = 0;
        }
        return 0;
    }
    if (state->status != DLMS_PUSH_STATUS_GENERATED ||
        !state->awaitingSendResult)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    state->awaitingSendResult = 0;
    ++state->attempts;
    state->lastSendSucceeded = success != 0;
    if (!success)
    {
        notify_retryPush(push, now);
    }
    else if (state->operation ==
             DLMS_PUSH_OPERATION_METHOD_UNCONFIRMED_FAILURE)
    {
        state->status = DLMS_PUSH_STATUS_COMPLETED;
    }
    else
    {
        state->status = DLMS_PUSH_STATUS_WAITING;
        state->waitStarted = now;
        state->nextAttempt = now + state->ackTimeout;
        push->confirmationPending =
            state->operation == DLMS_PUSH_OPERATION_METHOD_CONFIRMED;
    }
    return 0;
}

int notify_pushTransportConfirmation(gxPushSetup *push, uint32_t now,
                                     unsigned char success)
{
#if DLMS_PUSH_SETUP_VERSION >= 2
    if (push == NULL || push->base.version > DLMS_PUSH_SETUP_VERSION || push->base.version < 2 ||
        push->delivery.operation !=
            DLMS_PUSH_OPERATION_METHOD_UNCONFIRMED_MISSING ||
        !notify_pushActive(push) ||
        push->delivery.status == DLMS_PUSH_STATUS_COMPLETED ||
        !push->delivery.lastSendSucceeded ||
        (!success && push->delivery.awaitingSendResult))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (success)
    {
        push->delivery.status = DLMS_PUSH_STATUS_COMPLETED;
    }
    else
    {
        push->delivery.lastSendSucceeded = 0;
        notify_retryPush(push, now);
    }
    return 0;

#else
    (void)push;
    (void)now;
    (void)success;
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif
}

DLMS_PUSH_STATUS notify_getPushStatus(gxPushSetup *push, uint32_t now,
                                      uint32_t *nextAttempt)
{
    gxPushDelivery *state;
    if (nextAttempt != NULL)
    {
        *nextAttempt = 0;
    }
    if (push == NULL)
    {
        return DLMS_PUSH_STATUS_FAILED;
    }
    state = &push->delivery;
    if (state->status == DLMS_PUSH_STATUS_WAITING && state->ackTimeout != 0 &&
        (uint32_t)(now - state->waitStarted) >= state->ackTimeout)
    {
        notify_retryPush(push, state->waitStarted + state->ackTimeout);
    }
    if (state->status == DLMS_PUSH_STATUS_RETRY_WAIT &&
        (uint32_t)(now - state->waitStarted) >=
            (uint32_t)(state->nextAttempt - state->waitStarted))
    {
        state->status = DLMS_PUSH_STATUS_SEND;
    }
    if (nextAttempt != NULL)
    {
        if (state->status == DLMS_PUSH_STATUS_SEND)
        {
            *nextAttempt = now;
        }
        else if (state->status == DLMS_PUSH_STATUS_RETRY_WAIT ||
                 (state->status == DLMS_PUSH_STATUS_WAITING &&
                  state->ackTimeout != 0))
        {
            *nextAttempt = state->nextAttempt;
        }
    }
    return state->status;
}

int notify_generatePushSetupMessages(dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
                                     uint32_t date,
#else
                                     struct tm *date,
#endif /* DLMS_USE_EPOCH_TIME */
                                     gxPushSetup *push, message *messages)
{
    int ret = 0;
    uint16_t pos;
    gxByteBuffer pdu;
    unsigned char replay;
    unsigned char operation;
    if (settings == NULL || push == NULL || messages == NULL ||
        push->base.version > DLMS_PUSH_SETUP_VERSION ||
        (push->delivery.managed &&
         push->delivery.status != DLMS_PUSH_STATUS_SEND) ||
        (!push->delivery.managed && notify_pushActive(push))
#if DLMS_PUSH_SETUP_VERSION >= 2
        ||
        (!push->delivery.managed && push->base.version >= 2 &&
         push->pushOperationMethod > DLMS_PUSH_OPERATION_METHOD_CONFIRMED)
#endif
        )
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#if DLMS_PUSH_SETUP_VERSION >= 2
    operation = push->delivery.managed
                    ? push->delivery.operation
                    : (push->base.version < 2
                           ? DLMS_PUSH_OPERATION_METHOD_UNCONFIRMED_FAILURE
                           : push->pushOperationMethod);
#else
    operation = DLMS_PUSH_OPERATION_METHOD_UNCONFIRMED_FAILURE;
#endif
    if (operation == DLMS_PUSH_OPERATION_METHOD_CONFIRMED &&
        !settings->useLogicalNameReferencing)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (settings->serializedPdu == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    if (!push->delivery.managed)
    {
        notify_configurePush(push, 0, 0, 0);
    }
    replay = push->delivery.managed && push->delivery.bodyReady;
    if (push->delivery.managed && settings->serializedPdu != NULL &&
        push->delivery.data.data != NULL &&
        push->delivery.data.data == settings->serializedPdu->data)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    {
#ifdef DLMS_IGNORE_MALLOC
        gxTarget *it;
        bb_clear(settings->serializedPdu);
        pdu = *settings->serializedPdu;
#else
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
        gxTarget *it;
#else
        gxKey *it;
#endif
        BYTE_BUFFER_INIT(&pdu);
#endif /* DLMS_IGNORE_MALLOC */
        mes_clear(messages);
        if (replay)
        {
            ret = bb_set(&pdu, push->delivery.data.data, push->delivery.data.size);
        }
        else if ((ret = bb_setUInt8(&pdu, DLMS_DATA_TYPE_STRUCTURE)) == 0 &&
                 (ret = hlp_setObjectCount(push->pushObjectList.size, &pdu)) ==
                     0)
        {
            for (pos = 0; pos != push->pushObjectList.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&push->pushObjectList, pos, (void **)&it,
                                          sizeof(gxTarget))) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&push->pushObjectList, pos, (void **)&it)) !=
                    0)
                {
                    break;
                }
#endif /* DLMS_IGNORE_MALLOC */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
                {
                    gxObject *target;
                    if (it == NULL)
                    {
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                        break;
                    }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                    ret = oa_findByLN(&settings->objects, it->objectType, it->logicalName, &target);
                    if (ret != 0)
                    {
                        break;
                    }
                    if (target == NULL)
                    {
                        ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
                        break;
                    }
#else
                    target = it->target;
#endif
                    ret = notify_addData2(settings, target, (unsigned char)it->attributeIndex,
                                              it->dataIndex, &pdu);
                }
#else
                if (it == NULL || it->value == NULL)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                ret = notify_addData2(settings, (gxObject *)it->key,
                                          (unsigned char)((gxTarget *)it->value)->attributeIndex,
                                          ((gxTarget *)it->value)->dataIndex, &pdu);
#endif
                if (ret != 0)
                {
                    break;
                }
            }
        }
        if (ret == 0 && !replay)
        {
            if (push->delivery.managed)
            {
                push->delivery.data.size = push->delivery.data.position = 0;
                ret = bb_set(&push->delivery.data, pdu.data, pdu.size);
            }
            if (ret == 0)
            {
                push->delivery.invokeId =
                    ((uint32_t)settings->longInvokeID & 0xFFFFFF) |
                    (settings->priority == DLMS_PRIORITY_HIGH ? 0x80000000 : 0) |
                    (push->delivery.operation == DLMS_PUSH_OPERATION_METHOD_CONFIRMED
                         ? 0x40000000
                         : 0);
                settings->longInvokeID =
                    (int)(((uint32_t)settings->longInvokeID + 1) & 0xFFFFFF);
                push->pendingInvokeId = push->delivery.invokeId & 0xFFFFFF;
#ifdef DLMS_USE_EPOCH_TIME
                push->delivery.date = date;
#else
                push->delivery.hasDate = date != NULL;
                if (date != NULL)
                {
                    push->delivery.date = *date;
                }
#endif
                push->delivery.bodyReady = 1;
            }
        }
        if (ret == 0)
        {
            DLMS_SERVICE_CLASS serviceClass;
            DLMS_PRIORITY priority;
            int invokeId;
            unsigned char confirmed;
#ifdef DLMS_IGNORE_MALLOC
            /* Update size and position */
            settings->serializedPdu->position = pdu.position;
            settings->serializedPdu->size = pdu.size;
#endif /* DLMS_IGNORE_MALLOC */
            serviceClass = settings->serviceClass;
            priority = settings->priority;
            invokeId = settings->longInvokeID;
            confirmed =
                push->delivery.operation == DLMS_PUSH_OPERATION_METHOD_CONFIRMED;
            settings->serviceClass = confirmed ? DLMS_SERVICE_CLASS_CONFIRMED
                                               : DLMS_SERVICE_CLASS_UN_CONFIRMED;
            settings->priority = (push->delivery.invokeId & 0x80000000) != 0
                                     ? DLMS_PRIORITY_HIGH
                                     : DLMS_PRIORITY_NORMAL;
            settings->longInvokeID = (int)(push->delivery.invokeId & 0xFFFFFF);
            ret = notify_generateDataNotificationMessages2(settings,
#ifdef DLMS_USE_EPOCH_TIME
                                                           push->delivery.date,
#else
                                                           push->delivery.hasDate
                                                               ? &push->delivery.date
                                                               : NULL,
#endif
                                                           &pdu, messages);
            settings->serviceClass = serviceClass;
            settings->priority = priority;
            settings->longInvokeID = invokeId;
            if (ret == 0)
            {
                push->delivery.status = DLMS_PUSH_STATUS_GENERATED;
                push->delivery.awaitingSendResult = 1;
            }
        }
        if (ret != 0)
        {
            mes_clear(messages);
            if (!push->delivery.managed)
            {
                push->delivery.status = DLMS_PUSH_STATUS_FAILED;
            }
        }
#ifndef DLMS_IGNORE_MALLOC
        bb_clear(&pdu);
#endif /* DLMS_IGNORE_MALLOC */
        return ret;
    }
}

int notify_generateDataNotificationConfirmMessages(dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
                                                   uint32_t date,
#else
                                                   struct tm *date,
#endif
                                                   gxReplyData *notification,
                                                   message *messages)
{
    gxLNParameters p;
    if (settings == NULL || notification == NULL || messages == NULL ||
        !settings->useLogicalNameReferencing || !notification->complete ||
        notification->moreData != DLMS_DATA_REQUEST_TYPES_NONE ||
        notification->command != DLMS_COMMAND_DATA_NOTIFICATION ||
        (notification->longInvokeId & 0x40000000) == 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (notification->encryptedCommand != DLMS_COMMAND_NONE &&
        settings->cipher.security == DLMS_SECURITY_NONE)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
#ifdef DLMS_IGNORE_MALLOC
    if (settings->serializedPdu == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    mes_clear(messages);
    if (settings->serializedPdu != NULL)
    {
        bb_clear(settings->serializedPdu);
    }
    params_initLN(&p, settings, notification->longInvokeId & 0x40FFFFFF,
                  DLMS_COMMAND_DATA_NOTIFICATION_CONFIRM, 0, NULL, NULL, 0xFF,
                  DLMS_COMMAND_NONE, 0, 0);
    p.time = date;
    return dlms_getLnMessages(&p, messages);
}

int notify_handlePushConfirmation(gxPushSetup *push, gxReplyData *confirmation,
                                  const gxtime *receivedAt)
{
#if DLMS_PUSH_SETUP_VERSION >= 2
    if (push == NULL || push->base.version > DLMS_PUSH_SETUP_VERSION || push->base.version < 2 || confirmation == NULL || !push->confirmationPending ||
        !confirmation->complete ||
        confirmation->moreData != DLMS_DATA_REQUEST_TYPES_NONE ||
        confirmation->command != DLMS_COMMAND_DATA_NOTIFICATION_CONFIRM ||
        (confirmation->longInvokeId & 0x40FFFFFF) !=
            (0x40000000 | push->pendingInvokeId))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (receivedAt != NULL)
    {
        push->lastConfirmationDateTime = *receivedAt;
    }
    push->confirmationPending = 0;
    push->delivery.status = DLMS_PUSH_STATUS_COMPLETED;
    return 0;

#else
    (void)push;
    (void)confirmation;
    (void)receivedAt;
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif
}

void notify_resetPushConfirmation(gxPushSetup *push)
{
    if (push != NULL)
    {
        push->confirmationPending = 0;
        push->pendingInvokeId = 0;
        {
            gxByteBuffer data = push->delivery.data;
            memset(&push->delivery, 0, sizeof(push->delivery));
            data.size = data.position = 0;
            push->delivery.data = data;
        }
    }
}

int notify_parsePush(dlmsSettings *settings, variantArray *data,
                     gxArray *items)
{
    gxListItem *k;
    gxObject *obj;
    unsigned char index;
    int classID, ret;
    uint16_t pos;
    gxValueEventArg e;
    dlmsVARIANT *it, *list, *tmp;
    if ((ret = va_getByIndex(data, 0, &list)) != 0)
    {
        return ret;
    }

    for (pos = 0; pos != list->Arr->size; ++pos)
    {
        if ((ret = va_getByIndex(list->Arr, pos, &it)) != 0)
        {
            return ret;
        }
        if ((ret = va_getByIndex(it->Arr, 0, &tmp)) != 0)
        {
            return ret;
        }
        classID = var_toInteger(tmp) & 0xFFFF;
        if (classID > 0)
        {
            if ((ret = va_getByIndex(it->Arr, 1, &tmp)) != 0)
            {
                return ret;
            }
            if (tmp->vt != DLMS_DATA_TYPE_OCTET_STRING ||
                bb_size(tmp->byteArr) != 6)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if ((ret = oa_findByLN(&settings->objects, (DLMS_OBJECT_TYPE)classID,
                                   tmp->byteArr->data, &obj)) != 0)
            {
                return ret;
            }
            if (obj == NULL)
            {
#ifdef DLMS_IGNORE_MALLOC
                return DLMS_ERROR_CODE_OUTOFMEMORY;
#else
                if ((ret = cosem_createObject((DLMS_OBJECT_TYPE)classID, &obj)) != 0)
                {
                    return ret;
                }
                memcpy(obj->logicalName, tmp->byteArr->data, 6);
                oa_push(&settings->objects, obj);
                /* Add object to released objects list. */
                ret = oa_push(&settings->releasedObjects, obj);
#endif /* DLMS_IGNORE_MALLOC */
            }
#ifdef DLMS_IGNORE_MALLOC
            return DLMS_ERROR_CODE_OUTOFMEMORY;
#else
            if ((ret = va_getByIndex(it->Arr, 2, &tmp)) != 0)
            {
                return ret;
            }
            index = (unsigned char)var_toInteger(tmp);
#if defined(_WIN64) || defined(__LP64__) || defined(_LP64)
            arr_push(items, key_init(obj, (void *)(uint64_t)index));
#else
            arr_push(items, key_init(obj, (void *)(uint32_t)index));
#endif /* DLMS_IGNORE_MALLOC */

#endif /* DLMS_IGNORE_MALLOC */
        }
    }
    ve_init(&e);
    for (pos = 0; pos != items->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(items, pos, (void **)&k, sizeof(gxListItem))) !=
            0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(items, pos, (void **)&k)) != 0)
        {
            break;
        }
#endif /* DLMS_IGNORE_MALLOC */

        obj = (gxObject *)k->key;
        if ((ret = va_getByIndex(data, pos, &it)) != 0)
        {
            return ret;
        }
        index = k->value;
        e.target = obj;
        e.index = index;
        e.value = *it;
        if ((ret = cosem_setValue(settings, &e)) != 0)
        {
            return ret;
        }
    }
    return ret;
}

#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
int notify_getPushValues(dlmsSettings *settings, gxPushSetup *pushSetup,
                         variantArray *data, gxArray *items)
{
    gxObject *tmp;
    gxKey *k;
    int ret = 0;
    uint16_t pos;
    gxValueEventArg e;
    dlmsVARIANT *it;
    for (pos = 0; pos != pushSetup->pushObjectList.size; ++pos)
    {
        if ((ret = arr_getByIndex(&pushSetup->pushObjectList, pos, (void **)&k)) !=
            0)
        {
            break;
        }
        if ((ret = cosem_createObject(((gxObject *)k->key)->objectType, &tmp)) !=
            0)
        {
            break;
        }
        memcpy(tmp->logicalName, ((gxObject *)k->key)->logicalName, 6);

        if ((ret = va_getByIndex(data, pos, &it)) != 0)
        {
            return ret;
        }
        e.target = (gxObject *)tmp;
        e.index = ((gxTarget *)k->value)->attributeIndex;
        e.value = *it;
        if ((ret = cosem_setValue(settings, &e)) != 0)
        {
            break;
        }
        {
            gxTarget *capture = (gxTarget *)gxmalloc(sizeof(gxTarget));
            gxKey *pair;
            if (!capture)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            memset(capture, 0, sizeof(*capture));
            capture->attributeIndex = e.index;
            pair = key_init(e.target, capture);
            if (!pair)
            {
                gxfree(capture);
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            if ((ret = arr_push(items, pair)) != 0)
            {
                gxfree(capture);
                gxfree(pair);
                return ret;
            }
        }
    }
    return ret;
}
#endif /*! defined(DLMS_IGNORE_MALLOC) && \
          !defined(DLMS_COSEM_EXACT_DATA_TYPES) */

#endif /* DLMS_IGNORE_PUSH_SETUP */

#endif /* DLMS_IGNORE_NOTIFY */

/* A disabled module still needs a declaration in an ISO C90 translation unit. */
#ifdef DLMS_IGNORE_NOTIFY
typedef int gx_notify_disabled_translation_unit;
#endif
