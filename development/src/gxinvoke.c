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
 * @file gxinvoke.c
 * @brief COSEM action handlers and their C argument contracts.
 */

#include "../include/gxignore.h"
#ifndef DLMS_IGNORE_SERVER

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif

#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <string.h>

#include "../include/cosem.h"
#include "../include/dlms.h"
#include "../include/gxset.h"
#include "../include/gxinvoke.h"
#include "../include/helpers.h"
#include "../include/objectarray.h"
#include "../include/ciphering.h"
#include "../include/gxget.h"
#include "../include/gxkey.h"
#include "../include/serverevents.h"
#include "../include/server.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "../include/gxecdsa.h"
#include "../include/gxPkcs10.h"
#include "../include/gx509Certificate.h"
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */

#if !defined(DLMS_IGNORE_CHARGE) || !defined(DLMS_IGNORE_CREDIT) || !defined(DLMS_IGNORE_NTP_SETUP) ||                 \
    !defined(DLMS_IGNORE_FUNCTION_CONTROL)
static int invoke_getEncoded(dlmsVARIANT *value, gxByteBuffer *encoded)
{
    if (value == NULL || value->pVal == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
    {
        *encoded = *value->byteArr;
        return 0;
    }
#ifdef DLMS_IGNORE_MALLOC
    if (value->vt == (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF))
    {
        if (value->size > value->capacity)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        bb_attach(encoded, (unsigned char *)value->pVal, value->size, value->capacity);
        return 0;
    }
#endif
    /* Malloc BYREF octets carry no byte count and cannot be decoded safely. */
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
}
#endif

#if !defined(DLMS_IGNORE_CHARGE) || !defined(DLMS_IGNORE_CREDIT) || !defined(DLMS_IGNORE_NTP_SETUP)
/* Action parameters can be decoded variants or a complete encoded AXDR scalar. */
static int invoke_getScalar(dlmsVARIANT *value, DLMS_DATA_TYPE type, int64_t *result)
{
    gxByteBuffer encoded;
    int ret;
    int16_t signed16;
    int32_t signed32;
    uint32_t unsigned32;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (value->vt == DLMS_DATA_TYPE_OCTET_STRING || value->vt == (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF))
    {
        if ((ret = invoke_getEncoded(value, &encoded)) != 0)
        {
            return ret;
        }
        if (type == DLMS_DATA_TYPE_INT16)
        {
            if ((ret = cosem_getInt16(&encoded, &signed16)) != 0)
            {
                return ret;
            }
            *result = signed16;
        }
        else if (type == DLMS_DATA_TYPE_INT32)
        {
            if ((ret = cosem_getInt32(&encoded, &signed32)) != 0)
            {
                return ret;
            }
            *result = signed32;
        }
        else if (type == DLMS_DATA_TYPE_UINT32)
        {
            if ((ret = cosem_getUInt32(&encoded, &unsigned32)) != 0)
            {
                return ret;
            }
            *result = unsigned32;
        }
        else
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (bb_available(&encoded))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            value->byteArr->position = encoded.position;
        }
        return 0;
    }
    if (value->vt == (type | DLMS_DATA_TYPE_BYREF))
    {
        if (value->pVal == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        switch (type)
        {
        case DLMS_DATA_TYPE_INT16:
            *result = *value->piVal;
            return 0;
        case DLMS_DATA_TYPE_INT32:
            *result = *value->plVal;
            return 0;
        case DLMS_DATA_TYPE_UINT32:
            *result = *value->pulVal;
            return 0;
        default:
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    if (value->vt != type)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    switch (type)
    {
    case DLMS_DATA_TYPE_INT16:
        *result = value->iVal;
        break;
    case DLMS_DATA_TYPE_INT32:
        *result = value->lVal;
        break;
    case DLMS_DATA_TYPE_UINT32:
        *result = value->ulVal;
        break;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}
#endif

#ifndef DLMS_IGNORE_CHARGE

/**
 * @brief Executes the requested Charge action.
 *
 * @see gxCharge for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @param value Method argument value; its fields and encoding depend on the selected COSEM action.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_Charge(gxCharge *object, unsigned char index, dlmsVARIANT *value)
{
    gxChargeTable *source, *target;
    int ret;
    uint16_t pos;
    int64_t amount;
    if (index == 1)
    {
        if ((ret = invoke_getScalar(value, DLMS_DATA_TYPE_INT16, &amount)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->unitChargePassive.chargeTables.size; ++pos)
        {
            if ((ret = arr_getByIndex2(&object->unitChargePassive.chargeTables, pos, (void **)&source,
                                       sizeof(gxChargeTable))) != 0)
            {
                return ret;
            }
            source->chargePerUnit = (int16_t)amount;
        }
    }
    else if (index == 2)
    {
        /* Activation replaces the active table and gives it independent indices. */
#ifdef DLMS_IGNORE_MALLOC
        if (object->unitChargePassive.chargeTables.size > arr_getCapacity(&object->unitChargeActive.chargeTables))
        {
            return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        for (pos = 0; pos < object->unitChargePassive.chargeTables.size; ++pos)
        {
            if ((ret = arr_getByIndex(&object->unitChargePassive.chargeTables, pos, (void **)&source,
                                      sizeof(gxChargeTable))) != 0)
            {
                return ret;
            }
            if (source->index.size > sizeof(source->index.data))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        object->unitChargeActive.chargeTables.size = object->unitChargePassive.chargeTables.size;
        for (pos = 0; pos < object->unitChargePassive.chargeTables.size; ++pos)
        {
            arr_getByIndex(&object->unitChargePassive.chargeTables, pos, (void **)&source, sizeof(gxChargeTable));
            arr_getByIndex(&object->unitChargeActive.chargeTables, pos, (void **)&target, sizeof(gxChargeTable));
            *target = *source;
        }
#else
        if (arr_isAttached(&object->unitChargeActive.chargeTables))
        {
            gxArray *active = &object->unitChargeActive.chargeTables;
            if (object->unitChargePassive.chargeTables.size > arr_getCapacity(active))
            {
                return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
            /* Attached pointer slots and their records belong to the caller. */
            for (pos = 0; pos < object->unitChargePassive.chargeTables.size; ++pos)
            {
                if ((ret = arr_getByIndex(&object->unitChargePassive.chargeTables, pos, (void **)&source)) != 0)
                {
                    return ret;
                }
                target = (gxChargeTable *)active->data[pos];
                if (target == NULL || target == source)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                if (source->index.size > bb_getCapacity(&target->index) &&
                    (ret = bb_capacity(&target->index, source->index.size)) != 0)
                {
                    return ret;
                }
            }
            for (pos = 0; pos < object->unitChargePassive.chargeTables.size; ++pos)
            {
                arr_getByIndex(&object->unitChargePassive.chargeTables, pos, (void **)&source);
                target = (gxChargeTable *)active->data[pos];
                bb_empty(&target->index);
                bb_set(&target->index, source->index.data, source->index.size);
                target->chargePerUnit = source->chargePerUnit;
            }
            active->size = object->unitChargePassive.chargeTables.size;
        }
        else
        {
            gxArray pending;
            arr_init(&pending);
            for (pos = 0; pos < object->unitChargePassive.chargeTables.size; ++pos)
            {
                if ((ret = arr_getByIndex(&object->unitChargePassive.chargeTables, pos, (void **)&source)) != 0)
                {
                    obj_clearChargeTables(&pending);
                    return ret;
                }
                target = (gxChargeTable *)gxcalloc(1, sizeof(gxChargeTable));
                if (target == NULL)
                {
                    obj_clearChargeTables(&pending);
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                target->chargePerUnit = source->chargePerUnit;
                ret = bb_set(&target->index, source->index.data, source->index.size);
                if (ret == 0)
                {
                    ret = arr_push(&pending, target);
                }
                if (ret != 0)
                {
                    bb_clear(&target->index);
                    gxfree(target);
                    obj_clearChargeTables(&pending);
                    return ret;
                }
            }
            obj_clearChargeTables(&object->unitChargeActive.chargeTables);
            object->unitChargeActive.chargeTables = pending;
        }
#endif
        object->unitChargeActive.chargePerUnitScaling = object->unitChargePassive.chargePerUnitScaling;
        object->unitChargeActive.commodity = object->unitChargePassive.commodity;
    }
    else if (index == 4)
    {
        if ((ret = invoke_getScalar(value, DLMS_DATA_TYPE_INT32, &amount)) != 0)
        {
            return ret;
        }
        amount += object->totalAmountRemaining;
        if (amount < INT32_MIN || amount > INT32_MAX)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->totalAmountRemaining = (int32_t)amount;
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_CREDIT
/**
 * @brief Executes the requested Credit action.
 *
 * @see gxCredit for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @param value Method argument value; its fields and encoding depend on the selected COSEM action.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_Credit(gxCredit *object, unsigned char index, dlmsVARIANT *value)
{
    int64_t amount;
    int ret;
    if (index == 1 || index == 2)
    {
        if ((ret = invoke_getScalar(value, DLMS_DATA_TYPE_INT32, &amount)) != 0)
        {
            return ret;
        }
        if (index == 1)
        {
            amount += object->currentCreditAmount;
        }
        if (amount < INT32_MIN || amount > INT32_MAX)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->currentCreditAmount = (int32_t)amount;
    }
    else if (index == 3)
    {
        if ((object->creditConfiguration & DLMS_CREDIT_CONFIGURATION_CONFIRMATION) != 0 &&
            object->status == DLMS_CREDIT_STATUS_SELECTABLE)
        {
            object->status = DLMS_CREDIT_STATUS_INVOKED;
        }
    }
    else
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return 0;
}
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
/**
 * @brief Executes the requested Token Gateway action.
 *
 * @see gxTokenGateway for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @param value Method argument value; its fields and encoding depend on the selected COSEM action.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_gxTokenGateway(gxTokenGateway *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    /*Update token. */
    if (index == 1)
    {
        bb_clear(&object->token);
#ifdef DLMS_IGNORE_MALLOC
        ret = cosem_getOctetString(value->byteArr, &object->token);
#else
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            bb_set(&object->token, value->byteArr->data, value->byteArr->size);
        }
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */

#if !defined(DLMS_IGNORE_MALLOC) && (!defined(DLMS_IGNORE_SAP_ASSIGNMENT) || \
    (!defined(DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME) && DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2))
/* Association user methods take a visible string. SAP methods also accept
 * an octet string. Validate both fields before allocating or removing an entry. */
static int invoke_name_pair(dlmsVARIANT *parameters, DLMS_DATA_TYPE idType,
                            dlmsVARIANT **id, gxByteBuffer **name)
{
    dlmsVARIANT *field;
    if (parameters->vt != DLMS_DATA_TYPE_STRUCTURE || parameters->Arr == NULL ||
        parameters->Arr->size != 2 || va_getCapacity(parameters->Arr) < 2 ||
        parameters->Arr->data == NULL || va_getByIndex(parameters->Arr, 0, id) != 0 ||
        *id == NULL || (*id)->vt != idType ||
        va_getByIndex(parameters->Arr, 1, &field) != 0 || field == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (field->vt == DLMS_DATA_TYPE_STRING)
    {
        *name = field->strVal;
    }
    else if (idType == DLMS_DATA_TYPE_UINT16 && field->vt == DLMS_DATA_TYPE_OCTET_STRING)
    {
        *name = field->byteArr;
    }
    else
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (*name != NULL && ((*name)->size > bb_getCapacity(*name) ||
        ((*name)->size != 0 && (*name)->data == NULL)))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return 0;
}
#endif

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
/**
 * @brief Executes the requested Association Logical Name action.
 *
 * @see gxAssociationLogicalName for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, INVALID_PARAMETER for an HLS argument that is not
 * an octet-string variant with a valid byte buffer, or another DLMS_ERROR_CODE on failure.
 */
static int invoke_AssociationLogicalName(dlmsServerSettings *settings, gxValueEventArg *e)
{
    int ret = 0;
    gxAssociationLogicalName *object = (gxAssociationLogicalName *)e->target;
    if (object->base.version > DLMS_ASSOCIATION_LOGICAL_NAME_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->index < 1 || e->index > obj_methodCount(e->target))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* Check reply_to_HLS_authentication */
    if (e->index == 1)
    {
#ifdef DLMS_IGNORE_MALLOC
        uint16_t count;
#endif

#if defined(DLMS_IGNORE_MALLOC) || !defined(DLMS_IGNORE_HIGH_GMAC)
        unsigned char ch; /* GX_PRUNED_CIPHERING: static HLS AXDR tag. */
#endif
#ifndef DLMS_IGNORE_HIGH_GMAC
        gxByteBuffer tmp;
#endif /*DLMS_IGNORE_HIGH_GMAC */
        unsigned char tmp2[64];
        unsigned char equal;
        uint32_t ic = 0;
        gxByteBuffer bb;
        gxByteBuffer *readSecret;
        /* GX_HLS_DIRECTIONAL_REPLY: preserve the receive workspace. */
        gxByteBuffer *hlsReply = settings->sendPdu.data != NULL && settings->sendPdu.data != settings->info.data.data
                                     ? &settings->sendPdu
                                     : &settings->info.data;
        /* Validate the variant before accessing its byte-buffer union member. */
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING || e->parameters.byteArr == NULL ||
            bb_size(e->parameters.byteArr) > bb_getCapacity(e->parameters.byteArr) ||
            (bb_size(e->parameters.byteArr) != 0 && e->parameters.byteArr->data == NULL) ||
            e->parameters.byteArr->position > bb_size(e->parameters.byteArr))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        BYTE_BUFFER_INIT(&bb);
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0)
        {
            return ret;
        }
        if (ch != DLMS_DATA_TYPE_OCTET_STRING)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("High authentication failed. "), DLMS_ERROR_CODE_INVALID_PARAMETER);
#endif /*DLMS_DEBUG */
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = hlp_getObjectCount2(e->parameters.byteArr, &count)) != 0)
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("High authentication failed. "), DLMS_ERROR_CODE_INVALID_PARAMETER);
#endif /*DLMS_DEBUG */
            return ret;
        }
        if (count > bb_available(e->parameters.byteArr))
        {
#ifdef DLMS_DEBUG
            svr_notifyTrace(GET_STR_FROM_EEPROM("High authentication failed. "), DLMS_ERROR_CODE_INVALID_PARAMETER);
#endif /*DLMS_DEBUG */
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#endif /*DLMS_IGNORE_MALLOC */

#ifndef DLMS_IGNORE_HIGH_GMAC
        if (settings->base.authentication == DLMS_AUTHENTICATION_HIGH_GMAC)
        {
            bb_attach(&tmp, settings->base.sourceSystemTitle, sizeof(settings->base.sourceSystemTitle),
                      sizeof(settings->base.sourceSystemTitle));
            if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0 ||
                (ret = bb_getUInt32(e->parameters.byteArr, &ic)) != 0)
            {
                return ret;
            }
            /*IC is also compared. */
            e->parameters.byteArr->position -= 5;
            readSecret = &tmp;
        }
        else
#endif /*DLMS_IGNORE_MALLOC */
        {
            readSecret = &object->secret;
        }

        BYTE_BUFFER_INIT(&bb);
        bb_attach(&bb, tmp2, 0, sizeof(tmp2));
        if ((ret = dlms_secure(&settings->base, ic, &settings->base.stoCChallenge, readSecret, &bb)) != 0)
        {
            return ret;
        }
        equal = bb_available(e->parameters.byteArr) != 0 &&
                bb_compare(&bb, e->parameters.byteArr->data + e->parameters.byteArr->position,
                           bb_available(e->parameters.byteArr));
        bb_clear(hlsReply);
        if (equal)
        {
#ifndef DLMS_IGNORE_HIGH_GMAC
            if (settings->base.authentication == DLMS_AUTHENTICATION_HIGH_GMAC)
            {
#ifdef DLMS_IGNORE_MALLOC
                bb_attach(&tmp, settings->base.cipher.systemTitle, sizeof(settings->base.cipher.systemTitle),
                          sizeof(settings->base.cipher.systemTitle));
                readSecret = &tmp;
#else
                readSecret = &settings->base.cipher.systemTitle;
#endif /*DLMS_IGNORE_MALLOC */
                ic = settings->base.cipher.invocationCounter;
            }
#endif /*DLMS_IGNORE_HIGH_GMAC */
            e->byteArray = 1;
            if ((ret = dlms_secure(&settings->base, ic, &settings->base.ctoSChallenge, readSecret, hlsReply)) != 0)
            {
                return ret;
            }
            bb_insertUInt8(hlsReply, 0, DLMS_DATA_TYPE_OCTET_STRING);
            /*bb_insertUInt8 is increasing the size by one. */
            --hlsReply->size;
            bb_insertUInt8(hlsReply, 1, (unsigned char)(hlsReply->size));
            object->associationStatus = DLMS_ASSOCIATION_STATUS_ASSOCIATED;
        }
        else
        {
            object->associationStatus = DLMS_ASSOCIATION_STATUS_NON_ASSOCIATED;
            ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
    }
    else if (e->index == 2)
    {
#ifdef DLMS_IGNORE_MALLOC
        ret = cosem_getOctetString(e->parameters.byteArr, &object->secret);
#else
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) ||                                                                            \
    (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
        uint32_t size;
#else
        uint16_t size;
#endif
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING || e->parameters.byteArr == NULL ||
            e->parameters.byteArr->size > bb_getCapacity(e->parameters.byteArr) ||
            e->parameters.byteArr->position > e->parameters.byteArr->size || e->parameters.byteArr->data == NULL)
        {
            return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        size = bb_available(e->parameters.byteArr);
        if (size == 0)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            bb_clear(&object->secret);
            ret = bb_set(&object->secret, e->parameters.byteArr->data + e->parameters.byteArr->position, size);
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
    else if (e->index == 5)
    {
#ifdef DLMS_IGNORE_MALLOC
        gxUser *it;
        if (!(object->userList.size < arr_getCapacity(&object->userList)))
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        else
        {
            ++object->userList.size;
            if ((ret = arr_getByIndex(&object->userList, object->userList.size - 1, (void **)&it, sizeof(gxUser))) == 0)
            {
                if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt8(e->parameters.byteArr, &it->id)) != 0 ||
                    (ret = cosem_getString2(e->parameters.byteArr, it->name, sizeof(it->name))) != 0)
                {
                    /*Error code is returned at the end of the function. */
                }
            }
        }
#else
        dlmsVARIANT *id;
        gxByteBuffer *name;
        gxKey2 *it;
        char *text;
        size_t length;
        if ((ret = invoke_name_pair(&e->parameters, DLMS_DATA_TYPE_UINT8, &id, &name)) != 0)
        {
            return ret;
        }
        length = (size_t)bb_size(name);
        if (length != bb_size(name) || length == (size_t)-1)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        it = (gxKey2 *)gxmalloc(sizeof(gxKey2));
        if (it == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        text = (char *)gxmalloc(length + 1);
        if (text == NULL)
        {
            gxfree(it);
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        if (length != 0)
        {
            memcpy(text, name->data, length);
        }
        text[length] = 0;
        it->key = id->bVal;
        it->value = text;
        if ((ret = arr_push(&object->userList, it)) != 0)
        {
            gxfree(text);
            gxfree(it);
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    else if (e->index == 6)
    {
        int pos;
#ifdef DLMS_IGNORE_MALLOC
        gxUser *it;
        unsigned char id;
        char name[MAX_SAP_ITEM_NAME_LENGTH];
        if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
            (ret = cosem_getUInt8(e->parameters.byteArr, &id)) == 0 &&
            (ret = cosem_getString2(e->parameters.byteArr, name, sizeof(name))) == 0)
        {
            uint16_t size = (uint16_t)strlen(name);
            for (pos = 0; pos != ((gxAssociationLogicalName *)e->target)->userList.size; ++pos)
            {
                if ((ret = arr_getByIndex(&((gxAssociationLogicalName *)e->target)->userList, pos, (void **)&it,
                                          sizeof(gxUser))) != 0)
                {
                    return ret;
                }
                if (it->id == id && memcmp(it->name, name, size) == 0)
                {
                    int pos2;
                    gxUser *it2;
                    for (pos2 = pos + 1; pos2 < ((gxAssociationLogicalName *)e->target)->userList.size; ++pos2)
                    {
                        if ((ret = arr_getByIndex(&((gxAssociationLogicalName *)e->target)->userList, pos2,
                                                  (void **)&it2, sizeof(gxUser))) != 0)
                        {
                            break;
                        }
                        memcpy(it, it2, sizeof(gxUser));
                        it = it2;
                    }
                    --((gxAssociationLogicalName *)e->target)->userList.size;
                    break;
                }
            }
        }
#else
        gxKey2 *it;
        dlmsVARIANT *id;
        gxByteBuffer *name;
        if ((ret = invoke_name_pair(&e->parameters, DLMS_DATA_TYPE_UINT8, &id, &name)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != object->userList.size; ++pos)
        {
            if ((ret = arr_getByIndex(&object->userList, pos, (void **)&it)) != 0)
            {
                return ret;
            }
            if (it->key == id->bVal && it->value != NULL &&
                strlen((const char *)it->value) == bb_size(name) &&
                (bb_size(name) == 0 || memcmp(it->value, name->data, name->size) == 0))
            {
                if ((ret = arr_removeByIndex(&object->userList, pos, (void **)&it)) == 0)
                {
                    gxfree(it->value);
                    gxfree(it);
                }
                break;
            }
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
#endif

    else
    {
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */

#ifndef DLMS_IGNORE_IMAGE_TRANSFER
/**
 * @brief Executes the requested Image Transfer action.
 *
 * @see gxImageTransfer for action indices and operation-specific parameters.
 *
 * @param target Destination object or collection updated by the operation.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ImageTransfer(gxImageTransfer *target, gxValueEventArg *e)
{
    int pos, ret = 0;
    /*Image transfer initiate */
    if (e->index == 1)
    {
#ifdef DLMS_IGNORE_MALLOC
        dlmsVARIANT imageIdentifier2, size2;
        uint16_t count;
        unsigned char ch;
        gxByteBuffer bb;
#endif

        dlmsVARIANT *imageIdentifier, *size;
        unsigned char exists;

        gxByteBuffer tmp;
        gxImageActivateInfo *it, *item = NULL;
        target->imageFirstNotTransferredBlockNumber = 0;
        ba_clear(&target->imageTransferredBlocksStatus);
#ifdef DLMS_IGNORE_MALLOC

        if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) != 0 ||
            (ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0 || ch != DLMS_DATA_TYPE_OCTET_STRING ||
            (ret = hlp_getObjectCount2(e->parameters.byteArr, &count)) != 0)
        {
            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
            return ret;
        }
        imageIdentifier2.vt = DLMS_DATA_TYPE_OCTET_STRING;
        size2.vt = DLMS_DATA_TYPE_UINT32;
        /* The image identifier must fit the input and identification storage. */
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING || count > bb_available(e->parameters.byteArr) ||
            count > MAX_IMAGE_IDENTIFICATION_LENGTH)
        {
            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        /*Attach image identifier so heap is not used. */
        bb_attach(&bb, e->parameters.byteArr->data + e->parameters.byteArr->position, count, count);
        imageIdentifier2.byteArr = &bb;
        e->parameters.byteArr->position += count;
        if ((ret = cosem_getUInt32(e->parameters.byteArr, &size2.ulVal)) != 0)
        {
            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
            return ret;
        }
        imageIdentifier = &imageIdentifier2;
        size = &size2;
#else
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &imageIdentifier)) != 0 ||
            (ret = va_getByIndex(e->parameters.Arr, 1, &size)) != 0)
        {
            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
            return ret;
        }
#endif /*DLMS_IGNORE_MALLOC */
        target->imageTransferStatus = DLMS_IMAGE_TRANSFER_STATUS_INITIATED;
        exists = 0;
        for (pos = 0; pos != target->imageActivateInfo.size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&target->imageActivateInfo, pos, (void **)&it, sizeof(gxImageActivateInfo))) != 0)
            {
                return ret;
            }
#else
            if ((ret = arr_getByIndex(&target->imageActivateInfo, pos, (void **)&it)) != 0)
            {
                return ret;
            }
#endif /*DLMS_IGNORE_MALLOC */
            bb_attach(&tmp, it->identification.data, it->identification.size, it->identification.size);
            if (bb_size(imageIdentifier->byteArr) != 0 &&
                bb_compare(&tmp, imageIdentifier->byteArr->data, imageIdentifier->byteArr->size))
            {
                item = it;
                exists = 1;
            }
        }
        if (!exists)
        {
            uint16_t cnt;

#ifdef DLMS_IGNORE_MALLOC
            ++target->imageActivateInfo.size;
            if ((ret = arr_getByIndex(&target->imageActivateInfo, pos, (void **)&item, sizeof(gxImageActivateInfo))) !=
                0)
            {
                --target->imageActivateInfo.size;
                return ret;
            }
#else
            item = (gxImageActivateInfo *)gxmalloc(sizeof(gxImageActivateInfo));
            BYTE_BUFFER_INIT(&item->identification);
            BYTE_BUFFER_INIT(&item->signature);
            arr_push(&target->imageActivateInfo, item);
#endif /*DLMS_IGNORE_MALLOC */
            item->size = var_toInteger(size);
#ifdef DLMS_IGNORE_MALLOC
            item->identification.size = (uint16_t)imageIdentifier->byteArr->size;
            if ((ret = bb_get(imageIdentifier->byteArr, item->identification.data, imageIdentifier->byteArr->size)) !=
                0)
            {
                return ret;
            }
#else
            item->identification.size = 0;
            if ((ret = bb_set2(&item->identification, imageIdentifier->byteArr, 0,
                               bb_size(imageIdentifier->byteArr))) != 0)
            {
                return ret;
            }
#endif /*DLMS_IGNORE_MALLOC */
            cnt = (uint16_t)(item->size / target->imageBlockSize);
            if (item->size % target->imageBlockSize != 0)
            {
                ++cnt;
            }
            cnt = ba_getByteCount(cnt);
#ifndef GX_DLMS_MICROCONTROLLER
            target->imageTransferredBlocksStatus.position = 0;
#endif /*GX_DLMS_MICROCONTROLLER */
#ifdef DLMS_IGNORE_MALLOC
            /*Image transferred blocks status must handle in server side when malloc is not used if image size is huge. */
            if (target->imageTransferredBlocksStatus.capacity != 0)
            {
                if (cnt > ba_getCapacity(&target->imageTransferredBlocksStatus))
                {
                    e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
                    return ret;
                }
                else
                {
                    target->imageTransferredBlocksStatus.size = 0;
                    if ((ret = ba_capacity(&target->imageTransferredBlocksStatus, cnt)) == 0)
                    {
                        for (pos = 0; pos != cnt; ++pos)
                        {
                            ba_set(&target->imageTransferredBlocksStatus, 0);
                        }
                    }
                }
            }
#else
            target->imageTransferredBlocksStatus.size = 0;
            if ((ret = ba_capacity(&target->imageTransferredBlocksStatus, cnt)) == 0)
            {
                for (pos = 0; pos != cnt; ++pos)
                {
                    ba_set(&target->imageTransferredBlocksStatus, 0);
                }
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
    }
    /*Image block transfer */
    else if (e->index == 2)
    {
        uint32_t index;
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) != 0 ||
            (ret = cosem_getUInt32(e->parameters.byteArr, &index)) != 0)
        {
            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
            return ret;
        }
#else
        dlmsVARIANT *imageIndex;
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &imageIndex)) != 0)
        {
            e->error = DLMS_ERROR_CODE_HARDWARE_FAULT;
            return ret;
        }
        index = (uint16_t)var_toInteger(imageIndex);
