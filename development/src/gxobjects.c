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

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#ifndef GX_DLMS_MICROCONTROLLER
#include <stdio.h> /*printf needs this or error is generated. */
#endif
#endif
#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <string.h>

#include "../include/helpers.h"
#include "../include/gxobjects.h"
#include "../include/objectarray.h"

const unsigned char *obj_getLogicalName(gxObject *target)
{
    if (target == NULL)
    {
        return EMPTY_LN;
    }
    return target->logicalName;
}

#ifndef DLMS_IGNORE_PROFILE_GENERIC
#ifndef DLMS_IGNORE_MALLOC
/*Create capture object with given attribute and data indexes. */
gxTarget *co_init(
    unsigned char attributeIndex,
    unsigned char dataIndex)
{
    gxTarget *obj = (gxTarget *)gxmalloc(sizeof(gxTarget));
    obj->attributeIndex = attributeIndex;
    obj->dataIndex = dataIndex;
    return obj;
}
#endif /*DLMS_IGNORE_MALLOC */

int obj_clearProfileGenericBuffer(gxArray *buffer)
{
    /*Clear data rows. */
#ifndef DLMS_IGNORE_MALLOC
    variantArray *va;
    int pos, ret;
    for (pos = 0; pos != buffer->size; ++pos)
    {
        ret = arr_getByIndex(buffer, pos, (void **)&va);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        va_clear(va);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(buffer);
    return 0;
}
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

#if !(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA) && defined(DLMS_IGNORE_PUSH_SETUP))
int obj_clearPushObjectList(gxArray *buffer)
{
    int ret = 0;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    int pos;
    gxKey *kv;
    /*Objects are not cleared because client owns them and clears them later. */
    for (pos = 0; pos != buffer->size; ++pos)
    {
        ret = arr_getByIndex(buffer, pos, (void **)&kv);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        gxfree(kv->value);
    }
#endif /* !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */
    arr_clear(buffer);
    return ret;
}
#endif /*!(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_OBJECT_TYPE_PUSH_SETUP) && defined(DLMS_IGNORE_PUSH_SETUP)) */

#ifndef DLMS_IGNORE_PUSH_SETUP
void obj_clearPushProtectionParameter(gxPushProtectionParameters *value)
{
    bb_clear(&value->transactionId);
    bb_clear(&value->otherInformation);
    bb_clear(&value->keyInfo.wrappedKey.key);
    bb_clear(&value->keyInfo.agreedKey.parameters);
    bb_clear(&value->keyInfo.agreedKey.data);
}

int obj_clearPushProtectionParameters(gxArray *list)
{
    uint16_t pos;
    int ret;
    gxPushProtectionParameters *value;
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        ret = arr_getByIndex(list, pos, (void **)&value, sizeof(gxPushProtectionParameters));
#else
        ret = arr_getByIndex(list, pos, (void **)&value);
#endif
        if (ret != 0)
        {
            return ret;
        }
        obj_clearPushProtectionParameter(value);
    }
    arr_clear(list);
    return 0;
}
#endif /*DLMS_IGNORE_PUSH_SETUP */

#ifndef DLMS_IGNORE_ACCOUNT

int obj_clearCreditChargeConfigurations(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    gxCreditChargeConfiguration *it;
    int pos;
    /*Clear push objects. */
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        memset(it->creditReference, 0, sizeof(it->creditReference));
        memset(it->chargeReference, 0, sizeof(it->creditReference));
        it->collectionConfiguration = DLMS_CREDIT_COLLECTION_CONFIGURATION_DISCONNECTED;
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

int obj_clearTokenGatewayConfigurations(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    gxTokenGatewayConfiguration *it;
    int pos;
    /*Clear push objects. */
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        memset(it->creditReference, 0, 6);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_ACCOUNT */
#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
int obj_clearSapList(gxArray *buffer)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    gxSapItem *it;
    /*Objects are not cleared because client owns them and clears them later. */
    for (pos = 0; pos != buffer->size; ++pos)
    {
        ret = arr_getByIndex(buffer, pos, (void **)&it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        bb_clear(&it->name);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(buffer);
    return ret;
}
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */
#if !(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA) && defined(DLMS_IGNORE_PUSH_SETUP) && defined(DLMS_IGNORE_PARAMETER_MONITOR))
int obj_clearProfileGenericCaptureObjects(gxArray *captureObjects)
{
    int ret = DLMS_ERROR_CODE_OK;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    int pos;
    gxKey *kv;
    /*Objects are not cleared because client owns them and clears them later. */
    for (pos = 0; pos != captureObjects->size; ++pos)
    {
        ret = arr_getByIndex(captureObjects, pos, (void **)&kv);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        gxfree(kv->value);
    }
#endif /* !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */
    arr_clear(captureObjects);
    return ret;
}
#endif /*!(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA)) */

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
int obj_clearCertificates(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos;
    gxCertificateInfo *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        bb_clear(&it->cert);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*defined(DLMS_SECURITY_SUITE_1) ||defined(DLMS_SECURITY_SUITE_2)  */

#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
int obj_clearSeasonProfile(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos;
    gxSeasonProfile *sp;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&sp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        bb_clear(&sp->name);
        bb_clear(&sp->weekName);
    };
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

int obj_clearWeekProfileTable(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos;
    gxWeekProfile *wp;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&wp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        bb_clear(&wp->name);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

int obj_clearDayProfileTable(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos, pos2;
    gxDayProfile *it;
    gxDayProfileAction *dp;
    for (pos = 0; pos != list->size; ++pos)
    {
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        for (pos2 = 0; pos2 != it->daySchedules.size; ++pos2)
        {
            if ((ret = arr_getByIndex(&it->daySchedules, pos2, (void **)&dp)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if (ret != 0)
            {
                break;
            }
        }
        arr_clear(&it->daySchedules);
    };
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */
#ifndef DLMS_IGNORE_REGISTER_MONITOR
int obj_clearRegisterMonitorActions(gxArray *list)
{
    arr_clear(list);
    return 0;
}
#endif /*DLMS_IGNORE_REGISTER_MONITOR */
#ifndef DLMS_IGNORE_MODEM_CONFIGURATION
int obj_clearModemConfigurationInitialisationStrings(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos;
    gxModemInitialisation *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        bb_clear(&it->request);
        bb_clear(&it->response);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */

#ifndef DLMS_IGNORE_SCHEDULE
int obj_clearScheduleEntries(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos;
    gxScheduleEntry *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            break;
        }
        ba_clear(&it->execSpecDays);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_SCHEDULE */

#if !defined(DLMS_IGNORE_MBUS_CLIENT) && !defined(DLMS_IGNORE_MALLOC)
void obj_clearMBusCaptureDefinition(gxArray *list)
{
    uint16_t pos;
    gxKey *pair;
    for (pos = 0; pos != list->size; ++pos)
    {
        pair = (gxKey *)list->data[pos];
        bb_clear((gxByteBuffer *)pair->key);
        bb_clear((gxByteBuffer *)pair->value);
    }
    arr_clearKeyValuePair(list);
}

int obj_addMBusCaptureDefinition(gxArray *list, gxByteBuffer **dib, gxByteBuffer **vib)
{
    int ret = DLMS_ERROR_CODE_OUTOFMEMORY;
    gxKey *pair = key_init(NULL, NULL);
    if (pair == NULL)
    {
        return ret;
    }
    pair->key = gxmalloc(sizeof(gxByteBuffer));
    pair->value = gxmalloc(sizeof(gxByteBuffer));
    if (pair->key != NULL && pair->value != NULL)
    {
        ret = arr_push(list, pair);
        if (ret == 0)
        {
            *dib = (gxByteBuffer *)pair->key;
            *vib = (gxByteBuffer *)pair->value;
            BYTE_BUFFER_INIT(*dib);
            BYTE_BUFFER_INIT(*vib);
            return 0;
        }
    }
    gxfree(pair->key);
    gxfree(pair->value);
    gxfree(pair);
    return ret;
}
#endif

int obj_clearByteBufferList(gxArray *list)
{
#ifdef DLMS_IGNORE_MALLOC
    list->size = 0;
    return 0;
#else
    int ret = 0;
    uint16_t pos;
    gxByteBuffer *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        bb_clear(it);
    }
    arr_clear(list);
    return ret;
#endif /*DLMS_IGNORE_MALLOC */
}

#ifndef DLMS_IGNORE_SCRIPT_TABLE
int obj_clearScriptTable(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos, pos2;
    gxScript *s;
    gxScriptAction *sa;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&s);
        if (ret != 0)
        {
            break;
        }
        for (pos2 = 0; pos2 != s->actions.size; ++pos2)
        {
            ret = arr_getByIndex(&s->actions, pos2, (void **)&sa);
            if (ret != 0)
            {
                break;
            }
            var_clear(&sa->parameter);
        }
        arr_clear(&s->actions);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_SCRIPT_TABLE */

#ifndef DLMS_IGNORE_CHARGE
int obj_clearChargeTables(gxArray *list)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifndef DLMS_IGNORE_MALLOC
    uint16_t pos;
    gxChargeTable *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            break;
        }
        bb_clear(&it->index);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_CHARGE */

#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES))
int obj_clearRegisterActivationAssignment(objectArray *list)
{
    oa_empty(list);
    return 0;
}
#else
int obj_clearRegisterActivationAssignment(gxArray *list)
{
#if defined(DLMS_IGNORE_OBJECT_POINTERS) && !defined(DLMS_IGNORE_MALLOC)
    if (!arr_isAttached(list))
    {
        arr_clear(list);
    }
    else
    {
        list->size = 0;
    }
#else
    arr_empty(list);
#endif
    return 0;
}
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC)) */

int obj_clearRegisterActivationMaskList(gxArray *list)
{
#ifdef DLMS_IGNORE_MALLOC
    list->size = 0;
    return 0;
#else
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
    int ret = 0, pos;
    gxRegisterActivationMask *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            break;
        }
        bb_clear(&it->name);
        bb_clear(&it->indexes);
    }
    arr_clear(list);
    return ret;
#else
    int ret = 0;
    uint16_t pos;
    gxKey *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            break;
        }
        bb_clear((gxByteBuffer *)it->key);
        bb_clear((gxByteBuffer *)it->value);
    }
    arr_clearKeyValuePair(list);
    return ret;
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
#endif /*DLMS_IGNORE_MALLOC */
}
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */
#ifndef DLMS_IGNORE_IP4_SETUP
int obj_clearIP4SetupOptions(gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    gxip4SetupIpOption *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        bb_clear(&it->data);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_IP4_SETUP */

#ifndef DLMS_IGNORE_PPP_SETUP
int obj_clearPPPSetupIPCPOptions(gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    gxpppSetupIPCPOption *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        var_clear(&it->data);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

int obj_clearPPPSetupLCPOptions(gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    gxpppSetupLcpOption *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        var_clear(&it->data);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_PPP_SETUP */
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
int obj_clearActiveDevices(gxArray *list)
{
    uint16_t pos;
    gxActiveDevice *row;
    int ret;
    if (arr_isAttached(list))
    {
        list->size = 0;
        return 0;
    }
    for (pos = 0; pos != list->size; ++pos)
    {
        if ((ret = arr_getByIndex2(list, pos, (void **)&row, sizeof(gxActiveDevice))) != 0)
        {
            return ret;
        }
        bb_clear(&row->macAddress);
    }
    arr_clear(list);
    return 0;
}
#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */

int obj_clearUserList(gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    gxKey2 *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        gxfree(it->value);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
int obj_clearNeighbourTable(gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    gxNeighbourTable *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        ba_clear(&it->toneMap);
        ba_clear(&it->txCoeff);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#ifndef DLMS_IGNORE_FUNCTION_CONTROL

int obj_clearActivationStatus(gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    functionStatus *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            break;
        }
        bb_clear(&it->name);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

int obj_clearFunctionList(gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    functionalBlock *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            break;
        }
        bb_clear(&it->name);
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_OBJECT_POINTERS)
        it->functionSpecificationsSize = 0;
#else
        oa_empty(&it->functionSpecifications);
#endif
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

#endif /*DLMS_IGNORE_FUNCTION_CONTROL */

int obj_clearBitArrayList(
    gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    bitArray *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        ba_clear(it);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

int obj_clearVariantList(
    gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    dlmsVARIANT *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        var_clear(it);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
/*Clear available switches. */
int obj_clearAvailableSwitches(
    gxArray *list)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    int pos;
    gxMacAvailableSwitch *it;
    for (pos = 0; pos != list->size; ++pos)
    {
        ret = arr_getByIndex(list, pos, (void **)&it);
        if (ret != 0)
        {
            return ret;
        }
        bb_clear(&it->sna);
    }
#endif /*DLMS_IGNORE_MALLOC */
    arr_clear(list);
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */

#ifndef DLMS_IGNORE_SECURITY_SETUP
int obj_clearCertificateInfo(gxArray *arr)
{
    int ret = 0;
#if !(defined(DLMS_IGNORE_MALLOC) || defined(DLMS_IGNORE_CLIENT))
    gxCertificateInfo *it;
    uint16_t pos;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex(arr, pos, (void **)&it)) != 0)
        {
            break;
        }
        gxfree(it->serialNumber);
        gxfree(it->issuer);
        gxfree(it->subject);
        gxfree(it->subjectAltName);
    }
#endif /*!(defined(DLMS_IGNORE_MALLOC) || defined(DLMS_IGNORE_CLIENT)) */
    arr_clear(arr);
    return ret;
}
#endif /*DLMS_IGNORE_SECURITY_SETUP */

#ifndef DLMS_IGNORE_NTP_SETUP
int obj_clearNtpSetupKeys(gxArray *arr)
{
    int ret = 0;
#ifndef DLMS_IGNORE_MALLOC
    gxKey3 *it;
    uint16_t pos;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex(arr, pos, (void **)&it)) != 0)
        {
            break;
        }
        if (it->value != NULL)
        {
            bb_clear((gxByteBuffer *)it->value);
            gxfree(it->value);
        }
    }
#endif /*!(defined(DLMS_IGNORE_MALLOC) || defined(DLMS_IGNORE_CLIENT)) */
    arr_clear(arr);
    return ret;
}
#endif /*DLMS_IGNORE_NTP_SETUP */

#ifndef DLMS_IGNORE_SENSOR_MANAGER
void obj_clearSensorManagerRawValueActions(gxArray *list)
{
    uint16_t pos;
    gxSensorActionSet *it;
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (arr_getByIndex(list, pos, (void **)&it, sizeof(gxSensorActionSet)) != 0)
        {
            break;
        }
#else
        if (arr_getByIndex(list, pos, (void **)&it) != 0)
        {
            break;
        }
#endif

#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(list))
        {
            gxfree(it);
        }
#endif
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        gxfree(list->data);
        list->data = NULL;
        list->capacity = 0;
    }
#endif
    list->size = 0;
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
void obj_clearSensorManagerProcessedValueActions(gxArray *list)
{
    uint16_t pos;
    gxSensorActionSet *it;
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (arr_getByIndex(list, pos, (void **)&it, sizeof(gxSensorActionSet)) != 0)
        {
            break;
        }
#else
        if (arr_getByIndex(list, pos, (void **)&it) != 0)
        {
            break;
        }
#endif

#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(list))
        {
            gxfree(it);
        }
#endif
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        gxfree(list->data);
        list->data = NULL;
        list->capacity = 0;
    }
#endif
    list->size = 0;
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_ATTESTATION
void obj_clearAttestationCertificates(gxArray *list)
{
    uint16_t pos;
    gxAttestationCertificate *it;
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (arr_getByIndex(list, pos, (void **)&it, sizeof(gxAttestationCertificate)) != 0)
        {
            break;
        }
#else
        if (arr_getByIndex(list, pos, (void **)&it) != 0)
        {
            break;
        }
#endif
        bb_clear(&it->serialNumber);
        bb_clear(&it->issuer);
        bb_clear(&it->subject);
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(list))
        {
            gxfree(it);
        }
#endif
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        gxfree(list->data);
        list->data = NULL;
        list->capacity = 0;
    }
