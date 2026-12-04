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
#ifndef DLMS_IGNORE_NOTIFY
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

int notify_getData(dlmsSettings *settings, gxByteBuffer *reply,
                   gxReplyData *data)
{
    return dlms_getData2(settings, reply, data, 0);
}

int notify_addData(dlmsSettings *settings, gxObject *obj, unsigned char index,
                   gxByteBuffer *buff)
{
    int ret;
    gxValueEventArg e;
    ve_init(&e);
    e.target = obj;
    e.index = index;
#ifdef DLMS_IGNORE_MALLOC
    e.value.byteArr = buff;
    e.value.vt = DLMS_DATA_TYPE_OCTET_STRING;
#endif /* DLMS_IGNORE_MALLOC */
    if ((ret = cosem_getValue(settings, &e)) != 0)
    {
        return ret;
    }
    if (e.byteArray)
    {
        if (!bb_isAttached(buff))
        {
            bb_set(buff, e.value.byteArr->data, e.value.byteArr->size);
            var_clear(&e.value);
        }
        return 0;
    }
    ret = dlms_setData(buff, e.value.vt, &e.value);
    var_clear(&e.value);
    return ret;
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
    BYTE_BUFFER_INIT(&buff);
    bb_setUInt8(&buff, DLMS_DATA_TYPE_STRUCTURE);
    hlp_setObjectCount(objects->size, &buff);
    for (pos = 0; pos != objects->size; ++pos)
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
        return notify_generateDataNotificationMessages2(settings, date, &buff,
                                                        messages);
    }
    bb_clear(&buff);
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
    gxValueEventCollection args;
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
        gxValueEventArg p[1];
        bb_clear(settings->serializedPdu);
        pdu = *settings->serializedPdu;
        ve_init(&p[0]);
        p[0].action = 1;
        vec_attach(&args, p, 1, 1);
#else
        gxValueEventArg e;
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
        gxTarget *it;
#else
        gxKey *it;
#endif
        BYTE_BUFFER_INIT(&pdu);
        ve_init(&e);
        vec_init(&args);
        vec_push(&args, &e);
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
#ifdef DLMS_IGNORE_MALLOC
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = oa_findByLN(&settings->objects, it->objectType,
                                       it->logicalName, &p[0].target)) != 0)
                {
                    break;
                }
                if (p[0].target == NULL)
                {
                    ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
                    break;
                }
#else
                p[0].target = it->target;
#endif
                p[0].index = it->attributeIndex;
                p[0].dataIndex = it->dataIndex;
                /* Allocate space for byte array where reply data can be saved. */
                p[0].value.byteArr = &pdu;
                p[0].value.vt = DLMS_DATA_TYPE_OCTET_STRING;
                svr_preRead(settings, &args);
                if (p[0].error != 0)
                {
                    ret = p[0].error;
                    break;
                }
                if (!p[0].handled)
                {
                    if ((ret = notify_addData(settings, p[0].target, it->attributeIndex,
                                              &pdu)) != 0)
                    {
                        break;
                    }
                }
#else
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = oa_findByLN(&settings->objects, it->objectType,
                                       it->logicalName, &e.target)) != 0)
                {
                    break;
                }
                if (e.target == NULL)
                {
                    ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
                    break;
                }
#else
                e.target = it->target;
#endif
                e.index = it->attributeIndex;
                e.dataIndex = it->dataIndex;
#else
                e.target = (gxObject *)it->key;
                e.index = ((gxTarget *)it->value)->attributeIndex;
                e.dataIndex = ((gxTarget *)it->value)->dataIndex;
#endif
#ifndef DLMS_IGNORE_SERVER
                svr_preRead(settings, &args);
#endif
                if (e.error != 0)
                {
                    ret = e.error;
                    break;
                }
                if (e.value.vt != DLMS_DATA_TYPE_NONE)
                {
                    ret = dlms_setData(&pdu, e.value.vt, &e.value);
                    var_clear(&e.value);
                }
                else
                {
                    if ((ret = notify_addData(settings, e.target, e.index, &pdu)) != 0)
                    {
                        break;
                    }
                }
#endif /* DLMS_IGNORE_MALLOC */
#ifndef DLMS_IGNORE_SERVER
                svr_postRead(settings, &args);
#endif /* DLMS_IGNORE_SERVER */
#ifdef DLMS_IGNORE_MALLOC
                ve_clear(&p[0]);
                if (p[0].error != 0)
                {
                    ret = p[0].error;
                    break;
                }
#else
                ve_clear(&e);
                if (e.error != 0)
                {
                    ret = e.error;
                    break;
                }
#endif /* DLMS_IGNORE_MALLOC */
            }
        }
        vec_empty(&args);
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