#endif /*DLMS_IGNORE_MALLOC */
        if ((ret = ba_setByIndex(&target->imageTransferredBlocksStatus, (uint16_t)index, 1)) == 0)
        {
            target->imageFirstNotTransferredBlockNumber = index + 1;
            target->imageTransferStatus = DLMS_IMAGE_TRANSFER_STATUS_INITIATED;
        }
#ifdef DLMS_IGNORE_MALLOC
        bb_clear(e->parameters.byteArr);
#endif /*DLMS_IGNORE_MALLOC */
    }
    /*Image verify */
    else if (e->index == 3)
    {
        ret = 0;
    }
    /*Image activate. */
    else if (e->index == 4)
    {
        ret = 0;
    }
    else
    {
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */

#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
/**
 * @brief Executes the requested Sap Assigment action.
 *
 * @see gxSapAssignment for action indices and operation-specific parameters.
 *
 * @param target Destination object or collection updated by the operation.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_SapAssigment(gxSapAssignment *target, gxValueEventArg *e)
{
    int pos, ret = 0;
    uint16_t id;
    gxSapItem *it;
    /*Image transfer initiate */
    if (e->index == 1)
    {
#if !defined(DLMS_IGNORE_MALLOC)
        gxByteBuffer *name;
#endif

#ifdef DLMS_IGNORE_MALLOC
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
                 (ret = cosem_getUInt16(e->parameters.byteArr, &id)) == 0)
        {
            if (id == 0)
            {
                uint16_t size;
                unsigned char name[MAX_SAP_ITEM_NAME_LENGTH];
                if ((ret = cosem_getOctetString2(e->parameters.byteArr, name, sizeof(name), &size)) == 0)
                {
                    name[size] = 0;
                    for (pos = 0; pos != target->sapAssignmentList.size; ++pos)
                    {
                        if ((ret = arr_getByIndex(&target->sapAssignmentList, pos, (void **)&it, sizeof(gxSapItem))) !=
                            0)
                        {
                            return ret;
                        }
                        if (it->name.size == size && memcmp(it->name.value, name, size) == 0)
                        {
                            if ((ret = arr_removeByIndex(&target->sapAssignmentList, pos, sizeof(gxSapItem))) == 0)
                            {
                                /*arr_removeByIndex is decreasing amount already. */
                                break;
                            }
                        }
                    }
                }
            }
            else
            {
                /*If buffer is full. */
                if (!(target->sapAssignmentList.size < target->sapAssignmentList.capacity))
                {
                    ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                }
                else
                {
                    ++target->sapAssignmentList.size;
                    if ((ret = arr_getByIndex(&target->sapAssignmentList, target->sapAssignmentList.size - 1,
                                              (void **)&it, sizeof(gxSapItem))) == 0 &&
                        (ret = cosem_getOctetString2(e->parameters.byteArr, it->name.value, sizeof(it->name.value),
                                                     &it->name.size)) == 0)
                    {
                        it->id = id;
                    }
                    else
                    {
                        --target->sapAssignmentList.size;
                    }
                }
            }
        }
#else
        dlmsVARIANT *tmp;
        if ((ret = invoke_name_pair(&e->parameters, DLMS_DATA_TYPE_UINT16, &tmp, &name)) != 0)
        {
            return ret;
        }
        id = tmp->uiVal;
        if (id == 0)
        {
            for (pos = 0; pos != target->sapAssignmentList.size; ++pos)
            {
                if ((ret = arr_getByIndex(&target->sapAssignmentList, pos, (void **)&it)) != 0)
                {
                    return ret;
                }
                it->name.position = 0;
                if (name != NULL && bb_compare(&it->name, name->data, bb_size(name)))
                {
                    ret = arr_removeByIndex(&target->sapAssignmentList, pos, (void **)&it);
                    if (ret == 0)
                    {
                        bb_clear(&it->name);
                        gxfree(it);
                    }
                    return ret;
                }
            }
        }
        else
        {
            it = (gxSapItem *)gxmalloc(sizeof(gxSapItem));
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            it->id = id;
            BYTE_BUFFER_INIT(&it->name);
            if ((name != NULL && (ret = bb_set(&it->name, name->data, name->size)) != 0) ||
                (ret = arr_push(&target->sapAssignmentList, it)) != 0)
            {
                bb_clear(&it->name);
                gxfree(it);
            }
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    else
    {
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */

#ifndef DLMS_IGNORE_SECURITY_SETUP
#if defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_IGNORE_HIGH_GMAC)
/** Validate the entire encoded key array before replacing any key. */
static int transferGlobalKeys(dlmsServerSettings *settings, gxSecuritySetup *target, dlmsVARIANT *value)
{
    unsigned char staged[4][32], wrapped_bytes[40];
    unsigned char *destinations[4];
    unsigned char type, seen = 0;
    uint16_t count = 4, pos;
    unsigned int size = target->securitySuite == DLMS_SECURITY_SUITE_V2 ? 32 : 16;
    gxByteBuffer kek, wrapped, plain;
    int ret;
    memset(staged, 0, sizeof(staged));
    destinations[0] = target->guek;
    destinations[1] = target->gbek;
    destinations[2] = target->gak;
    destinations[3] = settings->base.kek;
    if (size > sizeof(settings->base.kek))
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    BB_ATTACH(kek, settings->base.kek, size);
    if (value->vt != DLMS_DATA_TYPE_OCTET_STRING || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    ret = cosem_checkArray(value->byteArr, &count);
    if (!ret && (count == 0 || count > 4))
    {
        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    for (pos = 0; !ret && pos < count; ++pos)
    {
        BB_ATTACH(wrapped, wrapped_bytes, 0);
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 || (ret = cosem_getEnum(value->byteArr, &type)) != 0 ||
            (ret = cosem_getOctetString(value->byteArr, &wrapped)) != 0)
        {
            break;
        }
        if (type > 3 || (seen & (1u << type)) || wrapped.size != size + 8)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            break;
        }
        BB_ATTACH(plain, staged[type], 0);
        ret = cip_decryptKey(&kek, &wrapped, &plain);
        if (!ret && plain.size != size)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        if (!ret)
        {
            seen |= 1u << type;
        }
    }
    if (!ret)
    {
        for (pos = 0; pos < 4; ++pos)
        {
            if (seen & (1u << pos))
            {
                memcpy(destinations[pos], staged[pos], size);
            }
        }
    }
    memset(staged, 0, sizeof(staged));
    memset(wrapped_bytes, 0, sizeof(wrapped_bytes));
    return ret;
}
#endif
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_IGNORE_HIGH_GMAC)
/** Validate every entry against the original KEK,
 * allocate every replacement, then commit with no fallible operation. */
static int transferGlobalKeys(dlmsServerSettings *settings, gxSecuritySetup *target, dlmsVARIANT *value)
{
    gxByteBuffer staged[4];
    gxByteBuffer *destinations[4];
    dlmsVARIANT *entry, *kind, *wrapped;
    unsigned int pos, index, seen = 0;
    unsigned int size = target->securitySuite == DLMS_SECURITY_SUITE_V2 ? 32 : 16;
    int ret = 0;
    for (pos = 0; pos != 4; ++pos)
    {
        BYTE_BUFFER_INIT(&staged[pos]);
    }
    destinations[0] = &target->guek;
    destinations[1] = &target->gbek;
    destinations[2] = &target->gak;
    destinations[3] = &settings->base.kek;
    if (value->vt != DLMS_DATA_TYPE_ARRAY || value->Arr == NULL || value->Arr->size == 0 || value->Arr->size > 4 ||
        settings->base.kek.size != size)
    {
        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    for (pos = 0; ret == 0 && pos != value->Arr->size; ++pos)
    {
        if (va_getByIndex(value->Arr, pos, &entry) || entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL ||
            entry->Arr->size != 2 || va_getByIndex(entry->Arr, 0, &kind) || va_getByIndex(entry->Arr, 1, &wrapped) ||
            kind->vt != DLMS_DATA_TYPE_ENUM || wrapped->vt != DLMS_DATA_TYPE_OCTET_STRING || wrapped->byteArr == NULL ||
            wrapped->byteArr->size != size + 8 || kind->bVal > 3)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            break;
        }
        index = kind->bVal;
        if (seen & (1u << index))
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            break;
        }
        seen |= 1u << index;
        ret = cip_decryptKey(&settings->base.kek, wrapped->byteArr, &staged[index]);
        if (ret == 0 && (staged[index].size != size ||
                         (bb_isAttached(destinations[index]) && bb_getCapacity(destinations[index]) < size)))
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
    }
    if (ret == 0)
    {
        for (pos = 0; pos != 4; ++pos)
        {
            if (!(seen & (1u << pos)))
            {
                continue;
            }
            if (bb_isAttached(destinations[pos]))
            {
                memcpy(destinations[pos]->data, staged[pos].data, size);
                destinations[pos]->size = size;
                destinations[pos]->position = 0;
            }
            else
            {
                if (destinations[pos]->data != NULL)
                {
                    memset(destinations[pos]->data, 0, destinations[pos]->size);
                }
                bb_clear(destinations[pos]);
                *destinations[pos] = staged[pos];
                BYTE_BUFFER_INIT(&staged[pos]);
            }
        }
    }
    for (pos = 0; pos != 4; ++pos)
    {
        if (staged[pos].data != NULL)
        {
            memset(staged[pos].data, 0, staged[pos].size);
        }
        bb_clear(&staged[pos]);
    }
    return ret;
}
#endif
/**
 * @brief Executes the requested Security Setup action.
 *
 * @see gxSecuritySetup for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param target Security setup instance containing the current policy, key material and certificates.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_SecuritySetup(dlmsServerSettings *settings, gxSecuritySetup *target, gxValueEventArg *e)
{
#ifdef DLMS_IGNORE_MALLOC
    gxByteBuffer sn, issuer;
#endif

    int ret = 0;
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
    int pos;
    gxCertificateInfo *it;
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    gxByteBuffer sn2;
    BYTE_BUFFER_INIT(&sn2);
#ifdef DLMS_IGNORE_MALLOC
    BYTE_BUFFER_INIT(&sn);
    BYTE_BUFFER_INIT(&issuer);
#endif /*DLMS_IGNORE_MALLOC */
    if (target->securitySuite == 0 && e->index > 3)
    {
        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    else if (e->index == 1)
    {
        /*Version 1 policies are requirement bits; no existing bit may be removed. */
        long policy = var_toInteger(&e->parameters);
        if (policy < 0 || target->base.version > 1 ||
            (target->base.version == 0 ? (policy > 3 || (long)target->securityPolicy > policy)
                                       : (((unsigned long)policy &
                                           ~(target->securitySuite == DLMS_SECURITY_SUITE_V0 ? 0x6Cul : 0xFCul)) != 0 ||
                                          ((unsigned long)target->securityPolicy & (unsigned long)policy) !=
                                              (unsigned long)target->securityPolicy)))
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            target->securityPolicy = (DLMS_SECURITY_POLICY)policy;
#if !defined(DLMS_IGNORE_HIGH_GMAC) && !defined(DLMS_IGNORE_SECURITY_SETUP)
            if (settings != NULL && settings->base.securityContext == target)
            {
                settings->base.cipher.securityPolicy = target->securityPolicy;
                /* 0xFF delegates policy enforcement to the application adapter. */
                if (settings->base.expectedSecurityPolicy != 0xFF)
                {
                    settings->base.expectedSecurityPolicy =
                        target->base.version == 0 ? (unsigned char)policy : (unsigned char)((policy & 0x0C) >> 2);
                }
            }
#endif
        }
    }
    else if (e->index == 2)
    {
#ifdef DLMS_IGNORE_HIGH_GMAC
        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
#else
        ret = transferGlobalKeys(settings, target, &e->parameters);
#endif /*DLMS_IGNORE_HIGH_GMAC */
    }
    else if (e->index == 3)
    {
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    else if (e->index == 4)
    {
        /*Generate key pair. */
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        uint8_t type;
#ifdef DLMS_IGNORE_MALLOC
        if (e->parameters.vt != DLMS_DATA_TYPE_ENUM)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            type = e->parameters.bVal;
        }
#else
        if (e->parameters.vt != DLMS_DATA_TYPE_ENUM)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            type = (uint8_t)var_toInteger(&e->parameters);
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (ret == 0)
        {
            gxPrivateKey *key;
            if (type == DLMS_CERTIFICATE_TYPE_DIGITAL_SIGNATURE)
            {
                key = &target->signingKey;
            }
            else if (type == DLMS_CERTIFICATE_TYPE_KEY_AGREEMENT)
            {
                key = &target->keyAgreementKey;
            }
            else if (type == DLMS_CERTIFICATE_TYPE_TLS)
            {
                key = &target->tlsKey;
            }
            else
            {
                ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
            if (ret == 0)
            {
                ret = gxecdsa_generateKeyPair((ECC)(target->securitySuite - 1), &key->publicKey, key);
            }
        }
#else
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    }
    else if (e->index == 5)
    {
        /*GenerateCertificateRequest */
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        /*Generate key pair. */
        uint8_t type;
#ifdef DLMS_IGNORE_MALLOC
        if (e->parameters.vt != DLMS_DATA_TYPE_ENUM)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            type = e->parameters.bVal;
        }
#else
        if (e->parameters.vt != DLMS_DATA_TYPE_ENUM)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            type = (uint8_t)var_toInteger(&e->parameters);
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (ret == 0)
        {
            gxPrivateKey *key;
            if (type == DLMS_CERTIFICATE_TYPE_DIGITAL_SIGNATURE)
            {
                key = &target->signingKey;
            }
            else if (type == DLMS_CERTIFICATE_TYPE_KEY_AGREEMENT)
            {
                key = &target->keyAgreementKey;
            }
            else if (type == DLMS_CERTIFICATE_TYPE_TLS)
            {
                key = &target->tlsKey;
            }
            else
            {
                ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
            if (ret == 0)
            {
                if (key->rawValue.size != 0)
                {
                    e->byteArray = 1;
                    bb_empty(&settings->info.data);
                    if (key->publicKey.rawValue.size == 0)
                    {
                        ret = priv_getPublicKey(key, &key->publicKey);
                    }
                    if (ret == 0)
                    {
                        ret = pkcs10_createCertificateSigningRequest(key, target->serverSystemTitle.data,
                                                                     &settings->info.data);
                        if (ret == 0 && settings->info.data.size != 0)
                        {
                            uint16_t size = (uint16_t)settings->info.data.size;
                            unsigned char cnt = hlp_getObjectCountSizeInBytes(size);
                            ret = bb_move(&settings->info.data, 0, cnt + 1, size);
                            settings->info.data.size = 0;
                            if ((ret = bb_setUInt8(&settings->info.data, DLMS_DATA_TYPE_OCTET_STRING)) == 0 &&
                                (ret = hlp_setObjectCount(size, &settings->info.data)) == 0)
                            {
                                settings->info.data.size += size;
                            }
                        }
                    }
                    else
                    {
                        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    }
                }
            }
        }
#else
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    }
    else if (e->index == 6)
    {
        /*Import certificate. */
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#ifdef DLMS_IGNORE_MALLOC
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
#else
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (ret == 0)
        {
#ifdef DLMS_IGNORE_MALLOC
            unsigned char ch;
            uint16_t count;
            gxCertificateInfo *it;
            /*Find by system title and key usage. */
            if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0 || ch != DLMS_DATA_TYPE_OCTET_STRING ||
                hlp_getObjectCount2(e->parameters.byteArr, &count) != 0 || bb_available(e->parameters.byteArr) < count)
            {
                return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
            if ((ret = gx509Certificate_getSystemTitle(e->parameters.byteArr, &sn)) == 0)
            {
                /*Remove old server certificate. */
                for (pos = 0; pos != target->certificates.size; ++pos)
                {
                    if ((ret = arr_getByIndex(&target->certificates, target->certificates.size - 1, (void **)&it,
                                              sizeof(gxCertificateInfo))) != 0)
                    {
                        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
                    }
                    if ((ret = gx509Certificate_getSystemTitle(&it->cert, &sn2)) != 0)
                    {
                        break;
                    }
                    if (memcmp(sn2.data, sn.data, 8) == 0)
                    {
                        ret = arr_removeByIndex(&target->certificates, pos, sizeof(gxCertificateInfo));
                        break;
                    }
                }
                if (ret == 0)
                {
                    if (!(target->certificates.size < target->certificates.capacity))
                    {
                        /*If certificates are full. */
                        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
                    }
                    else
                    {
                        ++target->certificates.size;
                        if ((ret = arr_getByIndex(&target->certificates, target->certificates.size - 1, (void **)&it,
                                                  sizeof(gxCertificateInfo))) != 0)
                        {
                            --target->certificates.size;
                            ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
                        }
                        else
                        {
                            /*Update the new certificate. */
                            bb_clear(&it->cert);
                            if ((ret = bb_set(&it->cert, e->parameters.byteArr->data + e->parameters.byteArr->position,
                                              bb_available(e->parameters.byteArr))) != 0)
                            {
                                --target->certificates.size;
                            }
                        }
                    }
                }
                bb_clear(e->parameters.byteArr);
            }
#else
            gx509Certificate cert;
            gx509Certificate certInstalled;
            gxCertificateInfo *it;
            gxCertificateInfo *cInfo = (gxCertificateInfo *)gxmalloc(sizeof(gxCertificateInfo));
            if (cInfo == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            BYTE_BUFFER_INIT(&cInfo->cert);
            if ((ret = bb_set(&cInfo->cert, e->parameters.byteArr->data, e->parameters.byteArr->size)) == 0)
            {
                uint32_t now;

                gx509Certificate_init(&cert);
                gx509Certificate_init(&certInstalled);
                now = 0;
                if (settings->defaultClock != NULL)
                {
                    now = time_toUnixTime2(&settings->defaultClock->time);
                }
                if ((ret = gx509Certificate_fromBytes(&cert, DLMS_X509_CERTIFICATE_DATA_NONE, e->parameters.byteArr)) ==
                        0 &&
                    (ret = gx509Certificate_validate(&cert, now)) == 0)
                {
                    /*Remove old server certificate. */
                    for (pos = 0; pos != target->certificates.size; ++pos)
                    {
                        if ((ret = arr_getByIndex(&target->certificates, pos, (void **)&it)) != 0)
                        {
                            break;
                        }
                        if ((ret = gx509Certificate_fromBytes(&certInstalled, DLMS_X509_CERTIFICATE_DATA_NONE,
                                                              &it->cert)) == 0)
                        {
                            if (certInstalled.keyUsage == cert.keyUsage &&
                                memcmp(certInstalled.systemTitle, cert.systemTitle, 8) == 0)
                            {
                                if ((ret = arr_removeByIndex(&target->certificates, pos, (void **)&it)) == 0)
                                {
                                    gxfree(it);
                                }
                                break;
                            }
                        }
                    }
                    if (ret == 0)
                    {
                        ret = arr_push(&target->certificates, cInfo);
                    }
                }
            }
            if (ret != 0 && cInfo != NULL)
            {
                gxfree(cInfo);
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
#else
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    }
    else if (e->index == 7)
    {
        /*Export certificate. */
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        uint8_t type;
#ifdef DLMS_IGNORE_MALLOC
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
                (ret = cosem_getEnum(e->parameters.byteArr, &type)) == 0)
            {
            }
        }
#else
        dlmsVARIANT *sn, *tmp, *tmp2;
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &tmp)) == 0)
        {
            type = (uint8_t)var_toInteger(tmp);
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (ret == 0)
        {
            if (type == 0)
            {
                /*Find certificate by entity. */
            }
            else if (type == 1)
            {
                /*Find by serial. */
#ifdef DLMS_IGNORE_MALLOC
                unsigned char ch;
                uint16_t count;
                if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
                    /*serialNumber */
                    (ret = bb_getUInt8(e->parameters.byteArr, &ch)) == 0 && ch == DLMS_DATA_TYPE_OCTET_STRING &&
                    (ret = hlp_getObjectCount2(e->parameters.byteArr, &count)) == 0)
                {
                    bb_attach(&sn, e->parameters.byteArr->data + e->parameters.byteArr->position, count, count);
                    e->parameters.byteArr->position += count;
                    /*Issuer */
                    if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) == 0 && ch == DLMS_DATA_TYPE_OCTET_STRING &&
                        (ret = hlp_getObjectCount2(e->parameters.byteArr, &count)) == 0)
                    {
                        bb_attach(&issuer, e->parameters.byteArr->data + e->parameters.byteArr->position, count, count);
                        e->parameters.byteArr->position += count;
                        /*Find certificate. */
                        for (pos = 0; pos != target->certificates.size; ++pos)
                        {
                            if ((ret = arr_getByIndex(&target->certificates, pos, (void **)&it,
                                                      sizeof(gxCertificateInfo))) != 0)
                            {
                                break;
                            }
                            if ((ret = gx509Certificate_getSerialNumber(&it->cert, &sn2)) != 0)
                            {
                                break;
                            }
                            if (bb_size(&sn) == bb_size(&sn2) && bb_compare(&sn, sn2.data, sn2.size))
                            {
                                e->byteArray = 1;
                                bb_empty(&settings->info.data);
                                if ((ret = bb_setUInt8(&settings->info.data, DLMS_DATA_TYPE_OCTET_STRING)) == 0 &&
                                    (ret = hlp_setObjectCount(it->cert.size, &settings->info.data)) == 0 &&
                                    (ret = bb_set(&settings->info.data, it->cert.data, it->cert.size)) == 0)
                                {
                                }
                                return ret;
                            }
                        }
                        /*Return error if certificate is not found. */
                        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    }
                }
            }
#else
                if ((ret = va_getByIndex(e->parameters.Arr, 1, &tmp2)) == 0 &&
                    /*serialNumber */
                    (ret = va_getByIndex(tmp2->Arr, 0, &sn)) == 0 &&
                    /*Issuer */
                    (ret = va_getByIndex(tmp2->Arr, 1, &tmp)) == 0)
                {
                    /*Find certificate. */
                    for (pos = 0; pos != target->certificates.size; ++pos)
                    {
                        if ((ret = arr_getByIndex(&target->certificates, pos, (void **)&it)) != 0)
                        {
                            break;
                        }
                        if ((ret = gx509Certificate_getSerialNumber(&it->cert, &sn2)) != 0)
                        {
                            break;
                        }
                        if (bb_size(sn->byteArr) == bb_size(&sn2) && bb_compare(sn->byteArr, sn2.data, sn2.size))
                        {
                            e->byteArray = 1;
                            bb_empty(&settings->info.data);
                            if ((ret = bb_setUInt8(&settings->info.data, DLMS_DATA_TYPE_OCTET_STRING)) == 0 &&
                                (ret = hlp_setObjectCount(it->cert.size, &settings->info.data)) == 0 &&
                                (ret = bb_set(&settings->info.data, it->cert.data, it->cert.size)) == 0)
                            {
                            }
                            return ret;
                        }
                    }
                    /*Return error if certificate is not found. */
                    ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                }
            }
#endif /*DLMS_IGNORE_MALLOC */
            else
            {
                ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
        }
#else
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    }
    else if (e->index == 8)
    {
        /*Remove certificate. */
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        uint8_t type;
#ifdef DLMS_IGNORE_MALLOC
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        else
        {
            if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
                (ret = cosem_getEnum(e->parameters.byteArr, &type)) == 0)
            {
            }
        }
#else
        dlmsVARIANT *sn, *tmp, *tmp2;
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &tmp)) == 0)
        {
            type = (uint8_t)var_toInteger(tmp);
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (ret == 0)
        {
            if (type == 0)
            {
                /*Find certificate by entity. */
            }
            else if (type == 1)
            {
                gxCertificateInfo *it;
#ifdef DLMS_IGNORE_MALLOC
                unsigned char ch;
                uint16_t count;
                if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
                    /*serialNumber */
                    (ret = bb_getUInt8(e->parameters.byteArr, &ch)) == 0 && ch == DLMS_DATA_TYPE_OCTET_STRING &&
                    (ret = hlp_getObjectCount2(e->parameters.byteArr, &count)) == 0)
                {
                    bb_attach(&sn, e->parameters.byteArr->data + e->parameters.byteArr->position, count, count);
                    e->parameters.byteArr->position += count;
                    /*Issuer */
                    if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) == 0 && ch == DLMS_DATA_TYPE_OCTET_STRING &&
                        (ret = hlp_getObjectCount2(e->parameters.byteArr, &count)) == 0)
                    {
                        bb_attach(&issuer, e->parameters.byteArr->data + e->parameters.byteArr->position, count, count);
                        e->parameters.byteArr->position += count;
                        /*Find certificate. */
                        for (pos = 0; pos != target->certificates.size; ++pos)
                        {
                            if ((ret = arr_getByIndex(&target->certificates, pos, (void **)&it,
                                                      sizeof(gxCertificateInfo))) != 0)
                            {
                                break;
                            }
                            if ((ret = gx509Certificate_getSerialNumber(&it->cert, &sn2)) != 0)
                            {
                                break;
                            }
                            if (bb_size(&sn) == bb_size(&sn2) && bb_compare(&sn, sn2.data, sn2.size))
                            {
                                bb_empty(&settings->info.data);
                                return arr_removeByIndex(&target->certificates, pos, sizeof(gxCertificateInfo));
                            }
                        }
                        /*Return error if certificate is not found. */
                        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    }
                }
            }
#else
                gxByteBuffer sn2;
                if ((ret = va_getByIndex(e->parameters.Arr, 1, &tmp2)) == 0 &&
                    /*serialNumber */
                    (ret = va_getByIndex(tmp2->Arr, 0, &sn)) == 0 &&
                    /*Issuer */
                    (ret = va_getByIndex(tmp2->Arr, 1, &tmp)) == 0)
                {
                    /*Find certificate. */
                    for (pos = 0; pos != target->certificates.size; ++pos)
                    {
                        if ((ret = arr_getByIndex(&target->certificates, pos, (void **)&it)) != 0)
                        {
                            break;
                        }
                        if ((ret = gx509Certificate_getSerialNumber(&it->cert, &sn2)) != 0)
                        {
                            break;
                        }
                        if (bb_size(sn->byteArr) == bb_size(&sn2) && bb_compare(sn->byteArr, sn2.data, sn2.size))
                        {
                            bb_empty(&settings->info.data);
                            if ((ret = arr_removeByIndex(&target->certificates, pos, (void **)&it)) == 0)
                            {
                                gxfree(it);
                            }
                            return ret;
                        }
                    }
                    /*Return error if certificate is not found. */
                    ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                }
            }
#endif /*DLMS_IGNORE_MALLOC */
            else
            {
                ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
        }
#else
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    }
    else
    {
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}

#endif /*DLMS_IGNORE_SECURITY_SETUP */

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
/**
 * @brief Executes the requested Association Short Name action.
 *
 * @see gxAssociationShortName for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, INVALID_PARAMETER for an HLS argument that is not
 * an octet-string variant with a valid byte buffer, or another DLMS_ERROR_CODE on failure.
 */