#endif
    list->size = 0;
}

#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_DATA_PROTECTION
void legacy_clearObjects(gxArray *list)
{
    uint16_t pos;
    gxDataProtectionObject *it;
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (arr_getByIndex(list, pos, (void **)&it, sizeof(gxDataProtectionObject)) != 0)
        {
            break;
        }
#else
        if (arr_getByIndex(list, pos, (void **)&it) != 0)
        {
            break;
        }
#endif
        bb_clear(&it->restriction.fromDate);
        bb_clear(&it->restriction.toDate);
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(list))
        {
            gxfree(it);
        }
#endif
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        gxfree(list->data);
        list->data = NULL;
        list->capacity = 0;
    }
#endif
    list->size = 0;
}
void legacy_clearParameters(gxArray *list)
{
    uint16_t pos;
    gxProtectionParameter *it;
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (arr_getByIndex(list, pos, (void **)&it, sizeof(gxProtectionParameter)) != 0)
        {
            break;
        }
#else
        if (arr_getByIndex(list, pos, (void **)&it) != 0)
        {
            break;
        }
#endif
        clear_ProtectionParameter(it);
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(list))
        {
            gxfree(it);
        }
#endif
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        gxfree(list->data);
        list->data = NULL;
        list->capacity = 0;
    }
#endif
    list->size = 0;
}
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_initWiSunChannelPlan(gxWiSunChannelPlan *object)
{
    object->regulatoryDomainIdentifier = 0;
    object->operatingClassDesignator = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_clearWiSunChannelPlan(gxWiSunChannelPlan *object)
{
    object->regulatoryDomainIdentifier = 0;
    object->operatingClassDesignator = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_initWiSunChannelRange(gxWiSunChannelRange *object)
{
    object->startChannelNumber = 0;
    object->endChannelNumber = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_clearWiSunChannelRange(gxWiSunChannelRange *object)
{
    object->startChannelNumber = 0;
    object->endChannelNumber = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_initWiSunExcludedChannels(gxWiSunExcludedChannels *object)
{
    object->type = 0;
    ba_init(&object->mask);
    arr_init(&object->ranges);
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_clearWiSunExcludedChannels(gxWiSunExcludedChannels *object)
{
    object->type = 0;
    ba_clear(&object->mask);
    gxnet_clearArrayWiSunChannelRange(&object->ranges);
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_initWiSunChannelExclusions(gxWiSunChannelExclusions *object)
{
    object->numberOfChannels = 0;
    ba_init(&object->excludedChannels);
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_clearWiSunChannelExclusions(gxWiSunChannelExclusions *object)
{
    object->numberOfChannels = 0;
    ba_clear(&object->excludedChannels);
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_initWiSunSetup(gxWiSunSetup *object)
{
    BYTE_BUFFER_INIT(&object->networkName);
    object->routingMethod = 0;
    object->panId = 0;
    object->discoveryMinimumInterval = 0;
    object->discoveryMaximumInterval = 0;
    object->dataMessageMinimumInterval = 0;
    object->dataMessageMaximumInterval = 0;
    object->defaultDioIntervalMinimum = 0;
    object->defaultDioIntervalDoublings = 0;
    gxnet_initWiSunChannelPlan(&object->channelPlan);
    object->channelFunction = 0;
    gxnet_initWiSunExcludedChannels(&object->excludedChannels);
    object->joinState = 0;
    gxnet_initWiSunChannelExclusions(&object->regulatoryChannelExclusions);
    object->routingMethod = 1;
    object->dataMessageMinimumInterval = 10;
    object->dataMessageMaximumInterval = 3;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_clearWiSunSetup(gxWiSunSetup *object)
{
    bb_clear(&object->networkName);
    object->routingMethod = 0;
    object->panId = 0;
    object->discoveryMinimumInterval = 0;
    object->discoveryMaximumInterval = 0;
    object->dataMessageMinimumInterval = 0;
    object->dataMessageMaximumInterval = 0;
    object->defaultDioIntervalMinimum = 0;
    object->defaultDioIntervalDoublings = 0;
    gxnet_clearWiSunChannelPlan(&object->channelPlan);
    object->channelFunction = 0;
    gxnet_clearWiSunExcludedChannels(&object->excludedChannels);
    object->joinState = 0;
    gxnet_clearWiSunChannelExclusions(&object->regulatoryChannelExclusions);
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_initWiSunInterface(gxWiSunInterface *object)
{
    BYTE_BUFFER_INIT(&object->description);
    BYTE_BUFFER_INIT(&object->physicalAddress);
    object->inOctets = 0;
    object->inUnicastPackets = 0;
    object->inNonUnicastPackets = 0;
    object->inErrors = 0;
    object->inUnknownProtocols = 0;
    object->outOctets = 0;
    object->outUnicastPackets = 0;
    object->outNonUnicastPackets = 0;
    object->outErrors = 0;
    object->outQueueLength = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_clearWiSunInterface(gxWiSunInterface *object)
{
    bb_clear(&object->description);
    bb_clear(&object->physicalAddress);
    object->inOctets = 0;
    object->inUnicastPackets = 0;
    object->inNonUnicastPackets = 0;
    object->inErrors = 0;
    object->inUnknownProtocols = 0;
    object->outOctets = 0;
    object->outUnicastPackets = 0;
    object->outNonUnicastPackets = 0;
    object->outErrors = 0;
    object->outQueueLength = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_initWiSunNeighbour(gxWiSunNeighbour *object)
{
    BYTE_BUFFER_INIT(&object->neighbourId);
    object->neighbourType = 0;
    object->deviceRank = 0;
    object->rssi = 0;
    object->etxToParent = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_clearWiSunNeighbour(gxWiSunNeighbour *object)
{
    bb_clear(&object->neighbourId);
    object->neighbourType = 0;
    object->deviceRank = 0;
    object->rssi = 0;
    object->etxToParent = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_initWiSunTransmission(gxWiSunTransmission *object)
{
    BYTE_BUFFER_INIT(&object->neighbourId);
    object->numberOfReceptions = 0;
    object->numberOfSuccessfulTransmissions = 0;
    object->numberOfFailedTransmissions = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_clearWiSunTransmission(gxWiSunTransmission *object)
{
    bb_clear(&object->neighbourId);
    object->numberOfReceptions = 0;
    object->numberOfSuccessfulTransmissions = 0;
    object->numberOfFailedTransmissions = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_initWiSunDiagnostic(gxWiSunDiagnostic *object)
{
    BYTE_BUFFER_INIT(&object->systemDescription);
    object->interfaceNumber = 0;
    arr_init(&object->interfaceTable);
    arr_init(&object->neighbourTableInformation);
    arr_init(&object->transmissionInformation);
    object->interfaceNumber = 1;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_clearWiSunDiagnostic(gxWiSunDiagnostic *object)
{
    bb_clear(&object->systemDescription);
    object->interfaceNumber = 0;
    gxnet_clearArrayWiSunInterface(&object->interfaceTable);
    gxnet_clearArrayWiSunNeighbour(&object->neighbourTableInformation);
    gxnet_clearArrayWiSunTransmission(&object->transmissionInformation);
}
#endif
#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
void gxnet_initRplDiagnostic(gxRplDiagnostic *object)
{
    object->rplInstanceId = 0;
    object->dodagVersionNumber = 0;
    object->dodagRank = 0;
    object->grounded = 0;
    object->modeOfOperation = 0;
    object->dodagPreference = 0;
    object->dodagDestinationAdvertisementTriggerSequenceNumber = 0;
    BYTE_BUFFER_INIT(&object->dodagId);
    object->rplInstanceId = 191;
}
#endif
#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
void gxnet_clearRplDiagnostic(gxRplDiagnostic *object)
{
    object->rplInstanceId = 0;
    object->dodagVersionNumber = 0;
    object->dodagRank = 0;
    object->grounded = 0;
    object->modeOfOperation = 0;
    object->dodagPreference = 0;
    object->dodagDestinationAdvertisementTriggerSequenceNumber = 0;
    bb_clear(&object->dodagId);
}
#endif
#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
void gxnet_initMplDiagnostic(gxMplDiagnostic *object)
{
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
}
#endif
#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
void gxnet_clearMplDiagnostic(gxMplDiagnostic *object)
{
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
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
int gxnet_initZigBeeTunnelSetup(gxZigBeeTunnelSetup *object)
{
    object->maximumIncomingTransferSize = 0;
    object->maximumOutgoingTransferSize = 0;
    BYTE_BUFFER_INIT(&object->protocolAddress);
    object->closeTunnelTimeout = 0;
    object->maximumIncomingTransferSize = 1500;
    object->maximumOutgoingTransferSize = 1500;
    object->closeTunnelTimeout = 65535;
#ifdef DLMS_IGNORE_MALLOC
    memset(object->protocolAddressStorage, 0, 6);
    bb_attach(&object->protocolAddress, object->protocolAddressStorage, 6, 6);
    return 0;
#else
    {
        const unsigned char zero[6] = {0};
        return bb_set(&object->protocolAddress, zero, 6);
    }
#endif
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
void gxnet_clearZigBeeTunnelSetup(gxZigBeeTunnelSetup *object)
{
    object->maximumIncomingTransferSize = 0;
    object->maximumOutgoingTransferSize = 0;
    bb_clear(&object->protocolAddress);
    object->closeTunnelTimeout = 0;
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_initSchcFieldDescriptor(gxSchcFieldDescriptor *object)
{
    object->fieldId = 0;
    object->fieldLength = 0;
    object->fieldPosition = 0;
    object->directionIndicator = 0;
    BYTE_BUFFER_INIT(&object->targetValue);
    object->matchingOperator = 0;
    object->compressionDecompressionAction = 0;
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearSchcFieldDescriptor(gxSchcFieldDescriptor *object)
{
    object->fieldId = 0;
    object->fieldLength = 0;
    object->fieldPosition = 0;
    object->directionIndicator = 0;
    bb_clear(&object->targetValue);
    object->matchingOperator = 0;
    object->compressionDecompressionAction = 0;
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_initSchcCompressionRule(gxSchcCompressionRule *object)
{
    object->ruleId = 0;
    arr_init(&object->fieldDescriptors);
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearSchcCompressionRule(gxSchcCompressionRule *object)
{
    object->ruleId = 0;
    gxnet_clearArraySchcFieldDescriptor(&object->fieldDescriptors);
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_initSchcFragmentationRule(gxSchcFragmentationRule *object)
{
    object->ruleId = 0;
    object->ruleIdLength = 0;
    object->datagramTagLength = 0;
    object->windowLength = 0;
    object->fragmentCompressedNumberLength = 0;
    object->rcsAlgorithm = 0;
    object->reliabilityMode = 0;
    object->retransmissionTimer = 0;
    object->inactivityTimer = 0;
    object->maximumAckRequests = 0;
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearSchcFragmentationRule(gxSchcFragmentationRule *object)
{
    object->ruleId = 0;
    object->ruleIdLength = 0;
    object->datagramTagLength = 0;
    object->windowLength = 0;
    object->fragmentCompressedNumberLength = 0;
    object->rcsAlgorithm = 0;
    object->reliabilityMode = 0;
    object->retransmissionTimer = 0;
    object->inactivityTimer = 0;
    object->maximumAckRequests = 0;
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_initSchcFragmentationParameters(gxSchcFragmentationParameters *object)
{
    object->ruleIdScheme = 0;
    object->maximumPacketSize = 0;
    object->paddingLayer2WordSize = 0;
    object->paddingBitsValue = 0;
    object->delayAfterTransmission = 0;
    object->interleavedPacketTransmission = 0;
    object->windowSize = 0;
    arr_init(&object->ruleParameters);
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearSchcFragmentationParameters(gxSchcFragmentationParameters *object)
{
    object->ruleIdScheme = 0;
    object->maximumPacketSize = 0;
    object->paddingLayer2WordSize = 0;
    object->paddingBitsValue = 0;
    object->delayAfterTransmission = 0;
    object->interleavedPacketTransmission = 0;
    object->windowSize = 0;
    gxnet_clearArraySchcFragmentationRule(&object->ruleParameters);
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_initSchcLpwanSetup(gxSchcLpwanSetup *object)
{
    memset(object->lpwanReference, 0, 6);
    arr_init(&object->compressionDecompressionRules);
    gxnet_initSchcFragmentationParameters(&object->fragmentationReassemblyParameters);
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearSchcLpwanSetup(gxSchcLpwanSetup *object)
{
    memset(object->lpwanReference, 0, 6);
    gxnet_clearArraySchcCompressionRule(&object->compressionDecompressionRules);
    gxnet_clearSchcFragmentationParameters(&object->fragmentationReassemblyParameters);
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
void gxnet_initSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object)
{
    object->packetsTxCounter = 0;
    object->packetsRxCounter = 0;
    object->fragmentsTxCounter = 0;
    object->fragmentsRxCounter = 0;
    object->ackTxCounter = 0;
    object->ackRxCounter = 0;
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
void gxnet_clearSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object)
{
    object->packetsTxCounter = 0;
    object->packetsRxCounter = 0;
    object->fragmentsTxCounter = 0;
    object->fragmentsRxCounter = 0;
    object->ackTxCounter = 0;
    object->ackRxCounter = 0;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_initLoRaWanDeviceOperation(gxLoRaWanDeviceOperation *object)
{
    object->totalJoinRequestCounter = 0;
    object->timeSinceLastJoinRequest = 0;
    object->timeSinceLastJoinAccept = 0;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_clearLoRaWanDeviceOperation(gxLoRaWanDeviceOperation *object)
{
    object->totalJoinRequestCounter = 0;
    object->timeSinceLastJoinRequest = 0;
    object->timeSinceLastJoinAccept = 0;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_initLoRaWanModemVersions(gxLoRaWanModemVersions *object)
{
    BYTE_BUFFER_INIT(&object->hardwareVersion.value);
    object->hardwareVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
    BYTE_BUFFER_INIT(&object->softwareVersion.value);
    object->softwareVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
    BYTE_BUFFER_INIT(&object->regionalParametersVersion.value);
    object->regionalParametersVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
    BYTE_BUFFER_INIT(&object->protocolVersion.value);
    object->protocolVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_clearLoRaWanModemVersions(gxLoRaWanModemVersions *object)
{
    bb_clear(&object->hardwareVersion.value);
    object->hardwareVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
    bb_clear(&object->softwareVersion.value);
    object->softwareVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
    bb_clear(&object->regionalParametersVersion.value);
    object->regionalParametersVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
    bb_clear(&object->protocolVersion.value);
    object->protocolVersion.type = DLMS_DATA_TYPE_OCTET_STRING;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_initLoRaWanMulticastParameters(gxLoRaWanMulticastParameters *object)
{
    object->address = 0;
    BYTE_BUFFER_INIT(&object->key);
    object->minimumFrameCounter = 0;
    object->maximumFrameCounter = 0;
    time_clear(&object->startTime);
    object->duration = 0;
    object->deviceClass = 0;
    object->downlinkDataRate = 0;
    object->downlinkFrequency = 0;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_clearLoRaWanMulticastParameters(gxLoRaWanMulticastParameters *object)
{
    object->address = 0;
    bb_clear(&object->key);
    object->minimumFrameCounter = 0;
    object->maximumFrameCounter = 0;
    time_clear(&object->startTime);
    object->duration = 0;
    object->deviceClass = 0;
    object->downlinkDataRate = 0;
    object->downlinkFrequency = 0;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_initLoRaWanSetup(gxLoRaWanSetup *object)
{
    object->deviceClass = 0;
    object->state = 0;
    object->maximumTransmitEirpSetting = 0;
    object->adaptiveDataRateMode = 0;
    object->regionalParameters = 0;
    gxnet_initLoRaWanDeviceOperation(&object->deviceOperation);
    gxnet_initLoRaWanModemVersions(&object->modemVersions);
    object->deviceAddress = 0;
    object->joinStrategy = 0;
    arr_init(&object->multicastParameters);
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_clearLoRaWanSetup(gxLoRaWanSetup *object)
{
    object->deviceClass = 0;
    object->state = 0;
    object->maximumTransmitEirpSetting = 0;
    object->adaptiveDataRateMode = 0;
    object->regionalParameters = 0;
    gxnet_clearLoRaWanDeviceOperation(&object->deviceOperation);
    gxnet_clearLoRaWanModemVersions(&object->modemVersions);
    object->deviceAddress = 0;
    object->joinStrategy = 0;
    gxnet_clearArrayLoRaWanMulticastParameters(&object->multicastParameters);
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
void gxnet_initLoRaWanDiagnostic(gxLoRaWanDiagnostic *object)
{
    object->internalErrorCode = 0;
    object->outFramesUnconfirmedCounter = 0;
    object->outFramesConfirmedCounter = 0;
    object->inFramesUnconfirmedCounter = 0;
    object->inFramesConfirmedCounter = 0;
    object->inMacCommandCounter = 0;
    object->inMacAnswerErrorCounter = 0;
    object->inMacIgnoredCounter = 0;
    object->packetErrorRate = 0;
    object->meanRssiRx1 = 0;
    object->meanSnrRx1 = 0;
    object->meanRssiRx2 = 0;
    object->meanSnrRx2 = 0;
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
void gxnet_clearLoRaWanDiagnostic(gxLoRaWanDiagnostic *object)
{
    object->internalErrorCode = 0;
    object->outFramesUnconfirmedCounter = 0;
    object->outFramesConfirmedCounter = 0;
    object->inFramesUnconfirmedCounter = 0;
    object->inFramesConfirmedCounter = 0;
    object->inMacCommandCounter = 0;
    object->inMacAnswerErrorCounter = 0;
    object->inMacIgnoredCounter = 0;
    object->packetErrorRate = 0;
    object->meanRssiRx1 = 0;
    object->meanSnrRx1 = 0;
    object->meanRssiRx2 = 0;
    object->meanSnrRx2 = 0;
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
void gxnet_clearArrayWiSunChannelRange(gxArray *arr)
{
    uint16_t pos;
    gxWiSunChannelRange *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunChannelRange), 1) == 0)
        {
            gxnet_clearWiSunChannelRange(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_clearArrayWiSunInterface(gxArray *arr)
{
    uint16_t pos;
    gxWiSunInterface *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunInterface), 1) == 0)
        {
            gxnet_clearWiSunInterface(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_clearArrayWiSunNeighbour(gxArray *arr)
{
    uint16_t pos;
    gxWiSunNeighbour *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunNeighbour), 1) == 0)
        {
            gxnet_clearWiSunNeighbour(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
void gxnet_clearArrayWiSunTransmission(gxArray *arr)
{
    uint16_t pos;
    gxWiSunTransmission *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunTransmission), 1) == 0)
        {
            gxnet_clearWiSunTransmission(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearArraySchcFieldDescriptor(gxArray *arr)
{
    uint16_t pos;
    gxSchcFieldDescriptor *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFieldDescriptor), 1) == 0)
        {
            gxnet_clearSchcFieldDescriptor(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearArraySchcFragmentationRule(gxArray *arr)
{
    uint16_t pos;
    gxSchcFragmentationRule *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFragmentationRule), 1) == 0)
        {
            gxnet_clearSchcFragmentationRule(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif
#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
void gxnet_clearArraySchcCompressionRule(gxArray *arr)
{
    uint16_t pos;
    gxSchcCompressionRule *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcCompressionRule), 1) == 0)
        {
            gxnet_clearSchcCompressionRule(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif
#ifndef DLMS_IGNORE_LORA_WAN_SETUP
void gxnet_clearArrayLoRaWanMulticastParameters(gxArray *arr)
{
    uint16_t pos;
    gxLoRaWanMulticastParameters *it;
    for (pos = 0; pos != arr->size; ++pos)
    {
        if (arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxLoRaWanMulticastParameters), 1) == 0)
        {
            gxnet_clearLoRaWanMulticastParameters(it);
        }
    }
    if (arr_isAttached(arr))
    {
        arr->size = 0;
    }
    else
    {
        arr_clear(arr);
    }
}
#endif

#ifndef DLMS_IGNORE_REGISTER_TABLE
#ifndef DLMS_IGNORE_MALLOC
int legacy_replaceCells(variantArray *target, variantArray *source)
{
    uint16_t pos;
    int ret;
    if (va_isAttached(target))
    {
        if (source->size > va_getCapacity(target))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        for (pos = 0; pos != source->size; ++pos)
        {
            if (target->data[pos] == NULL)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        for (pos = 0; pos != source->size; ++pos)
        {
            if ((ret = var_copy(target->data[pos], source->data[pos])) != 0)
            {
                return ret;
            }
        }
        target->size = source->size;
    }
    else
    {
        va_clear(target);
        *target = *source;
        va_init(source);
    }
    return 0;
}
#endif
#endif

void obj_clear(gxObject *object)
{
    int ret = 0;
    if (object != NULL)
    {
        if (object->access != NULL)
        {
            bb_clear(&object->access->attributeAccessModes);
            bb_clear(&object->access->methodAccessModes);
#ifndef DLMS_IGNORE_MALLOC
            gxfree(object->access);
            object->access = NULL;
#endif /*DLMS_IGNORE_MALLOC */
        }
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
        object->shortName = 0;
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
        switch (object->objectType)
        {
#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
        case DLMS_OBJECT_TYPE_IEC_61334_4_32_LLC_SETUP:
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST)
            var_clear(&((gxIec61334432LlcSetup *)object)->replyStatusList);
#endif
            break;
#endif

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
        case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
            bb_clear(&((gxCommunicationPortProtection *)object)->port);
            break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_DATA_PROTECTION
        case DLMS_OBJECT_TYPE_DATA_PROTECTION:
            bb_clear(&((gxDataProtection *)object)->protection_buffer);
            legacy_clearObjects(&((gxDataProtection *)object)->protectionObjectList);
            legacy_clearParameters(&((gxDataProtection *)object)->protectionParametersGet);
            legacy_clearParameters(&((gxDataProtection *)object)->protectionParametersSet);
            break;
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
        case DLMS_OBJECT_TYPE_WIRELESS_MODE_Q_CHANNEL:
            bb_clear(&((gxWirelessModeQChannel *)object)->deviceAddress);
            bb_clear(&((gxWirelessModeQChannel *)object)->addressMask);
            break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
        case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
            gxnet_clearWiSunSetup((gxWiSunSetup *)object);
            break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
            gxnet_clearWiSunDiagnostic((gxWiSunDiagnostic *)object);
            break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
            gxnet_clearRplDiagnostic((gxRplDiagnostic *)object);
            break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
            gxnet_clearMplDiagnostic((gxMplDiagnostic *)object);
            break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
        case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
            gxnet_clearZigBeeTunnelSetup((gxZigBeeTunnelSetup *)object);
            break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
        case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
            gxnet_clearSchcLpwanSetup((gxSchcLpwanSetup *)object);
            break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
            gxnet_clearSchcLpwanDiagnostic((gxSchcLpwanDiagnostic *)object);
            break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
        case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
            gxnet_clearLoRaWanSetup((gxLoRaWanSetup *)object);
            break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
            gxnet_clearLoRaWanDiagnostic((gxLoRaWanDiagnostic *)object);
            break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
        case DLMS_OBJECT_TYPE_ISO_IEC_14908_IDENTIFICATION:
        {
            gxIsoIec14908Identification *it = (gxIsoIec14908Identification *)object;
            bb_clear(&it->domainId);
            bb_clear(&it->programId);
            bb_clear(&it->uniqueNodeId);
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
        case DLMS_OBJECT_TYPE_ISO_IEC_14908_PROTOCOL_SETUP:
        {
            gxIsoIec14908ProtocolSetup *it = (gxIsoIec14908ProtocolSetup *)object;
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
        case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS:
        {
            gxIsoIec14908Status *it = (gxIsoIec14908Status *)object;
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC:
        {
            gxIsoIec14908Diagnostic *it = (gxIsoIec14908Diagnostic *)object;
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
        case DLMS_OBJECT_TYPE_HS_PLC_MAC_SETUP:
        {
            gxHsplcMacSetup *it = (gxHsplcMacSetup *)object;
            bb_clear(&it->initialEncryptionKey);
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
        case DLMS_OBJECT_TYPE_HS_PLC_CPAS_SETUP:
        {
            gxHsplcCpasSetup *it = (gxHsplcCpasSetup *)object;
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
        case DLMS_OBJECT_TYPE_HS_PLC_IP_SSAS_SETUP:
        {
            gxHsplcIpSsasSetup *it = (gxHsplcIpSsasSetup *)object;
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
        case DLMS_OBJECT_TYPE_HS_PLC_HDLC_SSAS_SETUP:
        {
            gxHsplcHdlcSsasSetup *it = (gxHsplcHdlcSsasSetup *)object;
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
        case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS:
        {
            gxG3PlcHybridRfMacLayerCounters *it = (gxG3PlcHybridRfMacLayerCounters *)object;
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
        case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP:
        {
            gxG3PlcHybridRfMacSetup *it = (gxG3PlcHybridRfMacSetup *)object;
            if (arr_isAttached(&it->macPosTableRf))
            {
                it->macPosTableRf.size = 0;
            }
            else
            {
                arr_clear(&it->macPosTableRf);
            }
            ba_clear(&it->macExtendedBitmapRf);
            (void)it;
            break;
        }
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
        case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP:
        {
            gxG3PlcHybrid6LoWPANAdaptationLayerSetup *it = (gxG3PlcHybrid6LoWPANAdaptationLayerSetup *)object;
            if (arr_isAttached(&it->adpRoutingTable))
            {
                it->adpRoutingTable.size = 0;
            }
            else
            {
                arr_clear(&it->adpRoutingTable);
            }
            if (arr_isAttached(&it->adpBlacklistTable))
            {
                it->adpBlacklistTable.size = 0;
            }
            else
            {
                arr_clear(&it->adpBlacklistTable);
            }
            if (arr_isAttached(&it->adpRoutingConfigurationRf))
            {
                it->adpRoutingConfigurationRf.size = 0;
            }
            else
            {
                arr_clear(&it->adpRoutingConfigurationRf);
            }
            (void)it;
            break;
        }
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
        case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
            bb_clear(&((gxMeasurementDataMonitoring *)object)->waveformData);
            break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
        case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
            bb_clear(&((gxSensorManager *)object)->serialNumber);
            bb_clear(&((gxSensorManager *)object)->metrologicalIdentification);
            bb_clear(&((gxSensorManager *)object)->adjustmentMethod);
            var_clear(&((gxSensorManager *)object)->rawValue);
            var_clear(&((gxSensorManager *)object)->status);
            var_clear(&((gxSensorManager *)object)->rawValueThresholds);
            obj_clearSensorManagerRawValueActions(&((gxSensorManager *)object)->rawValueActions);
            var_clear(&((gxSensorManager *)object)->processedValueThresholds);
            obj_clearSensorManagerProcessedValueActions(&((gxSensorManager *)object)->processedValueActions);
            var_clear(&((gxSensorManager *)object)->defaultRawValue);
            break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
        case DLMS_OBJECT_TYPE_IEC_62055_41_ATTRIBUTES:
            bb_clear(&((gxIEC6205541Attributes *)object)->commodity);
            bb_clear(&((gxIEC6205541Attributes *)object)->tokenCarrierTypes);
            bb_clear(&((gxIEC6205541Attributes *)object)->stsCertificate);
            break;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
        case DLMS_OBJECT_TYPE_ATTESTATION:
            bb_clear(&((gxAttestation *)object)->attestationToken);
            obj_clearAttestationCertificates(&((gxAttestation *)object)->certificates);
            bb_clear(&((gxAttestation *)object)->qualificationDeclaration);
            break;
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_COAP_SETUP
        case DLMS_OBJECT_TYPE_COAP_SETUP:
            bb_clear(&((gxCoAPSetup *)object)->coAPUriPath);
            var_clear(&((gxCoAPSetup *)object)->wrapperVersion);
            break;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
            break;
#endif

#ifndef DLMS_IGNORE_DATA
        case DLMS_OBJECT_TYPE_DATA:
            var_clear(&((gxData *)object)->value);
            break;
#endif /*DLMS_IGNORE_DATA */
#ifndef DLMS_IGNORE_REGISTER
        case DLMS_OBJECT_TYPE_REGISTER:
            var_clear(&((gxRegister *)object)->value);
            break;
#endif /*DLMS_IGNORE_REGISTER */
#ifndef DLMS_IGNORE_CLOCK
        case DLMS_OBJECT_TYPE_CLOCK:
            /*Clock object do not need to clean. */
            break;
#endif /*DLMS_IGNORE_CLOCK */
#ifndef DLMS_IGNORE_ACTION_SCHEDULE
        case DLMS_OBJECT_TYPE_ACTION_SCHEDULE:
            arr_clear(&((gxActionSchedule *)object)->executionTime);
            break;
#endif /*DLMS_IGNORE_ACTION_SCHEDULE */
#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
        case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
            bb_clear(&((gxActivityCalendar *)object)->calendarNameActive);
            bb_clear(&((gxActivityCalendar *)object)->calendarNamePassive);
            if ((ret = obj_clearSeasonProfile(&((gxActivityCalendar *)object)->seasonProfileActive)) != 0 ||
                (ret = obj_clearWeekProfileTable(&((gxActivityCalendar *)object)->weekProfileTableActive)) != 0 ||
                (ret = obj_clearDayProfileTable(&((gxActivityCalendar *)object)->dayProfileTableActive)) != 0 ||
                (ret = obj_clearSeasonProfile(&((gxActivityCalendar *)object)->seasonProfilePassive)) != 0 ||
                (ret = obj_clearWeekProfileTable(&((gxActivityCalendar *)object)->weekProfileTablePassive)) != 0 ||
                (ret = obj_clearDayProfileTable(&((gxActivityCalendar *)object)->dayProfileTablePassive)) != 0)
            {
            }
            break;
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
        case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
            oa_empty(&((gxAssociationLogicalName *)object)->objectList);
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
            bb_clear(&((gxAssociationLogicalName *)object)->clientView);
#endif
            ((gxAssociationLogicalName *)object)->xDLMSContextInfo.conformance = (DLMS_CONFORMANCE)0;
            bb_clear(&((gxAssociationLogicalName *)object)->xDLMSContextInfo.cypheringInfo);
            bb_clear(&((gxAssociationLogicalName *)object)->secret);
            obj_clearUserList(&((gxAssociationLogicalName *)object)->userList);
#ifdef DLMS_IGNORE_MALLOC
            ((gxAssociationLogicalName *)object)->currentUser.id = -1;
            ((gxAssociationLogicalName *)object)->currentUser.name[0] = 0;
#else
            if (((gxAssociationLogicalName *)object)->currentUser.value != NULL)
            {
                gxfree(((gxAssociationLogicalName *)object)->currentUser.value);
                ((gxAssociationLogicalName *)object)->currentUser.value = NULL;
            }
#endif /*DLMS_IGNORE_MALLOC */
            break;
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
        case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME:
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
            oa_empty(&((gxAssociationShortName *)object)->objectList);
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
            bb_clear(&((gxAssociationShortName *)object)->clientRights);
#endif
            bb_clear(&((gxAssociationShortName *)object)->secret);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
            break;
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
#ifndef DLMS_IGNORE_AUTO_ANSWER
        case DLMS_OBJECT_TYPE_AUTO_ANSWER:
#if DLMS_AUTO_ANSWER_VERSION >= 2
            var_clear(&((gxAutoAnswer *)object)->allowedCallers);
#endif
            arr_clearKeyValuePair(&((gxAutoAnswer *)object)->listeningWindow);
            break;
#endif /*DLMS_IGNORE_AUTO_ANSWER */
#ifndef DLMS_IGNORE_AUTO_CONNECT
        case DLMS_OBJECT_TYPE_AUTO_CONNECT:
            arr_clearKeyValuePair(&((gxAutoConnect *)object)->callingWindow);
            arr_clearStrings(&((gxAutoConnect *)object)->destinations);
            break;
#endif /*DLMS_IGNORE_AUTO_CONNECT */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
        case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
            var_clear(&((gxDemandRegister *)object)->currentAverageValue);
            var_clear(&((gxDemandRegister *)object)->lastAverageValue);
            var_clear(&((gxDemandRegister *)object)->status);
            break;
#endif /*DLMS_IGNORE_DEMAND_REGISTER */
#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP
        case DLMS_OBJECT_TYPE_MAC_ADDRESS_SETUP:
            bb_clear(&((gxMacAddressSetup *)object)->macAddress);
            break;
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
        case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
            var_clear(&((gxExtendedRegister *)object)->status);
            break;
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */
#ifndef DLMS_IGNORE_GPRS_SETUP
        case DLMS_OBJECT_TYPE_GPRS_SETUP:
            bb_clear(&((gxGPRSSetup *)object)->apn);
            break;
#endif /*DLMS_IGNORE_GPRS_SETUP */
#ifndef DLMS_IGNORE_SECURITY_SETUP
        case DLMS_OBJECT_TYPE_SECURITY_SETUP:
            bb_clear(&((gxSecuritySetup *)object)->clientSystemTitle);
            bb_clear(&((gxSecuritySetup *)object)->serverSystemTitle);
#ifndef DLMS_IGNORE_MALLOC
            bb_clear(&((gxSecuritySetup *)object)->guek);
            bb_clear(&((gxSecuritySetup *)object)->gbek);
            bb_clear(&((gxSecuritySetup *)object)->gak);
#endif /*DLMS_IGNORE_MALLOC */
            obj_clearCertificateInfo(&((gxSecuritySetup *)object)->certificates);
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
            priv_clear(&((gxSecuritySetup *)object)->signingKey);
            priv_clear(&((gxSecuritySetup *)object)->keyAgreementKey);
            priv_clear(&((gxSecuritySetup *)object)->tlsKey);
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
            break;
#endif /*DLMS_IGNORE_SECURITY_SETUP */
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
        case DLMS_OBJECT_TYPE_IEC_HDLC_SETUP:
            /*Do nothing. */
            break;
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
        case DLMS_OBJECT_TYPE_IEC_LOCAL_PORT_SETUP:
            bb_clear(&((gxLocalPortSetup *)object)->password1);
            bb_clear(&((gxLocalPortSetup *)object)->password2);
            bb_clear(&((gxLocalPortSetup *)object)->password5);
            bb_clear(&((gxLocalPortSetup *)object)->deviceAddress);
            break;
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */
#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
        case DLMS_OBJECT_TYPE_IEC_TWISTED_PAIR_SETUP:
            bb_clear(&((gxIecTwistedPairSetup *)object)->primaryAddresses);
            bb_clear(&((gxIecTwistedPairSetup *)object)->tabis);
            break;
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */
#ifndef DLMS_IGNORE_IP4_SETUP
        case DLMS_OBJECT_TYPE_IP4_SETUP:
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ((gxIp4Setup *)object)->dataLinkLayer = NULL;
#else
            memset(((gxIp4Setup *)object)->dataLinkLayerReference, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            var_clear(&((gxIp4Setup *)object)->value);
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
            arr_clear(&((gxIp4Setup *)object)->multicastIPAddress);
#else
            va_clear(&((gxIp4Setup *)object)->multicastIPAddress);
#endif /*DLMS_IGNORE_MALLOC */

            obj_clearIP4SetupOptions(&((gxIp4Setup *)object)->ipOptions);
            break;
#endif /*DLMS_IGNORE_IP4_SETUP */
#ifndef DLMS_IGNORE_IP6_SETUP
        case DLMS_OBJECT_TYPE_IP6_SETUP:
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ((gxIp6Setup *)object)->dataLinkLayer = NULL;
#else
            memset(((gxIp6Setup *)object)->dataLinkLayerReference, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#ifdef DLMS_IGNORE_MALLOC
            arr_clear(&((gxIp6Setup *)object)->multicastIPAddress);
            arr_clear(&((gxIp6Setup *)object)->unicastIPAddress);
            arr_clear(&((gxIp6Setup *)object)->gatewayIPAddress);
            arr_clear(&((gxIp6Setup *)object)->neighborDiscoverySetup);
#else
            arr_clear(&((gxIp6Setup *)object)->multicastIPAddress);
            arr_clear(&((gxIp6Setup *)object)->unicastIPAddress);
            arr_clear(&((gxIp6Setup *)object)->gatewayIPAddress);
            arr_clear(&((gxIp6Setup *)object)->neighborDiscoverySetup);
#endif /*DLMS_IGNORE_MALLOC */
            break;
#endif /*DLMS_IGNORE_IP6_SETUP */
#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
        case DLMS_OBJECT_TYPE_MBUS_SLAVE_PORT_SETUP:
            /*Do nothing. */
            break;
#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
#ifndef DLMS_IGNORE_IMAGE_TRANSFER
        case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        {
#ifndef DLMS_IGNORE_MALLOC
            gxImageActivateInfo *it;
            int pos = 0;
            while (pos != ((gxImageTransfer *)object)->imageActivateInfo.size)
            {
                if (arr_getByIndex(&((gxImageTransfer *)object)->imageActivateInfo, pos, (void **)&it) == 0)
                {
                    bb_clear(&it->identification);
                    bb_clear(&it->signature);
                }
                ++pos;
            }
#endif /*DLMS_IGNORE_MALLOC */
            ba_clear(&((gxImageTransfer *)object)->imageTransferredBlocksStatus);
            arr_clear(&((gxImageTransfer *)object)->imageActivateInfo);
            break;
        }
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */
#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
        case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
            /*Do nothing. */
            break;
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */
#ifndef DLMS_IGNORE_LIMITER
        case DLMS_OBJECT_TYPE_LIMITER:
            var_clear(&((gxLimiter *)object)->thresholdActive);
            var_clear(&((gxLimiter *)object)->thresholdNormal);
            var_clear(&((gxLimiter *)object)->thresholdEmergency);
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
            arr_clear(&((gxLimiter *)object)->emergencyProfileGroupIDs);
#else
            va_clear(&((gxLimiter *)object)->emergencyProfileGroupIDs);
#endif /*DLMS_IGNORE_MALLOC */
            break;
#endif /*DLMS_IGNORE_LIMITER */
#ifndef DLMS_IGNORE_MBUS_CLIENT
        case DLMS_OBJECT_TYPE_MBUS_CLIENT:
#if DLMS_MBUS_CLIENT_VERSION >= 2
            var_clear(&((gxMBusClient *)object)->invocationStatus);
#endif
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ((gxMBusClient *)object)->mBusPort = NULL;
#else
            memset(((gxMBusClient *)object)->mBusPortReference, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#ifdef DLMS_IGNORE_MALLOC
            arr_clear(&((gxMBusClient *)object)->captureDefinition);
#else
            obj_clearMBusCaptureDefinition(&((gxMBusClient *)object)->captureDefinition);
#endif
            break;
#endif /*DLMS_IGNORE_MBUS_CLIENT */
#ifndef DLMS_IGNORE_MODEM_CONFIGURATION
        case DLMS_OBJECT_TYPE_MODEM_CONFIGURATION:
            ret = obj_clearModemConfigurationInitialisationStrings(&((gxModemConfiguration *)object)->initialisationStrings);
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
            assert(ret == 0);
#endif
            arr_clearStrings(&((gxModemConfiguration *)object)->modemProfile);
            break;
#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */
#ifndef DLMS_IGNORE_PPP_SETUP
        case DLMS_OBJECT_TYPE_PPP_SETUP:
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ((gxPppSetup *)object)->phy = NULL;
#else
            memset(((gxPppSetup *)object)->PHYReference, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            bb_clear(&((gxPppSetup *)object)->userName);
            bb_clear(&((gxPppSetup *)object)->password);
            obj_clearPPPSetupIPCPOptions(&((gxPppSetup *)object)->ipcpOptions);
            obj_clearPPPSetupLCPOptions(&((gxPppSetup *)object)->lcpOptions);
            break;
#endif /*DLMS_IGNORE_PPP_SETUP */
#ifndef DLMS_IGNORE_PROFILE_GENERIC
        case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
#ifndef DLMS_IGNORE_MALLOC
            obj_clearProfileGenericBuffer(&((gxProfileGeneric *)object)->buffer);
#endif /*DLMS_IGNORE_MALLOC */
            obj_clearProfileGenericCaptureObjects(&((gxProfileGeneric *)object)->captureObjects);
            break;
#endif /*DLMS_IGNORE_PROFILE_GENERIC */
#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
        case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES))
            oa_empty(&((gxRegisterActivation *)object)->registerAssignment);
#else
            obj_clearRegisterActivationAssignment(&((gxRegisterActivation *)object)->registerAssignment);
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC)) */
            obj_clearRegisterActivationMaskList(&((gxRegisterActivation *)object)->maskList);
            bb_clear(&((gxRegisterActivation *)object)->activeMask);
            break;
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */
#ifndef DLMS_IGNORE_REGISTER_MONITOR
        case DLMS_OBJECT_TYPE_REGISTER_MONITOR:
            va_clear(&((gxRegisterMonitor *)object)->thresholds);
            va_clear(&((gxRegisterMonitor *)object)->lastValues);
            obj_clearRegisterMonitorActions(&((gxRegisterMonitor *)object)->actions);
            break;
#endif /*DLMS_IGNORE_REGISTER_MONITOR */
#ifndef DLMS_IGNORE_REGISTER_TABLE
        case DLMS_OBJECT_TYPE_REGISTER_TABLE:
            va_clear(&((gxRegisterTable *)object)->tableCellValues);
            bb_clear(&((gxRegisterTable *)object)->tableCellDefinition.groupEValues);
            break;
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
        case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_STARTUP:
            bb_clear(&((gxZigBeeSasStartup *)object)->extendedPanId);
            bb_clear(&((gxZigBeeSasStartup *)object)->trustCenterAddress);
            bb_clear(&((gxZigBeeSasStartup *)object)->linkKey);
            bb_clear(&((gxZigBeeSasStartup *)object)->networkKey);
            break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
        case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_JOIN:
            break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
        case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_APS_FRAGMENTATION:
            break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
        case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
            obj_clearActiveDevices(&((gxZigBeeNetworkControl *)object)->activeDevices);
            break;
#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */
#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
        case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
            obj_clearSapList(&((gxSapAssignment *)object)->sapAssignmentList);
            break;
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */
#ifndef DLMS_IGNORE_SCHEDULE
        case DLMS_OBJECT_TYPE_SCHEDULE:
            obj_clearScheduleEntries(&((gxSchedule *)object)->entries);
            break;
#endif /*DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
        case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
            obj_clearScriptTable(&((gxScriptTable *)object)->scripts);
            break;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SMTP_SETUP
        case DLMS_OBJECT_TYPE_SMTP_SETUP:
            bb_clear(&((gxSmtpSetup *)object)->userName);
            bb_clear(&((gxSmtpSetup *)object)->loginPassword);
            bb_clear(&((gxSmtpSetup *)object)->serverAddress);
            bb_clear(&((gxSmtpSetup *)object)->senderAddress);
            break;
#endif
#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
        case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
            arr_clear(&((gxSpecialDaysTable *)object)->entries);
            break;
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */
#ifndef DLMS_IGNORE_STATUS_MAPPING
        case DLMS_OBJECT_TYPE_STATUS_MAPPING:
            var_clear(&((gxStatusMapping *)object)->statusWord);
            var_clear(&((gxStatusMapping *)object)->mappingTable.referenceTableMapping);
            break;
#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
        case DLMS_OBJECT_TYPE_TCP_UDP_SETUP:
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ((gxTcpUdpSetup *)object)->ipSetup = NULL;
#else
            memset(&((gxTcpUdpSetup *)object)->ipReference, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

            break;
#endif /*DLMS_IGNORE_TCP_UDP_SETUP */
#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
            arr_clear(&((gxMbusDiagnostic *)object)->broadcastFrames);
            break;
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */
#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
        case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
            break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
        case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
            arr_clear(&((gxG3PlcMacSetup *)object)->keyTable);
            ba_clear(&((gxG3PlcMacSetup *)object)->toneMask);
            obj_clearNeighbourTable(&((gxG3PlcMacSetup *)object)->neighbourTable);
            arr_clear(&((gxG3PlcMacSetup *)object)->macPosTable);
            break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN
        case DLMS_OBJECT_TYPE_G3_PLC_6LO_WPAN:
            bb_clear(&((gxG3Plc6LoWPAN *)object)->prefixTable);
            arr_clear(&((gxG3Plc6LoWPAN *)object)->routingConfiguration);
            arr_clear(&((gxG3Plc6LoWPAN *)object)->routingTable);
            arr_clear(&((gxG3Plc6LoWPAN *)object)->contextInformationTable);
            arr_clear(&((gxG3Plc6LoWPAN *)object)->blacklistTable);
            arr_clear(&((gxG3Plc6LoWPAN *)object)->broadcastLogTable);
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
            arr_clear(&((gxG3Plc6LoWPAN *)object)->groupTable);
            arr_clear(&((gxG3Plc6LoWPAN *)object)->destinationAddress);
#else
            va_clear(&((gxG3Plc6LoWPAN *)object)->groupTable);
            va_clear(&((gxG3Plc6LoWPAN *)object)->destinationAddress);
#endif /*DLMS_IGNORE_MALLOC             */
            break;
#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */
#ifndef DLMS_IGNORE_FUNCTION_CONTROL
        case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
            obj_clearActivationStatus(&((gxFunctionControl *)object)->activationStatus);
            obj_clearFunctionList(&((gxFunctionControl *)object)->functions);
            break;
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */
#ifndef DLMS_IGNORE_ARRAY_MANAGER
        case DLMS_OBJECT_TYPE_ARRAY_MANAGER:
            arr_clear(&((gxArrayManager *)object)->elements);
            break;
#endif /*DLMS_IGNORE_ARRAY_MANAGER */
#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
        case DLMS_OBJECT_TYPE_MBUS_PORT_SETUP:
            arr_clearKeyValuePair(&((gxMBusPortSetup *)object)->listeningWindow);
            break;
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */
#ifndef DLMS_IGNORE_UTILITY_TABLES
        case DLMS_OBJECT_TYPE_UTILITY_TABLES:
            bb_clear(&((gxUtilityTables *)object)->buffer);
            break;
#endif /*DLMS_IGNORE_UTILITY_TABLES */
#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
        case DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP:
            /*Do nothing. */
            break;
#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */
#ifndef DLMS_IGNORE_PUSH_SETUP
        case DLMS_OBJECT_TYPE_PUSH_SETUP:
            ((gxPushSetup *)object)->confirmationPending = 0;
            ((gxPushSetup *)object)->pendingInvokeId = 0;
            bb_clear(&((gxPushSetup *)object)->delivery.data);
            ((gxPushSetup *)object)->delivery.status = DLMS_PUSH_STATUS_IDLE;
            ((gxPushSetup *)object)->delivery.managed = 0;
            ((gxPushSetup *)object)->delivery.awaitingSendResult = 0;
#if DLMS_PUSH_SETUP_VERSION >= 1
            bb_clear(&((gxPushSetup *)object)->captureOptions);
#endif
            obj_clearPushObjectList(&((gxPushSetup *)object)->pushObjectList);
            obj_clearPushProtectionParameters(&((gxPushSetup *)object)->pushProtectionParameters);
#ifdef DLMS_IGNORE_MALLOC
            ((gxPushSetup *)object)->destination.size = 0;
#else
            bb_clear(&((gxPushSetup *)object)->destination);
#endif /*DLMS_IGNORE_MALLOC */
            arr_clearKeyValuePair(&((gxPushSetup *)object)->communicationWindow);
            break;

#endif /*DLMS_IGNORE_PUSH_SETUP */
#ifndef DLMS_IGNORE_ACCOUNT
        case DLMS_OBJECT_TYPE_ACCOUNT:
            arr_clear(&((gxAccount *)object)->creditReferences);
            arr_clear(&((gxAccount *)object)->chargeReferences);
            arr_clear(&((gxAccount *)object)->creditChargeConfigurations);
            arr_clear(&((gxAccount *)object)->tokenGatewayConfigurations);
#ifdef DLMS_IGNORE_MALLOC
            ((gxAccount *)object)->currency.name.size = 0;
#else
            bb_clear(&((gxAccount *)object)->currency.name);
#endif /*DLMS_IGNORE_MALLOC */
            break;
#endif /*DLMS_IGNORE_ACCOUNT */
#ifndef DLMS_IGNORE_CREDIT
        case DLMS_OBJECT_TYPE_CREDIT:
            ((gxCredit *)object)->creditConfiguration = DLMS_CREDIT_CONFIGURATION_NONE;
            break;
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_CHARGE
        case DLMS_OBJECT_TYPE_CHARGE:
            ((gxCharge *)object)->chargeConfiguration = DLMS_CHARGE_CONFIGURATION_NONE;
            obj_clearChargeTables(&((gxCharge *)object)->unitChargeActive.chargeTables);
            obj_clearChargeTables(&((gxCharge *)object)->unitChargePassive.chargeTables);
            break;
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
        case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
            bb_clear(&((gxTokenGateway *)object)->token);
            obj_clearByteBufferList(&((gxTokenGateway *)object)->descriptions);
            ba_clear(&((gxTokenGateway *)object)->dataValue);
            break;
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */
#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
        case DLMS_OBJECT_TYPE_GSM_DIAGNOSTIC:
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
            gxfree(((gxGsmDiagnostic *)object)->operatorName);
            ((gxGsmDiagnostic *)object)->operatorName = NULL;
#else
            bb_clear(&((gxGsmDiagnostic *)object)->operatorName);
#endif /*!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */
            arr_clear(&((gxGsmDiagnostic *)object)->adjacentCells);
            break;
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */
#ifndef DLMS_IGNORE_COMPACT_DATA
        case DLMS_OBJECT_TYPE_COMPACT_DATA:
            bb_clear(&((gxCompactData *)object)->buffer);
#if DLMS_COMPACT_DATA_VERSION >= 1
            bb_clear(&((gxCompactData *)object)->captureOptions);
#endif
            obj_clearProfileGenericCaptureObjects(&((gxCompactData *)object)->captureObjects);
            bb_clear(&((gxCompactData *)object)->templateDescription);
            break;
#endif /*DLMS_IGNORE_COMPACT_DATA */
#ifndef DLMS_IGNORE_PARAMETER_MONITOR
        case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
#if DLMS_PARAMETER_MONITOR_VERSION >= 1
            var_clear(&((gxParameterMonitor *)object)->parameterListName);
            var_clear(&((gxParameterMonitor *)object)->parameterValueDigest);
            var_clear(&((gxParameterMonitor *)object)->parameterValues);
#endif
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ((gxParameterMonitor *)object)->changedParameter.target = NULL;
#else
            ((gxParameterMonitor *)object)->changedParameter.type = DLMS_OBJECT_TYPE_NONE;
            memset(((gxParameterMonitor *)object)->changedParameter.logicalName, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            var_clear(&((gxParameterMonitor *)object)->changedParameter.value);
            obj_clearParametersList(&((gxParameterMonitor *)object)->parameters);
            break;
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */
#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
        case DLMS_OBJECT_TYPE_LLC_SSCS_SETUP:
            break;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
        case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS:
            break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
        case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_SETUP:
            break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
        case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS:
            bb_clear(&((gxPrimeNbOfdmPlcMacFunctionalParameters *)object)->sna);
            break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
        case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_COUNTERS:
            break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
        case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA:
            arr_clear(&((gxPrimeNbOfdmPlcMacNetworkAdministrationData *)object)->multicastEntries);
            arr_clear(&((gxPrimeNbOfdmPlcMacNetworkAdministrationData *)object)->switchTable);
            arr_clear(&((gxPrimeNbOfdmPlcMacNetworkAdministrationData *)object)->directTable);
            obj_clearAvailableSwitches(&((gxPrimeNbOfdmPlcMacNetworkAdministrationData *)object)->availableSwitches);
            arr_clear(&((gxPrimeNbOfdmPlcMacNetworkAdministrationData *)object)->communications);
            break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
        case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION:
            bb_clear(&((gxPrimeNbOfdmPlcApplicationsIdentification *)object)->firmwareVersion);
            break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
        case DLMS_OBJECT_TYPE_ARBITRATOR:
            arr_clear(&((gxArbitrator *)object)->actions);
            obj_clearBitArrayList(&((gxArbitrator *)object)->permissionsTable);
            obj_clearVariantList(&((gxArbitrator *)object)->weightingsTable);
            obj_clearBitArrayList(&((gxArbitrator *)object)->mostRecentRequestsTable);
            break;
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
        case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE1_SETUP:
            break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
        case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE2_SETUP:
            break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
        case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE3_SETUP:
            break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
        case DLMS_OBJECT_TYPE_SFSK_ACTIVE_INITIATOR:
            bb_clear(&((gxSFSKActiveInitiator *)object)->systemTitle);
            break;
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
        case DLMS_OBJECT_TYPE_SFSK_MAC_COUNTERS:
            arr_clear(&((gxFSKMacCounters *)object)->synchronizationRegister);
            arr_clear(&((gxFSKMacCounters *)object)->broadcastFramesCounter);
            break;
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
        case DLMS_OBJECT_TYPE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS:
            break;
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
        case DLMS_OBJECT_TYPE_SFSK_PHY_MAC_SETUP:
            arr_clear(&((gxSFSKPhyMacSetUp *)object)->macGroupAddresses);
            break;
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
        case DLMS_OBJECT_TYPE_SFSK_REPORTING_SYSTEM_LIST:
            obj_clearByteBufferList(&((gxSFSKReportingSystemList *)object)->reportingSystemList);
            break;
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */
#ifndef DLMS_IGNORE_LTE_MONITORING
        case DLMS_OBJECT_TYPE_LTE_MONITORING:
            break;
#endif /*DLMS_IGNORE_LTE_MONITORING */
#ifndef DLMS_IGNORE_NTP_SETUP
        case DLMS_OBJECT_TYPE_NTP_SETUP:
            bb_clear(&((gxNtpSetup *)object)->serverAddress);
            bb_clear(&((gxNtpSetup *)object)->clientKey);
            obj_clearNtpSetupKeys(&((gxNtpSetup *)object)->keys);
            break;
#endif /*DLMS_IGNORE_IP6_SETUP */

#ifdef DLMS_ITALIAN_STANDARD
        case DLMS_OBJECT_TYPE_TARIFF_PLAN:
        {
            bb_clear(&((gxTariffPlan *)object)->calendarName);
            ba_clear(&((gxTariffPlan *)object)->plan.weeklyActivation);
#ifdef DLMS_IGNORE_MALLOC
            arr_clear(&((gxTariffPlan *)object)->plan.specialDays);
#else
            va_clear(&((gxTariffPlan *)object)->plan.specialDays);
#endif
            break;
        }
#endif           /*DLMS_ITALIAN_STANDARD */
        default: /*Unknown type. */
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
            assert(0);
#endif
            break;
        }
    }
#if !(defined(_WIN32) || defined(_WIN64) || defined(__linux__))
    if (ret == 0)
    {
        /*Remove warning. */
    }
#endif
}

unsigned char obj_attributeCount(gxObject *object)
{
    unsigned char ret;
#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    if (object->objectType == DLMS_OBJECT_TYPE_IEC_61334_4_32_LLC_SETUP)
    {
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST)
        if (object->version == 1)
        {
            return 3;
        }
#endif
        return 2;
    }
#endif
    switch (object->objectType)
    {
#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
        ret = 10;
        break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    case DLMS_OBJECT_TYPE_WIRELESS_MODE_Q_CHANNEL:
        ret = 4;
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
        ret = 15;
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
        ret = 6;
        break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
        ret = 9;
        break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
        ret = 13;
        break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
        ret = 5;
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
        ret = 4;
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
        ret = 7;
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
        ret = 11;
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
        ret = 14;
        break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_IDENTIFICATION:
        ret = 6;
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_PROTOCOL_SETUP:
        ret = 2;
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS:
        ret = 11;
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC:
        ret = 9;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_MAC_SETUP:
        ret = 9;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_CPAS_SETUP:
        ret = 4;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_IP_SSAS_SETUP:
        ret = 3;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_HDLC_SSAS_SETUP:
        ret = 2;
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS:
        ret = 9;
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP:
        ret = object->version == 0 ? 15 : 38;
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP:
        ret = object->version == 0 ? 7 : 19;
        break;
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
        ret = 9;
        break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
        ret = 15;
        break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    case DLMS_OBJECT_TYPE_IEC_62055_41_ATTRIBUTES:
        ret = 12;
        break;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    case DLMS_OBJECT_TYPE_ATTESTATION:
        ret = 4;
        break;
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_COAP_SETUP
    case DLMS_OBJECT_TYPE_COAP_SETUP:
        ret = 13;
        break;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
        ret = 5;
        break;
#endif

    case DLMS_OBJECT_TYPE_DATA:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_REGISTER:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_ACTION_SCHEDULE:
        ret = 4;
        break;
    case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
        ret = 10;
        break;
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
        if (object->version > DLMS_ASSOCIATION_LOGICAL_NAME_VERSION)
        {
            ret = 0;
            break;
        }
        /*user_list and current_user are in version 2. */
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
        if (object->version > 1)
        {
            ret = 11;
        }
        else
#endif
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 1
        if (object->version > 0)
        {
            ret = 9;
        }

        else
#endif
        {
            ret = 8;
        }
        break;
    case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME:
        if (object->version < 2)
        {
            ret = 2;
        }
        else if (object->version < 3)
        {
            ret = 4;
        }
        else
        {
            ret = 6;
        }
        break;
    case DLMS_OBJECT_TYPE_AUTO_ANSWER:
#if DLMS_AUTO_ANSWER_VERSION >= 2
        if (object->version >= 2)
        {
            return 7;
        }
#endif
        ret = 6;
        break;
    case DLMS_OBJECT_TYPE_AUTO_CONNECT:
        ret = 6;
        break;
    case DLMS_OBJECT_TYPE_CLOCK:
        ret = 9;
        break;
    case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
        ret = 9;
        break;
    case DLMS_OBJECT_TYPE_MAC_ADDRESS_SETUP:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
        ret = 5;
        break;
    case DLMS_OBJECT_TYPE_GPRS_SETUP:
        ret = 4;
        break;
    case DLMS_OBJECT_TYPE_SECURITY_SETUP:
        if (object->version == 0)
        {
            ret = 5;
        }
        else
        {
            ret = 6;
        }
        break;
    case DLMS_OBJECT_TYPE_IEC_HDLC_SETUP:
        ret = 9;
        break;
    case DLMS_OBJECT_TYPE_IEC_LOCAL_PORT_SETUP:
        ret = 9;
        break;
    case DLMS_OBJECT_TYPE_IEC_TWISTED_PAIR_SETUP:
        ret = 5;
        break;
    case DLMS_OBJECT_TYPE_IP4_SETUP:
        ret = 10;
        break;
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        ret = 10;
        break;
    case DLMS_OBJECT_TYPE_MBUS_SLAVE_PORT_SETUP:
        ret = 5;
        break;
    case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        ret = 7;
        break;
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        ret = 4;
        break;
    case DLMS_OBJECT_TYPE_LIMITER:
        ret = 11;
        break;
    case DLMS_OBJECT_TYPE_MBUS_CLIENT:
#if DLMS_MBUS_CLIENT_VERSION >= 2
        if (object->version >= 2)
        {
            return 16;
        }
#endif
#if DLMS_MBUS_CLIENT_VERSION >= 1
        if (object->version >= 1)
        {
            return 14;
        }
#endif
        ret = 12;
        break;
    case DLMS_OBJECT_TYPE_MODEM_CONFIGURATION:
        ret = 4;
        break;
    case DLMS_OBJECT_TYPE_PPP_SETUP:
        ret = 5;
        break;
    case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
        ret = 8;
        break;
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        ret = 4;
        break;
    case DLMS_OBJECT_TYPE_REGISTER_MONITOR:
        ret = 4;
        break;
#ifndef DLMS_IGNORE_REGISTER_TABLE
    case DLMS_OBJECT_TYPE_REGISTER_TABLE:
        ret = 4;
        break;
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_STARTUP:
        ret = 12;
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_JOIN:
        ret = 5;
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_APS_FRAGMENTATION:
        ret = 3;
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
        ret = 4;
        break;
#endif
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        ret = 2;
        break;
#ifndef DLMS_IGNORE_SCHEDULE
    case DLMS_OBJECT_TYPE_SCHEDULE:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SMTP_SETUP
    case DLMS_OBJECT_TYPE_SMTP_SETUP:
        ret = 6;
        break;
#endif
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        ret = 2;
        break;
#ifndef DLMS_IGNORE_STATUS_MAPPING
    case DLMS_OBJECT_TYPE_STATUS_MAPPING:
        ret = 3;
        break;
#endif /*DLMS_IGNORE_STATUS_MAPPING */
    case DLMS_OBJECT_TYPE_TCP_UDP_SETUP:
        ret = 6;
        break;
    case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
        ret = 9;
        break;
    case DLMS_OBJECT_TYPE_MBUS_PORT_SETUP:
        ret = 11;
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
        ret = 10;
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
#if DLMS_G3_PLC_MAC_SETUP_VERSION >= 4
        if (object->version >= 4)
        {
            return 29;
        }
#endif
        if (object->version > 2)
        {
            ret = 26;
        }
        else if (object->version == 2)
        {
            ret = 25;
        }
        else
        {
            /*Object version is one or zero. */
            ret = 22;
        }
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_6LO_WPAN:
#if DLMS_G3_PLC_6LO_WPAN_VERSION >= 4
        if (object->version >= 4)
        {
            return 40;
        }
#endif
        if (object->version > 2)
        {
            /*Version #3. */
            ret = 23;
        }
        else if (object->version == 2)
        {
            ret = 21;
        }
        else if (object->version == 1)
        {
            ret = 19;
        }
        else
        {
            /*Object version is zero. */
            ret = 16;
        }
        break;
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_ARRAY_MANAGER:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_UTILITY_TABLES:
        ret = 4;
        break;
    case DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_PUSH_SETUP:
        if (object->version > DLMS_PUSH_SETUP_VERSION)
        {
            ret = 0;
            break;
        }
#if DLMS_PUSH_SETUP_VERSION >= 2
        if (object->version >= 2)
        {
            ret = 13;
        }
        else
#endif
#if DLMS_PUSH_SETUP_VERSION >= 1
        if (object->version == 1)
        {
            ret = 10;
        }
        else
#endif
        {
            ret = 7;
        }
        break;
    case DLMS_OBJECT_TYPE_DATA_PROTECTION:
        ret = 6;
        break;
    case DLMS_OBJECT_TYPE_ACCOUNT:
        ret = 19;
        break;
    case DLMS_OBJECT_TYPE_CREDIT:
        ret = 11;
        break;
    case DLMS_OBJECT_TYPE_CHARGE:
        ret = 13;
        break;
    case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
        ret = 6;
        break;
    case DLMS_OBJECT_TYPE_COMPACT_DATA:
        return 6;
#ifdef DLMS_ITALIAN_STANDARD
    case DLMS_OBJECT_TYPE_TARIFF_PLAN:
        ret = 5;
        break;
#endif /*DLMS_ITALIAN_STANDARD */
    case DLMS_OBJECT_TYPE_GSM_DIAGNOSTIC:
        ret = 8;
        break;
    case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
#if DLMS_PARAMETER_MONITOR_VERSION >= 1
        if (object->version >= 1)
        {
            return 8;
        }
#endif
        ret = 4;
        break;
#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    case DLMS_OBJECT_TYPE_LLC_SSCS_SETUP:
        ret = 3;
        break;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS:
        ret = 5;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_SETUP:
        ret = 8;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS:
        ret = 14;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_COUNTERS:
        ret = 7;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA:
        ret = 6;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION:
        ret = 4;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
    case DLMS_OBJECT_TYPE_ARBITRATOR:
        ret = 6;
        break;
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE1_SETUP:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE2_SETUP:
        ret = 9;
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE3_SETUP:
        ret = 6;
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    case DLMS_OBJECT_TYPE_SFSK_ACTIVE_INITIATOR:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_SFSK_MAC_COUNTERS:
        ret = 8;
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    case DLMS_OBJECT_TYPE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS:
        ret = 5;
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    case DLMS_OBJECT_TYPE_SFSK_PHY_MAC_SETUP:
        ret = 15;
        break;
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
    case DLMS_OBJECT_TYPE_SFSK_REPORTING_SYSTEM_LIST:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */
#ifndef DLMS_IGNORE_LTE_MONITORING
    case DLMS_OBJECT_TYPE_LTE_MONITORING:
        ret = 3;
        break;
#endif /*DLMS_IGNORE_LTE_MONITORING */
#ifndef DLMS_IGNORE_NTP_SETUP
    case DLMS_OBJECT_TYPE_NTP_SETUP:
        ret = 7;
        break;
#endif /*DLMS_IGNORE_NTP_SETUP */
    default:
        /*Unknown type. */
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
        ret = 1;
        break;
    }
    return ret;
}

/*Returns collection of attributes to read. */
int obj_getAttributeIndexToRead(gxObject *object, gxByteBuffer *ba)
{
    unsigned char ch, pos;
    int ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    unsigned char cnt;
    bb_clear(ba);

    /*If register unit and scaler are read first if not read yet */
    if (object->objectType == DLMS_OBJECT_TYPE_REGISTER)
    {
#ifndef DLMS_IGNORE_REGISTER
        if (object->access == NULL)
        {
            if ((ret = bb_setUInt8(ba, 3)) == 0 &&
                (ret = bb_setUInt8(ba, 2)) == 0)
            {
            }
        }
        else
        {
            ret = 0;
            if (!((gxRegister *)object)->unitRead)
            {
                ret = bb_getUInt8ByIndex(&object->access->attributeAccessModes, 3 - 1, &ch);
                if (ret == 0 && ch != DLMS_ACCESS_MODE_NONE)
                {
                    ret = bb_setUInt8(ba, 3);
                }
            }
            if (ret == 0)
            {
                ret = bb_getUInt8ByIndex(&object->access->attributeAccessModes, 2 - 1, &ch);
                if (ret == 0 && ch != DLMS_ACCESS_MODE_NONE)
                {
                    ret = bb_setUInt8(ba, 2);
                }
            }
        }
#endif /*DLMS_IGNORE_REGISTER */
    }
    else if (object->objectType == DLMS_OBJECT_TYPE_EXTENDED_REGISTER)
    {
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
        /* Unit zero is valid. Read the scaler and unit before the value. */
        ret = bb_setUInt8(ba, 3);
        if (ret == 0 && (ret = bb_setUInt8(ba, 2)) == 0 &&
            (ret = bb_setUInt8(ba, 4)) == 0 &&
            (ret = bb_setUInt8(ba, 5)) == 0)
        {
        }
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */
    }
    else if (object->objectType == DLMS_OBJECT_TYPE_DEMAND_REGISTER)
    {
#ifndef DLMS_IGNORE_DEMAND_REGISTER
        if (!((gxDemandRegister *)object)->unitRead)
        {
            ret = bb_setUInt8(ba, 4);
        }
        else
        {
            ret = 0;
        }
        if (ret == 0 && (ret = bb_setUInt8(ba, 2)) == 0 &&
            (ret = bb_setUInt8(ba, 3)) == 0 &&
            (ret = bb_setUInt8(ba, 5)) == 0 &&
            (ret = bb_setUInt8(ba, 6)) == 0 &&
            (ret = bb_setUInt8(ba, 7)) == 0 &&
            (ret = bb_setUInt8(ba, 8)) == 0 &&
            (ret = bb_setUInt8(ba, 9)) == 0)
        {
        }
#endif /*DLMS_IGNORE_DEMAND_REGISTER */
    }
    else
    {
        cnt = obj_attributeCount(object) + 1;
        if ((ret = bb_capacity(ba, cnt)) == 0)
        {
            for (pos = 2; pos < cnt; ++pos)
            {
                if (object->access == NULL)
                {
                    if ((ret = bb_setUInt8(ba, pos)) != 0)
                    {
                        break;
                    }
                }
                else
                {
                    /* Read only attributes advertised as readable by the meter. */
                    if (pos > object->access->attributeAccessModes.size) break;
                    ret = bb_getUInt8ByIndex(&object->access->attributeAccessModes, pos - 1, &ch);
                    if (ret != 0) break;
                    if (ch == DLMS_ACCESS_MODE_READ || ch == DLMS_ACCESS_MODE_READ_WRITE ||
                        ch == DLMS_ACCESS_MODE_AUTHENTICATED_READ || ch == DLMS_ACCESS_MODE_AUTHENTICATED_READ_WRITE)
                    {
                        if ((ret = bb_setUInt8(ba, pos)) != 0) break;
                    }
                }
            }
        }
    }
    return ret;
}

unsigned char obj_methodCount(gxObject *object)
{
    unsigned char ret;
#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    if (object->objectType == DLMS_OBJECT_TYPE_IEC_61334_4_32_LLC_SETUP)
    {
        return 0;
    }
#endif
    switch (object->objectType)
    {
#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    case DLMS_OBJECT_TYPE_WIRELESS_MODE_Q_CHANNEL:
        ret = 0;
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
        ret = 1;
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
        ret = 1;
        break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
        ret = 1;
        break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
        ret = 1;
        break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
        ret = 0;
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
        ret = 0;
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
        ret = 1;
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
        ret = 3;
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
        ret = 1;
        break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_IDENTIFICATION:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_PROTOCOL_SETUP:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS:
        ret = object->version == 0 ? 0 : 1;
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC:
        ret = object->version == 0 ? 0 : 1;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_MAC_SETUP:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_CPAS_SETUP:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_IP_SSAS_SETUP:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_HDLC_SSAS_SETUP:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS:
        ret = 1;
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP:
        ret = 1;
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP:
        ret = 0;
        break;
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    case DLMS_OBJECT_TYPE_IEC_62055_41_ATTRIBUTES:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    case DLMS_OBJECT_TYPE_ATTESTATION:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_COAP_SETUP
    case DLMS_OBJECT_TYPE_COAP_SETUP:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
        ret = 1;
        break;
#endif

    case DLMS_OBJECT_TYPE_DATA:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_REGISTER:
        ret = 1;
        break;
    case DLMS_OBJECT_TYPE_ACTION_SCHEDULE:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
        ret = 1;
        break;
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
        if (object->version > DLMS_ASSOCIATION_LOGICAL_NAME_VERSION)
        {
            ret = 0;
            break;
        }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
        if (object->version > 1)
        {
            ret = 6;
        }
        else
#endif
        {
            ret = 4;
        }
        break;
    case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME:
        if (object->version < 3)
        {
            ret = 8;
        }
        else
        {
            ret = 10;
        }
        break;
    case DLMS_OBJECT_TYPE_AUTO_ANSWER:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_AUTO_CONNECT:
        ret = object->version == 0 ? 0 : 1;
        break;
    case DLMS_OBJECT_TYPE_CLOCK:
        ret = 6;
        break;
    case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_MAC_ADDRESS_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
        ret = 1;
        break;
    case DLMS_OBJECT_TYPE_GPRS_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_SECURITY_SETUP:
        if (object->version == 0)
        {
            ret = 2;
        }
        else
        {
            ret = 8;
        }
        break;
    case DLMS_OBJECT_TYPE_IEC_HDLC_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_IEC_LOCAL_PORT_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_IEC_TWISTED_PAIR_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_IP4_SETUP:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_MBUS_SLAVE_PORT_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        ret = 4;
        break;
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        ret = object->version >= 2 ? 4 : 2;
        break;
    case DLMS_OBJECT_TYPE_LIMITER:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_MBUS_CLIENT:
#if DLMS_MBUS_CLIENT_VERSION >= 2
        if (object->version >= 2)
        {
            return 10;
        }
#endif
        ret = 8;
        break;
    case DLMS_OBJECT_TYPE_MODEM_CONFIGURATION:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_PPP_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_REGISTER_MONITOR:
        ret = 0;
        break;
#ifndef DLMS_IGNORE_REGISTER_TABLE
    case DLMS_OBJECT_TYPE_REGISTER_TABLE:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_STARTUP:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_JOIN:
        ret = 0;
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_APS_FRAGMENTATION:
        ret = 0;
        break;
#endif
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        ret = 1;
        break;
#ifndef DLMS_IGNORE_SCHEDULE
    case DLMS_OBJECT_TYPE_SCHEDULE:
        ret = 3;
        break;
#endif /*DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SMTP_SETUP
    case DLMS_OBJECT_TYPE_SMTP_SETUP:
        ret = 0;
        break;
#endif
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        ret = 2;
        break;
#ifndef DLMS_IGNORE_STATUS_MAPPING
    case DLMS_OBJECT_TYPE_STATUS_MAPPING:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_STATUS_MAPPING */
    case DLMS_OBJECT_TYPE_TCP_UDP_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
        ret = 1;
        break;
    case DLMS_OBJECT_TYPE_MBUS_PORT_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
        ret = 1;
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
        if (object->version < 3)
        {
            ret = 1;
        }
        else
        {
            ret = 2;
        }
        break;
    case DLMS_OBJECT_TYPE_G3_PLC_6LO_WPAN:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_ARRAY_MANAGER:
        ret = 5;
        break;
    case DLMS_OBJECT_TYPE_UTILITY_TABLES:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_PUSH_SETUP:
        if (object->version > DLMS_PUSH_SETUP_VERSION)
        {
            ret = 0;
            break;
        }
#if DLMS_PUSH_SETUP_VERSION >= 2
        if (object->version >= 2)
        {
            ret = 2;
        }
        else
#endif
        {
            ret = 1;
        }
        break;
    case DLMS_OBJECT_TYPE_DATA_PROTECTION:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_ACCOUNT:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_CREDIT:
        ret = 3;
        break;
    case DLMS_OBJECT_TYPE_CHARGE:
        ret = 5;
        break;
    case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
        ret = 1;
        break;
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
        ret = 11;
        break;
#endif
    case DLMS_OBJECT_TYPE_GSM_DIAGNOSTIC:
        ret = 0;
        break;
    case DLMS_OBJECT_TYPE_COMPACT_DATA:
        ret = 2;
        break;
    case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
        ret = 2;
        break;
#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    case DLMS_OBJECT_TYPE_LLC_SSCS_SETUP:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_SETUP:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_COUNTERS:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
    case DLMS_OBJECT_TYPE_ARBITRATOR:
        ret = 2;
        break;
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE1_SETUP:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE2_SETUP:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE3_SETUP:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    case DLMS_OBJECT_TYPE_SFSK_ACTIVE_INITIATOR:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_SFSK_MAC_COUNTERS:
        ret = 1;
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    case DLMS_OBJECT_TYPE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    case DLMS_OBJECT_TYPE_SFSK_PHY_MAC_SETUP:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
    case DLMS_OBJECT_TYPE_SFSK_REPORTING_SYSTEM_LIST:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */
#ifndef DLMS_IGNORE_LTE_MONITORING
    case DLMS_OBJECT_TYPE_LTE_MONITORING:
        ret = 0;
        break;
#endif /*DLMS_IGNORE_LTE_MONITORING */
#ifndef DLMS_IGNORE_NTP_SETUP
    case DLMS_OBJECT_TYPE_NTP_SETUP:
        ret = 3;
        break;
#endif /*DLMS_IGNORE_NTP_SETUP */
#ifdef DLMS_ITALIAN_STANDARD
    case DLMS_OBJECT_TYPE_TARIFF_PLAN:
        ret = 0;
        break;
#endif /*DLMS_ITALIAN_STANDARD */
    default:
        /*Unknown type. */
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
        ret = 0;
    }
    return ret;
}

#ifndef DLMS_IGNORE_DATA_PROTECTION
void init_ProtectionParameter(gxProtectionParameter *target)
{
    target->type = DLMS_PROTECTION_TYPE_AUTHENTICATION;
    target->options.info.identifiedOptions = DLMS_IDENTIFIED_KEY_INFO_OPTIONS_GLOBAL_UNICAST_ENCRYPTION_KEY;
    target->options.info.type = DLMS_KEY_INFO_TYPE_IDENTIFIED_KEY;
    BYTE_BUFFER_INIT(&target->options.id);
    BYTE_BUFFER_INIT(&target->options.info.agreedOptions.cipheredData);
    BYTE_BUFFER_INIT(&target->options.info.agreedOptions.parameters);
    BYTE_BUFFER_INIT(&target->options.info.wrappedKeyoptions.data);
    BYTE_BUFFER_INIT(&target->options.information);
    BYTE_BUFFER_INIT(&target->options.originator);
    BYTE_BUFFER_INIT(&target->options.recipient);
}

void clear_ProtectionParameter(gxProtectionParameter *target)
{
    target->type = DLMS_PROTECTION_TYPE_AUTHENTICATION;
    target->options.info.identifiedOptions = DLMS_IDENTIFIED_KEY_INFO_OPTIONS_GLOBAL_UNICAST_ENCRYPTION_KEY;
    target->options.info.type = DLMS_KEY_INFO_TYPE_IDENTIFIED_KEY;
    bb_clear(&target->options.id);
    bb_clear(&target->options.info.agreedOptions.cipheredData);
    bb_clear(&target->options.info.agreedOptions.parameters);
    bb_clear(&target->options.info.wrappedKeyoptions.data);
    bb_clear(&target->options.information);
    bb_clear(&target->options.originator);
    bb_clear(&target->options.recipient);
}
#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
int obj_clearParametersList(gxArray *buffer)
{
    int ret = 0;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    int pos;
    gxKey *kv;
    /*Objects are not cleared because client owns them and clears them later. */
    for (pos = 0; pos != buffer->size; ++pos)
    {
        ret = arr_getByIndex(buffer, pos, (void **)&kv);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        gxfree(kv->value);
    }
#endif /* !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */
    arr_clear(buffer);
    return ret;
}
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

#ifndef DLMS_IGNORE_CLOCK
#ifndef DLMS_IGNORE_SERVER
void clock_updateDST(gxClock *object, gxtime *value)
{
    if (object->enabled && time_compare(&object->begin, value) != 1 && time_compare(&object->end, value) != -1)
    {
        object->status |= DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE;
    }
    else
    {
        object->status &= ~DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE;
    }
    object->time.status = object->status;
}
#endif /*DLMS_IGNORE_SERVER */

int clock_utcToMeterTime(gxClock *object, gxtime *value)
{
    if (value->deviation == 0 && object->timeZone != 0 && object->timeZone != -32768) /*-32768 = 0x8000 */
    {
#ifdef DLMS_USE_UTC_TIME_ZONE
        time_addMinutes(value, object->timeZone);
#else
        time_addMinutes(value, -object->timeZone);
#endif /*DLMS_USE_UTC_TIME_ZONE */
        value->deviation = object->timeZone;
    }
    /*If DST is enabled for the meter and it's not set for the time. */
    if ((object->status & DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE) != 0)
    {
#ifdef DLMS_USE_UTC_TIME_ZONE
        time_addMinutes(value, object->deviation);
        value->deviation += object->deviation;
#else
        time_addMinutes(value, object->deviation);
        value->deviation -= object->deviation;
#endif /*DLMS_USE_UTC_TIME_ZONE */
        value->status |= DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE;
    }
    else if ((object->status & DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE) == 0)
    {
        value->status &= ~DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE;
    }
    else if ((object->status & DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE) != 0 && (value->status & DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE) != 0)
    {
#ifdef DLMS_USE_UTC_TIME_ZONE
        value->deviation += object->deviation;
#else
        value->deviation -= object->deviation;
#endif /*DLMS_USE_UTC_TIME_ZONE */
    }
    return 0;
}

#endif /*DLMS_IGNORE_CLOCK */