int invoke_AssociationShortName(dlmsServerSettings *settings, gxValueEventArg *e)
{
    int ret;
    unsigned char equal;
    uint32_t ic = 0;
#ifndef DLMS_IGNORE_HIGH_GMAC
    gxByteBuffer bb;
#endif /*DLMS_IGNORE_HIGH_GMAC */
    gxByteBuffer *readSecret;
    /* Check reply_to_HLS_authentication */
    if (e->index == 8)
    {
        /* Validate the variant before accessing its byte-buffer union member. */
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING || e->parameters.byteArr == NULL ||
            (e->parameters.byteArr->size != 0 && e->parameters.byteArr->data == NULL) ||
            e->parameters.byteArr->position > e->parameters.byteArr->size)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_HIGH_GMAC
        if (settings->base.authentication == DLMS_AUTHENTICATION_HIGH_GMAC)
        {
            unsigned char ch;
            bb_attach(&bb, settings->base.sourceSystemTitle, sizeof(settings->base.sourceSystemTitle),
                      sizeof(settings->base.sourceSystemTitle));
            readSecret = &bb;
            if ((ret = bb_getUInt8(&settings->info.data, &ch)) != 0 ||
                (ret = bb_getUInt32(&settings->info.data, &ic)) != 0)
            {
                bb_clear(&settings->info.data);
                return ret;
            }
        }
        else
#endif /*DLMS_IGNORE_HIGH_GMAC */
        {
            readSecret = &((gxAssociationShortName *)e->target)->secret;
        }
        bb_clear(&settings->info.data);
        if ((ret = dlms_secure(&settings->base, ic, &settings->base.stoCChallenge, readSecret, &settings->info.data)) !=
            0)
        {
            bb_clear(&settings->info.data);
            return ret;
        }
        equal = bb_size(e->parameters.byteArr) != 0 &&
                bb_compare(&settings->info.data, e->parameters.byteArr->data, e->parameters.byteArr->size);
        bb_clear(&settings->info.data);
        if (equal)
        {
            e->byteArray = 1;
#ifndef DLMS_IGNORE_HIGH_GMAC
            if (settings->base.authentication == DLMS_AUTHENTICATION_HIGH_GMAC)
            {
#ifdef DLMS_IGNORE_MALLOC
                bb_attach(&bb, settings->base.cipher.systemTitle, sizeof(settings->base.cipher.systemTitle),
                          sizeof(settings->base.cipher.systemTitle));
                readSecret = &bb;
#else
                readSecret = &settings->base.cipher.systemTitle;
#endif /*DLMS_IGNORE_MALLOC */
                ic = settings->base.cipher.invocationCounter;
            }
#endif /*DLMS_IGNORE_HIGH_GMAC */
            if ((ret = dlms_secure(&settings->base, ic, &settings->base.ctoSChallenge, readSecret,
                                   &settings->info.data)) != 0)
            {
                return ret;
            }
            bb_insertUInt8(&settings->info.data, 0, DLMS_DATA_TYPE_OCTET_STRING);
            bb_insertUInt8(&settings->info.data, 1, (unsigned char)(settings->info.data.size - 1));
        }
        else
        {
            return 0;
        }
    }
    else
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return 0;
}
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
/**
 * @brief Executes the requested Script Table action.
 *
 * @see gxScriptTable for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ScriptTable(dlmsServerSettings *settings, gxValueEventArg *e)
{
    gxScript *s;
    gxScriptAction *sa;
    gxValueEventArg *e1;
    int ret = 0, pos, pos2;
    uint16_t id;
    gxByteBuffer encoded;
#ifdef DLMS_WELMEC
    unsigned char previousScope;
#endif
    if (settings == NULL || e == NULL || e->target == NULL ||
        e->target->objectType != DLMS_OBJECT_TYPE_SCRIPT_TABLE)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (((gxScriptTable *)e->target)->scripts.size > arr_getCapacity(&((gxScriptTable *)e->target)->scripts) ||
        (((gxScriptTable *)e->target)->scripts.size != 0 && ((gxScriptTable *)e->target)->scripts.data == NULL))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((e->parameters.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_UINT16)
    {
        if ((e->parameters.vt & DLMS_DATA_TYPE_BYREF) != 0 && e->parameters.pVal == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        id = (GX_GET_UINT16(e->parameters));
    }
    else if (e->parameters.vt == DLMS_DATA_TYPE_OCTET_STRING && e->parameters.byteArr != NULL)
    {
        encoded = *e->parameters.byteArr;
        if (encoded.data == NULL || encoded.position > encoded.size || encoded.size > bb_getCapacity(&encoded))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = cosem_getUInt16(&encoded, &id);
        if (ret != 0 || encoded.position != encoded.size)
        {
            return ret != 0 ? ret : DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    else
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
#ifdef DLMS_WELMEC
    previousScope = settings->base.welmecExecutionScope;
    /* Client authorization is unchanged, but every script executes within its
     * own domain, including scripts entered through a network METHOD. */
    if ((ret = svr_enterObjectScope(&settings->base, e->target, &previousScope)) != 0)
    {
        return ret;
    }
#endif
    /*Find index and execute it. */
    if (e->index == 1)
    {
        gxValueEventCollection args;
        gxValueEventArg temporary;
#ifndef DLMS_IGNORE_MALLOC
        gxValueEventArg *reference;
#endif
        ve_init(&temporary);
        e1 = &temporary;
        vec_init(&args);
#ifdef DLMS_IGNORE_MALLOC
        vec_attach(&args, &temporary, 1, 1);
#else
        reference = &temporary;
        args.data = &reference;
        args.capacity = 0x81;
        args.size = 1;
#endif /*DLMS_IGNORE_MALLOC */
        for (pos = 0; pos != ((gxScriptTable *)e->target)->scripts.size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&((gxScriptTable *)e->target)->scripts, pos, (void **)&s, sizeof(gxScript))) != 0)
#else
            if ((ret = arr_getByIndex(&((gxScriptTable *)e->target)->scripts, pos, (void **)&s)) != 0)
#endif /*DLMS_IGNORE_MALLOC */
            {
                break;
            }
            if (s == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            if (s->id == id)
            {
                if (s->actions.size > arr_getCapacity(&s->actions) ||
                    (s->actions.size != 0 && s->actions.data == NULL))
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                for (pos2 = 0; pos2 != s->actions.size; ++pos2)
                {
#ifdef DLMS_IGNORE_MALLOC
                    if ((ret = arr_getByIndex(&s->actions, pos2, (void **)&sa, sizeof(gxScriptAction))) != 0)
#else
                    if ((ret = arr_getByIndex(&s->actions, pos2, (void **)&sa)) != 0)
#endif /*DLMS_IGNORE_MALLOC */
                    {
                        break;
                    }
                    if (sa == NULL || (sa->type != DLMS_SCRIPT_ACTION_TYPE_WRITE &&
                                       sa->type != DLMS_SCRIPT_ACTION_TYPE_EXECUTE))
                    {
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                        break;
                    }
                    /* Each action owns its copied arguments and starts unhandled. */
                    ve_clear(e1);
                    ve_init(e1);
                    e1->action = sa->type == DLMS_SCRIPT_ACTION_TYPE_EXECUTE;
                    /* A client-started script must not acquire scheduler trust. */
                    e1->internal = e->internal;
                    if ((ret = var_copy(sa->type == DLMS_SCRIPT_ACTION_TYPE_WRITE ? &e1->value : &e1->parameters,
                                        &sa->parameter)) != 0)
                    {
                        break;
                    }
                    e1->index = sa->index;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    e1->target = sa->target;
#else
                    if ((ret = oa_findByLN(&settings->base.objects, sa->objectType, sa->logicalName, &e1->target)) != 0)
                    {
                        break;
                    }
                    if (e1->target == NULL)
                    {
                        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                        break;
                    }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    if (e1->target == NULL)
                    {
                        ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
                        break;
                    }
#ifdef DLMS_WELMEC
                    if ((ret = svr_checkObjectScope(&settings->base, e1->target)) != 0)
                    {
                        break;
                    }
#endif
                    if (sa->type == DLMS_SCRIPT_ACTION_TYPE_WRITE)
                    {
                        svr_preWrite(&settings->base, &args);
                        if (e1->error != 0)
                        {
                            ret = e1->error;
                        }
                        else if (!e1->handled)
                        {
                            /*Set action to true to indicate that this is called from the action method. */
                            e1->action = 1;
                            if ((ret = cosem_setValue(&settings->base, e1)) != 0)
                            {
                                break;
                            }
                            svr_postWrite(&settings->base, &args);
                            if (e1->error != 0)
                            {
                                ret = e1->error;
                            }
                        }
                    }
                    else if (sa->type == DLMS_SCRIPT_ACTION_TYPE_EXECUTE)
                    {
                        svr_preAction(&settings->base, &args);
                        if (e1->error != 0)
                        {
                            ret = e1->error;
                        }
                        else if (!e1->handled)
                        {
                            if ((ret = cosem_invoke(settings, e1)) != 0)
                            {
                                break;
                            }
                            svr_postAction(&settings->base, &args);
                            if (e1->error != 0)
                            {
                                ret = e1->error;
                            }
                        }
                    }
                    else
                    {
                        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    }
                    if (ret != 0)
                    {
                        break;
                    }
                }
                /*Stop looping once the script ID is found, since it is unique. */
                break;
            }
        }
        if (ret == 0 && pos == ((gxScriptTable *)e->target)->scripts.size)
        {
            ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        ve_clear(e1);
        vec_clear(&args);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
#ifdef DLMS_WELMEC
    settings->base.welmecExecutionScope = previousScope;
#endif
    var_clear(&e->value);
    return ret;
}
#endif /*DLMS_IGNORE_SCRIPT_TABLE */

#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
/**
 * @brief Executes the requested zigbee Network Control action.
 *
 * @see gxZigBeeNetworkControl for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @param value Method argument value; its fields and encoding depend on the selected COSEM action.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_zigbeeNetworkControl(gxZigBeeNetworkControl *object, unsigned char index, dlmsVARIANT *value)
{
    /* Network management is provided by the application action callback, as in .NET. */
    (void)object;
    (void)index;
    (void)value;
    return DLMS_ERROR_CODE_READ_WRITE_DENIED;
}
#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
/**
 * @brief Executes the requested Extended Register action.
 *
 * @see gxExtendedRegister for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ExtendedRegister(dlmsServerSettings *settings, gxExtendedRegister *object, unsigned char index)
{
    int ret = 0;
    /*Reset. */
    if (index == 1)
    {
        ret = var_clear(&object->value);
        if (ret != 0)
        {
            return ret;
        }
#ifndef DLMS_IGNORE_CLOCK
        if (settings->defaultClock != NULL)
        {
            object->captureTime = settings->defaultClock->time;
        }
        else
#endif
        {
            time_clear(&object->captureTime);
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */

#ifndef DLMS_IGNORE_DEMAND_REGISTER
/* GX_GENERATOR_DEMAND_REGISTER: reset preserves the declared numerical
   wire type; next_period is method 2 and latches the completed value. */
static unsigned char gxgen_demand_numeric_size(dlmsVARIANT *value)
{
    switch (value->vt & ~DLMS_DATA_TYPE_BYREF)
    {
    case DLMS_DATA_TYPE_INT8:
    case DLMS_DATA_TYPE_UINT8:
        return 1;
    case DLMS_DATA_TYPE_INT16:
    case DLMS_DATA_TYPE_UINT16:
        return 2;
    case DLMS_DATA_TYPE_INT32:
    case DLMS_DATA_TYPE_UINT32:
        return 4;
    case DLMS_DATA_TYPE_INT64:
    case DLMS_DATA_TYPE_UINT64:
        return 8;
#ifndef DLMS_IGNORE_FLOAT32
    case DLMS_DATA_TYPE_FLOAT32:
        return 4;
#endif
#ifndef DLMS_IGNORE_FLOAT64
    case DLMS_DATA_TYPE_FLOAT64:
        return 8;
#endif
    default:
        return 0;
    }
}
static void gxgen_demand_zero(dlmsVARIANT *value, unsigned char size)
{
    memset((value->vt & DLMS_DATA_TYPE_BYREF) ? value->pVal : (void *)&value->bVal, 0, size);
}
/**
 * @brief Executes the requested Demand Register action.
 *
 * @see gxDemandRegister for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_DemandRegister(dlmsServerSettings *settings, gxDemandRegister *object, unsigned char index)
{
    unsigned char currentSize = gxgen_demand_numeric_size(&object->currentAverageValue);
    unsigned char lastSize = gxgen_demand_numeric_size(&object->lastAverageValue);
    int ret;
    if (index != 1 && index != 2)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (!currentSize || !lastSize ||
        ((object->currentAverageValue.vt & DLMS_DATA_TYPE_BYREF) && !object->currentAverageValue.pVal) ||
        ((object->lastAverageValue.vt & DLMS_DATA_TYPE_BYREF) && !object->lastAverageValue.pVal))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (index == 2)
    {
        if ((ret = var_copy(&object->lastAverageValue, &object->currentAverageValue)) != 0)
        {
            return ret;
        }
    }
    else
    {
        gxgen_demand_zero(&object->lastAverageValue, lastSize);
    }
    gxgen_demand_zero(&object->currentAverageValue, currentSize);
#ifndef DLMS_IGNORE_CLOCK
    if (settings->defaultClock != NULL)
    {
        object->startTimeCurrent = object->captureTime = settings->defaultClock->time;
    }
    else
#endif
    {
        time_clear(&object->captureTime);
        time_clear(&object->startTimeCurrent);
    }
    (void)settings;
    return 0;
}
#endif /*DLMS_IGNORE_DEMAND_REGISTER */

#ifndef DLMS_IGNORE_CLOCK
/**
 * @brief Executes the requested Clock action.
 *
 * @see gxClock for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @param value Method argument value; its fields and encoding depend on the selected COSEM action.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_Clock(gxClock *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    dlmsVARIANT *it;
    dlmsVARIANT tmp;
#endif /*DLMS_IGNORE_MALLOC */
    /* Resets the value to the default value. */
    /* The default value is an instance specific constant. */
    if (index == 1)
    {
#ifdef DLMS_USE_EPOCH_TIME
        int minutes = time_getMinutes(&object->time);
#else
        int minutes = object->time.value.tm_min;
#endif /* DLMS_USE_EPOCH_TIME */
        if (minutes < 8)
        {
            minutes = 0;
        }
        else if (minutes < 23)
        {
            minutes = 15;
        }
        else if (minutes < 38)
        {
            minutes = 30;
        }
        else if (minutes < 53)
        {
            minutes = 45;
        }
        else
        {
            minutes = 0;
            time_addHours(&object->time, 1);
        }
#ifdef DLMS_USE_EPOCH_TIME
        time_addTime(&object->time, 0, -time_getMinutes(&object->time) + minutes, -time_getSeconds(&object->time));
#else
        time_addTime(&object->time, 0, -object->time.value.tm_min + minutes, -object->time.value.tm_sec);
#endif /* DLMS_USE_EPOCH_TIME */
    }
    /* Sets the meter's time to the nearest minute. */
    else if (index == 3)
    {
#ifdef DLMS_USE_EPOCH_TIME
        int s = time_getSeconds(&object->time);
#else
        int s = object->time.value.tm_sec;
#endif /* DLMS_USE_EPOCH_TIME */
        if (s > 30)
        {
            time_addTime(&object->time, 0, 1, 0);
        }
        time_addTime(&object->time, 0, 0, -s);
    }
    /*Adjust to preset time. */
    else if (index == 4)
    {
        object->time = object->presetTime;
    }
    /* Presets the time to a new value (preset_time) and defines */
    /* avalidity_interval within which the new time can be activated. */
    else if (index == 5)
    {
#ifdef DLMS_IGNORE_MALLOC
        ret = cosem_getDateFromOctetString(value->byteArr, &object->presetTime);
#else
        if (value == NULL || value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL ||
            value->Arr->size != 3 || va_getCapacity(value->Arr) < 3 || value->Arr->data == NULL ||
            va_getByIndex(value->Arr, 0, &it) != 0 || it == NULL || it->vt != DLMS_DATA_TYPE_OCTET_STRING ||
            it->byteArr == NULL || it->byteArr->data == NULL || it->byteArr->size != 12 ||
            bb_getCapacity(it->byteArr) < 12 || it->byteArr->position != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        var_init(&tmp);
        ret = dlms_changeType2(it, DLMS_DATA_TYPE_DATETIME, &tmp);
        if (ret == 0)
        {
            if (tmp.vt != DLMS_DATA_TYPE_DATETIME || tmp.dateTime == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else
            {
                object->presetTime = *tmp.dateTime;
            }
        }
        var_clear(&tmp);
#endif /*DLMS_IGNORE_MALLOC */
    }
    /* Shifts the time. */
    else if (index == 6)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (value->vt != DLMS_DATA_TYPE_INT16 && value->vt != DLMS_DATA_TYPE_INT8 &&
            value->vt != DLMS_DATA_TYPE_INT32 && value->vt != DLMS_DATA_TYPE_UINT8 &&
            value->vt != DLMS_DATA_TYPE_UINT16 && value->vt != DLMS_DATA_TYPE_UINT32)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#endif
        time_addTime(&object->time, 0, 0, var_toInteger(value));
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_CLOCK */
#ifndef DLMS_IGNORE_REGISTER
/**
 * @brief Executes the requested Register action.
 *
 * @see gxRegister for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_Register(gxRegister *object, gxValueEventArg *e)
{
    int ret;
#ifdef DLMS_IGNORE_MALLOC
    signed char parameter;
    if (e->parameters.vt == DLMS_DATA_TYPE_OCTET_STRING)
    {
        if ((ret = cosem_getInt8(e->parameters.byteArr, &parameter)) != 0)
        {
            return ret;
        }
        if (parameter != 0)
        {
            return DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
        if (e->index != 1)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        return var_clear(&object->value);
    }
#endif
    /*Reset. */
    if (e->index == 1)
    {
        if (e->parameters.vt != DLMS_DATA_TYPE_INT8 || e->parameters.cVal != 0)
        {
            ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
        else
        {
            ret = var_clear(&object->value);
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_REGISTER */

#ifndef DLMS_IGNORE_PROFILE_GENERIC
/*
* Copies the values of the objects to capture into the buffer by reading
* capture objects.
*/
#ifndef DLMS_IGNORE_MALLOC
/* Build a complete owned row before evicting any history. Failure keeps the
 * published row count and old rows unchanged. Physical persistence is supplied
 * by preGet or by an application-owned profile implementation. */
static int capture_profile_row(dlmsSettings *settings, gxProfileGeneric *object)
{
    variantArray *row, *removed;
    dlmsVARIANT *value, *selected;
    gxValueEventArg sample;
    gxByteBuffer encoded;
    gxDataInfo info;
    gxObject *target;
    gxTarget *descriptor;
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
    gxKey *key;
#endif
    uint16_t pos;
    int ret;
    if (object->profileEntries == 0 || object->captureObjects.size == 0 || object->buffer.size >= 0x7FFF)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    row = (variantArray *)gxmalloc(sizeof(*row));
    if (row == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    va_init(row);
    ret = va_capacity(row, object->captureObjects.size);
    BYTE_BUFFER_INIT(&encoded);
    for (pos = 0; ret == 0 && pos < object->captureObjects.size; ++pos)
    {
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
        ret = arr_getByIndex(&object->captureObjects, pos, (void **)&descriptor);
        if (ret != 0 || descriptor == NULL)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
        ret = oa_findByLN(&settings->objects, descriptor->objectType, descriptor->logicalName, &target);
        if (ret != 0)
        {
            break;
        }
#else
        target = descriptor->target;
#endif
#else
        ret = arr_getByIndex(&object->captureObjects, pos, (void **)&key);
        if (ret != 0 || key == NULL || key->value == NULL)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        descriptor = (gxTarget *)key->value;
        target = (gxObject *)key->key;
#endif
        value = (dlmsVARIANT *)gxmalloc(sizeof(*value));
        if (value == NULL)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        var_init(value);
        ve_init(&sample);
        encoded.size = encoded.position = 0;
        sample.target = target;
        sample.index = (unsigned char)descriptor->attributeIndex;
        sample.dataIndex = descriptor->dataIndex;
        sample.internal = 1;
        sample.value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
        sample.value.byteArr = &encoded;
        sample.byteArray = 1;
        ret = svr_read(settings, &sample);
        if (ret == 0)
        {
            if (sample.byteArray && (sample.value.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_OCTET_STRING)
            {
                di_init(&info);
                ret = dlms_getData(sample.value.byteArr, &info, value);
                if (ret == 0 && !info.complete)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
            }
            else
            {
                ret = var_copy(value, &sample.value);
            }
        }
        if (ret == 0 && descriptor->dataIndex != 0 && !sample.handled &&
            target->objectType != DLMS_OBJECT_TYPE_PROFILE_GENERIC)
        {
            if (value->vt != DLMS_DATA_TYPE_ARRAY && value->vt != DLMS_DATA_TYPE_STRUCTURE)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else
            {
                ret = va_getByIndex(value->Arr, descriptor->dataIndex - 1, &selected);
                if (ret == 0)
                {
                    var_clear(&sample.parameters);
                    ret = var_copy(&sample.parameters, selected);
                    if (ret == 0)
                    {
                        var_clear(value);
                        *value = sample.parameters;
                        var_init(&sample.parameters);
                    }
                }
            }
        }
        if ((sample.value.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_OCTET_STRING && sample.value.byteArr == &encoded)
        {
            var_init(&sample.value);
        }
        ve_clear(&sample);
        if (ret == 0)
        {
            ret = va_push(row, value);
        }
        if (ret != 0)
        {
            var_clear(value);
            gxfree(value);
        }
    }
    bb_clear(&encoded);
    if (ret == 0)
    {
        ret = arr_capacity(&object->buffer, object->buffer.size + 1);
    }
    if (ret == 0)
    {
        ret = arr_push(&object->buffer, row);
    }
    if (ret != 0)
    {
        va_clear(row);
        gxfree(row);
        return ret;
    }
    if (object->buffer.size > object->profileEntries)
    {
        ret = arr_removeByIndex(&object->buffer, 0, (void **)&removed);
        if (ret == 0)
        {
            va_clear(removed);
            gxfree(removed);
        }
    }
    object->entriesInUse = object->buffer.size;
    return ret;
}
#endif

int capture(dlmsSettings *settings, gxProfileGeneric *object)
{
    gxValueEventArg event;
    gxValueEventCollection args;
#ifndef DLMS_IGNORE_MALLOC
    gxValueEventArg *reference;
#endif
    int ret;
    if (settings == NULL || object == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_WELMEC
    if ((ret = svr_checkObjectScope(settings, &object->base)) != 0)
    {
        return ret;
    }
#endif
    ve_init(&event);
    event.action = 1;
    event.internal = 1;
    event.target = &object->base;
    event.index = 2;
    vec_init(&args);
#ifdef DLMS_IGNORE_MALLOC
    vec_attach(&args, &event, 1, 1);
#else
    reference = &event;
    args.data = &reference;
    args.capacity = 0x81;
    args.size = 1;
#endif
    svr_preGet(settings, &args);
    ret = event.error;
    if (ret == 0 && !event.handled)
    {
#ifdef DLMS_IGNORE_MALLOC
        /* Static profile history is application-owned. Do not report a stored
         * sample when no application capture handler accepted it. */
        ret = DLMS_ERROR_CODE_NOT_IMPLEMENTED;
#else
        ret = capture_profile_row(settings, object);
#endif
    }
    if (ret == 0)
    {
        svr_postGet(settings, &args);
        ret = event.error;
    }
    ve_clear(&event);
    return ret;
}

/**
 * @brief Executes the requested Profile Generic action.
 *
 * @see gxProfileGeneric for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ProfileGeneric(dlmsServerSettings *settings, gxProfileGeneric *object, unsigned char index)
{
    int ret = 0;
    /*Reset. */
    if (index == 1)
    {
#ifndef DLMS_IGNORE_MALLOC
        ret = obj_clearProfileGenericBuffer(&object->buffer);
        if (ret == 0)
        {
            /* Attribute 7 must reflect the rows released by Reset. */
            object->entriesInUse = 0;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    /*Capture. */
    else if (index == 2)
    {
        /* Capture. */
        ret = capture(&settings->base, object);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

#ifndef DLMS_IGNORE_COMPACT_DATA
int compactDataAppend(unsigned char byteArray, dlmsVARIANT *value3, gxByteBuffer *bb)
{
#ifdef DLMS_IGNORE_MALLOC
    int ret;
    if (byteArray && value3->vt == DLMS_DATA_TYPE_OCTET_STRING)
    {
        if (bb_size(value3->byteArr) == 1)
        {
            ret = bb_setUInt8(bb, 0);
        }
        else
        {
            ret = bb_set(bb, value3->byteArr->data + 1, value3->byteArr->size - 1);
        }
        return ret;
    }
#endif /*DLMS_IGNORE_MALLOC */
    (void)byteArray;
    /*Compact data adds count to array, bit-string. */
    return var_getBytes4(value3, value3->vt, bb, 0, 1, 0);
}

int compactDataAppendArray(dlmsVARIANT *value, gxByteBuffer *bb, uint16_t dataIndex)
{
    dlmsVARIANT *value2;

    int ret, pos;
    int cnt = value->Arr->size;
    if (dataIndex > 0xFFF)
    {
        /*0x1000 to 0xFFFF is the selective access to the array. */
        cnt = value->Arr->size;
    }
    for (pos = 0; pos != cnt; ++pos)
    {
        if ((ret = va_getByIndex(value->Arr, pos, &value2)) != 0)
        {
            return ret;
        }
        if (value2->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            dlmsVARIANT *value3;
            int pos1;
            for (pos1 = 0; pos1 != value2->Arr->size; ++pos1)
            {
                if ((ret = va_getByIndex(value2->Arr, pos1, &value3)) != 0 ||
                    (ret = compactDataAppend(0, value3, bb)) != 0)
                {
                    return ret;
                }
            }
        }
        else
        {
            if ((ret = compactDataAppend(0, value2, bb)) != 0)
            {
                return ret;
            }
        }
    }
    return 0;
}

/*
* Copies the values of the objects to capture into the buffer by reading
* capture objects.
*/
/**
 * @brief Captures the configured attributes into the compact-data buffer.
 *
 * @see gxCompactData for action indices and operation-specific parameters.
 *
 * @param settings DLMS context used to read the attributes selected by the capture-object list.
 * @param object Compact data instance whose capture objects, template and buffer are used.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
static int capture_compact_default(dlmsSettings *settings, gxCompactData *object)
{

#ifdef DLMS_IGNORE_MALLOC
    return compactData_update(settings, object, 0);
#else
    gxValueEventArg event;
    gxValueEventArg *e = &event;
    unsigned char tmp[MAX_CAPTURE_OBJECT_BUFFER_SIZE];
    gxByteBuffer bb;

    int ret = 0;
    uint16_t pos;
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
    gxTarget *kv;
#else
    gxKey *kv;
#endif
    bb_clear(&object->buffer);

    ve_init(e);
    e->action = 1;
    e->target = &object->base;
    e->index = 2;
    /*Allocate space where captured values are saved before they are added to the buffer. */
    /* We can't use server buffer because there might be transaction on progress when this is called. */

    bb_attach(&bb, tmp, 0, sizeof(tmp));
    if (!e->handled)
    {
        for (pos = 0; pos != object->captureObjects.size; ++pos)
        {
            ret = arr_getByIndex(&object->captureObjects, pos, (void **)&kv);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                bb_clear(&object->buffer);
                break;
            }
            if (kv == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
#ifdef DLMS_IGNORE_OBJECT_POINTERS
            ret = oa_findByLN(&settings->objects, kv->objectType, kv->logicalName, &e->target);
            if (ret != 0)
            {
                break;
            }
#else
            e->target = kv->target;
#endif
            e->index = (unsigned char)kv->attributeIndex;
            e->dataIndex = kv->dataIndex;
#else
            if (kv->value == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            e->target = (gxObject *)kv->key;
            e->index = (unsigned char)((gxTarget *)kv->value)->attributeIndex;
            e->dataIndex = ((gxTarget *)kv->value)->dataIndex;
#endif
            bb_clear(&bb);
            e->value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
            e->value.byteArr = &bb;
            e->byteArray = 1;
            e->action = 0;
            e->internal = 1;
            if ((ret = svr_read(settings, e)) != 0)
            {
                bb_clear(&object->buffer);
                break;
            }
            if (e->byteArray && (e->value.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_OCTET_STRING)
            {
                gxDataInfo info;
                dlmsVARIANT value;
                di_init(&info);
                var_init(&value);
                if ((ret = dlms_getData(e->value.byteArr, &info, &value)) != 0)
                {
                    var_clear(&value);
                    break;
                }
                if (info.type == DLMS_DATA_TYPE_STRUCTURE || info.type == DLMS_DATA_TYPE_ARRAY)
                {
#ifdef DLMS_ITALIAN_STANDARD
                    /*Italian standard requires that there is a array count in data. */
                    if (info.type == DLMS_DATA_TYPE_ARRAY)
                    {
                        if ((ret = hlp_setObjectCount(value.Arr->size, &object->buffer)) != 0)
                        {
                            var_clear(&value);
                            break;
                        }
                    }
#endif /*DLMS_ITALIAN_STANDARD */
                    if ((ret = compactDataAppendArray(&value, &object->buffer, e->dataIndex)) != 0)
                    {
                        var_clear(&value);
                        break;
                    }
                }
                else
                {
                    if ((ret = compactDataAppend(1, &value, &object->buffer)) != 0)
                    {
                        var_clear(&value);
                        break;
                    }
                }
                var_clear(&value);
            }
            else if ((ret = compactDataAppend(0, &e->value, &object->buffer)) != 0)
            {
                break;
            }
            if ((e->value.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_OCTET_STRING && e->value.byteArr == &bb)
            {
                var_init(&e->value);
            }
            ve_clear(e);
        }
    }
    if (ret != 0)
    {
        bb_clear(&object->buffer);
    }
    if ((e->value.vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_OCTET_STRING && e->value.byteArr == &bb)
    {
        var_init(&e->value);
    }
    ve_clear(e);
    return ret;
#endif /*DLMS_IGNORE_MALLOC */
}

/** See gxinvoke.h. Both allocation modes support application-owned capture. */
int cosem_captureCompactData(dlmsSettings *settings, gxCompactData *object)
{
    gxValueEventArg event;
    gxValueEventCollection args;
#ifndef DLMS_IGNORE_MALLOC
    gxValueEventArg *reference;
#endif
    int ret;
    if (settings == NULL || object == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifdef DLMS_WELMEC
    if ((ret = svr_checkObjectScope(settings, &object->base)) != 0)
    {
        return ret;
    }
#endif
    ve_init(&event);
    event.target = &object->base;
    event.index = 2;
    event.action = 1;
    event.internal = 1;
    vec_init(&args);
#ifdef DLMS_IGNORE_MALLOC
    vec_attach(&args, &event, 1, 1);
#else
    reference = &event;
    args.data = &reference;
    args.size = 1;
    args.capacity = 0x81;
#endif
    svr_preGet(settings, &args);
    ret = event.error;
    if (ret == 0 && !event.handled)
    {
        ret = capture_compact_default(settings, object);
    }
    if (ret == 0)
    {
        svr_postGet(settings, &args);
        ret = event.error;
    }
    ve_clear(&event);
    return ret;
}

/**
 * @brief Executes the requested Compact Data action.
 *
 * @see gxCompactData for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_CompactData(dlmsServerSettings *settings, gxCompactData *object, unsigned char index)
{
    int ret;
    /*Reset. */
    if (index == 1)
    {
        ret = bb_clear(&object->buffer);
    }
    /*Capture. */
    else if (index == 2)
    {
        /* Capture. */
        if (object->captureMethod == DLMS_CAPTURE_METHOD_INVOKE)
        {
            ret = cosem_captureCompactData(&settings->base, object);
        }
        else
        {
            ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
int cosem_getNextDisconnectControlState(const gxDisconnectControl *object, GX_DISCONNECT_CONTROL_TRIGGER trigger,
                                        DLMS_CONTROL_STATE *nextControlState, unsigned char *nextOutputState)
{
    DLMS_CONTROL_STATE state;
    DLMS_CONTROL_MODE mode;
    if (object == NULL || nextControlState == NULL || nextOutputState == NULL || object->base.version > 1 ||
        (unsigned int)object->controlMode >
            (unsigned int)(object->base.version == 0 ? DLMS_CONTROL_MODE_MODE_6 : DLMS_CONTROL_MODE_MODE_7) ||
        (unsigned int)object->controlState > (unsigned int)DLMS_CONTROL_STATE_READY_FOR_RECONNECTION ||
        (unsigned int)trigger > (unsigned int)GX_DISCONNECT_CONTROL_LOCAL_RECONNECT)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    state = object->controlState;
    mode = object->controlMode;
    if (mode == DLMS_CONTROL_MODE_NONE)
    {
        state = DLMS_CONTROL_STATE_CONNECTED;
    }
    else if (trigger == GX_DISCONNECT_CONTROL_REMOTE_DISCONNECT)
    {
        state = DLMS_CONTROL_STATE_DISCONNECTED;
    }
    else if (trigger == GX_DISCONNECT_CONTROL_REMOTE_RECONNECT)
    {
        if (state == DLMS_CONTROL_STATE_DISCONNECTED)
        {
            if (mode == DLMS_CONTROL_MODE_MODE_2 || mode == DLMS_CONTROL_MODE_MODE_4 ||
                mode == DLMS_CONTROL_MODE_MODE_7)
            {
                state = DLMS_CONTROL_STATE_CONNECTED;
            }
            else
            {
                state = DLMS_CONTROL_STATE_READY_FOR_RECONNECTION;
            }
        }
        else if (state == DLMS_CONTROL_STATE_READY_FOR_RECONNECTION && mode == DLMS_CONTROL_MODE_MODE_7)
        {
            state = DLMS_CONTROL_STATE_CONNECTED;
        }
    }
    else if (trigger == GX_DISCONNECT_CONTROL_MANUAL_DISCONNECT)
    {
        if (state == DLMS_CONTROL_STATE_CONNECTED &&
            (mode == DLMS_CONTROL_MODE_MODE_1 || mode == DLMS_CONTROL_MODE_MODE_2 || mode == DLMS_CONTROL_MODE_MODE_5))
        {
            state = DLMS_CONTROL_STATE_READY_FOR_RECONNECTION;
        }
    }
    else if (trigger == GX_DISCONNECT_CONTROL_LOCAL_DISCONNECT)
    {
        if (state == DLMS_CONTROL_STATE_CONNECTED)
        {
            state = DLMS_CONTROL_STATE_READY_FOR_RECONNECTION;
        }
    }
    else if (state == DLMS_CONTROL_STATE_READY_FOR_RECONNECTION &&
             (trigger == GX_DISCONNECT_CONTROL_MANUAL_RECONNECT || mode == DLMS_CONTROL_MODE_MODE_5 ||
              mode == DLMS_CONTROL_MODE_MODE_6 || mode == DLMS_CONTROL_MODE_MODE_7))
    {
        state = DLMS_CONTROL_STATE_CONNECTED;
    }
    *nextControlState = state;
    *nextOutputState = (unsigned char)(state == DLMS_CONTROL_STATE_CONNECTED);
    return 0;
}

/** @deprecated Use cosem_getNextDisconnectControlState. */
int cosem_getDisconnectControlState(const gxDisconnectControl *object, GX_DISCONNECT_CONTROL_TRIGGER trigger,
                                    DLMS_CONTROL_STATE *controlState, unsigned char *outputState)
{
    return cosem_getNextDisconnectControlState(object, trigger, controlState, outputState);
}

/**
 * @brief Applies the requested remote operation to the logical controller model.
 *
 * @see gxDisconnectControl for action indices and operation-specific parameters.
 *
 * @param settings Server context; unused by this state-only handler.
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success (including a disabled transition), or INVALID_PARAMETER.
 * @note This reference handler performs no hardware I/O or persistence. Applications
 * must handle physical operations through svr_preAction before native dispatch.
 * @see cosem_getNextDisconnectControlState
 */
int invoke_DisconnectControl(dlmsServerSettings *settings, gxDisconnectControl *object, unsigned char index)
{
    int ret;
    DLMS_CONTROL_STATE state;
    unsigned char output;
    GX_DISCONNECT_CONTROL_TRIGGER trigger;
    (void)settings;
    if (object == NULL || index < 1 || index > (object->base.version >= 2 ? 4 : 2))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (index)
    {
    case 1:
        trigger = GX_DISCONNECT_CONTROL_REMOTE_DISCONNECT;
        break;
    case 2:
        trigger = GX_DISCONNECT_CONTROL_REMOTE_RECONNECT;
        break;
    case 3:
        trigger = GX_DISCONNECT_CONTROL_MANUAL_DISCONNECT;
        break;
    default:
        trigger = GX_DISCONNECT_CONTROL_MANUAL_RECONNECT;
        break;
    }
    ret = cosem_getNextDisconnectControlState(object, trigger, &state, &output);
    if (ret == 0)
    {
        object->controlState = state;
        object->outputState = output;
    }
    return ret;
}
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */

#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
/**
 * @brief Executes the requested Llc Sscs Setup action.
 *
 * @see gxLlcSscsSetup for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_LlcSscsSetup(gxLlcSscsSetup *object, unsigned char index)
{
    int ret = 0;
    /*Reset. */
    if (index == 1)
    {
        object->serviceNodeAddress = 0xFFE;
        object->baseNodeAddress = 0;
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
/**
 * @brief Executes the requested Prime Nb Ofdm Plc Physical Layer Counters action.
 *
 * @see gxPrimeNbOfdmPlcPhysicalLayerCounters for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_PrimeNbOfdmPlcPhysicalLayerCounters(gxPrimeNbOfdmPlcPhysicalLayerCounters *object, unsigned char index)
{
    int ret = 0;
    /*Reset. */
    if (index == 1)
    {
        object->crcIncorrectCount = object->crcFailedCount = object->txDropCount = object->rxDropCount = 0;
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
/**
 * @brief Executes the requested Prime Nb Ofdm Plc Mac Counters action.
 *
 * @see gxPrimeNbOfdmPlcMacCounters for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_PrimeNbOfdmPlcMacCounters(gxPrimeNbOfdmPlcMacCounters *object, unsigned char index)
{
    int ret = 0;
    /*Reset. */
    if (index == 1)
    {
        object->txDataPktCount = object->rxDataPktCount = object->txCtrlPktCount = object->rxCtrlPktCount =
            object->csmaFailCount = object->csmaChBusyCount = 0;
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
/**
 * @brief Executes the requested Prime Nb Ofdm Plc Mac Network Administration Data action.
 *
 * @see gxPrimeNbOfdmPlcMacNetworkAdministrationData for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param index One-based COSEM method index selecting the action documented for this object class.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_PrimeNbOfdmPlcMacNetworkAdministrationData(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object,
                                                      unsigned char index)
{
    int ret = 0;
    /*Reset. */
    if (index == 1)
    {
        arr_clear(&object->multicastEntries);
        arr_empty(&object->switchTable);
        arr_clear(&object->directTable);
        obj_clearAvailableSwitches(&object->availableSwitches);
        arr_clear(&object->communications);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */

#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
/**
 * @brief Executes the requested Special Days Table action.
 *
 * @see gxSpecialDaysTable for action indices and operation-specific parameters.
 *
 * @param object COSEM object instance on which the operation is performed.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_SpecialDaysTable(gxSpecialDaysTable *object, gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos, index;
    gxSpecialDay *specialDay;
    /*Insert. */
    if (e->index == 1)
    {
        unsigned char append = 1;
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = cosem_checkStructure(e->parameters.byteArr, 3)) == 0 &&
            (ret = cosem_getUInt16(e->parameters.byteArr, &index)) == 0)
        {
            for (pos = 0; pos != object->entries.size; ++pos)
            {
                if ((ret = arr_getByIndex(&object->entries, object->entries.size - 1, (void **)&specialDay,
                                          sizeof(gxSpecialDay))) != 0)
                {
                    break;
                }
                /*Overwrite existing item. */
                if (specialDay->index == index)
                {
                    if ((ret = cosem_getDateFromOctetString(e->parameters.byteArr, &specialDay->date)) != 0 ||
                        (ret = cosem_getUInt8(e->parameters.byteArr, &specialDay->dayId)) != 0)
                    {
                    }
                    append = 0;
                    break;
                }
            }
            if (ret == 0 && append)
            {
                ++object->entries.size;
                if ((ret = arr_getByIndex(&object->entries, object->entries.size - 1, (void **)&specialDay,
                                          sizeof(gxSpecialDay))) != 0)
                {
                    --object->entries.size;
                }
                else
                {
                    specialDay->index = index;
                    if ((ret = cosem_getDateFromOctetString(e->parameters.byteArr, &specialDay->date)) != 0 ||
                        (ret = cosem_getUInt8(e->parameters.byteArr, &specialDay->dayId)) != 0)
                    {
                    }
                }
            }
        }
#else
        dlmsVARIANT *tmp3;
        dlmsVARIANT tmp2;
        if (e->parameters.Arr != NULL)
        {
            ret = va_getByIndex(e->parameters.Arr, 0, &tmp3);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            index = (uint16_t)var_toInteger(tmp3);
            for (pos = 0; pos != object->entries.size; ++pos)
            {
                if ((ret = arr_getByIndex(&object->entries, object->entries.size - 1, (void **)&specialDay)) != 0)
                {
                    break;
                }
                /*Overwrite existing item. */
                if (specialDay->index == index)
                {
                    append = 0;
                    break;
                }
            }
            if (append)
            {
                specialDay = (gxSpecialDay *)gxmalloc(sizeof(gxSpecialDay));
                if (specialDay == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                arr_push(&object->entries, specialDay);
            }
            specialDay->index = index;
            ret = va_getByIndex(e->parameters.Arr, 1, &tmp3);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            var_init(&tmp2);
            ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATE, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            time_copy(&specialDay->date, tmp2.dateTime);
            var_clear(&tmp2);
            ret = va_getByIndex(e->parameters.Arr, 2, &tmp3);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            specialDay->dayId = (unsigned char)var_toInteger(tmp3);
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    /*Remove. */
    else if (e->index == 2)
    {
        uint16_t pos, index = e->parameters.uiVal;
        for (pos = 0; pos != object->entries.size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->entries, pos, (void **)&specialDay, sizeof(gxSpecialDay))) != 0)
#else
            if ((ret = arr_getByIndex(&object->entries, pos, (void **)&specialDay)) != 0)
#endif /*DLMS_IGNORE_MALLOC */
            {
                break;
            }
            if (specialDay->index == index)
            {
                /*Remove item. */
#ifdef DLMS_IGNORE_MALLOC
                ret = arr_removeByIndex(&object->entries, pos, sizeof(gxSpecialDay));
#else
                ret = arr_removeByIndex(&object->entries, pos, (void **)&specialDay);
                if (ret == 0)
                {
                    gxfree(specialDay);
                }
#endif /*DLMS_IGNORE_MALLOC */
                break;
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */

#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
/**
 * @brief Executes the requested Register Activation action.
 *
 * @see gxRegisterActivation for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_RegisterActivation(dlmsServerSettings *settings, gxRegisterActivation *object, gxValueEventArg *e)
{
    int ret = 0;
    gxRegisterActivationMask *k;
    uint16_t pos;

#ifdef DLMS_IGNORE_MALLOC
    uint16_t count;
#else
    gxKey *mask;
#endif /*DLMS_IGNORE_MALLOC */
#ifdef DLMS_IGNORE_OBJECT_POINTERS
    gxObjectDefinition *it;
#else
    gxObject *it;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    /*Add Register. */
    (void)settings;
    if (e->index == 1)
    {
#if !defined(DLMS_IGNORE_MALLOC)
        dlmsVARIANT *tmp;
        short type;
#endif
#ifndef DLMS_IGNORE_MALLOC
        const unsigned char *ln;
#endif

#ifdef DLMS_IGNORE_MALLOC
        uint16_t ot;
        unsigned char ln[6];
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC))
        uint16_t count = oa_getCapacity(&object->registerAssignment);
#else
        count = arr_getCapacity(&object->registerAssignment);
        if (!(object->registerAssignment.size < count))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC)) */
        if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) != 0 ||
            (ret = cosem_getUInt16(e->parameters.byteArr, &ot)) != 0 ||
            (ret = cosem_getOctetString2(e->parameters.byteArr, ln, 6, &count)) != 0)
        {
            return ret;
        }
        if (count != 6)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
        if ((ret = arr_getByIndex4(&object->registerAssignment, object->registerAssignment.size, (void **)&it,
                                   sizeof(gxObjectDefinition), 0)) != 0)
        {
            return ret;
        }
        it->objectType = (DLMS_OBJECT_TYPE)ot;
        memcpy(it->logicalName, ln, 6);
        ++object->registerAssignment.size;
#else
        if ((ret = oa_findByLN(&settings->base.objects, (DLMS_OBJECT_TYPE)ot, ln, &it)) != 0)
        {
            return ret;
        }
        if (it == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        if ((ret = arr_setByIndexRef(&object->registerAssignment, it)) != 0)
        {
            return ret;
        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#else
        if (e->parameters.vt != DLMS_DATA_TYPE_STRUCTURE || e->parameters.Arr == NULL || e->parameters.Arr->size != 2)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }

        ret = va_getByIndex(e->parameters.Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        type = var_toInteger(tmp);
        ret = va_getByIndex(e->parameters.Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (!validateLogicalName(tmp))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ln = tmp->byteArr->data;
#ifdef DLMS_IGNORE_OBJECT_POINTERS
        it = (gxObjectDefinition *)gxmalloc(sizeof(gxObjectDefinition));
        if (it == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        it->objectType = (DLMS_OBJECT_TYPE)type;
        memcpy(it->logicalName, ln, 6);
#else
        if ((ret = oa_findByLN(&settings->base.objects, type, ln, &it)) != 0)
        {
            return ret;
        }
        if (it == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#if !defined(DLMS_IGNORE_OBJECT_POINTERS) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        ret = oa_push(&object->registerAssignment, it);
#else
        ret = arr_push(&object->registerAssignment, it);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#ifdef DLMS_IGNORE_OBJECT_POINTERS
        if (ret != 0 && it != NULL)
        {
            gxfree(it);
        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#endif /*DLMS_IGNORE_MALLOC */
    }
    else if (e->index == 2)
    {
#ifdef DLMS_IGNORE_MALLOC
        uint16_t size;
        count = arr_getCapacity(&object->maskList);
        if (!(object->maskList.size < count))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        ++object->maskList.size;
        if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
            (ret = arr_getByIndex(&object->maskList, object->maskList.size - 1, (void **)&k,
                                  sizeof(gxRegisterActivationMask))) == 0 &&
            (ret = cosem_getOctetString2(e->parameters.byteArr, k->name, sizeof(k->name), &size)) == 0)
        {
            k->length = (unsigned char)size;
            size = sizeof(k->indexes);
            if ((ret = cosem_checkArray(e->parameters.byteArr, &size)) == 0)
            {
                k->count = (unsigned char)size;
                for (pos = 0; pos != k->count; ++pos)
                {
                    if ((ret = cosem_getUInt8(e->parameters.byteArr, &k->indexes[pos])) != 0)
                    {
                        break;
                    }
                }
            }
        }
#else
        dlmsVARIANT *name;
        dlmsVARIANT *indexes;
        dlmsVARIANT *index;
        gxByteBuffer *maskName;
        gxByteBuffer *maskIndexes;
        if (e->parameters.vt != DLMS_DATA_TYPE_STRUCTURE || e->parameters.Arr == NULL || e->parameters.Arr->size != 2)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &name)) != 0 ||
            (ret = va_getByIndex(e->parameters.Arr, 1, &indexes)) != 0)
        {
            return ret;
        }
        if (name->vt != DLMS_DATA_TYPE_OCTET_STRING || name->byteArr == NULL || indexes->vt != DLMS_DATA_TYPE_ARRAY ||
            indexes->Arr == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
        k = (gxRegisterActivationMask *)gxmalloc(sizeof(gxRegisterActivationMask));
        if (k == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        maskName = &k->name;
        maskIndexes = &k->indexes;
#else
        mask = (gxKey *)gxmalloc(sizeof(gxKey));
        maskName = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
        maskIndexes = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
        if (mask == NULL || maskName == NULL || maskIndexes == NULL)
        {
            gxfree(mask);
            gxfree(maskName);
            gxfree(maskIndexes);
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        mask->key = maskName;
        mask->value = maskIndexes;
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
        BYTE_BUFFER_INIT(maskName);
        BYTE_BUFFER_INIT(maskIndexes);
        if ((ret = bb_set(maskName, name->byteArr->data, name->byteArr->size)) == 0)
        {
            for (pos = 0; pos != indexes->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(indexes->Arr, pos, &index)) != 0 ||
                    (ret = bb_setUInt8(maskIndexes, (unsigned char)var_toInteger(index))) != 0)
                {
                    break;
                }
            }
        }
        if (ret == 0)
        {
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
            ret = arr_push(&object->maskList, k);
#else
            ret = arr_push(&object->maskList, mask);
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
        }
        if (ret != 0)
        {
            bb_clear(maskName);
            bb_clear(maskIndexes);
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
            gxfree(k);
#else
            gxfree(maskName);
            gxfree(maskIndexes);
            gxfree(mask);
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    /*Remove mask. */
    else if (e->index == 3)
    {
#if defined(DLMS_IGNORE_MALLOC)
        unsigned char ch;
        if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) == 0)
        {
            if (ch != DLMS_DATA_TYPE_OCTET_STRING)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else
            {
                uint16_t count;
                if ((ret = hlp_getObjectCount2(e->parameters.byteArr, &count)) == 0)
                {
                    for (pos = 0; pos != object->maskList.size; ++pos)
                    {
                        if ((ret = arr_getByIndex2(&object->maskList, pos, (void **)&k,
                                                   sizeof(gxRegisterActivationMask))) != 0)
                        {
                            break;
                        }
                        if (count == k->length &&
                            memcmp(k->name, e->parameters.byteArr->data + e->parameters.byteArr->position, count) == 0)
                        {
                            /*arr_removeByIndex is decreasing amount already. */
                            ret = arr_removeByIndex(&object->maskList, pos, sizeof(gxRegisterActivationMask));
                            break;
                        }
                    }
                }
            }
        }
        bb_clear(e->parameters.byteArr);
#else
        if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        else
        {
            for (pos = 0; pos != object->maskList.size; ++pos)
            {
                gxByteBuffer *maskName;
                gxByteBuffer *maskIndexes;

                if ((ret = arr_getByIndex2(&object->maskList, pos, (void **)&mask, sizeof(gxKey))) != 0)
                {
                    break;
                }
                maskName = (gxByteBuffer *)mask->key;
                maskIndexes = (gxByteBuffer *)mask->value;
                if (bb_size(e->parameters.byteArr) == maskName->size &&
                    memcmp(maskName->data, e->parameters.byteArr->data, maskName->size) == 0)
                {
                    /*arr_removeByIndex is decreasing amount already. */
                    if ((ret = arr_removeByIndex(&object->maskList, pos, (void **)&k)) == 0)
                    {
                        bb_clear(maskName);
                        bb_clear(maskIndexes);
                        gxfree(k);
                    }
                    break;
                }
            }
        }
#endif /*defined(DLMS_IGNORE_MALLOC) */
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */

#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR

/* GX_INDIA_CALENDAR_OWNED_COPIES */
/**
 * @brief Copies the season profile entries.
 *
 * @see gxArray for action indices and operation-specific parameters.
 *
 * @param target Destination object or collection updated by the operation.
 * @param source Source collection whose entries are copied; ownership remains with the caller.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_copySeasonProfile(gxArray *target, gxArray *source)
{
    int ret = obj_clearSeasonProfile(target);
    if (ret == 0)
    {
        int pos;
        gxSeasonProfile *sp, *it;
#if defined(DLMS_IGNORE_MALLOC)
        target->size = source->size;
#endif /* */
        for (pos = 0; pos != source->size; ++pos)
        {
            if (ret == 0)
            {
                if ((ret = arr_getByIndex2(source, pos, (void **)&sp, sizeof(gxSeasonProfile))) != 0)
                {
                    break;
                }
#if defined(DLMS_IGNORE_MALLOC)
                if ((ret = arr_getByIndex2(target, pos, (void **)&it, sizeof(gxSeasonProfile))) != 0)
                {
                    break;
                }
                memcpy(&it->name, &sp->name, sizeof(gxSeasonProfileName));
                it->start = sp->start;
                memcpy(&it->weekName, &sp->weekName, sizeof(gxSeasonProfileWeekName));
#else
                it = gxcalloc(1, sizeof(gxSeasonProfile));
                if (!it)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = arr_push(target, it)) != 0)
                {
                    gxfree(it);
                    break;
                }
                BYTE_BUFFER_INIT(&it->name);
                BYTE_BUFFER_INIT(&it->weekName);
                if ((ret = bb_set(&it->name, sp->name.data, sp->name.size)) != 0)
                {
                    break;
                }
                it->start = sp->start;
                if ((ret = bb_set(&it->weekName, sp->weekName.data, sp->weekName.size)) != 0)
                {
                    break;
                }
#endif /*#if defined(DLMS_IGNORE_MALLOC) */
            }
        }
    }
    return ret;
}

/**
 * @brief Copies the week profile table entries.
 *
 * @see gxArray for action indices and operation-specific parameters.
 *
 * @param target Destination object or collection updated by the operation.
 * @param source Source collection whose entries are copied; ownership remains with the caller.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_copyWeekProfileTable(gxArray *target, gxArray *source)
{
    int ret = obj_clearWeekProfileTable(target);
    if (ret == 0)
    {
        int pos;
        gxWeekProfile *wp, *it;
#if defined(DLMS_IGNORE_MALLOC)
        target->size = source->size;
#endif /* */
        for (pos = 0; pos != source->size; ++pos)
        {
            if (ret == 0)
            {
                if ((ret = arr_getByIndex2(source, pos, (void **)&wp, sizeof(gxWeekProfile))) != 0)
                {
                    break;
                }
#if defined(DLMS_IGNORE_MALLOC)
                if ((ret = arr_getByIndex2(target, pos, (void **)&it, sizeof(gxWeekProfile))) != 0)
                {
                    break;
                }
                memcpy(&it->name, &wp->name, sizeof(gxWeekProfileName));
#else
                it = gxcalloc(1, sizeof(gxWeekProfile));
                if (!it)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = arr_push(target, it)) != 0)
                {
                    gxfree(it);
                    break;
                }
                BYTE_BUFFER_INIT(&it->name);
                if ((ret = bb_set(&it->name, wp->name.data, wp->name.size)) != 0)
                {
                    break;
                }
#endif /*#if defined(DLMS_IGNORE_MALLOC) */
                it->monday = wp->monday;
                it->tuesday = wp->tuesday;
                it->wednesday = wp->wednesday;
                it->thursday = wp->thursday;
                it->friday = wp->friday;
                it->saturday = wp->saturday;
                it->sunday = wp->sunday;
            }
        }
    }
    return ret;
}

/**
 * @brief Copies the day profile table entries.
 *
 * @see gxArray for action indices and operation-specific parameters.
 *
 * @param target Destination object or collection updated by the operation.
 * @param source Source collection whose entries are copied; ownership remains with the caller.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_copyDayProfileTable(gxArray *target, gxArray *source)
{
    int ret = obj_clearDayProfileTable(target);
    if (ret == 0)
    {
        int pos, pos2;
        gxDayProfile *it, *it2;
        gxDayProfileAction *dp, *dp2;
#if defined(DLMS_IGNORE_MALLOC)
        target->size = source->size;
#endif /* */
        for (pos = 0; pos != source->size; ++pos)
        {
            if (ret == 0)
            {
                if ((ret = arr_getByIndex2(source, pos, (void **)&it, sizeof(gxDayProfile))) != 0)
                {
                    break;
                }
#if defined(DLMS_IGNORE_MALLOC)
                if ((ret = arr_getByIndex2(target, pos, (void **)&it2, sizeof(gxDayProfile))) != 0)
                {
                    break;
                }
                it2->daySchedules.size = it->daySchedules.size;
#else
                it2 = gxcalloc(1, sizeof(gxDayProfile));
                if (!it2)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                arr_init(&it2->daySchedules);
                if ((ret = arr_push(target, it2)) != 0)
                {
                    gxfree(it2);
                    break;
                }
#endif /*#if defined(DLMS_IGNORE_MALLOC) */
                it2->dayId = it->dayId;
                for (pos2 = 0; pos2 != it->daySchedules.size; ++pos2)
                {
                    if ((ret = arr_getByIndex2(&it->daySchedules, pos2, (void **)&dp, sizeof(gxDayProfileAction))) !=
                        DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
#if defined(DLMS_IGNORE_MALLOC)
                    if ((ret = arr_getByIndex2(&it2->daySchedules, pos2, (void **)&dp2, sizeof(gxDayProfileAction))) !=
                        DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
#else
                    dp2 = gxcalloc(1, sizeof(gxDayProfileAction));
                    if (!dp2)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                    if ((ret = arr_push(&it2->daySchedules, dp2)) != 0)
                    {
                        gxfree(dp2);
                        break;
                    }
#endif /*#if defined(DLMS_IGNORE_MALLOC) */
                    dp2->startTime = dp->startTime;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    dp2->script = dp->script;
#else
                    memcpy(dp2->scriptLogicalName, dp->scriptLogicalName, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    dp2->scriptSelector = dp->scriptSelector;
                }
            }
        }
    }
    return ret;
}

/**
 * @brief Executes the requested Activity Calendar action.
 *
 * @see gxActivityCalendar for action indices and operation-specific parameters.
 *
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ActivityCalendar(gxValueEventArg *e)
{
    int ret;
    if (e->index == 1)
    {
        /*Copy all passive items to active. */
        gxActivityCalendar *object = (gxActivityCalendar *)e->target;
        bb_clear(&object->calendarNameActive);
        if ((ret = bb_set(&object->calendarNameActive, object->calendarNamePassive.data,
                          object->calendarNamePassive.size)) != 0 ||
            (ret = invoke_copyDayProfileTable(&object->dayProfileTableActive, &object->dayProfileTablePassive)) != 0 ||
            (ret = invoke_copyWeekProfileTable(&object->weekProfileTableActive, &object->weekProfileTablePassive)) !=
                0 ||
            (ret = invoke_copySeasonProfile(&object->seasonProfileActive, &object->seasonProfilePassive)) != 0)
        {
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */

#ifndef DLMS_IGNORE_ARRAY_MANAGER

/**
 * @brief Inserts an encoded entry into a managed array.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @param index One-based position at which the entry encoded in e->parameters is inserted.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ArrayManagerInsertEntry(dlmsServerSettings *settings, gxValueEventArg *e, uint16_t index)
{
    uint16_t newDataSize;

    int ret;
    uint16_t count, pos, totalCount;
    uint16_t origPos = 0;
    unsigned char ch;
    dlmsVARIANT value;
    gxDataInfo info;
    di_init(&info);
    var_init(&value);
    /*Move new data to the begin of the buffer. */
    ret = bb_move(e->value.byteArr, e->value.byteArr->position, 0, bb_available(e->value.byteArr));
    newDataSize = (uint16_t)e->value.byteArr->size;
    if ((ret = cosem_getValue(&settings->base, e)) == 0 && bb_size(e->value.byteArr) != 0)
    {
        if ((ret = bb_getUInt8(e->value.byteArr, &ch)) != 0 || ch != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = hlp_getObjectCount2(e->value.byteArr, &totalCount)) != 0)
        {
            return ret;
        }
        /*Change index to zero-based. */
        count = (uint16_t)e->value.byteArr->size;
        e->value.byteArr->size = newDataSize + 1;
        if ((ret = hlp_setObjectCount(1 + totalCount, e->value.byteArr)) != 0)
        {
            return ret;
        }
        totalCount = 0;
        /*Return original size. */
        e->value.byteArr->size = count;
        for (pos = (uint16_t)e->value.byteArr->position; pos != bb_size(e->value.byteArr); ++pos)
        {
            /*Get data type. */
            if ((ret = bb_getUInt8ByIndex(e->value.byteArr, e->value.byteArr->position, &ch)) != 0)
            {
                break;
            }
            if (ch == DLMS_DATA_TYPE_ARRAY || ch == DLMS_DATA_TYPE_STRUCTURE)
            {
                if (index == 0)
                {
                    /*Save start position. */
                    origPos = (uint16_t)e->value.byteArr->position;
                }
                ++e->value.byteArr->position;
                if ((ret = hlp_getObjectCount2(e->value.byteArr, &count)) != 0)
                {
                    break;
                }
                totalCount += 1 + count;
            }
            else
            {
                if ((ret = dlms_getData(e->value.byteArr, &info, &value)) != 0)
                {
                    var_clear(&value);
                    break;
                }
#ifdef DLMS_IGNORE_MALLOC
                if (value.vt == DLMS_DATA_TYPE_OCTET_STRING)
                {
                    ++e->value.byteArr->position;
                    if ((ret = hlp_getObjectCount2(e->value.byteArr, &count)) != 0)
                    {
                        var_clear(&value);
                        break;
                    }
                    if (e->value.byteArr->size < e->value.byteArr->position + count)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        var_clear(&value);
                        break;
                    }
                    e->value.byteArr->position += count;
                }
#endif /*DLMS_IGNORE_MALLOC */
                di_init(&info);
                var_clear(&value);
            }
            --totalCount;
            if (index == 0 && totalCount == 0)
            {
                if (bb_available(e->value.byteArr) == 0)
                {
                    /*Move first item to last. */
                    ret = bb_move(e->value.byteArr, 0, e->value.byteArr->size, newDataSize);
                    /*Move all items to begin. */
                    ret = bb_move(e->value.byteArr, newDataSize, 0, e->value.byteArr->size - newDataSize);
                    e->value.byteArr->position = 0;
                    ret = cosem_setValue(&settings->base, e);
                    bb_clear(e->value.byteArr);
                    break;
                }
                else if (index == 0)
                {
#if !defined(DLMS_IGNORE_MALLOC)
                    gxByteBuffer *bb;
#endif

                    /*Make space for the new item.                    */
                    ret =
                        bb_move(e->value.byteArr, origPos, origPos + newDataSize, e->value.byteArr->size - newDataSize);
                    /*Move new item to new location. */
                    totalCount = (uint16_t)e->value.byteArr->size;
                    ret = bb_move(e->value.byteArr, 0, origPos, newDataSize);
                    e->value.byteArr->size = totalCount;
                    /*Move all items to first. */
                    ret = bb_move(e->value.byteArr, newDataSize, 0, e->value.byteArr->size - newDataSize);
                    e->value.byteArr->position = 0;
#ifdef DLMS_IGNORE_MALLOC
                    ret = cosem_setValue(&settings->base, e);
                    bb_clear(e->value.byteArr);
#else
                    bb = e->value.byteArr;
                    e->value.vt = DLMS_DATA_TYPE_NONE;
                    if ((ret = dlms_getData(e->value.byteArr, &info, &e->value)))
                    {
                        bb_clear(bb);
                        var_clear(&value);
                        break;
                    }
                    bb_clear(bb);
                    if ((ret = cosem_setValue(&settings->base, e)) != 0)
                    {
                        var_clear(&value);
                        break;
                    }
#endif /*DLMS_IGNORE_MALLOC */
                    break;
                }
                --index;
            }
        }
    }
    return ret;
}

/**
 * @brief Removes an inclusive range of entries from a managed array.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @param from First one-based array entry to remove, inclusive.
 * @param to Last one-based array entry to remove, inclusive.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ArrayManagerDeleteEntry(dlmsServerSettings *settings, gxValueEventArg *e, uint16_t from, uint16_t to)
{
    int ret;
    uint16_t count, pos, totalCount;
    uint16_t origPos = 0;
    unsigned char ch;
    dlmsVARIANT value;
    gxDataInfo info;
    di_init(&info);
    var_init(&value);
    if ((ret = cosem_getValue(&settings->base, e)) == 0 && bb_size(e->value.byteArr) != 0)
    {
        if ((ret = bb_getUInt8(e->value.byteArr, &ch)) != 0 || ch != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = hlp_getObjectCount2(e->value.byteArr, &totalCount)) != 0)
        {
            return ret;
        }
        /*Change from to zero-based. */
        --from;
        if (to - from < totalCount)
        {
            totalCount -= to - from;
        }
        else
        {
            totalCount = from;
            to = from + 1;
        }
        count = (uint16_t)e->value.byteArr->size;
        e->value.byteArr->size = 1;
        if ((ret = hlp_setObjectCount(totalCount, e->value.byteArr)) != 0)
        {
            return ret;
        }
        totalCount = 0;
        /*Return original size. */
        e->value.byteArr->size = count;
        for (pos = (uint16_t)e->value.byteArr->position; pos != bb_size(e->value.byteArr); ++pos)
        {
            /*Get data type. */
            if ((ret = bb_getUInt8ByIndex(e->value.byteArr, e->value.byteArr->position, &ch)) != 0)
            {
                break;
            }
            if (ch == DLMS_DATA_TYPE_ARRAY || ch == DLMS_DATA_TYPE_STRUCTURE)
            {
                if (from == 0)
                {
                    /*Save start position. */
                    origPos = (uint16_t)e->value.byteArr->position;
                }
                ++e->value.byteArr->position;
                if ((ret = hlp_getObjectCount2(e->value.byteArr, &count)) != 0)
                {
                    break;
                }
                totalCount += 1 + count;
            }
            else
            {
                if ((ret = dlms_getData(e->value.byteArr, &info, &value)) != 0)
                {
                    var_clear(&value);
                    break;
                }
#ifdef DLMS_IGNORE_MALLOC
                if (value.vt == DLMS_DATA_TYPE_OCTET_STRING)
                {
                    ++e->value.byteArr->position;
                    if ((ret = hlp_getObjectCount2(e->value.byteArr, &count)) != 0)
                    {
                        break;
                    }
                    if (e->value.byteArr->size < e->value.byteArr->position + count)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                    e->value.byteArr->position += count;
                }
#endif /*DLMS_IGNORE_MALLOC */
                di_init(&info);
                var_clear(&value);
            }
            --totalCount;
            if (totalCount == 0)
            {
                --to;
                if (to == 0)
                {
                    ret =
                        bb_move(e->value.byteArr, e->value.byteArr->position, origPos, bb_available(e->value.byteArr));
                    e->value.byteArr->position = 0;
                    ret = cosem_setValue(&settings->base, e);
                    bb_clear(e->value.byteArr);
                    break;
                }
                --from;
            }
        }
    }
    return ret;
}

/**
 * @brief Executes the requested Array Manager action.
 *
 * @see gxArrayManager for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_ArrayManager(dlmsServerSettings *settings, gxValueEventArg *e)
{
    unsigned char id;
    uint16_t index, from, to, origSize, origPos;

    uint32_t pos;
    int ret = 0;
    gxArrayManagerItem *it;
    gxArrayManager *object = (gxArrayManager *)e->target;
    unsigned char ch, found = 0;
    uint16_t count, totalCount;
    dlmsVARIANT tmp;
    dlmsVARIANT value;
    gxDataInfo info;
#ifndef DLMS_IGNORE_MALLOC
    dlmsVARIANT *tmp2, *tmp3;
    e->value.byteArr = &settings->info.data;
#endif /*DLMS_IGNORE_MALLOC */
    e->byteArray = 1;
    index = 0;
    from = 0;
    to = 0;
    origPos = 0;
    if (e->index == 1)
    {
        id = e->parameters.bVal;
        bb_clear(e->value.byteArr);
    }
    else if (e->index == 3 || e->index == 4)
    {
        /*Insert or update entry. */
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = cosem_getStructure(e->parameters.byteArr, &count)) != 0 ||
            (ret = cosem_getUInt8(e->parameters.byteArr, &id)) != 0 ||
            (ret = cosem_getStructure(e->parameters.byteArr, &count)) != 0 ||
            (ret = cosem_getUInt16(e->parameters.byteArr, &index)) != 0)
        {
            return ret;
        }
#else
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &tmp2)) != 0)
        {
            return ret;
        }
        id = tmp2->bVal;
        if ((ret = va_getByIndex(e->parameters.Arr, 1, &tmp3)) != 0)
        {
            return ret;
        }
        if ((ret = va_getByIndex(tmp3->Arr, 0, &tmp2)) != 0)
        {
            return ret;
        }
        from = tmp2->uiVal;
        if ((ret = va_getByIndex(tmp3->Arr, 1, &tmp2)) != 0)
        {
            return ret;
        }
        to = tmp2->uiVal;
#endif /*DLMS_IGNORE_MALLOC */
    }
    else
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = cosem_getStructure(e->parameters.byteArr, &count)) != 0 ||
            (ret = cosem_getUInt8(e->parameters.byteArr, &id)) != 0 ||
            (ret = cosem_getStructure(e->parameters.byteArr, &count)) != 0 ||
            (ret = cosem_getUInt16(e->parameters.byteArr, &from)) != 0 ||
            (ret = cosem_getUInt16(e->parameters.byteArr, &to)) != 0)
        {
            return ret;
        }
#else
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &tmp2)) != 0)
        {
            return ret;
        }
        id = tmp2->bVal;
        if ((ret = va_getByIndex(e->parameters.Arr, 1, &tmp3)) != 0)
        {
            return ret;
        }
        if ((ret = va_getByIndex(tmp3->Arr, 0, &tmp2)) != 0)
        {
            return ret;
        }
        from = tmp2->uiVal;
        if ((ret = va_getByIndex(tmp3->Arr, 1, &tmp2)) != 0)
        {
            return ret;
        }
        to = tmp2->uiVal;
#endif /*DLMS_IGNORE_MALLOC */
        bb_clear(e->value.byteArr);
    }
    for (pos = 0; pos != object->elements.size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        ret = arr_getByIndex(&object->elements, pos, (void **)&it, sizeof(gxArrayManagerItem));
#else
        ret = arr_getByIndex(&object->elements, pos, (void **)&it);
#endif /*DLMS_IGNORE_MALLOC */
        if (ret != 0)
        {
            break;
        }
        if (it->id == id)
        {
            if (e->index == 1)
            {
                /*Number Of Entries. */
                if (it->element.target->objectType == DLMS_OBJECT_TYPE_PROFILE_GENERIC &&
                    it->element.attributeIndex == 2)
                {
                    /*Entries in use is returned when buffer size is asked. */
                    GX_UINT32(tmp) = ((gxProfileGeneric *)it->element.target)->entriesInUse;
                }
                else
                {
                    e->index = it->element.attributeIndex;
                    e->target = it->element.target;
                    if ((ret = cosem_getValue(&settings->base, e)) != 0 ||
                        (ret = bb_getUInt8(e->value.byteArr, &ch)) != 0)
                    {
                        break;
                    }
                    if (ch != DLMS_DATA_TYPE_ARRAY)
                    {
                        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
                        break;
                    }
                    if (hlp_getObjectCount2(e->value.byteArr, &count) != 0)
                    {
                        break;
                    }
                    if (count < 0x100)
                    {
                        GX_UINT8(tmp) = (unsigned char)count;
                    }
                    else
                    {
                        GX_UINT16(tmp) = count;
                    }
                }
                bb_clear(e->value.byteArr);
                if ((ret = dlms_setData(e->value.byteArr, tmp.vt, &tmp)) != 0)
                {
                    break;
                }
                found = 1;
                break;
            }
            else if (e->index == 2)
            {
                /*Retrieve entries. */
                if (it->element.target->objectType == DLMS_OBJECT_TYPE_PROFILE_GENERIC)
                {
                }
                if (!found)
                {
                    di_init(&info);
                    var_init(&value);
                    e->index = it->element.attributeIndex;
                    e->target = it->element.target;
                    if ((ret = cosem_getValue(&settings->base, e)) == 0 && bb_size(e->value.byteArr) != 0)
                    {
                        if ((ret = bb_getUInt8(e->value.byteArr, &ch)) != 0 || ch != DLMS_DATA_TYPE_ARRAY)
                        {
                            break;
                        }
                        if ((ret = hlp_getObjectCount2(e->value.byteArr, &totalCount)) != 0)
                        {
                            break;
                        }
                        /*Change from to zero-based. */
                        --from;
                        if (to - from < totalCount)
                        {
                            totalCount = to - from;
                        }
                        else if (totalCount < to)
                        {
                            if (totalCount == 0)
                            {
                                to = 1;
                            }
                            else
                            {
                                to = totalCount;
                            }
                        }
                        count = (uint16_t)e->value.byteArr->size;
                        e->value.byteArr->size = 1;
                        if ((ret = hlp_setObjectCount(totalCount, e->value.byteArr)) != 0)
                        {
                            break;
                        }
                        totalCount = 0;
                        origSize = (uint16_t)e->value.byteArr->size;
                        /*Return original size. */
                        e->value.byteArr->size = count;
                        for (pos = e->value.byteArr->position; pos != bb_size(e->value.byteArr); ++pos)
                        {
                            /*Get data type. */
                            if ((ret = bb_getUInt8ByIndex(e->value.byteArr, e->value.byteArr->position, &ch)) != 0)
                            {
                                break;
                            }
                            if (ch == DLMS_DATA_TYPE_ARRAY || ch == DLMS_DATA_TYPE_STRUCTURE)
                            {
                                if (from == 0)
                                {
                                    /*Save start position. */
                                    origPos = (uint16_t)e->value.byteArr->position;
                                }
                                ++e->value.byteArr->position;
                                if ((ret = hlp_getObjectCount2(e->value.byteArr, &count)) != 0)
                                {
                                    break;
                                }
                                totalCount += 1 + count;
                            }
                            else
                            {
                                if ((ret = dlms_getData(e->value.byteArr, &info, &value)) != 0)
                                {
                                    var_clear(&value);
                                    break;
                                }
#ifdef DLMS_IGNORE_MALLOC
                                if (value.vt == DLMS_DATA_TYPE_OCTET_STRING)
                                {
                                    ++e->value.byteArr->position;
                                    if ((ret = hlp_getObjectCount2(e->value.byteArr, &count)) != 0)
                                    {
                                        break;
                                    }
                                    if (e->value.byteArr->size < e->value.byteArr->position + count)
                                    {
                                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                                        break;
                                    }
                                    e->value.byteArr->position += count;
                                }
#endif /*DLMS_IGNORE_MALLOC */

                                di_init(&info);
                                var_clear(&value);
                            }
                            --totalCount;
                            if (totalCount == 0)
                            {
                                --to;
                                if (to == 0)
                                {
                                    ret = bb_move(e->value.byteArr, origPos, origSize,
                                                  e->value.byteArr->position - origPos);
                                    e->value.byteArr->position = 0;
                                    break;
                                }
                                --from;
                            }
                        }
                        found = 1;
                        break;
                    }
                }
                break;
            }
            else if (e->index == 3)
            {
                e->index = it->element.attributeIndex;
                e->target = it->element.target;
                ret = invoke_ArrayManagerInsertEntry(settings, e, index);
                found = 1;
                break;
            }
            else if (e->index == 4)
            {
                e->index = it->element.attributeIndex;
                e->target = it->element.target;
                ret = invoke_ArrayManagerDeleteEntry(settings, e, index, index);
                ret = invoke_ArrayManagerInsertEntry(settings, e, index);
                found = 1;
                break;
            }
            else if (e->index == 5)
            {
                e->index = it->element.attributeIndex;
                e->target = it->element.target;
                ret = invoke_ArrayManagerDeleteEntry(settings, e, from, to);
                found = 1;
                break;
            }
        }
    }
    if (!found)
    {
        bb_clear(e->value.byteArr);
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ARRAY_MANAGER */

#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
/**
 * @brief Executes the requested G3_PLC_MAC_Setup action.
 *
 * @see gxG3PlcMacSetup for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_G3_PLC_MAC_Setup(dlmsServerSettings *settings, gxG3PlcMacSetup *object, gxValueEventArg *e)
{
    uint16_t address, pos, count = 0;
    int ret = 0;
    e->byteArray = 1;
    bb_clear(&settings->info.data);
    e->value.byteArr = &settings->info.data;
    if (e->parameters.vt != DLMS_DATA_TYPE_UINT16)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    address = e->parameters.uiVal;
    if (e->index == 1)
    {
        /*Get amount of neighbour tables.  */
        gxNeighbourTable *it;
        for (pos = 0; pos < (uint16_t)object->neighbourTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->neighbourTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->neighbourTable, pos, (void **)&it, sizeof(gxNeighbourTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC         */
            if (it->shortAddress == address)
            {
                ++count;
            }
        }
        if (ret == 0)
        {
            return cosem_getG3PlcMacSetupNeighbourTables(&object->neighbourTable, address, count, e);
        }
    }
    else if (e->index == 2)
    {
        gxMacPosTable *it;
        /*Get amount of MAC POS tables.  */
        for (pos = 0; pos < object->macPosTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->macPosTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->macPosTable, pos, (void **)&it, sizeof(gxMacPosTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if (it->shortAddress == address)
            {
                ++count;
            }
        }
        if (ret == 0)
        {
            return cosem_getG3PlcMacSetupPosTables(&object->macPosTable, address, count, e);
        }
    }
    bb_clear(e->value.byteArr);
    return DLMS_ERROR_CODE_READ_WRITE_DENIED;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#ifndef DLMS_IGNORE_FUNCTION_CONTROL

/**
 * @brief Removes the matching entry from the collection.
 *
 * @param arr Collection to search or modify.
 * @param name Name bytes identifying the entry to remove.
 * @param len Number of bytes in name.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_removeFromActivationStatusList(gxArray *arr, unsigned char *name, uint16_t len)
{
    uint16_t pos;
    functionStatus *fs;
    int ret = 0;
    for (pos = 0; pos != arr->size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(arr, pos, (void **)&fs)) != 0)
        {
            break;
        }
        if (fs->name.size == len && memcmp(fs->name.data, name, len) == 0)
        {
            if (pos + 1 < arr->size)
            {
                memmove(arr->data + pos, arr->data + pos + 1, (arr->size - pos - 1) * sizeof(void *));
            }
            --arr->size;
            arr->data[arr->size] = arr_isAttached(arr) ? fs : NULL;
            if (!arr_isAttached(arr))
            {
                bb_clear(&fs->name);
                gxfree(fs);
            }
            break;
        }
#else
        if ((ret = arr_getByIndex(arr, pos, (void **)&fs, sizeof(functionStatus))) != 0)
        {
            break;
        }
        if (fs->size == len && memcmp(fs->name, name, len) == 0)
        {
            ret = arr_removeByIndex(arr, pos, sizeof(functionStatus));
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    return ret;
}

/**
 * @brief Removes the matching entry from the collection.
 *
 * @param arr Collection to search or modify.
 * @param name Name bytes identifying the entry to remove.
 * @param len Number of bytes in name.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_removeFromFunctionList(gxArray *arr, unsigned char *name, uint16_t len)
{
    uint16_t pos;
    functionalBlock *fb;
    int ret = 0;
    for (pos = 0; pos != arr->size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(arr, pos, (void **)&fb)) != 0)
        {
            break;
        }
        if (fb->name.size == len && memcmp(fb->name.data, name, len) == 0)
        {
            if (pos + 1 < arr->size)
            {
                memmove(arr->data + pos, arr->data + pos + 1, (arr->size - pos - 1) * sizeof(void *));
            }
            --arr->size;
            arr->data[arr->size] = arr_isAttached(arr) ? fb : NULL;
            if (!arr_isAttached(arr))
            {
                bb_clear(&fb->name);
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
                oa_empty(&fb->functionSpecifications);
#endif
                gxfree(fb);
            }
            break;
        }
#else
        if ((ret = arr_getByIndex(arr, pos, (void **)&fb, sizeof(functionalBlock))) != 0)
        {
            break;
        }
        if (fb->nameSize == len && memcmp(fb->name, name, len) == 0)
        {
            ret = arr_removeByIndex(arr, pos, sizeof(functionalBlock));
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    return ret;
}

/**
 * @brief Executes the requested Function Control action.
 *
 * @see gxFunctionControl for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
static int invoke_getFunctionName(gxByteBuffer *encoded, unsigned char **name, uint16_t *size)
{
    unsigned char tag;
    int ret;
    if ((ret = bb_getUInt8(encoded, &tag)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_OCTET_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(encoded, size)) != 0)
    {
        return ret;
    }
    if (*size > bb_available(encoded))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    *name = encoded->data + encoded->position;
    encoded->position += *size;
    return 0;
}

static int invoke_validateFunctionControl(dlmsServerSettings *settings, gxFunctionControl *object, unsigned char index,
                                          gxByteBuffer *encoded)
{
    gxByteBuffer bb = *encoded;
    unsigned char *name, ln[6], status;
    uint16_t nameSize, count = 0xFFFF, pos, ot;
    gxObject *target;
    int ret;
    (void)object;
    if (index == 1)
    {
        if ((ret = cosem_checkArray(&bb, &count)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < count; ++pos)
        {
            if ((ret = cosem_checkStructure(&bb, 2)) != 0 ||
                (ret = invoke_getFunctionName(&bb, &name, &nameSize)) != 0 ||
                (ret = cosem_getBoolean(&bb, &status)) != 0)
            {
                return ret;
            }
        }
    }
    else if (index == 2)
    {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_OBJECT_POINTERS)
        count = MAX_FUNCTION_TARGET_LENGTH;
#endif
        if ((ret = cosem_checkStructure(&bb, 2)) != 0 || (ret = invoke_getFunctionName(&bb, &name, &nameSize)) != 0 ||
            (ret = cosem_checkArray(&bb, &count)) != 0)
        {
            return ret;
        }
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_OBJECT_POINTERS)
        if (count > MAX_FUNCTION_TARGET_LENGTH)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#endif
        for (pos = 0; pos < count; ++pos)
        {
            uint16_t size = 0;
            if ((ret = cosem_checkStructure(&bb, 2)) != 0 || (ret = cosem_getUInt16(&bb, &ot)) != 0 ||
                (ret = cosem_getOctetString2(&bb, ln, sizeof(ln), &size)) != 0)
            {
                return ret;
            }
            if (size != 6)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if ((ret = cosem_findObjectByLN(&settings->base, (DLMS_OBJECT_TYPE)ot, ln, &target)) != 0)
            {
                return ret;
            }
            if (target == NULL)
            {
                return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
        }
#ifdef DLMS_IGNORE_MALLOC
        if (nameSize > MAX_FUNCTION_NAME_LENGTH)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        {
            functionalBlock *fb;
            functionStatus *fs;
            unsigned char haveBlock = 0, haveStatus = 0;
            for (pos = 0; pos < object->functions.size; ++pos)
            {
                if ((ret = arr_getByIndex(&object->functions, pos, (void **)&fb, sizeof(functionalBlock))) != 0)
                {
                    return ret;
                }
                if (fb->nameSize == nameSize && memcmp(fb->name, name, nameSize) == 0)
                {
                    haveBlock = 1;
                }
            }
            for (pos = 0; pos < object->activationStatus.size; ++pos)
            {
                if ((ret = arr_getByIndex(&object->activationStatus, pos, (void **)&fs, sizeof(functionStatus))) != 0)
                {
                    return ret;
                }
                if (fs->size == nameSize && memcmp(fs->name, name, nameSize) == 0)
                {
                    haveStatus = 1;
                }
            }
            if ((!haveBlock && object->functions.size >= arr_getCapacity(&object->functions)) ||
                (!haveStatus && object->activationStatus.size >= arr_getCapacity(&object->activationStatus)))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
#endif
    }
    else if (index == 3)
    {
        if ((ret = invoke_getFunctionName(&bb, &name, &nameSize)) != 0)
        {
            return ret;
        }
    }
    else
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return bb_available(&bb) == 0 ? 0 : DLMS_ERROR_CODE_INVALID_PARAMETER;
}

#ifndef DLMS_IGNORE_MALLOC
static int invoke_borrowedFunctionControl(dlmsServerSettings *settings, gxFunctionControl *object,
                                          gxByteBuffer *encoded)
{
    gxByteBuffer cursor = *encoded;
    unsigned char *name, *ln;
    uint16_t len, lnSize, count = 0xFFFF, pos, functionPos, statusPos, type;
    functionalBlock *fb;
    functionStatus *fs;
    gxObject **targets;
    int ret;
    /* Both attached lists supply caller-owned records in their spare slots. */
    if (!arr_isAttached(&object->functions) || !arr_isAttached(&object->activationStatus))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = cosem_checkStructure(&cursor, 2)) != 0 || (ret = invoke_getFunctionName(&cursor, &name, &len)) != 0 ||
        (ret = cosem_checkArray(&cursor, &count)) != 0)
    {
        return ret;
    }
    functionPos = object->functions.size;
    for (pos = 0; pos < object->functions.size; ++pos)
    {
        fb = (functionalBlock *)object->functions.data[pos];
        if (fb == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (fb->name.size == len && memcmp(fb->name.data, name, len) == 0)
        {
            functionPos = pos;
            break;
        }
    }
    statusPos = object->activationStatus.size;
    for (pos = 0; pos < object->activationStatus.size; ++pos)
    {
        fs = (functionStatus *)object->activationStatus.data[pos];
        if (fs == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (fs->name.size == len && memcmp(fs->name.data, name, len) == 0)
        {
            statusPos = pos;
            break;
        }
    }
    if (functionPos >= arr_getCapacity(&object->functions) || statusPos >= arr_getCapacity(&object->activationStatus))
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    fb = (functionalBlock *)object->functions.data[functionPos];
    fs = (functionStatus *)object->activationStatus.data[statusPos];
    if (fb == NULL || fs == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    targets = count == 0 ? NULL : (gxObject **)gxmalloc(count * sizeof(gxObject *));
    if (count != 0 && targets == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    for (pos = 0; pos < count; ++pos)
    {
        if ((ret = cosem_checkStructure(&cursor, 2)) != 0 || (ret = cosem_getUInt16(&cursor, &type)) != 0 ||
            (ret = invoke_getFunctionName(&cursor, &ln, &lnSize)) != 0 || lnSize != 6)
        {
            gxfree(targets);
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = cosem_findObjectByLN(&settings->base, (DLMS_OBJECT_TYPE)type, ln, &targets[pos])) != 0 ||
            targets[pos] == NULL)
        {
            gxfree(targets);
            return ret != 0 ? ret : DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
    }
    ret = 0;
    if (len > bb_getCapacity(&fb->name))
    {
        ret = bb_capacity(&fb->name, len);
    }
    if (ret == 0 && len > bb_getCapacity(&fs->name))
    {
        ret = bb_capacity(&fs->name, len);
    }
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
    if (ret == 0 && count > oa_getCapacity(&fb->functionSpecifications))
    {
        ret = oa_capacity(&fb->functionSpecifications, count);
    }
#else
    if (count > MAX_FUNCTION_TARGET_LENGTH)
    {
        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
#endif
    if (ret != 0)
    {
        gxfree(targets);
        return ret;
    }
    bb_empty(&fb->name);
    bb_set(&fb->name, name, len);
    bb_empty(&fs->name);
    bb_set(&fs->name, name, len);
    fs->status = 1;
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
    if (count != 0)
    {
        memcpy(fb->functionSpecifications.data, targets, count * sizeof(gxObject *));
    }
    fb->functionSpecifications.size = count;
#else
    if (count != 0)
    {
        memcpy(fb->functionSpecifications, targets, count * sizeof(gxObject *));
    }
    fb->functionSpecificationsSize = count;
#endif
    if (functionPos == object->functions.size)
    {
        ++object->functions.size;
    }
    if (statusPos == object->activationStatus.size)
    {
        ++object->activationStatus.size;
    }
    encoded->position = cursor.position;
    gxfree(targets);
    return 0;
}
#endif

int invoke_FunctionControl(dlmsServerSettings *settings, gxFunctionControl *object, gxValueEventArg *e)
{
    uint8_t ch;
    int ret;
    functionStatus *fs;
    functionalBlock *fb;
    unsigned char *name, *ln;
    uint16_t len, lnLen;

    uint16_t pos, pos2, ot, count = 0;
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer encoded;
    dlmsVARIANT original;
    if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING &&
        e->parameters.vt != (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF))
    {
        int result;
        original = e->parameters;
        BYTE_BUFFER_INIT(&encoded);
        result = dlms_setData(&encoded, original.vt, &original);
        if (result == 0)
        {
            e->parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
            e->parameters.byteArr = &encoded;
            result = invoke_FunctionControl(settings, object, e);
            e->parameters = original;
        }
        bb_clear(&encoded);
        return result;
    }
#else
    if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING &&
        e->parameters.vt != (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    if (e->parameters.vt == (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF))
    {
        gxByteBuffer view;
        dlmsVARIANT original = e->parameters;
        int result = invoke_getEncoded(&e->parameters, &view);
        if (result != 0)
        {
            return result;
        }
        e->parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
        e->parameters.byteArr = &view;
        result = invoke_FunctionControl(settings, object, e);
        e->parameters = original;
        return result;
    }
    if (e->parameters.byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;

    if ((ret = invoke_validateFunctionControl(settings, object, e->index, e->parameters.byteArr)) != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_MALLOC
    if (e->index == 2 && (arr_isAttached(&object->functions) || arr_isAttached(&object->activationStatus)))
    {
        return invoke_borrowedFunctionControl(settings, object, e->parameters.byteArr);
    }
#endif
    if (e->index == 1)
    {
        count = 0xFFFF;
        if ((ret = cosem_checkArray(e->parameters.byteArr, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) != 0)
                {
                    break;
                }
                if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0)
                {
                    return ret;
                }
                if (ch != DLMS_DATA_TYPE_OCTET_STRING)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                if ((ret = hlp_getObjectCount2(e->parameters.byteArr, &len)) != 0)
                {
                    return ret;
                }
                if (e->parameters.byteArr->position + len > e->parameters.byteArr->size)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                name = e->parameters.byteArr->data + e->parameters.byteArr->position;
                e->parameters.byteArr->position += len;
                if ((ret = cosem_getBoolean(e->parameters.byteArr, &ch)) != 0)
                {
                    break;
                }
                for (pos2 = 0; pos2 != object->activationStatus.size; ++pos2)
                {
#ifndef DLMS_IGNORE_MALLOC
                    if ((ret = arr_getByIndex(&object->activationStatus, pos2, (void **)&fs)) != 0)
                    {
                        break;
                    }
                    if (fs->name.size == len && memcmp(fs->name.data, name, len) == 0)
                    {
                        fs->status = ch;
                        break;
                    }
#else
                    if ((ret = arr_getByIndex(&object->activationStatus, pos2, (void **)&fs, sizeof(functionStatus))) !=
                        0)
                    {
                        break;
                    }
                    if (fs->size == len && memcmp(fs->name, name, len) == 0)
                    {
                        fs->status = ch;
                        break;
                    }
#endif /*DLMS_IGNORE_MALLOC */
                }
            }
        }
    }
    else if (e->index == 2)
    {
        if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) != 0 ||
            (ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0)
        {
            return ret;
        }
        if (ch != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = hlp_getObjectCount2(e->parameters.byteArr, &len)) != 0)
        {
            return ret;
        }
        if (e->parameters.byteArr->position + len > e->parameters.byteArr->size)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        name = e->parameters.byteArr->data + e->parameters.byteArr->position;
        e->parameters.byteArr->position += len;
#ifndef DLMS_IGNORE_MALLOC
        fb = (functionalBlock *)gxcalloc(1, sizeof(functionalBlock));
        fs = (functionStatus *)gxcalloc(1, sizeof(functionStatus));
        if (fb == NULL || fs == NULL)
        {
            gxfree(fb);
            gxfree(fs);
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        ret = bb_set(&fb->name, name, len);
        if (ret == 0)
        {
            ret = bb_set(&fs->name, name, len);
        }
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
        if (ret == 0)
        {
            gxByteBuffer tmp = *e->parameters.byteArr;
            count = 0xFFFF;
            ret = cosem_checkArray(&tmp, &count);
            if (ret == 0 && count > oa_getCapacity(&fb->functionSpecifications))
            {
                ret = oa_capacity(&fb->functionSpecifications, count);
            }
        }
#endif
        if (ret == 0 && object->functions.size == arr_getCapacity(&object->functions))
        {
            ret = arr_capacity(&object->functions, object->functions.size + 1);
        }
        if (ret == 0 && object->activationStatus.size == arr_getCapacity(&object->activationStatus))
        {
            ret = arr_capacity(&object->activationStatus, object->activationStatus.size + 1);
        }
        if (ret != 0)
        {
            bb_clear(&fb->name);
            bb_clear(&fs->name);
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
            oa_empty(&fb->functionSpecifications);
#endif
            gxfree(fb);
            gxfree(fs);
            return ret;
        }
        invoke_removeFromActivationStatusList(&object->activationStatus, name, len);
        invoke_removeFromFunctionList(&object->functions, name, len);
        fs->status = 1;
        arr_push(&object->functions, fb);
        arr_push(&object->activationStatus, fs);
#else
        if ((ret = invoke_removeFromActivationStatusList(&object->activationStatus, name, len)) == 0)
        {
            ret = invoke_removeFromFunctionList(&object->functions, name, len);
        }
        if (ret == 0 && object->functions.size < object->functions.capacity &&
            object->activationStatus.size < object->activationStatus.capacity)
        {
            ++object->functions.size;
            if ((ret = arr_getByIndex(&object->functions, object->functions.size - 1, (void **)&fb,
                                      sizeof(functionalBlock))) != 0)
            {
                --object->functions.size;
            }
            ++object->activationStatus.size;
            if ((ret = arr_getByIndex(&object->activationStatus, object->activationStatus.size - 1, (void **)&fs,
                                      sizeof(functionStatus))) != 0)
            {
                --object->functions.size;
                --object->activationStatus.size;
            }
            if (sizeof(fb->name) < len || sizeof(fs->name) < len)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else
            {
                memcpy(fb->name, name, len);
                fb->nameSize = len;
                fb->functionSpecificationsSize = 0;
                memcpy(fs->name, name, len);
                fs->size = len;
                fs->status = 1;
            }
        }
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#endif /*DLMS_IGNORE_MALLOC */
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
        count = 0xFFFF;
#else
        count = MAX_FUNCTION_TARGET_LENGTH;
#endif
        if (ret == 0 && (ret = cosem_checkArray(e->parameters.byteArr, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) != 0)
                {
                    break;
                }
                if ((ret = cosem_getUInt16(e->parameters.byteArr, &ot)) != 0)
                {
                    break;
                }
                if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0)
                {
                    return ret;
                }
                if (ch != DLMS_DATA_TYPE_OCTET_STRING)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                if ((ret = hlp_getObjectCount2(e->parameters.byteArr, &lnLen)) != 0)
                {
                    return ret;
                }
                if (e->parameters.byteArr->position + lnLen > e->parameters.byteArr->size)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                if (lnLen != 6)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ln = e->parameters.byteArr->data + e->parameters.byteArr->position;
                e->parameters.byteArr->position += lnLen;
                if (ret == 0)
                {
                    /*Add new function */
                    gxObject *obj;
                    ret = cosem_findObjectByLN(&settings->base, (DLMS_OBJECT_TYPE)ot, ln, &obj);
                    if (ret == 0)
                    {
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
                        if ((ret = oa_push(&fb->functionSpecifications, obj)) != 0)
                        {
                            break;
                        }
#else
                        if (ret == 0 && fb->functionSpecificationsSize < MAX_FUNCTION_TARGET_LENGTH)
                        {
                            fb->functionSpecifications[fb->functionSpecificationsSize] = obj;
                            ++fb->functionSpecificationsSize;
                        }
                        else
                        {
                            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                            break;
                        }
#endif /*DLMS_IGNORE_MALLOC */
                    }
                }
            }
        }
    }
    else if (e->index == 3)
    {
        /*Remove item from the function list and activation status. */
        if ((ret = bb_getUInt8(e->parameters.byteArr, &ch)) != 0)
        {
            return ret;
        }
        if (ch != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = hlp_getObjectCount2(e->parameters.byteArr, &len)) != 0)
        {
            return ret;
        }
        if (e->parameters.byteArr->position + len > e->parameters.byteArr->size)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        name = e->parameters.byteArr->data + e->parameters.byteArr->position;
        if ((ret = invoke_removeFromActivationStatusList(&object->activationStatus, name, len)) == 0)
        {
            ret = invoke_removeFromFunctionList(&object->functions, name, len);
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }

    return ret;
}
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */

#ifndef DLMS_IGNORE_NTP_SETUP

/**
 * @brief Removes the matching entry from the collection.
 *
 * @param arr Collection to search or modify.
 * @param id Identifier of the entry to remove.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_removeFromNtpKeys(gxArray *arr, uint32_t id)
{
    uint16_t pos;
#ifndef DLMS_IGNORE_MALLOC
    gxKey3 *it;
#else
    gxNtpKey *it;
#endif /*DLMS_IGNORE_MALLOC */
    int ret = 0;
    for (pos = 0; pos != arr->size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(arr, pos, (void **)&it)) != 0)
        {
            break;
        }
        if (it->key == id)
        {
            if (!arr_isAttached(arr))
            {
                /* An attached byte buffer and its descriptor remain caller-owned. */
                if (it->value != NULL && !bb_isAttached((gxByteBuffer *)it->value))
                {
                    bb_clear((gxByteBuffer *)it->value);
                    gxfree(it->value);
                }
                gxfree(it);
            }
            /* arr_removeByIndex reads one past the last pointer in full arrays. */
            if (pos + 1 < arr->size)
            {
                memmove(arr->data + pos, arr->data + pos + 1, (arr->size - pos - 1) * sizeof(void *));
            }
            --arr->size;
            arr->data[arr->size] = arr_isAttached(arr) ? it : NULL;
            if (arr->position > arr->size)
            {
                arr->position = arr->size;
            }
            break;
        }
#else
        if ((ret = arr_getByIndex(arr, pos, (void **)&it, sizeof(gxNtpKey))) != 0)
        {
            break;
        }
        if (it->id == id)
        {
            ret = arr_removeByIndex(arr, pos, sizeof(gxNtpKey));
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    return ret;
}

/**
 * @brief Executes the requested Ntp Setup action.
 *
 * @see gxNtpSetup for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_NtpSetup(dlmsServerSettings *settings, gxNtpSetup *object, gxValueEventArg *e)
{
    int ret;
    int64_t id;
    uint16_t pos, size;
    uint32_t keyId;
    unsigned char tag;
    gxByteBuffer encoded;
#ifndef DLMS_IGNORE_MALLOC
    gxKey3 *it;
#else
    gxNtpKey *it;
#endif
    (void)settings;
    if (e->index == 1)
    {
        return 0; /* Synchronization remains an application callback. */
    }
    if (e->index == 3)
    {
        if ((ret = invoke_getScalar(&e->parameters, DLMS_DATA_TYPE_UINT32, &id)) != 0)
        {
            return ret;
        }
        return invoke_removeFromNtpKeys(&object->keys, (uint32_t)id);
    }
    if (e->index != 2)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->parameters.vt != DLMS_DATA_TYPE_OCTET_STRING &&
        e->parameters.vt != (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF))
    {
#ifndef DLMS_IGNORE_MALLOC
        dlmsVARIANT original = e->parameters;
        BYTE_BUFFER_INIT(&encoded);
        ret = dlms_setData(&encoded, original.vt, &original);
        if (ret == 0)
        {
            e->parameters.vt = DLMS_DATA_TYPE_OCTET_STRING;
            e->parameters.byteArr = &encoded;
            ret = invoke_NtpSetup(settings, object, e);
            e->parameters = original;
        }
        bb_clear(&encoded);
        return ret;
#else
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif
    }
    if ((ret = invoke_getEncoded(&e->parameters, &encoded)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_checkStructure(&encoded, 2)) != 0 || (ret = cosem_getUInt32(&encoded, &keyId)) != 0 ||
        (ret = bb_getUInt8(&encoded, &tag)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_OCTET_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(&encoded, &size)) != 0)
    {
        return ret;
    }
    if (size != bb_available(&encoded))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    for (pos = 0; pos < object->keys.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->keys, pos, (void **)&it,
#ifndef DLMS_IGNORE_MALLOC
                                   sizeof(gxKey3)
#else
                                   sizeof(gxNtpKey)
#endif
                                       )) != 0)
        {
            return ret;
        }
#ifndef DLMS_IGNORE_MALLOC
        if (it->key == keyId)
        {
            break;
        }
#else
        if (it->id == keyId)
        {
            break;
        }
#endif
    }
#ifndef DLMS_IGNORE_MALLOC
    if (pos < object->keys.size || arr_isAttached(&object->keys))
    {
        gxByteBuffer *key;
        if (pos == object->keys.size)
        {
            if (pos >= arr_getCapacity(&object->keys))
            {
                return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
            }
            it = (gxKey3 *)object->keys.data[pos];
        }
        if (it == NULL || it->value == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        key = (gxByteBuffer *)it->value;
        if (size > bb_getCapacity(key) && (ret = bb_capacity(key, size)) != 0)
        {
            return ret;
        }
        bb_empty(key);
        if ((ret = bb_set(key, encoded.data + encoded.position, size)) != 0)
        {
            return ret;
        }
        it->key = keyId;
        if (pos == object->keys.size)
        {
            ++object->keys.size;
        }
    }
    else
    {
        gxByteBuffer *key = (gxByteBuffer *)gxcalloc(1, sizeof(gxByteBuffer));
        if (key == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        ret = bb_set(key, encoded.data + encoded.position, size);
        if (ret != 0)
        {
            gxfree(key);
            return ret;
        }
        it = (gxKey3 *)gxcalloc(1, sizeof(gxKey3));
        if (it == NULL)
        {
            bb_clear(key);
            gxfree(key);
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        ret = arr_push(&object->keys, it);
        if (ret != 0)
        {
            bb_clear(key);
            gxfree(key);
            gxfree(it);
            return ret;
        }
        it->key = keyId;
        it->value = key;
    }
#else
    if (size > MAX_AUTHENTICATION_KEY_LENGTH)
    {
        return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
    }
    if (pos == object->keys.size)
    {
        if (object->keys.size >= arr_getCapacity(&object->keys))
        {
            return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
        }
        ++object->keys.size;
        if ((ret = arr_getByIndex(&object->keys, pos, (void **)&it, sizeof(gxNtpKey))) != 0)
        {
            --object->keys.size;
            return ret;
        }
    }
    it->id = keyId;
    it->size = size;
    memcpy(it->key, encoded.data + encoded.position, size);
#endif
    if (e->parameters.vt == DLMS_DATA_TYPE_OCTET_STRING)
    {
        e->parameters.byteArr->position = encoded.position + size;
    }
    return 0;
}
#endif /*DLMS_IGNORE_NTP_SETUP */

#ifndef DLMS_IGNORE_IP6_SETUP

/**
 * @brief Removes the matching entry from the collection.
 *
 * @param arr Collection to search or modify.
 * @param ip IPv6 address to append or remove.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_removeFromIps(gxArray *arr, IN6_ADDR *ip)
{
    uint16_t pos;
    IN6_ADDR *it;
    int ret = 0;
    for (pos = 0; pos != arr->size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(arr, pos, (void **)&it)) != 0)
        {
            break;
        }
        if (memcmp(it, ip, sizeof(IN6_ADDR)) == 0)
        {
            ret = arr_removeByIndex(arr, pos, (void **)&it);
            gxfree(it);
            break;
        }
#else
        if ((ret = arr_getByIndex(arr, pos, (void **)&it, sizeof(IN6_ADDR))) != 0)
        {
            break;
        }
        if (memcmp(it, ip, sizeof(IN6_ADDR)) == 0)
        {
            ret = arr_removeByIndex(arr, pos, sizeof(IN6_ADDR));
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    return ret;
}

/**
 * @brief Appends an IPv6 address to the collection.
 *
 * @param arr Collection to search or modify.
 * @param ip IPv6 address to append or remove.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_appendToIps(gxArray *arr, IN6_ADDR *ip)
{
#ifndef DLMS_IGNORE_MALLOC
    return arr_push(arr, ip);
#else
    int ret;
    IN6_ADDR *it;
    if (arr_getCapacity(arr) < arr->size)
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    else
    {
        ++arr->size;
        if ((ret = arr_getByIndex(arr, arr->size - 1, (void **)&it, sizeof(IN6_ADDR))) != 0)
        {
            --arr->size;
        }
        else
        {
            memcpy(it, ip, sizeof(IN6_ADDR));
        }
    }
    return ret;
#endif /*DLMS_IGNORE_MALLOC */
}

/**
 * @brief Executes the requested Ip6Setup action.
 *
 * @see gxIp6Setup for action indices and operation-specific parameters.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param object COSEM object instance on which the operation is performed.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
int invoke_Ip6Setup(dlmsServerSettings *settings, gxIp6Setup *object, gxValueEventArg *e)
{
    int ret;
    unsigned char type;
#ifndef DLMS_IGNORE_MALLOC
    IN6_ADDR *ip = (IN6_ADDR *)gxmalloc(sizeof(IN6_ADDR));
    if (e->parameters.vt == DLMS_DATA_TYPE_STRUCTURE && e->parameters.Arr->size == 2)
    {
        dlmsVARIANT *tmp;
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &tmp)) == 0)
        {
            type = var_toInteger(tmp);
            if ((ret = va_getByIndex(e->parameters.Arr, 1, &tmp)) == 0)
            {
                memcpy(ip, (IN6_ADDR *)tmp->byteArr->data, sizeof(IN6_ADDR));
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (ret == 0)
#else
    IN6_ADDR tmp;
    IN6_ADDR *ip = &tmp;
    if ((ret = cosem_checkStructure(e->parameters.byteArr, 2)) == 0 &&
        (ret = cosem_getEnum(e->parameters.byteArr, &type)) == 0 &&
        (ret = cosem_getOctetString2(e->parameters.byteArr, (unsigned char *)ip, sizeof(IN6_ADDR), NULL)) == 0)
#endif /*DLMS_IGNORE_MALLOC */
    {
        if (e->index == 1)
        {
            /*Add IP address. */
            switch (type)
            {
            case DLMS_IPV6_ADDRESS_TYPE_UNICAST:
                ret = invoke_appendToIps(&object->unicastIPAddress, ip);
                break;
            case DLMS_IPV6_ADDRESS_TYPE_MULTICAST:
                ret = invoke_appendToIps(&object->multicastIPAddress, ip);
                break;
            case DLMS_IPV6_ADDRESS_TYPE_GATEWAY:
                ret = invoke_appendToIps(&object->gatewayIPAddress, ip);
                break;
            default:
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
        }
        else if (e->index == 2)
        {
            switch (type)
            {
            case DLMS_IPV6_ADDRESS_TYPE_UNICAST:
                ret = invoke_removeFromIps(&object->unicastIPAddress, ip);
                break;
            case DLMS_IPV6_ADDRESS_TYPE_MULTICAST:
                ret = invoke_removeFromIps(&object->multicastIPAddress, ip);
                break;
            case DLMS_IPV6_ADDRESS_TYPE_GATEWAY:
                ret = invoke_removeFromIps(&object->gatewayIPAddress, ip);
                break;
            default:
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
        }
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    (void)settings;
    return ret;
}
#endif /*DLMS_IGNORE_IP6_SETUP */

/**
 * @brief Dispatches a COSEM action to the handler selected by the target class.
 *
 * @param settings Server or client context providing object lookup, communication buffers and security state.
 * @param e Action event: target selects the COSEM object, index selects the one-based method, parameters contains the method arguments, and value receives any result.
 * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
 */
#if !defined(DLMS_IGNORE_ISO_IEC_14908_STATUS) || !defined(DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC) ||                    \
    !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS) || !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP)
static int plc_isIntegerParameter(dlmsVARIANT *value)
{
    switch (value->vt & ~DLMS_DATA_TYPE_BYREF)
    {
    case DLMS_DATA_TYPE_BOOLEAN:
    case DLMS_DATA_TYPE_ENUM:
    case DLMS_DATA_TYPE_INT8:
    case DLMS_DATA_TYPE_UINT8:
    case DLMS_DATA_TYPE_INT16:
    case DLMS_DATA_TYPE_UINT16:
    case DLMS_DATA_TYPE_INT32:
    case DLMS_DATA_TYPE_UINT32:
    case DLMS_DATA_TYPE_INT64:
    case DLMS_DATA_TYPE_UINT64:
        return 1;
    default:
        return 0;
    }
}
static int plc_parameterInRange(dlmsVARIANT *value, uint16_t maximum)
{
    int number;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
    {
        gxByteBuffer encoded = *value->byteArr;
        gxDataInfo info;
        dlmsVARIANT decoded;
        unsigned char tag;
        if (bb_getUInt8(&encoded, &tag) != 0)
        {
            return 0;
        }
        decoded.vt = (DLMS_DATA_TYPE)tag;
        if (!plc_isIntegerParameter(&decoded))
        {
            return 0;
        }
        encoded.position--;
        di_init(&info);
        var_init(&decoded);
        if (dlms_getData(&encoded, &info, &decoded) != 0 || !info.complete || encoded.position != encoded.size)
        {
            return 0;
        }
        *value = decoded;
    }
#endif
    if (!plc_isIntegerParameter(value))
    {
        return 0;
    }
    if ((value->vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_UINT64)
    {
        uint64_t number64 = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pullVal : value->ullVal;
        return number64 <= maximum;
    }
    if ((value->vt & ~DLMS_DATA_TYPE_BYREF) == DLMS_DATA_TYPE_INT64)
    {
        int64_t number64 = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pllVal : value->llVal;
        return number64 >= 0 && number64 <= maximum;
    }
    number = var_toInteger(value);
    return number >= 0 && number <= maximum;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
extern int cosem_getByteBuffer(gxValueEventArg *e);
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
int invoke_IsoIec14908Status(gxIsoIec14908Status *object, gxValueEventArg *e)
{
    if (e->index != 1 || object->base.version == 0)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if (!plc_parameterInRange(&e->parameters, 0))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[0] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[1] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[2] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[3] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[4] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[5] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[6] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[7] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    object->transmissionErrors = (uint16_t)object->resetDefaults[0];
    object->transmitTxFailure = (uint16_t)object->resetDefaults[1];
    object->transmitTxRetries = (uint16_t)object->resetDefaults[2];
    object->receiveTxFull = (uint16_t)object->resetDefaults[3];
    object->lostMessages = (uint16_t)object->resetDefaults[4];
    object->missedMessages = (uint16_t)object->resetDefaults[5];
    object->layer2Received = (uint16_t)object->resetDefaults[6];
    object->layer3Received = (uint16_t)object->resetDefaults[7];
    object->messagesReceived = (uint32_t)object->resetDefaults[8];
    object->messagesValidated = (uint32_t)object->resetDefaults[9];
    return 0;
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
int invoke_IsoIec14908Diagnostic(gxIsoIec14908Diagnostic *object, gxValueEventArg *e)
{
    if (e->index != 1 || object->base.version == 0)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if (!plc_parameterInRange(&e->parameters, 0))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[0] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[1] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[2] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[3] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (object->resetDefaults[4] > 65535)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    object->noReceiveBuffer = (uint16_t)object->resetDefaults[0];
    object->transmitNoData = (uint16_t)object->resetDefaults[1];
    object->backlogOverflows = (uint16_t)object->resetDefaults[2];
    object->lateAck = (uint16_t)object->resetDefaults[3];
    object->frequencyInvalid = (uint16_t)object->resetDefaults[4];
    return 0;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
int invoke_G3PlcHybridRfMacLayerCounters(gxG3PlcHybridRfMacLayerCounters *object, gxValueEventArg *e)
{
    if (e->index != 1)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if (!plc_parameterInRange(&e->parameters, 0))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    object->macRetryCountRf = 0;
    object->macMultipleRetryCountRf = 0;
    object->macTxFailCountRf = 0;
    object->macTxSuccessCountRf = 0;
    object->macFcsErrorCountRf = 0;
    object->macSecurityFailureCountRf = 0;
    object->macDuplicateFrameCountRf = 0;
    object->macRxSuccessCountRf = 0;
    return 0;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
int invoke_G3PlcHybridRfMacSetup(gxG3PlcHybridRfMacSetup *object, gxValueEventArg *e)
{
    if (e->index != 1)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if (!plc_parameterInRange(&e->parameters, 65535))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    {
        int ret = cosem_getByteBuffer(e);
        if (ret != 0)
        {
            return ret;
        }
    }
    e->byteArray = 1;
    return plc_encodeG3PlcHybridRfMacSetup8(object, e->value.byteArr, 1, (uint16_t)var_toInteger(&e->parameters));
}
#endif

#if !defined(DLMS_IGNORE_WI_SUN_SETUP) || !defined(DLMS_IGNORE_WI_SUN_DIAGNOSTIC) ||                                   \
    !defined(DLMS_IGNORE_RPL_DIAGNOSTIC) || !defined(DLMS_IGNORE_MPL_DIAGNOSTIC) ||                                    \
    !defined(DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP) || !defined(DLMS_IGNORE_SCHC_LPWAN_SETUP) ||                            \
    !defined(DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC) || !defined(DLMS_IGNORE_LORA_WAN_SETUP) ||                             \
    !defined(DLMS_IGNORE_LORA_WAN_DIAGNOSTIC)

static int gxnet_resetParameter(dlmsVARIANT *p)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    gxByteBuffer b;
    unsigned char t;
    int ret;
#endif

    DLMS_DATA_TYPE type = (DLMS_DATA_TYPE)(p->vt & ~DLMS_DATA_TYPE_BYREF);
    if (type == DLMS_DATA_TYPE_INT8 || type == DLMS_DATA_TYPE_UINT8 || type == DLMS_DATA_TYPE_INT16 ||
        type == DLMS_DATA_TYPE_UINT16 || type == DLMS_DATA_TYPE_INT32)
    {
        return var_toInteger(p) == 0;
    }
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)

    if (type != DLMS_DATA_TYPE_OCTET_STRING || p->byteArr == NULL)
    {
        return 0;
    }
    b = *p->byteArr;
    if ((ret = bb_getUInt8(&b, &t)) != 0)
    {
        return 0;
    }
    if (t == DLMS_DATA_TYPE_INT8 || t == DLMS_DATA_TYPE_UINT8)
    {
        unsigned char v;
        return bb_getUInt8(&b, &v) == 0 && v == 0;
    }
    if (t == DLMS_DATA_TYPE_INT16 || t == DLMS_DATA_TYPE_UINT16)
    {
        uint16_t v;
        return bb_getUInt16(&b, &v) == 0 && v == 0;
    }
    if (t == DLMS_DATA_TYPE_INT32)
    {
        uint32_t v;
        return bb_getUInt32(&b, &v) == 0 && v == 0;
    }
    return 0;
#else
    return 0;
#endif
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
int gxnet_invokeWiSunSetup(gxValueEventArg *e)
{
    gxWiSunSetup *object = (gxWiSunSetup *)e->target;
    if (e->index != 1 || !gxnet_resetParameter(&e->parameters))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->joinState = 0;
    return 0;
}
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
int gxnet_invokeWiSunDiagnostic(gxValueEventArg *e)
{
    gxWiSunDiagnostic *object = (gxWiSunDiagnostic *)e->target;
    if (e->index != 1 || !gxnet_resetParameter(&e->parameters))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    bb_clear(&object->systemDescription);
    object->interfaceNumber = 0;
    {
        uint16_t pos;
        gxWiSunInterface *it;
        for (pos = 0; pos != object->interfaceTable.size; ++pos)
        {
            if (arr_getByIndex4(&object->interfaceTable, pos, (void **)&it, sizeof(gxWiSunInterface), 1) == 0)
            {
                gxnet_clearWiSunInterface(it);
            }
        }
        if (arr_isAttached(&object->interfaceTable))
        {
            object->interfaceTable.size = 0;
        }
        else
        {
            arr_clear(&object->interfaceTable);
        }
    }
    return 0;
}
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
int gxnet_invokeRplDiagnostic(gxValueEventArg *e)
{
    gxRplDiagnostic *object = (gxRplDiagnostic *)e->target;
    if (e->index != 1 || !gxnet_resetParameter(&e->parameters))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->rplInstanceId = 0;
    object->dodagVersionNumber = 0;
    object->dodagRank = 0;
    object->grounded = 0;
    object->modeOfOperation = 0;
    object->dodagPreference = 0;
    object->dodagDestinationAdvertisementTriggerSequenceNumber = 0;
    bb_clear(&object->dodagId);
    object->rplInstanceId = 191;
    return 0;
}
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
int gxnet_invokeMplDiagnostic(gxValueEventArg *e)
{
    gxMplDiagnostic *object = (gxMplDiagnostic *)e->target;
    if (e->index != 1 || !gxnet_resetParameter(&e->parameters))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->proactiveForwarding = 0;
    object->z = 0;
    object->timeUnit = 0;
    object->seedEntryLifetime = 0;
    object->dataMessageK = 0;
    object->dataMessageMinimumInterval = 0;
    object->dataMessageMaximumInterval = 0;
    object->dataMessageTimerExpirations = 0;
    object->controlMessageK = 0;
    object->controlMessageMinimumInterval = 0;
    object->controlMessageMaximumInterval = 0;
    object->controlMessageTimerExpirations = 0;
    return 0;
}
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
int gxnet_invokeZigBeeTunnelSetup(gxValueEventArg *e)
{
    (void)e;
    return DLMS_ERROR_CODE_READ_WRITE_DENIED;
}
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
int gxnet_invokeSchcLpwanSetup(gxValueEventArg *e)
{
    (void)e;
    return DLMS_ERROR_CODE_READ_WRITE_DENIED;
}
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
int gxnet_invokeSchcLpwanDiagnostic(gxValueEventArg *e)
{
    gxSchcLpwanDiagnostic *object = (gxSchcLpwanDiagnostic *)e->target;
    if (e->index != 1 || !gxnet_resetParameter(&e->parameters))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->packetsTxCounter = 0;
    object->packetsRxCounter = 0;
    object->fragmentsTxCounter = 0;
    object->fragmentsRxCounter = 0;
    object->ackTxCounter = 0;
    object->ackRxCounter = 0;
    return 0;
}
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
int gxnet_invokeLoRaWanSetup(gxValueEventArg *e)
{
    (void)e;
    return DLMS_ERROR_CODE_READ_WRITE_DENIED;
}
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
int gxnet_invokeLoRaWanDiagnostic(gxValueEventArg *e)
{
    gxLoRaWanDiagnostic *object = (gxLoRaWanDiagnostic *)e->target;
    if (e->index != 1 || !gxnet_resetParameter(&e->parameters))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->outFramesUnconfirmedCounter = 0;
    object->outFramesConfirmedCounter = 0;
    object->inFramesUnconfirmedCounter = 0;
    object->inFramesConfirmedCounter = 0;
    object->inMacCommandCounter = 0;
    object->inMacAnswerErrorCounter = 0;
    object->inMacIgnoredCounter = 0;
    return 0;
}
#endif

#ifndef DLMS_IGNORE_REGISTER_TABLE
static int legacy_captureRegisterCell(dlmsSettings *settings, gxObject *target, unsigned char index,
                                      gxByteBuffer *encoded)
{
    gxValueEventArg e;
    gxValueEventCollection args;
    gxByteBuffer cell;
    unsigned char storage[MAX_CAPTURE_OBJECT_BUFFER_SIZE];
#ifndef DLMS_IGNORE_MALLOC
    gxValueEventArg *events[1];
#endif
    int ret;
    DLMS_ATTRIBUTE_ACCESS access = svr_getAttributeAccess(settings, target, index);
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION < 3
    if (access != DLMS_ACCESS_MODE_READ && access != DLMS_ACCESS_MODE_READ_WRITE &&
        access != DLMS_ACCESS_MODE_AUTHENTICATED_READ && access != DLMS_ACCESS_MODE_AUTHENTICATED_READ_WRITE)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
#else
    if ((access & DLMS_ACCESS_MODE3_READ) == 0)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
#endif
    bb_attach(&cell, storage, 0, sizeof(storage));
    ve_init(&e);
    vec_init(&args);
#ifdef DLMS_IGNORE_MALLOC
    vec_attach(&args, &e, 1, 1);
#else
    events[0] = &e;
    args.data = events;
    args.size = 1;
    args.capacity = 0x81;
#endif
    e.target = target;
    e.index = index;
    e.value.vt = DLMS_DATA_TYPE_OCTET_STRING;
    e.value.byteArr = &cell;
    e.byteArray = 1;
    svr_preRead(settings, &args);
    ret = e.error;
    if (ret == 0 && !e.handled)
    {
        ret = cosem_getValue(settings, &e);
    }
    if (ret == 0)
    {
        svr_postRead(settings, &args);
        ret = e.error;
    }
    if (ret == 0)
    {
        if (e.byteArray && e.value.vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = bb_set(encoded, e.value.byteArr->data, e.value.byteArr->size);
        }
        else
        {
            ret = cosem_setVariant(encoded, &e.value);
        }
    }
    if (e.value.vt != DLMS_DATA_TYPE_OCTET_STRING || e.value.byteArr != &cell)
    {
        var_clear(&e.value);
    }
    return ret;
}
static int legacy_invokeRegisterTable(dlmsServerSettings *settings, gxRegisterTable *object, unsigned char index)
{
    int ret = 0;
    uint16_t pos;
    gxByteBuffer encoded;
    gxObject *target;
    unsigned char ln[6], attribute, count;
#ifdef DLMS_IGNORE_MALLOC
    unsigned char storage[MAX_CAPTURE_OBJECT_BUFFER_SIZE];
#endif
    if (index == 1)
    {
        va_clear(&object->tableCellValues);
        return 0;
    }
    if (index != 2)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if (settings == NULL || object->tableCellDefinition.classId == 0 ||
        object->tableCellDefinition.logicalName[4] != 255 || object->tableCellDefinition.attributeIndex < 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&encoded);
#ifdef DLMS_IGNORE_MALLOC
    bb_attach(&encoded, storage, 0, sizeof(storage));
    if (object->tableCellDefinition.groupEValues.size > va_getCapacity(&object->tableCellValues))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
#endif
    ret = cosem_setArray(&encoded, (uint16_t)object->tableCellDefinition.groupEValues.size);
    memcpy(ln, object->tableCellDefinition.logicalName, 6);
    for (pos = 0; ret == 0 && pos != object->tableCellDefinition.groupEValues.size; ++pos)
    {
        ln[4] = object->tableCellDefinition.groupEValues.data[pos];
        target = NULL;
        ret = oa_findByLN(&settings->base.objects, (DLMS_OBJECT_TYPE)object->tableCellDefinition.classId, ln, &target);
        if (ret != 0)
        {
            break;
        }
        if (target == NULL || target == (gxObject *)object)
        {
            ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
            break;
        }
        count = obj_attributeCount(target);
        attribute = (unsigned char)object->tableCellDefinition.attributeIndex;
        if (attribute > count)
        {
            ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
            break;
        }
        if (attribute == 0)
        {
            ret = cosem_setStructure(&encoded, count);
            for (attribute = 1; ret == 0 && attribute <= count; ++attribute)
            {
                ret = legacy_captureRegisterCell(&settings->base, target, attribute, &encoded);
            }
        }
        else
        {
            ret = legacy_captureRegisterCell(&settings->base, target, attribute, &encoded);
        }
    }
    if (ret == 0)
    {
        ret = legacy_readRegisterTable(object, 2, &encoded);
    }
    bb_clear(&encoded);
    return ret;
}
#endif /*DLMS_IGNORE_REGISTER_TABLE */

#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
int invoke_G3PlcMacLayerCounters(gxG3PlcMacLayerCounters *object, unsigned char index)
{
    if (index != 1)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->txDataPacketCount = 0;
    object->rxDataPacketCount = 0;
    object->txCmdPacketCount = 0;
    object->rxCmdPacketCount = 0;
    object->cSMAFailCount = 0;
    object->cSMANoAckCount = 0;
    object->badCrcCount = 0;
    object->txDataBroadcastCount = 0;
    object->rxDataBroadcastCount = 0;
    return 0;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
int invoke_MbusDiagnostic(gxMbusDiagnostic *object, unsigned char index)
{
    if (index != 1)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->receivedSignalStrength = 0;
    object->transmissions = 0;
    object->receivedFrames = 0;
    object->failedReceivedFrames = 0;
    object->captureTime.attributeId = 0;
    time_clear(&object->captureTime.timeStamp);
    object->captureTime.timeStamp.skip =
        (DATETIME_SKIPS)(DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY | DATETIME_SKIPS_DAYOFWEEK |
                         DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MS |
                         DATETIME_SKIPS_DEVITATION | DATETIME_SKIPS_STATUS);
    return 0;
}
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */

#ifndef DLMS_IGNORE_ACCOUNT
int invoke_Account(dlmsServerSettings *settings, gxAccount *object, unsigned char index)
{
    if (index != 1 && index != 2)
    {
        /* Resetting meter-specific account state is handled by svr_preAction. */
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
#ifdef DLMS_IGNORE_CLOCK
    /* A host without a clock supplies transitions through svr_preAction. */
    (void)settings;
    (void)object;
    return DLMS_ERROR_CODE_READ_WRITE_DENIED;
#else
    if (settings == NULL || settings->defaultClock == NULL)
    {
        return DLMS_ERROR_CODE_HARDWARE_FAULT;
    }
    if (index == 1)
    {
        object->accountStatus = DLMS_ACCOUNT_STATUS_ACTIVE;
        object->accountActivationTime = settings->defaultClock->time;
    }
    else if (index == 2)
    {
        object->accountStatus = DLMS_ACCOUNT_STATUS_CLOSED;
        object->accountClosureTime = settings->defaultClock->time;
    }
    return 0;
#endif /*DLMS_IGNORE_CLOCK */
}
#endif /*DLMS_IGNORE_ACCOUNT */

#ifndef DLMS_IGNORE_SCHEDULE
static int schedule_readTime(gxByteBuffer *data, gxtime *value, unsigned char isDate)
{
    gxByteBuffer octets;
    unsigned char bytes[7], length = isDate ? 5 : 4;
    int ret;
    if (data->position >= data->size)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (data->data[data->position] == DLMS_DATA_TYPE_OCTET_STRING)
    {
        return isDate ? cosem_getDateFromOctetString(data, value) : cosem_getTimeFromOctetString(data, value);
    }
    if (data->data[data->position] != (isDate ? DLMS_DATA_TYPE_DATE : DLMS_DATA_TYPE_TIME) ||
        bb_available(data) < (uint16_t)(length + 1))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    bytes[0] = DLMS_DATA_TYPE_OCTET_STRING;
    bytes[1] = length;
    memcpy(bytes + 2, data->data + data->position + 1, length);
    bb_attach(&octets, bytes, length + 2, sizeof(bytes));
    ret = isDate ? cosem_getDateFromOctetString(&octets, value) : cosem_getTimeFromOctetString(&octets, value);
    if (ret == 0)
    {
        data->position += length + 1;
    }
    return ret;
}
/* Parse into a temporary entry before touching the live schedule. Special-day
 * bits initially borrow the request, then are copied to the destination. */
static int schedule_readEntry(dlmsSettings *settings, gxByteBuffer *data, gxScheduleEntry *entry)
{
    int ret;
    unsigned char ln[6], tag;
    uint16_t count, bytes;
    uint32_t weekdays, position;
    memset(entry, 0, sizeof(*entry));
    if ((ret = cosem_checkStructure(data, 10)) != 0 || (ret = cosem_getUInt16(data, &entry->index)) != 0 ||
        (ret = cosem_getBoolean(data, &entry->enable)) != 0 || (ret = cosem_getOctetString2(data, ln, 6, &count)) != 0)
    {
        return ret;
    }
    if (count != 6)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, ln, (gxObject **)&entry->scriptTable)) !=
        0)
    {
        return ret;
    }
    if (entry->scriptTable == NULL)
    {
        return DLMS_ERROR_CODE_UNDEFINED_OBJECT;
    }
#else
    (void)settings;
    return DLMS_ERROR_CODE_UNDEFINED_OBJECT;
#endif
#else
    (void)settings;
    memcpy(entry->logicalName, ln, 6);
#endif
    if ((ret = cosem_getUInt16(data, &entry->scriptSelector)) != 0 ||
        (ret = schedule_readTime(data, &entry->switchTime, 0)) != 0 ||
        (ret = cosem_getUInt16(data, &entry->validityWindow)) != 0)
    {
        return ret;
    }
    position = data->position;
    if ((ret = bb_getUInt8(data, &tag)) != 0 || (ret = hlp_getObjectCount2(data, &count)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_BIT_STRING || count != 7)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    data->position = position;
    if ((ret = cosem_getIntegerFromBitString(data, &weekdays)) != 0)
    {
        return ret;
    }
    if (weekdays > 127)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    entry->execWeekdays = (DLMS_WEEKDAYS)weekdays;
    if ((ret = bb_getUInt8(data, &tag)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_BIT_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(data, &count)) != 0)
    {
        return ret;
    }
    if (count > 0x7FFF)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    bytes = ba_getByteCount(count);
    if (bytes > data->size - data->position)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    ba_attach(&entry->execSpecDays, data->data + data->position, count, count);
    data->position += bytes;
    if ((ret = schedule_readTime(data, &entry->beginDate, 1)) != 0 ||
        (ret = schedule_readTime(data, &entry->endDate, 1)) != 0)
    {
        return ret;
    }
    return data->position == data->size ? 0 : DLMS_ERROR_CODE_UNMATCH_TYPE;
}

/* Rotate removed storage to the unused tail so attached bit buffers survive. */
static void schedule_remove(gxArray *entries, uint16_t index)
{
    uint16_t pos;
#ifdef DLMS_IGNORE_MALLOC
    gxScheduleEntry removed = ((gxScheduleEntry *)entries->data)[index];
    for (pos = index + 1; pos < entries->size; ++pos)
    {
        ((gxScheduleEntry *)entries->data)[pos - 1] = ((gxScheduleEntry *)entries->data)[pos];
    }
    removed.execSpecDays.size = 0;
    ((gxScheduleEntry *)entries->data)[entries->size - 1] = removed;
#else
    gxScheduleEntry *removed = (gxScheduleEntry *)entries->data[index];
    for (pos = index + 1; pos < entries->size; ++pos)
    {
        entries->data[pos - 1] = entries->data[pos];
    }
    if (arr_isAttached(entries))
    {
        entries->data[entries->size - 1] = removed;
    }
    else
    {
        ba_clear(&removed->execSpecDays);
        gxfree(removed);
    }
#endif
    --entries->size;
}

static int invoke_Schedule(dlmsServerSettings *settings, gxValueEventArg *e)
{
    gxSchedule *object = (gxSchedule *)e->target;
    gxByteBuffer data, encoded;
    gxScheduleEntry parsed, *entry, *destination = NULL;
    bitArray bits;
    int ret = 0;
    uint16_t pos, found, range[4], count;
    BYTE_BUFFER_INIT(&encoded);
    if (e->parameters.vt == DLMS_DATA_TYPE_OCTET_STRING && e->parameters.byteArr != NULL)
    {
        data = *e->parameters.byteArr;
    }
#ifndef DLMS_IGNORE_MALLOC
    else if ((ret = dlms_setData(&encoded, e->parameters.vt, &e->parameters)) == 0)
    {
        data = encoded;
    }
#endif
    else
    {
        bb_clear(&encoded);
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (ret != 0)
    {
        bb_clear(&encoded);
        return ret;
    }
    /* Verify live array storage before any mutation. */
    for (pos = 0; pos < object->entries.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->entries, pos, (void **)&entry, sizeof(*entry))) != 0 || entry == NULL)
        {
            bb_clear(&encoded);
            return ret != 0 ? ret : DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    if (e->index == 2)
    {
        if ((ret = schedule_readEntry(&settings->base, &data, &parsed)) != 0)
        {
            goto done;
        }
        found = object->entries.size;
        for (pos = 0; pos < object->entries.size; ++pos)
        {
            arr_getByIndex2(&object->entries, pos, (void **)&entry, sizeof(*entry));
            if (entry->index == parsed.index)
            {
                found = pos;
                destination = entry;
                break;
            }
        }
        if (destination == NULL)
        {
#ifdef DLMS_IGNORE_MALLOC
            if (object->entries.size >= arr_getCapacity(&object->entries))
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                goto done;
            }
            destination = &((gxScheduleEntry *)object->entries.data)[object->entries.size];
#else
            if (arr_isAttached(&object->entries))
            {
                if (object->entries.size >= arr_getCapacity(&object->entries) ||
                    object->entries.data[object->entries.size] == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    goto done;
                }
                destination = (gxScheduleEntry *)object->entries.data[object->entries.size];
            }
            else
            {
                if ((ret = arr_capacity(&object->entries, object->entries.size + 1)) != 0)
                {
                    goto done;
                }
                destination = (gxScheduleEntry *)gxmalloc(sizeof(*destination));
                if (destination == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    goto done;
                }
                memset(destination, 0, sizeof(*destination));
            }
#endif
        }
        bits = destination->execSpecDays;
#if defined(DLMS_IGNORE_MALLOC)
        if (parsed.execSpecDays.size > ba_getCapacity(&bits))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            goto done;
        }
#else
        if (ba_isAttached(&bits))
        {
            if (parsed.execSpecDays.size > ba_getCapacity(&bits))
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                goto done;
            }
        }
        else
        {
            ba_init(&bits);
            if ((ret = ba_copy(&bits, parsed.execSpecDays.data, parsed.execSpecDays.size)) != 0)
            {
                if (found == object->entries.size && !arr_isAttached(&object->entries))
                {
                    gxfree(destination);
                }
                goto done;
            }
        }
#endif
        if (ba_isAttached(&bits)
#ifdef DLMS_IGNORE_MALLOC
            || 1
#endif
        )
        {
            if (parsed.execSpecDays.size != 0)
            {
                memmove(bits.data, parsed.execSpecDays.data, ba_getByteCount(parsed.execSpecDays.size));
            }
            bits.size = parsed.execSpecDays.size;
        }
#ifndef DLMS_IGNORE_MALLOC
        if (!ba_isAttached(&destination->execSpecDays))
        {
            ba_clear(&destination->execSpecDays);
        }
#endif
        parsed.execSpecDays = bits;
        *destination = parsed;
        if (found < object->entries.size)
        {
#ifdef DLMS_IGNORE_MALLOC
            for (pos = found + 1; pos < object->entries.size; ++pos)
            {
                ((gxScheduleEntry *)object->entries.data)[pos - 1] = ((gxScheduleEntry *)object->entries.data)[pos];
            }
            ((gxScheduleEntry *)object->entries.data)[object->entries.size - 1] = parsed;
#else
            for (pos = found + 1; pos < object->entries.size; ++pos)
            {
                object->entries.data[pos - 1] = object->entries.data[pos];
            }
            object->entries.data[object->entries.size - 1] = destination;
#endif
        }
        else
        {
#ifndef DLMS_IGNORE_MALLOC
            object->entries.data[object->entries.size] = destination;
#endif
            ++object->entries.size;
        }
    }
    else
    {
        count = e->index == 1 ? 4 : 2;
        if ((ret = cosem_checkStructure(&data, count)) != 0)
        {
            goto done;
        }
        for (pos = 0; pos < count; ++pos)
        {
            if ((ret = cosem_getUInt16(&data, &range[pos])) != 0)
            {
                goto done;
            }
        }
        if (data.position != data.size)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            goto done;
        }
        for (pos = 0; pos < object->entries.size;)
        {
            arr_getByIndex2(&object->entries, pos, (void **)&entry, sizeof(*entry));
            if (e->index == 1)
            {
                if (entry->index != 0)
                {
                    if (entry->index >= range[0] && entry->index <= range[1])
                    {
                        entry->enable = 0;
                    }
                    if (entry->index >= range[2] && entry->index <= range[3])
                    {
                        entry->enable = 1;
                    }
                }
            }
            else if (entry->index >= range[0] && entry->index <= range[1])
            {
                schedule_remove(&object->entries, pos);
                continue;
            }
            ++pos;
        }
    }
done:
    bb_clear(&encoded);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
static int invoke_ParameterMonitor(dlmsServerSettings *settings, gxValueEventArg *e)
{
    gxParameterMonitor *object = (gxParameterMonitor *)e->target;
    gxByteBuffer data, encoded;
    gxTarget parsed, *row = NULL;
    uint16_t type, length, pos, found;
    signed char attribute;
    unsigned char ln[6];
    int ret = 0;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    gxKey *key = NULL;
#endif
#if !defined(DLMS_IGNORE_OBJECT_POINTERS) || (!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES))
    gxObject *target = NULL;
#ifndef DLMS_IGNORE_MALLOC
    unsigned char created = 0;
#endif
#endif
    (void)settings;
    memset(&parsed, 0, sizeof(parsed));
    BYTE_BUFFER_INIT(&encoded);
    if (e->parameters.vt == DLMS_DATA_TYPE_OCTET_STRING && e->parameters.byteArr != NULL)
    {
        data = *e->parameters.byteArr;
    }
#ifndef DLMS_IGNORE_MALLOC
    else if ((ret = dlms_setData(&encoded, e->parameters.vt, &e->parameters)) == 0)
    {
        data = encoded;
    }
#endif
    else
    {
        bb_clear(&encoded);
        return ret != 0 ? ret : DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (ret != 0)
    {
        goto monitor_done;
    }
    if ((ret = cosem_checkStructure(&data, 3)) != 0 || (ret = cosem_getUInt16(&data, &type)) != 0 ||
        (ret = cosem_getOctetString2(&data, ln, 6, &length)) != 0 || (ret = cosem_getInt8(&data, &attribute)) != 0)
    {
        goto monitor_done;
    }
    if (length != 6 || attribute < 0 || data.position != data.size)
    {
        ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
        goto monitor_done;
    }
    parsed.attributeIndex = attribute;
    found = object->parameters.size;
    for (pos = 0; pos < object->parameters.size; ++pos)
    {
        uint16_t rowType;
        unsigned char *rowLn;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if ((ret = arr_getByIndex(&object->parameters, pos, (void **)&key)) != 0)
        {
            goto monitor_done;
        }
        if (key == NULL || key->key == NULL || key->value == NULL)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            goto monitor_done;
        }
        row = (gxTarget *)key->value;
        rowType = ((gxObject *)key->key)->objectType;
        rowLn = ((gxObject *)key->key)->logicalName;
#else
        if ((ret = arr_getByIndex2(&object->parameters, pos, (void **)&row, sizeof(*row))) != 0)
        {
            goto monitor_done;
        }
        if (row == NULL)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            goto monitor_done;
        }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
        rowType = row->objectType;
        rowLn = row->logicalName;
#else
        if (row->target == NULL)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            goto monitor_done;
        }
        rowType = row->target->objectType;
        rowLn = row->target->logicalName;
#endif
#endif
        if (found == object->parameters.size && rowType == type && memcmp(rowLn, ln, 6) == 0 &&
            row->attributeIndex == attribute)
        {
            found = pos;
        }
    }
    if (e->index == 2)
    {
        if (found < object->parameters.size)
        {
#ifdef DLMS_IGNORE_MALLOC
            gxTarget saved = ((gxTarget *)object->parameters.data)[found];
            memmove(&((gxTarget *)object->parameters.data)[found], &((gxTarget *)object->parameters.data)[found + 1],
                    (object->parameters.size - found - 1) * sizeof(gxTarget));
            ((gxTarget *)object->parameters.data)[object->parameters.size - 1] = saved;
#else
            void *saved = object->parameters.data[found];
            memmove(object->parameters.data + found, object->parameters.data + found + 1,
                    (object->parameters.size - found - 1) * sizeof(void *));
            if (arr_isAttached(&object->parameters))
            {
                object->parameters.data[object->parameters.size - 1] = saved;
            }
            else
            {
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
                gxfree(((gxKey *)saved)->value);
#endif
                gxfree(saved);
            }
#endif
            --object->parameters.size;
        }
        goto monitor_done;
    }
    /* Reserve the destination before creating missing reference objects. */
    if (found == object->parameters.size)
    {
        if (arr_isAttached(&object->parameters) && object->parameters.size >= arr_getCapacity(&object->parameters))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            goto monitor_done;
        }
#ifdef DLMS_IGNORE_MALLOC
        if (object->parameters.size >= arr_getCapacity(&object->parameters))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            goto monitor_done;
        }
#else
        if (!arr_isAttached(&object->parameters) &&
            (ret = arr_capacity(&object->parameters, object->parameters.size + 1)) != 0)
        {
            goto monitor_done;
        }
#endif
    }
#if !defined(DLMS_IGNORE_OBJECT_POINTERS) || (!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES))
    if ((ret = oa_findByLN(&settings->base.objects, (DLMS_OBJECT_TYPE)type, ln, &target)) != 0)
    {
        goto monitor_done;
    }
    if (target == NULL &&
        (ret = oa_findByLN(&settings->base.releasedObjects, (DLMS_OBJECT_TYPE)type, ln, &target)) != 0)
    {
        goto monitor_done;
    }
    if (target == NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
        goto monitor_done;
#else
        if ((ret = cosem_createObject((DLMS_OBJECT_TYPE)type, &target)) != 0)
        {
            goto monitor_done;
        }
        memcpy(target->logicalName, ln, 6);
        created = 1;
#endif
    }
#endif
#ifdef DLMS_IGNORE_OBJECT_POINTERS
    parsed.objectType = type;
    memcpy(parsed.logicalName, ln, 6);
#elif defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    parsed.target = target;
#endif
#ifdef DLMS_IGNORE_MALLOC
    row = &((gxTarget *)object->parameters.data)[found];
#else
    if (found < object->parameters.size || arr_isAttached(&object->parameters))
    {
        if (object->parameters.data[found] == NULL)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            goto monitor_done;
        }
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
        row = (gxTarget *)object->parameters.data[found];
#else
        key = (gxKey *)object->parameters.data[found];
        row = (gxTarget *)key->value;
        if (row == NULL)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            goto monitor_done;
        }
#endif
    }
    else
    {
        row = (gxTarget *)gxmalloc(sizeof(*row));
        if (row == NULL)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            goto monitor_done;
        }
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
        key = (gxKey *)gxmalloc(sizeof(*key));
        if (key == NULL)
        {
            gxfree(row);
            row = NULL;
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            goto monitor_done;
        }
        key->value = row;
#endif
    }
#endif
#if !defined(DLMS_IGNORE_MALLOC) && (!defined(DLMS_IGNORE_OBJECT_POINTERS) || !defined(DLMS_COSEM_EXACT_DATA_TYPES))
    if (created && (ret = oa_push(&settings->base.releasedObjects, target)) != 0)
    {
        if (found == object->parameters.size && !arr_isAttached(&object->parameters))
        {
            gxfree(row);
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
            gxfree(key);
#endif
        }
        goto monitor_done;
    }
    created = 0;
#endif
    *row = parsed;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    key->key = target;
#endif
    if (found < object->parameters.size)
    {
#ifdef DLMS_IGNORE_MALLOC
        memmove(&((gxTarget *)object->parameters.data)[found], &((gxTarget *)object->parameters.data)[found + 1],
                (object->parameters.size - found - 1) * sizeof(gxTarget));
        ((gxTarget *)object->parameters.data)[object->parameters.size - 1] = parsed;
#else
        void *saved = object->parameters.data[found];
        memmove(object->parameters.data + found, object->parameters.data + found + 1,
                (object->parameters.size - found - 1) * sizeof(void *));
        object->parameters.data[object->parameters.size - 1] = saved;
#endif
    }
    else
    {
#ifndef DLMS_IGNORE_MALLOC
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
        object->parameters.data[object->parameters.size] = row;
#else
        object->parameters.data[object->parameters.size] = key;
#endif
#endif
        ++object->parameters.size;
    }
monitor_done:
#if !defined(DLMS_IGNORE_MALLOC) && (!defined(DLMS_IGNORE_OBJECT_POINTERS) || !defined(DLMS_COSEM_EXACT_DATA_TYPES))
    if (created)
    {
        obj_clear(target);
        gxfree(target);
    }
#endif
    bb_clear(&encoded);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
int invoke_CommunicationPortProtection(gxCommunicationPortProtection *object, unsigned char index)
{
    if (index != 1)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    object->failedAttempts = 0;
    if (object->protectionMode == DLMS_PROTECTION_MODE_LOCKED_ON_FAILED_ATTEMPTS)
    {
        object->protectionStatus = DLMS_PROTECTION_STATUS_UNLOCKED;
    }
    return 0;
}
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_ARBITRATOR
/* Validate every configured cell before either request replacement or reset.
 * Each representable actor contributes at most 65535, so a uint32_t sum cannot
 * overflow with the unsigned-eight-bit actor index used by this class. */
static int invoke_arbitrator_validate(gxArbitrator *object)
{
    uint16_t actor, column;
    bitArray *permissions, *requests;
    gxActionItem *action;
    dlmsVARIANT *row, *cell;
    int ret;
    if (object == NULL || object->actions.size > 255 || object->permissionsTable.size > 255 ||
        object->permissionsTable.size != object->weightingsTable.size ||
        object->permissionsTable.size != object->mostRecentRequestsTable.size ||
        (object->actions.size != 0 && object->actions.data == NULL) ||
        (object->permissionsTable.size != 0 &&
         (object->permissionsTable.data == NULL || object->weightingsTable.data == NULL ||
          object->mostRecentRequestsTable.data == NULL)) ||
        object->actions.size > arr_getCapacity(&object->actions) ||
        object->permissionsTable.size > arr_getCapacity(&object->permissionsTable) ||
        object->weightingsTable.size > arr_getCapacity(&object->weightingsTable) ||
        object->mostRecentRequestsTable.size > arr_getCapacity(&object->mostRecentRequestsTable))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    for (column = 0; column < object->actions.size; ++column)
    {
        ret = arr_getByIndex2(&object->actions, column, (void **)&action, sizeof(gxActionItem));
        if (ret != 0 || action == NULL)
        {
            return ret != 0 ? ret : DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    for (actor = 0; actor < object->permissionsTable.size; ++actor)
    {
        if ((ret = arr_getByIndex2(&object->permissionsTable, actor, (void **)&permissions, sizeof(bitArray))) != 0 ||
            (ret = arr_getByIndex2(&object->mostRecentRequestsTable, actor, (void **)&requests, sizeof(bitArray))) != 0 ||
            (ret = arr_getByIndex2(&object->weightingsTable, actor, (void **)&row, sizeof(dlmsVARIANT))) != 0)
        {
            return ret;
        }
        if (permissions == NULL || requests == NULL || permissions->size != object->actions.size ||
            requests->size != object->actions.size || ba_getCapacity(permissions) < permissions->size ||
            ba_getCapacity(requests) < requests->size ||
            (object->actions.size != 0 && (permissions->data == NULL || requests->data == NULL)))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (row == NULL || (row->vt & ~DLMS_DATA_TYPE_BYREF) != DLMS_DATA_TYPE_ARRAY ||
            row->Arr == NULL || row->Arr->size != object->actions.size ||
            (row->Arr->size != 0 && row->Arr->data == NULL) ||
            row->Arr->size > va_getCapacity(row->Arr))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        for (column = 0; column < object->actions.size; ++column)
        {
            ret = va_getByIndex(row->Arr, column, &cell);
            if (ret != 0)
            {
                return ret;
            }
            if (cell == NULL || (cell->vt & ~DLMS_DATA_TYPE_BYREF) != DLMS_DATA_TYPE_UINT16 ||
                ((cell->vt & DLMS_DATA_TYPE_BYREF) != 0 && cell->pVal == NULL))
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
        }
    }
    return 0;
}

static int invoke_arbitrator_request(dlmsVARIANT *value, unsigned char *actor, bitArray *request)
{
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    {
        gxByteBuffer data;
        unsigned char type;
        uint16_t size;
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING || value->byteArr == NULL ||
            value->byteArr->position > value->byteArr->size ||
            value->byteArr->size > bb_getCapacity(value->byteArr) ||
            (value->byteArr->size != 0 && value->byteArr->data == NULL))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        data = *value->byteArr;
        if ((ret = cosem_checkStructure(&data, 2)) != 0 || (ret = cosem_getUInt8(&data, actor)) != 0 ||
            (ret = bb_getUInt8(&data, &type)) != 0)
        {
            return ret;
        }
        if (type != DLMS_DATA_TYPE_BIT_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = hlp_getObjectCount2(&data, &size)) != 0)
        {
            return ret;
        }
        if (size > 255 || ba_getByteCount(size) != data.size - data.position)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ba_attach(request, data.data + data.position, size, size);
    }
#else
    {
        dlmsVARIANT *first, *second;
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL || value->Arr->size != 2 ||
            value->Arr->data == NULL || va_getCapacity(value->Arr) < 2)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = va_getByIndex(value->Arr, 0, &first)) != 0 || (ret = va_getByIndex(value->Arr, 1, &second)) != 0)
        {
            return ret;
        }
        if (first == NULL || second == NULL || first->vt != DLMS_DATA_TYPE_UINT8 ||
            second->vt != DLMS_DATA_TYPE_BIT_STRING || second->bitArr == NULL)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        *actor = first->bVal;
        *request = *second->bitArr;
        if (request->size > 255 || ba_getCapacity(request) < request->size ||
            (request->size != 0 && request->data == NULL))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
#endif
    return 0;
}

static int invoke_arbitrator_update(gxArbitrator *object, unsigned char index, dlmsVARIANT *value,
                                    unsigned char *outcome)
{
    uint16_t actor, column, byte;
    unsigned char requested_actor, bit, winner = 0, tied = 0;
    uint32_t total, maximum = 0;
    bitArray input, *permissions, *requests;
    dlmsVARIANT *row, *cell;
    int ret;
    if (index != 1 && index != 2)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    ret = invoke_arbitrator_validate(object);
    if (ret != 0)
    {
        return ret;
    }
    if (index == 2)
    {
        for (actor = 0; actor < object->permissionsTable.size; ++actor)
        {
            arr_getByIndex2(&object->permissionsTable, actor, (void **)&permissions, sizeof(bitArray));
            arr_getByIndex2(&object->mostRecentRequestsTable, actor, (void **)&requests, sizeof(bitArray));
            if (object->actions.size != 0)
            {
                memset(permissions->data, 0, ba_getByteCount(permissions->size));
                memset(requests->data, 0, ba_getByteCount(requests->size));
            }
            arr_getByIndex2(&object->weightingsTable, actor, (void **)&row, sizeof(dlmsVARIANT));
            for (column = 0; column < row->Arr->size; ++column)
            {
                va_getByIndex(row->Arr, column, &cell);
                if ((cell->vt & DLMS_DATA_TYPE_BYREF) != 0)
                {
                    *cell->puiVal = 0;
                }
                else
                {
                    cell->uiVal = 0;
                }
            }
        }
        object->lastOutcome = 0;
        *outcome = 0;
        return 0;
    }
    if ((ret = invoke_arbitrator_request(value, &requested_actor, &input)) != 0)
    {
        return ret;
    }
    if (requested_actor == 0 || requested_actor > object->permissionsTable.size ||
        input.size != object->actions.size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    actor = (uint16_t)(requested_actor - 1);
    arr_getByIndex2(&object->permissionsTable, actor, (void **)&permissions, sizeof(bitArray));
    arr_getByIndex2(&object->mostRecentRequestsTable, actor, (void **)&requests, sizeof(bitArray));
    for (byte = 0; byte < ba_getByteCount(input.size); ++byte)
    {
        requests->data[byte] = (unsigned char)(input.data[byte] & permissions->data[byte]);
    }
    if ((input.size & 7) != 0)
    {
        requests->data[ba_getByteCount(input.size) - 1] &= (unsigned char)(0xFF << (8 - (input.size & 7)));
    }
    for (column = 0; column < object->actions.size; ++column)
    {
        total = 0;
        for (actor = 0; actor < object->mostRecentRequestsTable.size; ++actor)
        {
            arr_getByIndex2(&object->mostRecentRequestsTable, actor, (void **)&requests, sizeof(bitArray));
            ba_getByIndex(requests, column, &bit);
            if (bit != 0)
            {
                arr_getByIndex2(&object->weightingsTable, actor, (void **)&row, sizeof(dlmsVARIANT));
                va_getByIndex(row->Arr, column, &cell);
                total += (GX_GET_UINT16((*cell)));
            }
        }
        if (total > maximum)
        {
            maximum = total;
            winner = (unsigned char)(column + 1);
            tied = 0;
        }
        else if (total == maximum)
        {
            tied = 1;
        }
    }
    *outcome = maximum != 0 && !tied ? winner : 0;
    return 0;
}

/** Legacy reference-model action handler; it performs no application I/O. */
int invoke_Arbitrator(gxArbitrator *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char outcome;
    int ret = invoke_arbitrator_update(object, index, value, &outcome);
    if (ret == 0 && outcome != 0)
    {
        object->lastOutcome = outcome;
    }
    return ret;
}

static int invoke_arbitrator_script(dlmsServerSettings *settings, gxValueEventArg *source, gxActionItem *action)
{
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    gxValueEventArg event;
    gxValueEventCollection args;
#ifndef DLMS_IGNORE_MALLOC
    gxValueEventArg *reference;
#endif
    gxObject *target;
    int ret;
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
#ifdef DLMS_WELMEC
    if ((ret = svr_checkObjectScope(&settings->base, target)) != 0)
    {
        return ret;
    }
#endif
    ve_init(&event);
    event.target = target;
    event.index = 1;
    event.action = 1;
    event.internal = source->internal;
    ret = var_setUInt16(&event.parameters, action->scriptSelector);
    vec_init(&args);
#ifdef DLMS_IGNORE_MALLOC
    vec_attach(&args, &event, 1, 1);
#else
    reference = &event;
    args.data = &reference;
    args.capacity = 0x81;
    args.size = 1;
#endif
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
#else
    (void)settings;
    (void)source;
    return action->scriptSelector == 0 ? 0 : DLMS_ERROR_CODE_READ_WRITE_DENIED;
#endif
}

int cosem_invokeArbitrator(dlmsServerSettings *settings, gxValueEventArg *event)
{
    unsigned char outcome;
    gxArbitrator *object;
    gxActionItem *action;
    int ret;
#ifdef DLMS_WELMEC
    unsigned char previous;
#endif
    if (settings == NULL || event == NULL || event->target == NULL ||
        event->target->objectType != DLMS_OBJECT_TYPE_ARBITRATOR)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    object = (gxArbitrator *)event->target;
#ifdef DLMS_WELMEC
    if ((ret = svr_enterObjectScope(&settings->base, event->target, &previous)) != 0)
    {
        return ret;
    }
#endif
    ret = invoke_arbitrator_update(object, event->index, &event->parameters, &outcome);
    if (ret == 0 && outcome != 0)
    {
        ret = arr_getByIndex2(&object->actions, outcome - 1, (void **)&action, sizeof(gxActionItem));
        if (ret == 0)
        {
            ret = invoke_arbitrator_script(settings, event, action);
        }
        if (ret == 0)
        {
            object->lastOutcome = outcome;
        }
    }
#ifdef DLMS_WELMEC
    settings->base.welmecExecutionScope = previous;
#endif
    return ret;
}
#endif /*DLMS_IGNORE_ARBITRATOR */

int cosem_invoke(dlmsServerSettings *settings, gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
#ifdef DLMS_WELMEC
    if ((ret = svr_checkObjectScope(&settings->base, e->target)) != 0)
    {
        return ret;
    }
#endif
    /*If invoke index is invalid. */
    if (e->index < 1 || e->index > obj_methodCount(e->target))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (e->target->objectType)
    {
#if !(defined(DLMS_IGNORE_AUTO_CONNECT) && defined(DLMS_IGNORE_IP4_SETUP) && defined(DLMS_IGNORE_MBUS_CLIENT) &&       \
      defined(DLMS_IGNORE_SFSK_ACTIVE_INITIATOR) && defined(DLMS_IGNORE_SFSK_MAC_COUNTERS) &&                          \
      defined(DLMS_IGNORE_PUSH_SETUP))
#ifndef DLMS_IGNORE_AUTO_CONNECT
    case DLMS_OBJECT_TYPE_AUTO_CONNECT:
#endif /*DLMS_IGNORE_AUTO_CONNECT */
#ifndef DLMS_IGNORE_IP4_SETUP
    case DLMS_OBJECT_TYPE_IP4_SETUP:
#endif /*DLMS_IGNORE_IP4_SETUP */
#ifndef DLMS_IGNORE_MBUS_CLIENT
    case DLMS_OBJECT_TYPE_MBUS_CLIENT:
#endif /*DLMS_IGNORE_MBUS_CLIENT */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    case DLMS_OBJECT_TYPE_SFSK_ACTIVE_INITIATOR:
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_SFSK_MAC_COUNTERS:
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PUSH_SETUP
    case DLMS_OBJECT_TYPE_PUSH_SETUP:
#endif /*DLMS_IGNORE_PUSH_SETUP */
        /* These actions need application I/O through svr_preAction. */
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
#endif
#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
        ret = invoke_CommunicationPortProtection((gxCommunicationPortProtection *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */
#ifndef DLMS_IGNORE_ARBITRATOR
    case DLMS_OBJECT_TYPE_ARBITRATOR:
        ret = cosem_invokeArbitrator(settings, e);
        break;
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_SCHEDULE
    case DLMS_OBJECT_TYPE_SCHEDULE:
        ret = invoke_Schedule(settings, e);
        break;
#endif
#ifndef DLMS_IGNORE_PARAMETER_MONITOR
    case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
        ret = invoke_ParameterMonitor(settings, e);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
        ret = invoke_G3PlcMacLayerCounters((gxG3PlcMacLayerCounters *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
        ret = invoke_MbusDiagnostic((gxMbusDiagnostic *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */
#ifndef DLMS_IGNORE_ACCOUNT
    case DLMS_OBJECT_TYPE_ACCOUNT:
        ret = invoke_Account(settings, (gxAccount *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_ACCOUNT */
#ifndef DLMS_IGNORE_DATA_PROTECTION
    case DLMS_OBJECT_TYPE_DATA_PROTECTION:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
#endif /*DLMS_IGNORE_DATA_PROTECTION */
#ifndef DLMS_IGNORE_REGISTER_TABLE
    case DLMS_OBJECT_TYPE_REGISTER_TABLE:
        ret = legacy_invokeRegisterTable(settings, (gxRegisterTable *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_REGISTER_TABLE */

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
        ret = gxnet_invokeWiSunSetup(e);
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
        ret = gxnet_invokeWiSunDiagnostic(e);
        break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
        ret = gxnet_invokeRplDiagnostic(e);
        break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
        ret = gxnet_invokeMplDiagnostic(e);
        break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
        ret = gxnet_invokeZigBeeTunnelSetup(e);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
        ret = gxnet_invokeSchcLpwanSetup(e);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
        ret = gxnet_invokeSchcLpwanDiagnostic(e);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
        ret = gxnet_invokeLoRaWanSetup(e);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
        ret = gxnet_invokeLoRaWanDiagnostic(e);
        break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS:
        ret = invoke_IsoIec14908Status((gxIsoIec14908Status *)e->target, e);
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC:
        ret = invoke_IsoIec14908Diagnostic((gxIsoIec14908Diagnostic *)e->target, e);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS:
        ret = invoke_G3PlcHybridRfMacLayerCounters((gxG3PlcHybridRfMacLayerCounters *)e->target, e);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP:
        ret = invoke_G3PlcHybridRfMacSetup((gxG3PlcHybridRfMacSetup *)e->target, e);
        break;
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
        /* Physical sampling is supplied by svr_preAction. */
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_ATTESTATION
    case DLMS_OBJECT_TYPE_ATTESTATION:
        /* Secure token generation is supplied by svr_preAction. */
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
#endif /*DLMS_IGNORE_ATTESTATION */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
        ret = var_copy(&((gxSensorManager *)e->target)->rawValue, &((gxSensorManager *)e->target)->defaultRawValue);
#ifndef DLMS_IGNORE_CLOCK
        if (ret == 0 && settings->defaultClock != NULL)
        {
            ((gxSensorManager *)e->target)->captureTime = settings->defaultClock->time;
        }
#endif
        break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */

#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
#endif

#ifndef DLMS_IGNORE_REGISTER
    case DLMS_OBJECT_TYPE_REGISTER:
        ret = invoke_Register((gxRegister *)e->target, e);
        break;
#endif /*DLMS_IGNORE_REGISTER */
#ifndef DLMS_IGNORE_CLOCK
    case DLMS_OBJECT_TYPE_CLOCK:
        ret = invoke_Clock((gxClock *)e->target, e->index, &e->parameters);
        break;
#endif /*DLMS_IGNORE_CLOCK */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
    case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
        ret = invoke_ExtendedRegister(settings, (gxExtendedRegister *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
    case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
        ret = invoke_DemandRegister(settings, (gxDemandRegister *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_DEMAND_REGISTER */
#ifndef DLMS_IGNORE_PROFILE_GENERIC
    case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
        ret = invoke_ProfileGeneric(settings, (gxProfileGeneric *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_PROFILE_GENERIC */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
        ret = invoke_ScriptTable(settings, e);
        break;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
        ret = invoke_zigbeeNetworkControl((gxZigBeeNetworkControl *)e->target, e->index, &e->parameters);
        break;
#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */
#ifndef DLMS_IGNORE_CHARGE
    case DLMS_OBJECT_TYPE_CHARGE:
        ret = invoke_Charge((gxCharge *)e->target, e->index, &e->parameters);
        break;
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_CREDIT
    case DLMS_OBJECT_TYPE_CREDIT:
        ret = invoke_Credit((gxCredit *)e->target, e->index, &e->parameters);
        break;
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
    case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
        ret = invoke_gxTokenGateway((gxTokenGateway *)e->target, e->index, &e->parameters);
        break;
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME:
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
        ret = invoke_AssociationShortName(settings, e);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
        break;
#endif /*ASSOCIATION_SHORT_NAME */
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
        ret = invoke_AssociationLogicalName(settings, e);
        break;
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
#ifndef DLMS_IGNORE_IMAGE_TRANSFER
    case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        ret = invoke_ImageTransfer((gxImageTransfer *)e->target, e);
        break;
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */
#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        ret = invoke_SapAssigment((gxSapAssignment *)e->target, e);
        break;
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */
#ifndef DLMS_IGNORE_SECURITY_SETUP
    case DLMS_OBJECT_TYPE_SECURITY_SETUP:
        ret = invoke_SecuritySetup(settings, (gxSecuritySetup *)e->target, e);
        break;
#endif /*DLMS_IGNORE_SECURITY_SETUP */
#ifndef DLMS_IGNORE_COMPACT_DATA
    case DLMS_OBJECT_TYPE_COMPACT_DATA:
        ret = invoke_CompactData(settings, (gxCompactData *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_COMPACT_DATA */
#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        ret = invoke_DisconnectControl(settings, (gxDisconnectControl *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */
#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    case DLMS_OBJECT_TYPE_LLC_SSCS_SETUP:
        ret = invoke_LlcSscsSetup((gxLlcSscsSetup *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS:
        ret = invoke_PrimeNbOfdmPlcPhysicalLayerCounters((gxPrimeNbOfdmPlcPhysicalLayerCounters *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_COUNTERS:
        ret = invoke_PrimeNbOfdmPlcMacCounters((gxPrimeNbOfdmPlcMacCounters *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA:
        ret = invoke_PrimeNbOfdmPlcMacNetworkAdministrationData(
            (gxPrimeNbOfdmPlcMacNetworkAdministrationData *)e->target, e->index);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        ret = invoke_SpecialDaysTable((gxSpecialDaysTable *)e->target, e);
        break;
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */
#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        ret = invoke_RegisterActivation(settings, (gxRegisterActivation *)e->target, e);
        break;
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */
#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
    case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
        ret = invoke_ActivityCalendar(e);
        break;
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */
#ifndef DLMS_IGNORE_ARRAY_MANAGER
    case DLMS_OBJECT_TYPE_ARRAY_MANAGER:
        ret = invoke_ArrayManager(settings, e);
        break;
#endif /*DLMS_IGNORE_ARRAY_MANAGER */
#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
        ret = invoke_G3_PLC_MAC_Setup(settings, (gxG3PlcMacSetup *)e->target, e);
        break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_FUNCTION_CONTROL
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        ret = invoke_FunctionControl(settings, (gxFunctionControl *)e->target, e);
        break;
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */
#ifndef DLMS_IGNORE_NTP_SETUP
    case DLMS_OBJECT_TYPE_NTP_SETUP:
        ret = invoke_NtpSetup(settings, (gxNtpSetup *)e->target, e);
        break;
#endif /*DLMS_IGNORE_NTP_SETUP */
#ifndef DLMS_IGNORE_IP6_SETUP
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        ret = invoke_Ip6Setup(settings, (gxIp6Setup *)e->target, e);
        break;
#endif /*DLMS_IGNORE_IP6_SETUP */
    default:
        /*Unknown type. */
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SERVER */
