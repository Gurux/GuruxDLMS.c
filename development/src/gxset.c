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

#ifdef DLMS_WELMEC
#include "../include/server.h"
#endif
#include "../include/gxignore.h"

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif

#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include "../include/gxset.h"
#include "../include/cosem.h"
#include "../include/gxget.h"
#include "../include/helpers.h"
#include "../include/dlms.h"
#include <string.h>

#if !defined(DLMS_IGNORE_SENSOR_MANAGER) || !defined(DLMS_IGNORE_IEC_62055_41_ATTRIBUTES) || !defined(DLMS_IGNORE_ATTESTATION)
/* Allocate only when the destination owns its buffer; attached storage keeps its capacity. */
static int cosem_readPortString(gxByteBuffer *bb, gxByteBuffer *value, unsigned char type)
{
    int ret;
    uint16_t count;
    unsigned char tag;
    if ((ret = bb_getUInt8(bb, &tag)) != 0)
    {
        return ret;
    }
    if (tag != type)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    if (count > bb->size - bb->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_capacity(value, count)) != 0)
    {
        return ret;
    }
    if (count != 0)
    {
        memmove(value->data, bb->data + bb->position, count);
    }
    value->size = count;
    value->position = 0;
    bb->position += count;
    return 0;
}
#endif

#ifndef DLMS_IGNORE_SENSOR_MANAGER
static int cosem_readSensorVariant(gxByteBuffer *bb, dlmsVARIANT *value)
{
    /* Static CHOICE values require caller-owned storage for every variable
     * member, including array children, and never borrow the request buffer. */
    return cosem_getVariantStrict(bb, value);
}

static int cosem_readSensorLogicalName(gxByteBuffer *bb, unsigned char *value)
{
    unsigned char name[6];
    uint16_t size;
    int ret = cosem_getOctetString2(bb, name, 6, &size);
    if (ret != 0)
    {
        return ret;
    }
    if (size != 6)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    memcpy(value, name, 6);
    return 0;
}

static int cosem_checkSensorActions(gxByteBuffer *input)
{
    gxByteBuffer bb = *input;
    uint16_t count = 0xFFFF, pos, selector;
    unsigned char ln[6];
    int ret;
    if ((ret = cosem_checkArray(&bb, &count)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != count; ++pos)
    {
        if ((ret = cosem_checkStructure(&bb, 2)) != 0 ||
            (ret = cosem_checkStructure(&bb, 2)) != 0 ||
            (ret = cosem_readSensorLogicalName(&bb, ln)) != 0 ||
            (ret = cosem_getUInt16(&bb, &selector)) != 0 ||
            (ret = cosem_checkStructure(&bb, 2)) != 0 ||
            (ret = cosem_readSensorLogicalName(&bb, ln)) != 0 ||
            (ret = cosem_getUInt16(&bb, &selector)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING

static int cosem_readMeasurementWaveform(gxByteBuffer *bb, gxMeasurementDataMonitoring *object)
{
    int ret, width;
    uint16_t count;
    unsigned char tag, type;
    if ((ret = bb_getUInt8(bb, &tag)) != 0 ||
        (ret = bb_getUInt8(bb, &type)) != 0)
    {
        return ret;
    }
    width = cosem_getMeasurementSampleSize((DLMS_DATA_TYPE)type);
    if (tag != DLMS_DATA_TYPE_COMPACT_ARRAY || width == 0)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    if (count % width != 0 || count > bb->size - bb->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_capacity(&object->waveformData, count)) != 0)
    {
        return ret;
    }
    if (count != 0)
    {
        memmove(object->waveformData.data, bb->data + bb->position, count);
    }
    object->waveformData.size = count;
    object->waveformData.position = 0;
    object->waveformDataType = (DLMS_DATA_TYPE)type;
    bb->position += count;
    return 0;
}

#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
static int cosem_setMeasurementSamples(gxMeasurementDataMonitoring *object, dlmsVARIANT *value)
{
    gxByteBuffer contents, item;
    DLMS_DATA_TYPE type = object->waveformDataType;
    dlmsVARIANT *sample;
    uint16_t pos;
    int ret = 0;
    if ((value->vt != DLMS_DATA_TYPE_ARRAY && value->vt != DLMS_DATA_TYPE_COMPACT_ARRAY) || value->Arr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    BYTE_BUFFER_INIT(&contents);
    BYTE_BUFFER_INIT(&item);
    for (pos = 0; pos != value->Arr->size; ++pos)
    {
        if ((ret = va_getByIndex(value->Arr, pos, &sample)) != 0)
        {
            break;
        }
        if (pos == 0)
        {
            type = sample->vt;
        }
        if (sample->vt != type || cosem_getMeasurementSampleSize(type) == 0)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        bb_empty(&item);
        if ((ret = cosem_setVariant(&item, sample)) != 0 ||
            (ret = bb_set(&contents, item.data + 1, item.size - 1)) != 0)
        {
            break;
        }
    }
    if (ret == 0 && (ret = bb_capacity(&object->waveformData, contents.size)) == 0)
    {
        if (contents.size != 0)
        {
            memmove(object->waveformData.data, contents.data, contents.size);
        }
        object->waveformData.size = contents.size;
        object->waveformData.position = 0;
        object->waveformDataType = type;
    }
    bb_clear(&contents);
    bb_clear(&item);
    return ret;
}
#endif

#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
static int cosem_readSensorManagerRawValueActions(gxByteBuffer *bb, gxArray *list)
{
    int ret;
    uint16_t pos, count = 0xFFFF;
    gxSensorActionSet *it;
    if ((ret = cosem_checkSensorActions(bb)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_checkArray(bb, &count)) != 0)
    {
        return ret;
    }
    if (arr_isAttached(list) && count > arr_getCapacity(list))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        obj_clearSensorManagerRawValueActions(list);
    }
#endif
    for (pos = 0; pos != count; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex4(list, pos, (void **)&it, sizeof(gxSensorActionSet), 0)) != 0)
        {
            return ret;
        }
#else
        if (arr_isAttached(list))
        {
            it = (gxSensorActionSet *)list->data[pos];
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        else
        {
            it = (gxSensorActionSet *)gxcalloc(1, sizeof(gxSensorActionSet));
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            if ((ret = arr_push(list, it)) != 0)
            {
                gxfree(it);
                return ret;
            }
        }
#endif
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readSensorLogicalName(bb, it->actionUp.logicalName)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt16(bb, &it->actionUp.scriptSelector)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readSensorLogicalName(bb, it->actionDown.logicalName)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt16(bb, &it->actionDown.scriptSelector)) != 0)
        {
            return ret;
        }
    }
    list->size = count;
    return 0;
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
static int cosem_readSensorManagerProcessedValueActions(gxByteBuffer *bb, gxArray *list)
{
    int ret;
    uint16_t pos, count = 0xFFFF;
    gxSensorActionSet *it;
    if ((ret = cosem_checkSensorActions(bb)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_checkArray(bb, &count)) != 0)
    {
        return ret;
    }
    if (arr_isAttached(list) && count > arr_getCapacity(list))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        obj_clearSensorManagerProcessedValueActions(list);
    }
#endif
    for (pos = 0; pos != count; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex4(list, pos, (void **)&it, sizeof(gxSensorActionSet), 0)) != 0)
        {
            return ret;
        }
#else
        if (arr_isAttached(list))
        {
            it = (gxSensorActionSet *)list->data[pos];
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        else
        {
            it = (gxSensorActionSet *)gxcalloc(1, sizeof(gxSensorActionSet));
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            if ((ret = arr_push(list, it)) != 0)
            {
                gxfree(it);
                return ret;
            }
        }
#endif
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readSensorLogicalName(bb, it->actionUp.logicalName)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt16(bb, &it->actionUp.scriptSelector)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readSensorLogicalName(bb, it->actionDown.logicalName)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt16(bb, &it->actionDown.scriptSelector)) != 0)
        {
            return ret;
        }
    }
    list->size = count;
    return 0;
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_ATTESTATION
static int cosem_readAttestationCertificates(gxByteBuffer *bb, gxArray *list)
{
    int ret;
    uint16_t pos, count = 0xFFFF;
    gxAttestationCertificate *it;
    if ((ret = cosem_checkArray(bb, &count)) != 0)
    {
        return ret;
    }
    if (arr_isAttached(list) && count > arr_getCapacity(list))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(list))
    {
        obj_clearAttestationCertificates(list);
    }
#endif
    for (pos = 0; pos != count; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex4(list, pos, (void **)&it, sizeof(gxAttestationCertificate), 0)) != 0)
        {
            return ret;
        }
#else
        if (arr_isAttached(list))
        {
            it = (gxAttestationCertificate *)list->data[pos];
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        else
        {
            it = (gxAttestationCertificate *)gxcalloc(1, sizeof(gxAttestationCertificate));
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            if ((ret = arr_push(list, it)) != 0)
            {
                gxfree(it);
                return ret;
            }
        }
#endif
        if ((ret = cosem_checkStructure(bb, 4)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getEnum(bb, &it->certificateEntity)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readPortString(bb, &it->serialNumber, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readPortString(bb, &it->issuer, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readPortString(bb, &it->subject, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
    }
    list->size = count;
    return 0;
}

#endif /*DLMS_IGNORE_ATTESTATION */
#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
static int cosem_readMeasurementDataMonitoring(gxMeasurementDataMonitoring *it, unsigned char index, gxByteBuffer *bb)
{
    int ret;
    unsigned char ch;
    switch (index)
    {
    case 2:
        if ((ret = cosem_readMeasurementWaveform(bb, it)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = bb_getUInt8(bb, &ch)) != 0)
        {
            return ret;
        }
        if (ch != DLMS_DATA_TYPE_UINT64)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = bb_getUInt64(bb, &it->triggerTime)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
    {
        gxMeasurementTriggerSource source;
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getEnum(bb, &source.origin)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt16(bb, &source.cause)) != 0)
        {
            return ret;
        }
        if (source.origin > 1 || (source.origin == 0 && source.cause != 0))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        it->triggerSource = source;
        return 0;
    }
    case 5:
        if ((ret = cosem_getEnum(bb, &it->status)) != 0)
        {
            return ret;
        }
        return 0;
    case 6:
        if ((ret = cosem_getUInt32(bb, &it->samplingRate)) != 0)
        {
            return ret;
        }
        return 0;
    case 7:
        if ((ret = cosem_getUInt32(bb, &it->numberOfSamplesBeforeTrigger)) != 0)
        {
            return ret;
        }
        return 0;
    case 8:
        if ((ret = cosem_getUInt32(bb, &it->numberOfSamplesAfterTrigger)) != 0)
        {
            return ret;
        }
        return 0;
    case 9:
    {
        signed char scaler;
        unsigned char unit;
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getInt8(bb, &scaler)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getEnum(bb, &unit)) != 0)
        {
            return ret;
        }
        it->scaler = scaler;
        it->unit = unit;
        return 0;
    }
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int cosem_setMeasurementDataMonitoring(gxMeasurementDataMonitoring *object, unsigned char index, dlmsVARIANT *value)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return cosem_readMeasurementDataMonitoring(object, index, value->byteArr);
#else
    gxByteBuffer bb;
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&bb);
    if (index == 2)
    {
        return cosem_setMeasurementSamples(object, value);
    }
    ret = cosem_setVariant(&bb, value);
    if (ret == 0)
    {
        ret = cosem_readMeasurementDataMonitoring(object, index, &bb);
    }
    bb_clear(&bb);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
static int cosem_readSensorManager(gxSensorManager *it, unsigned char index, gxByteBuffer *bb)
{
    int ret;
    switch (index)
    {
    case 2:
        if ((ret = cosem_readPortString(bb, &it->serialNumber, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_readPortString(bb, &it->metrologicalIdentification, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_getEnum(bb, &it->outputType)) != 0)
        {
            return ret;
        }
        return 0;
    case 5:
        if ((ret = cosem_readPortString(bb, &it->adjustmentMethod, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
        return 0;
    case 6:
        if ((ret = cosem_getEnum(bb, &it->sealingMethod)) != 0)
        {
            return ret;
        }
        return 0;
    case 7:
        if ((ret = cosem_readSensorVariant(bb, &it->rawValue)) != 0)
        {
            return ret;
        }
        return 0;
    case 8:
    {
        signed char scaler;
        unsigned char unit;
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getInt8(bb, &scaler)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getEnum(bb, &unit)) != 0)
        {
            return ret;
        }
        it->scaler = scaler;
        it->unit = unit;
        return 0;
    }
    case 9:
        if ((ret = cosem_readSensorVariant(bb, &it->status)) != 0)
        {
            return ret;
        }
        return 0;
    case 10:
        if (bb->position < bb->size && bb->data[bb->position] == DLMS_DATA_TYPE_OCTET_STRING)
        {
            if (bb->size - bb->position < 14 || bb->data[bb->position + 1] != 12)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if ((ret = cosem_getDateTimeFromOctetString(bb, &it->captureTime)) != 0)
            {
                return ret;
            }
        }
        else
        {
            if (bb->size - bb->position < 13)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if ((ret = cosem_getDateTime(bb, &it->captureTime)) != 0)
            {
                return ret;
            }
        }
        return 0;
    case 11:
        if (bb->position >= bb->size || bb->data[bb->position] != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = cosem_readSensorVariant(bb, &it->rawValueThresholds)) != 0)
        {
            return ret;
        }
        return 0;
    case 12:
        if ((ret = cosem_readSensorManagerRawValueActions(bb, &it->rawValueActions)) != 0)
        {
            return ret;
        }
        return 0;
    case 13:
    {
        gxSensorProcessedValue processed;
        if ((ret = cosem_checkStructure(bb, 3)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt16(bb, &processed.objectType)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_readSensorLogicalName(bb, processed.logicalName)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getInt8(bb, &processed.attributeIndex)) != 0)
        {
            return ret;
        }
        it->processedValue = processed;
        return 0;
    }
    case 14:
        if (bb->position >= bb->size || bb->data[bb->position] != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = cosem_readSensorVariant(bb, &it->processedValueThresholds)) != 0)
        {
            return ret;
        }
        return 0;
    case 15:
        if ((ret = cosem_readSensorManagerProcessedValueActions(bb, &it->processedValueActions)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int cosem_setSensorManager(gxSensorManager *object, unsigned char index, dlmsVARIANT *value)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return cosem_readSensorManager(object, index, value->byteArr);
#else
    gxByteBuffer bb;
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&bb);
    ret = cosem_setVariant(&bb, value);
    if (ret == 0)
    {
        ret = cosem_readSensorManager(object, index, &bb);
    }
    bb_clear(&bb);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
static int cosem_readIEC6205541Attributes(gxIEC6205541Attributes *it, unsigned char index, gxByteBuffer *bb)
{
    int ret;
    uint16_t pos, count = 0xFFFF;
    unsigned char ch;
    switch (index)
    {
    case 2:
    {
        gxMeterPrimaryAccountNumber pan;
        if ((ret = cosem_checkStructure(bb, 3)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt32(bb, &pan.issuerId)) != 0)
        {
            return ret;
        }
        if ((ret = bb_getUInt8(bb, &ch)) != 0)
        {
            return ret;
        }
        if (ch != DLMS_DATA_TYPE_UINT64)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = bb_getUInt64(bb, &pan.decoderReferenceNumber)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt8(bb, &pan.panCheckDigit)) != 0)
        {
            return ret;
        }
        it->meterPan = pan;
        return 0;
    }
    case 3:
        if ((ret = cosem_readPortString(bb, &it->commodity, DLMS_DATA_TYPE_STRING)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_checkArray(bb, &count)) != 0)
        {
            return ret;
        }
        if ((ret = bb_capacity(&it->tokenCarrierTypes, count)) != 0)
        {
            return ret;
        }
        it->tokenCarrierTypes.size = 0;
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getUInt8(bb, &ch)) != 0)
            {
                return ret;
            }
            if ((ret = bb_setUInt8(&it->tokenCarrierTypes, ch)) != 0)
            {
                return ret;
            }
        }
        return 0;
    case 5:
        if ((ret = cosem_getUInt8(bb, &it->encryptionAlgorithm)) != 0)
        {
            return ret;
        }
        return 0;
    case 6:
        if ((ret = cosem_getUInt32(bb, &it->supplyGroupCode)) != 0)
        {
            return ret;
        }
        return 0;
    case 7:
        if ((ret = cosem_getUInt8(bb, &it->tariffIndex)) != 0)
        {
            return ret;
        }
        return 0;
    case 8:
        if ((ret = cosem_getUInt8(bb, &it->keyRevisionNumber)) != 0)
        {
            return ret;
        }
        return 0;
    case 9:
        if ((ret = cosem_getUInt8(bb, &it->keyType)) != 0)
        {
            return ret;
        }
        return 0;
    case 10:
        if ((ret = cosem_getUInt8(bb, &it->keyExpiryNumber)) != 0)
        {
            return ret;
        }
        return 0;
    case 11:
        if ((ret = cosem_getUInt8(bb, &it->kctSupported)) != 0)
        {
            return ret;
        }
        return 0;
    case 12:
        if ((ret = cosem_readPortString(bb, &it->stsCertificate, DLMS_DATA_TYPE_STRING)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int cosem_setIEC6205541Attributes(gxIEC6205541Attributes *object, unsigned char index, dlmsVARIANT *value)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return cosem_readIEC6205541Attributes(object, index, value->byteArr);
#else
    gxByteBuffer bb;
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&bb);
    ret = cosem_setVariant(&bb, value);
    if (ret == 0)
    {
        ret = cosem_readIEC6205541Attributes(object, index, &bb);
    }
    bb_clear(&bb);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
static int cosem_readAttestation(gxAttestation *it, unsigned char index, gxByteBuffer *bb)
{
    int ret;
    switch (index)
    {
    case 2:
        if ((ret = cosem_readPortString(bb, &it->attestationToken, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_readAttestationCertificates(bb, &it->certificates)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_readPortString(bb, &it->qualificationDeclaration, DLMS_DATA_TYPE_OCTET_STRING)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int cosem_setAttestation(gxAttestation *object, unsigned char index, dlmsVARIANT *value)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return cosem_readAttestation(object, index, value->byteArr);
#else
    gxByteBuffer bb;
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&bb);
    ret = cosem_setVariant(&bb, value);
    if (ret == 0)
    {
        ret = cosem_readAttestation(object, index, &bb);
    }
    bb_clear(&bb);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_DATA_PROTECTION
static void legacy_trimRows(gxArray *list, uint16_t count, unsigned char parameters)
{
    uint16_t pos;
    int ret;
    void *row;
    for (pos = count; pos < list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        ret = arr_getByIndex4(list, pos, &row, parameters ? sizeof(gxProtectionParameter) : sizeof(gxDataProtectionObject), 0);
#else
        ret = arr_getByIndex(list, pos, &row);
#endif
        if (ret != 0)
        {
            break;
        }
        if (parameters)
        {
            clear_ProtectionParameter((gxProtectionParameter *)row);
        }
        else
        {
            gxDataProtectionObject *object = (gxDataProtectionObject *)row;
            bb_clear(&object->restriction.fromDate);
            bb_clear(&object->restriction.toDate);
        }
    }
}
static int legacy_newArrayItem(gxArray *list, uint16_t index, void **item, uint16_t size)
{
#ifdef DLMS_IGNORE_MALLOC
    return arr_getByIndex4(list, index, item, size, 0);
#else
    int ret;
    if (arr_isAttached(list))
    {
        if (index >= arr_getCapacity(list) || list->data[index] == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        *item = list->data[index];
        return 0;
    }
    *item = gxcalloc(1, size);
    if (*item == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ret = arr_push(list, *item);
    if (ret != 0)
    {
        gxfree(*item);
        *item = NULL;
    }
    return ret;
#endif
}
#endif /*DLMS_IGNORE_DATA_PROTECTION */
#ifndef DLMS_IGNORE_DATA_PROTECTION
static int legacy_readOctets(gxByteBuffer *bb, gxByteBuffer *value)
{
    int ret;
    unsigned char tag;
    uint16_t count;
    if ((ret = bb_getUInt8(bb, &tag)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_OCTET_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &count)) != 0)
    {
        return ret;
    }
    if (count > bb->size - bb->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_capacity(value, count)) != 0)
    {
        return ret;
    }
    if (count != 0)
    {
        memmove(value->data, bb->data + bb->position, count);
    }
    value->size = count;
    value->position = 0;
    bb->position += count;
    return 0;
}
#endif /*DLMS_IGNORE_DATA_PROTECTION */
#ifndef DLMS_IGNORE_REGISTER_TABLE
static int legacy_readCells(gxByteBuffer *bb, variantArray *cells)
{
#ifdef DLMS_IGNORE_MALLOC
    dlmsVARIANT target;
#else
    dlmsVARIANT parsed;
    gxDataInfo info;
#endif

    int ret;
    if ((ret = cosem_validateVariant(bb)) != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_MALLOC

    var_init(&parsed);
    di_init(&info);
    ret = dlms_getData(bb, &info, &parsed);
    if (ret == 0 && (!info.complete || parsed.vt != DLMS_DATA_TYPE_ARRAY))
    {
        ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (ret == 0)
    {
        ret = legacy_replaceCells(cells, parsed.Arr);
    }
    var_clear(&parsed);
    return ret;
#else
    var_init(&target);
    GX_ARRAY(target, (*cells));
    return cosem_getVariantStrict(bb, &target);
#endif
}
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_REGISTER_TABLE
static int legacy_validateRegisterDefinition(gxByteBuffer *bb, gxRegisterTable *object)
{
    gxByteBuffer probe = *bb;
    uint16_t type, count = 0xFFFF, length, pos;
    unsigned char ln[6], group;
    signed char attribute;
    int ret;
    if ((ret = cosem_checkStructure(&probe, 4)) != 0 || (ret = cosem_getUInt16(&probe, &type)) != 0 ||
        (ret = cosem_getOctetString2(&probe, ln, 6, &length)) != 0 || (ret = cosem_checkArray(&probe, &count)) != 0)
    {
        return ret;
    }
    if (bb_isAttached(&object->tableCellDefinition.groupEValues) && count > bb_getCapacity(&object->tableCellDefinition.groupEValues))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    for (pos = 0; pos != count; ++pos)
    {
        if ((ret = cosem_getUInt8(&probe, &group)) != 0)
        {
            return ret;
        }
    }
    if ((ret = cosem_getInt8(&probe, &attribute)) != 0)
    {
        return ret;
    }
    if (type == 0 || length != 6 || ln[4] != 255 || attribute < 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_REGISTER_TABLE
int legacy_readRegisterTable(gxRegisterTable *object, unsigned char index, gxByteBuffer *bb)
{
    int ret;
    switch (index)
    {
    case 2:
        if ((ret = legacy_readCells(bb, &object->tableCellValues)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = legacy_validateRegisterDefinition(bb, object)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_checkStructure(bb, 4)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt16(bb, &object->tableCellDefinition.classId)) != 0)
        {
            return ret;
        }
        {
            unsigned char ln[6];
            uint16_t size;
            if ((ret = cosem_getOctetString2(bb, ln, 6, &size)) != 0)
            {
                return ret;
            }
            if (size != 6)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            memcpy(object->tableCellDefinition.logicalName, ln, 6);
        }
        {
            uint16_t count = 0xFFFF, pos;
            unsigned char value;
            if ((ret = cosem_checkArray(bb, &count)) != 0)
            {
                return ret;
            }
            if ((ret = bb_capacity(&object->tableCellDefinition.groupEValues, count)) != 0)
            {
                return ret;
            }
            object->tableCellDefinition.groupEValues.size = 0;
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getUInt8(bb, &value)) != 0)
                {
                    return ret;
                }
                if ((ret = bb_setUInt8(&object->tableCellDefinition.groupEValues, value)) != 0)
                {
                    return ret;
                }
            }
        }
        if ((ret = cosem_getInt8(bb, &object->tableCellDefinition.attributeIndex)) != 0)
        {
            return ret;
        }
        if (object->tableCellDefinition.classId == 0 || object->tableCellDefinition.logicalName[4] != 255 || object->tableCellDefinition.attributeIndex < 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        va_clear(&object->tableCellValues);
        return 0;
    case 4:
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getInt8(bb, &object->scaler)) != 0)
        {
            return ret;
        }
        {
            unsigned char ch;
            if ((ret = cosem_getEnum(bb, &ch)) != 0)
            {
                return ret;
            }
            object->unit = ch;
        }
        object->unitRead = 1;
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int legacy_setRegisterTable(gxRegisterTable *object, unsigned char index, dlmsVARIANT *value)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return legacy_readRegisterTable(object, index, value->byteArr);
#else
    gxByteBuffer bb;
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&bb);
    ret = cosem_setVariant(&bb, value);
    if (ret == 0)
    {
        ret = legacy_readRegisterTable(object, index, &bb);
    }
    bb_clear(&bb);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_STATUS_MAPPING
int legacy_readStatusMapping(gxStatusMapping *object, unsigned char index, gxByteBuffer *bb)
{
    int ret;
    if ((ret = cosem_validateVariant(bb)) != 0)
    {
        return ret;
    }
    switch (index)
    {
    case 2:
        if ((ret = cosem_getVariantStrict(bb, &object->statusWord)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_checkStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getUInt8(bb, &object->mappingTable.referenceTableId)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_getVariantStrict(bb, &object->mappingTable.referenceTableMapping)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int legacy_setStatusMapping(gxStatusMapping *object, unsigned char index, dlmsVARIANT *value)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return legacy_readStatusMapping(object, index, value->byteArr);
#else
    gxByteBuffer bb;
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&bb);
    ret = cosem_setVariant(&bb, value);
    if (ret == 0)
    {
        ret = legacy_readStatusMapping(object, index, &bb);
    }
    bb_clear(&bb);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_DATA_PROTECTION
static int legacy_skipOctets(gxByteBuffer *bb)
{
    int ret;
    unsigned char tag;
    uint16_t length;
    if ((ret = bb_getUInt8(bb, &tag)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_OCTET_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(bb, &length)) != 0)
    {
        return ret;
    }
    if (length > bb->size - bb->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    bb->position += length;
    return 0;
}
static int legacy_validateParameters(gxByteBuffer *input)
{
    gxByteBuffer data = *input;
    gxByteBuffer *bb = &data;
    uint16_t count = 0xFFFF, pos;
    unsigned char type, value;
    int ret;
    if ((ret = cosem_checkArray(bb, &count)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != count; ++pos)
    {
        if ((ret = cosem_checkStructure(bb, 2)) != 0 || (ret = cosem_getEnum(bb, &value)) != 0 ||
            (ret = cosem_checkStructure(bb, 5)) != 0 || (ret = legacy_skipOctets(bb)) != 0 ||
            (ret = legacy_skipOctets(bb)) != 0 || (ret = legacy_skipOctets(bb)) != 0 ||
            (ret = legacy_skipOctets(bb)) != 0 || (ret = cosem_checkStructure(bb, 2)) != 0 ||
            (ret = cosem_getEnum(bb, &type)) != 0)
        {
            return ret;
        }
        switch (type)
        {
        case 0:
            if (bb->position < bb->size && bb->data[bb->position] == DLMS_DATA_TYPE_STRUCTURE)
            {
                if ((ret = cosem_checkStructure(bb, 1)) != 0)
                {
                    return ret;
                }
            }
            if ((ret = cosem_getEnum(bb, &value)) != 0)
            {
                return ret;
            }
            break;
        case 1:
            if ((ret = cosem_checkStructure(bb, 2)) != 0 || (ret = cosem_getEnum(bb, &value)) != 0 ||
                (ret = legacy_skipOctets(bb)) != 0)
            {
                return ret;
            }
            break;
        case 2:
            if ((ret = cosem_checkStructure(bb, 2)) != 0 || (ret = legacy_skipOctets(bb)) != 0 ||
                (ret = legacy_skipOctets(bb)) != 0)
            {
                return ret;
            }
            break;
        default:
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    return 0;
}
static int legacy_validateObjects(gxByteBuffer *input)
{
    gxByteBuffer data = *input;
    gxByteBuffer *bb = &data;
    uint16_t count = 0xFFFF, pos, number, length;
    unsigned char type, ln[6], tag;
    signed char attribute;
    uint32_t entry;
    int ret;
    if ((ret = cosem_checkArray(bb, &count)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != count; ++pos)
    {
        if ((ret = cosem_checkStructure(bb, 5)) != 0 || (ret = cosem_getUInt16(bb, &number)) != 0 ||
            (ret = cosem_getOctetString2(bb, ln, 6, &length)) != 0)
        {
            return ret;
        }
        if (length != 6)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = cosem_getInt8(bb, &attribute)) != 0 || (ret = cosem_getUInt16(bb, &number)) != 0 ||
            (ret = cosem_checkStructure(bb, 2)) != 0 || (ret = cosem_getEnum(bb, &type)) != 0)
        {
            return ret;
        }
        switch (type)
        {
        case 0:
            if ((ret = bb_getUInt8(bb, &tag)) != 0)
            {
                return ret;
            }
            if (tag != DLMS_DATA_TYPE_NONE)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            break;
        case 1:
            if ((ret = cosem_checkStructure(bb, 2)) != 0 || (ret = legacy_skipOctets(bb)) != 0 ||
                (ret = legacy_skipOctets(bb)) != 0)
            {
                return ret;
            }
            break;
        case 2:
            if ((ret = cosem_checkStructure(bb, 2)) != 0 || (ret = cosem_getUInt32(bb, &entry)) != 0 ||
                (ret = cosem_getUInt32(bb, &entry)) != 0)
            {
                return ret;
            }
            break;
        default:
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    return 0;
}
int legacy_readDataProtection(gxDataProtection *object, unsigned char index, gxByteBuffer *bb)
{
    int ret;
    switch (index)
    {
    case 2:
        if ((ret = legacy_readOctets(bb, &object->protection_buffer)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = legacy_validateObjects(bb)) != 0)
        {
            return ret;
        }
        {
            gxDataProtectionObject *item0;
            uint16_t pos0, count = 0xFFFF;
            if ((ret = cosem_checkArray(bb, &count)) != 0)
            {
                return ret;
            }
            if (arr_isAttached(&object->protectionObjectList) && count > arr_getCapacity(&object->protectionObjectList))
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(&object->protectionObjectList))
            {
                legacy_clearObjects(&object->protectionObjectList);
            }
#endif
            for (pos0 = 0; pos0 != count; ++pos0)
            {
                if ((ret = legacy_newArrayItem(&object->protectionObjectList, pos0, (void **)&item0, sizeof(gxDataProtectionObject))) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_checkStructure(bb, 5)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_getUInt16(bb, &item0->type)) != 0)
                {
                    return ret;
                }
                {
                    unsigned char ln[6];
                    uint16_t size;
                    if ((ret = cosem_getOctetString2(bb, ln, 6, &size)) != 0)
                    {
                        return ret;
                    }
                    if (size != 6)
                    {
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                    memcpy(item0->logicalName, ln, 6);
                }
                if ((ret = cosem_getInt8(bb, &item0->attributeIndex)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_getUInt16(bb, &item0->dataIndex)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_checkStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                {
                    unsigned char ch;
                    if ((ret = cosem_getEnum(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    item0->restriction.type = ch;
                }
                switch (item0->restriction.type)
                {
                case 0:
                {
                    unsigned char ch;
                    if ((ret = bb_getUInt8(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    if (ch != DLMS_DATA_TYPE_NONE)
                    {
                        return DLMS_ERROR_CODE_UNMATCH_TYPE;
                    }
                }
                break;
                case 1:
                    if ((ret = cosem_checkStructure(bb, 2)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->restriction.fromDate)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->restriction.toDate)) != 0)
                    {
                        return ret;
                    }
                    break;
                case 2:
                    if ((ret = cosem_checkStructure(bb, 2)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = cosem_getUInt32(bb, &item0->restriction.fromEntry)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = cosem_getUInt32(bb, &item0->restriction.toEntry)) != 0)
                    {
                        return ret;
                    }
                    break;
                default:
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
            }
            legacy_trimRows(&object->protectionObjectList, count, 0);
            object->protectionObjectList.size = count;
        }
        return 0;
    case 4:
        if ((ret = legacy_validateParameters(bb)) != 0)
        {
            return ret;
        }
        {
            gxProtectionParameter *item0;
            uint16_t pos0, count = 0xFFFF;
            if ((ret = cosem_checkArray(bb, &count)) != 0)
            {
                return ret;
            }
            if (arr_isAttached(&object->protectionParametersGet) && count > arr_getCapacity(&object->protectionParametersGet))
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(&object->protectionParametersGet))
            {
                legacy_clearParameters(&object->protectionParametersGet);
            }
#endif
            for (pos0 = 0; pos0 != count; ++pos0)
            {
                if ((ret = legacy_newArrayItem(&object->protectionParametersGet, pos0, (void **)&item0, sizeof(gxProtectionParameter))) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_checkStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                {
                    unsigned char ch;
                    if ((ret = cosem_getEnum(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    item0->type = ch;
                }
                if ((ret = cosem_checkStructure(bb, 5)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.id)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.originator)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.recipient)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.information)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_checkStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                {
                    unsigned char ch;
                    if ((ret = cosem_getEnum(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    item0->options.info.type = ch;
                }
                switch (item0->options.info.type)
                {
                case 0:
                {
                    unsigned char ch;
                    if (bb->position < bb->size && bb->data[bb->position] == DLMS_DATA_TYPE_STRUCTURE)
                    {
                        if ((ret = cosem_checkStructure(bb, 1)) != 0)
                        {
                            return ret;
                        }
                    }
                    if ((ret = cosem_getEnum(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    item0->options.info.identifiedOptions = ch;
                }
                break;
                case 1:
                    if ((ret = cosem_checkStructure(bb, 2)) != 0)
                    {
                        return ret;
                    }
                    {
                        unsigned char ch;
                        if ((ret = cosem_getEnum(bb, &ch)) != 0)
                        {
                            return ret;
                        }
                        item0->options.info.wrappedKeyoptions.id = ch;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->options.info.wrappedKeyoptions.data)) != 0)
                    {
                        return ret;
                    }
                    break;
                case 2:
                    if ((ret = cosem_checkStructure(bb, 2)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->options.info.agreedOptions.parameters)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->options.info.agreedOptions.cipheredData)) != 0)
                    {
                        return ret;
                    }
                    break;
                default:
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
            }
            legacy_trimRows(&object->protectionParametersGet, count, 1);
            object->protectionParametersGet.size = count;
        }
        return 0;
    case 5:
        if ((ret = legacy_validateParameters(bb)) != 0)
        {
            return ret;
        }
        {
            gxProtectionParameter *item0;
            uint16_t pos0, count = 0xFFFF;
            if ((ret = cosem_checkArray(bb, &count)) != 0)
            {
                return ret;
            }
            if (arr_isAttached(&object->protectionParametersSet) && count > arr_getCapacity(&object->protectionParametersSet))
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(&object->protectionParametersSet))
            {
                legacy_clearParameters(&object->protectionParametersSet);
            }
#endif
            for (pos0 = 0; pos0 != count; ++pos0)
            {
                if ((ret = legacy_newArrayItem(&object->protectionParametersSet, pos0, (void **)&item0, sizeof(gxProtectionParameter))) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_checkStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                {
                    unsigned char ch;
                    if ((ret = cosem_getEnum(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    item0->type = ch;
                }
                if ((ret = cosem_checkStructure(bb, 5)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.id)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.originator)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.recipient)) != 0)
                {
                    return ret;
                }
                if ((ret = legacy_readOctets(bb, &item0->options.information)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_checkStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                {
                    unsigned char ch;
                    if ((ret = cosem_getEnum(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    item0->options.info.type = ch;
                }
                switch (item0->options.info.type)
                {
                case 0:
                {
                    unsigned char ch;
                    if (bb->position < bb->size && bb->data[bb->position] == DLMS_DATA_TYPE_STRUCTURE)
                    {
                        if ((ret = cosem_checkStructure(bb, 1)) != 0)
                        {
                            return ret;
                        }
                    }
                    if ((ret = cosem_getEnum(bb, &ch)) != 0)
                    {
                        return ret;
                    }
                    item0->options.info.identifiedOptions = ch;
                }
                break;
                case 1:
                    if ((ret = cosem_checkStructure(bb, 2)) != 0)
                    {
                        return ret;
                    }
                    {
                        unsigned char ch;
                        if ((ret = cosem_getEnum(bb, &ch)) != 0)
                        {
                            return ret;
                        }
                        item0->options.info.wrappedKeyoptions.id = ch;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->options.info.wrappedKeyoptions.data)) != 0)
                    {
                        return ret;
                    }
                    break;
                case 2:
                    if ((ret = cosem_checkStructure(bb, 2)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->options.info.agreedOptions.parameters)) != 0)
                    {
                        return ret;
                    }
                    if ((ret = legacy_readOctets(bb, &item0->options.info.agreedOptions.cipheredData)) != 0)
                    {
                        return ret;
                    }
                    break;
                default:
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
            }
            legacy_trimRows(&object->protectionParametersSet, count, 1);
            object->protectionParametersSet.size = count;
        }
        return 0;
    case 6:
    {
        unsigned char ch;
        if ((ret = cosem_getEnum(bb, &ch)) != 0)
        {
            return ret;
        }
        object->requiredProtection = ch;
    }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int legacy_setDataProtection(gxDataProtection *object, unsigned char index, dlmsVARIANT *value)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return legacy_readDataProtection(object, index, value->byteArr);
#else
    gxByteBuffer bb;
    int ret;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&bb);
    ret = cosem_setVariant(&bb, value);
    if (ret == 0)
    {
        ret = legacy_readDataProtection(object, index, &bb);
    }
    bb_clear(&bb);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
static int cosem_readCommunicationPortProtection(gxCommunicationPortProtection *object, unsigned char index, gxByteBuffer *value)
{
    switch (index)
    {
    case 2:
        return cosem_getEnum(value, &object->protectionMode);
    case 3:
        return cosem_getUInt16(value, &object->allowedFailedAttempts);
    case 4:
        return cosem_getUInt32(value, &object->initialLockoutTime);
    case 5:
        return cosem_getUInt8(value, &object->steepnessFactor);
    case 6:
        return cosem_getUInt32(value, &object->maxLockoutTime);
    case 7:
    {
        unsigned char port[6];
        uint16_t size;
        int ret = cosem_getOctetString2(value, port, 6, &size);
        if (ret != 0)
        {
            return ret;
        }
        if (size != 0 && size != 6)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        bb_empty(&object->port);
        return bb_set(&object->port, port, size);
    }
    case 8:
        return cosem_getEnum(value, &object->protectionStatus);
    case 9:
        return cosem_getUInt32(value, &object->failedAttempts);
    case 10:
        return cosem_getUInt32(value, &object->cumulativeFailedAttempts);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int cosem_setCommunicationPortProtection(gxCommunicationPortProtection *object, unsigned char index, dlmsVARIANT *value)
{
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    gxByteBuffer data;
    int ret;
#endif
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    if (value->vt != DLMS_DATA_TYPE_OCTET_STRING || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return cosem_readCommunicationPortProtection(object, index, value->byteArr);
#else
    BYTE_BUFFER_INIT(&data);
    ret = cosem_setVariant(&data, value);
    if (ret == 0)
    {
        ret = cosem_readCommunicationPortProtection(object, index, &data);
    }
    bb_clear(&data);
    return ret;
#endif
}

#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

/* Keep stored attributes independent of the server invocation handlers. */
int cosem_setStoredAttribute(dlmsSettings *settings, gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    (void)settings;
    switch (e->target->objectType)
    {
#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    case DLMS_OBJECT_TYPE_IEC_61334_4_32_LLC_SETUP:
    {
        uint16_t length;
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST)
        if (e->target->version == 1 && e->index == 3)
        {
            uint16_t pos;
            unsigned char col;
            dlmsVARIANT *row;
            dlmsVARIANT *cell;
            if (e->value.vt != DLMS_DATA_TYPE_ARRAY || e->value.Arr == NULL)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            for (pos = 0; pos < e->value.Arr->size; ++pos)
            {
                if (va_getByIndex(e->value.Arr, pos, &row) != 0 ||
                    row->vt != DLMS_DATA_TYPE_STRUCTURE || row->Arr == NULL || row->Arr->size != 2)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                for (col = 0; col < 2; ++col)
                {
                    if (va_getByIndex(row->Arr, col, &cell) != 0 || cell->vt != DLMS_DATA_TYPE_UINT8)
                    {
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                }
            }
            ret = var_copy(&((gxIec61334432LlcSetup *)e->target)->replyStatusList, &e->value);
            break;
        }
        if (e->index != 2 || e->target->version > 1)
#else
        if (e->index != 2 || e->target->version != 0)
#endif
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        ret = cosem_getUInt16(e->value.byteArr, &length);
        if (ret != 0)
        {
            return ret;
        }
#else
        if (e->value.vt != DLMS_DATA_TYPE_UINT16)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        length = e->value.uiVal;
#endif
        ((gxIec61334432LlcSetup *)e->target)->maxFrameLength = length;
        break;
    }
#endif
#ifndef DLMS_IGNORE_FUNCTION_CONTROL
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        ret = cosem_setFunctionControl(settings,
                                       (gxFunctionControl *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */
#ifndef DLMS_IGNORE_PARAMETER_MONITOR
    case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
        ret = cosem_setParameterMonitor(settings, (gxParameterMonitor *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
    case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
        ret = cosem_setTokenGateway((gxTokenGateway *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS:
        ret = cosem_setPrimeNbOfdmPlcPhysicalLayerCounters(settings, (gxPrimeNbOfdmPlcPhysicalLayerCounters *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_SETUP:
        ret = cosem_setPrimeNbOfdmPlcMacSetup(settings, (gxPrimeNbOfdmPlcMacSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS:
        ret = cosem_setPrimeNbOfdmPlcMacFunctionalParameters(settings, (gxPrimeNbOfdmPlcMacFunctionalParameters *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_COUNTERS:
        ret = cosem_setPrimeNbOfdmPlcMacCounters(settings, (gxPrimeNbOfdmPlcMacCounters *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA:
        ret = cosem_setPrimeNbOfdmPlcMacNetworkAdministrationData(settings, (gxPrimeNbOfdmPlcMacNetworkAdministrationData *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION:
        ret = cosem_setPrimeNbOfdmPlcApplicationsIdentification(settings, (gxPrimeNbOfdmPlcApplicationsIdentification *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
    case DLMS_OBJECT_TYPE_ARBITRATOR:
        ret = cosem_setArbitrator(settings, (gxArbitrator *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE1_SETUP:
        ret = cosem_setIec8802LlcType1Setup(settings, (gxIec8802LlcType1Setup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE2_SETUP:
        ret = cosem_setIec8802LlcType2Setup(settings, (gxIec8802LlcType2Setup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE3_SETUP:
        ret = cosem_setIec8802LlcType3Setup(settings, (gxIec8802LlcType3Setup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    case DLMS_OBJECT_TYPE_SFSK_ACTIVE_INITIATOR:
        ret = cosem_setSFSKActiveInitiator(settings, (gxSFSKActiveInitiator *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_SFSK_MAC_COUNTERS:
        ret = cosem_setFSKMacCounters(settings, (gxFSKMacCounters *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    case DLMS_OBJECT_TYPE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS:
        ret = cosem_setSFSKMacSynchronizationTimeouts(settings, (gxSFSKMacSynchronizationTimeouts *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    case DLMS_OBJECT_TYPE_SFSK_PHY_MAC_SETUP:
        ret = cosem_setSFSKPhyMacSetUp(settings, (gxSFSKPhyMacSetUp *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
    case DLMS_OBJECT_TYPE_SFSK_REPORTING_SYSTEM_LIST:
        ret = cosem_setSFSKReportingSystemList(settings, (gxSFSKReportingSystemList *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */
#ifndef DLMS_IGNORE_LTE_MONITORING
    case DLMS_OBJECT_TYPE_LTE_MONITORING:
        ret = cosem_setLteMonitoring(settings, (gxLteMonitoring *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_LTE_MONITORING */
#ifndef DLMS_IGNORE_SCHEDULE
    case DLMS_OBJECT_TYPE_SCHEDULE:
        ret = cosem_setSchedule(settings, (gxSchedule *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_ACCOUNT
    case DLMS_OBJECT_TYPE_ACCOUNT:
        ret = cosem_setAccount((gxAccount *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ACCOUNT */
    default:
        /*Unknown type. */
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

int cosem_setValue(dlmsSettings *settings, gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
#ifdef DLMS_WELMEC
    ret = svr_checkObjectScope(settings, e->target);
    if (ret != 0)
    {
        return ret;
    }
#endif
    if (e->index == 1)
    {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        ret = cosem_getOctetString2(e->value.byteArr, e->target->logicalName, 6, NULL);
#else
        if (e->value.byteArr == NULL || e->value.byteArr->size - e->value.byteArr->position != 6)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        else
        {
            ret = bb_get(e->value.byteArr, e->target->logicalName, 6);
        }
#endif /*DLMS_IGNORE_MALLOC */
        return ret;
    }
    switch (e->target->objectType)
    {

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
        ret = cosem_setCommunicationPortProtection((gxCommunicationPortProtection *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    case DLMS_OBJECT_TYPE_WIRELESS_MODE_Q_CHANNEL:
        ret = cosem_setWirelessModeQChannel((gxWirelessModeQChannel *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
        ret = cosem_setWiSunSetup((gxWiSunSetup *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
        ret = cosem_setWiSunDiagnostic((gxWiSunDiagnostic *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
        ret = cosem_setRplDiagnostic((gxRplDiagnostic *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
        ret = cosem_setMplDiagnostic((gxMplDiagnostic *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
        ret = cosem_setZigBeeTunnelSetup((gxZigBeeTunnelSetup *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
        ret = cosem_setSchcLpwanSetup((gxSchcLpwanSetup *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
        ret = cosem_setSchcLpwanDiagnostic((gxSchcLpwanDiagnostic *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
        ret = cosem_setLoRaWanSetup((gxLoRaWanSetup *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
        ret = cosem_setLoRaWanDiagnostic((gxLoRaWanDiagnostic *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_IDENTIFICATION:
        ret = cosem_setIsoIec14908Identification((gxIsoIec14908Identification *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_PROTOCOL_SETUP:
        ret = cosem_setIsoIec14908ProtocolSetup((gxIsoIec14908ProtocolSetup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS:
        ret = cosem_setIsoIec14908Status((gxIsoIec14908Status *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC:
        ret = cosem_setIsoIec14908Diagnostic((gxIsoIec14908Diagnostic *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_MAC_SETUP:
        ret = cosem_setHsplcMacSetup((gxHsplcMacSetup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_CPAS_SETUP:
        ret = cosem_setHsplcCpasSetup((gxHsplcCpasSetup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_IP_SSAS_SETUP:
        ret = cosem_setHsplcIpSsasSetup((gxHsplcIpSsasSetup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_HDLC_SSAS_SETUP:
        ret = cosem_setHsplcHdlcSsasSetup((gxHsplcHdlcSsasSetup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS:
        ret = cosem_setG3PlcHybridRfMacLayerCounters((gxG3PlcHybridRfMacLayerCounters *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP:
        ret = cosem_setG3PlcHybridRfMacSetup((gxG3PlcHybridRfMacSetup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP:
        ret = cosem_setG3PlcHybrid6LoWPANAdaptationLayerSetup((gxG3PlcHybrid6LoWPANAdaptationLayerSetup *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
        ret = cosem_setMeasurementDataMonitoring((gxMeasurementDataMonitoring *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
        ret = cosem_setSensorManager((gxSensorManager *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    case DLMS_OBJECT_TYPE_IEC_62055_41_ATTRIBUTES:
        ret = cosem_setIEC6205541Attributes((gxIEC6205541Attributes *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    case DLMS_OBJECT_TYPE_ATTESTATION:
        ret = cosem_setAttestation((gxAttestation *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_COAP_SETUP
    case DLMS_OBJECT_TYPE_COAP_SETUP:
        ret = cosem_setCoAPSetup((gxCoAPSetup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
        ret = cosem_setCoAPDiagnostic((gxCoAPDiagnostic *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_SMTP_SETUP
    case DLMS_OBJECT_TYPE_SMTP_SETUP:
        ret = cosem_setSmtpSetup((gxSmtpSetup *)e->target, e->index, &e->value);
        break;
#endif

#ifndef DLMS_IGNORE_DATA
    case DLMS_OBJECT_TYPE_DATA:
        ret = cosem_setData(e);
        break;
#endif /*DLMS_IGNORE_DATA */
#ifndef DLMS_IGNORE_REGISTER
    case DLMS_OBJECT_TYPE_REGISTER:
        ret = cosem_setRegister((gxRegister *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_REGISTER */
#ifndef DLMS_IGNORE_CLOCK
    case DLMS_OBJECT_TYPE_CLOCK:
        ret = cosem_setClock(settings, (gxClock *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_CLOCK */
#ifndef DLMS_IGNORE_ACTION_SCHEDULE
    case DLMS_OBJECT_TYPE_ACTION_SCHEDULE:
        ret = cosem_setActionSchedule(settings, (gxActionSchedule *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ACTION_SCHEDULE */
#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
    case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
        ret = cosem_setActivityCalendar(settings, (gxActivityCalendar *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
        ret = cosem_setAssociationLogicalName(settings, (gxAssociationLogicalName *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME:
        ret = cosem_setAssociationShortName(settings, (gxAssociationShortName *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
#ifndef DLMS_IGNORE_AUTO_ANSWER
    case DLMS_OBJECT_TYPE_AUTO_ANSWER:
        ret = cosem_setAutoAnswer((gxAutoAnswer *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_AUTO_ANSWER */
#ifndef DLMS_IGNORE_AUTO_CONNECT
    case DLMS_OBJECT_TYPE_AUTO_CONNECT:
        ret = cosem_setAutoConnect((gxAutoConnect *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_AUTO_CONNECT */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
    case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
        ret = cosem_setDemandRegister((gxDemandRegister *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_DEMAND_REGISTER */
#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP
    case DLMS_OBJECT_TYPE_MAC_ADDRESS_SETUP:
        ret = cosem_setMacAddressSetup((gxMacAddressSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
    case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
        ret = cosem_setExtendedRegister((gxExtendedRegister *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */
#ifndef DLMS_IGNORE_GPRS_SETUP
    case DLMS_OBJECT_TYPE_GPRS_SETUP:
        ret = cosem_setGprsSetup((gxGPRSSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_GPRS_SETUP */
#ifndef DLMS_IGNORE_SECURITY_SETUP
    case DLMS_OBJECT_TYPE_SECURITY_SETUP:
        ret = cosem_setSecuritySetup(settings, (gxSecuritySetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SECURITY_SETUP */
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    case DLMS_OBJECT_TYPE_IEC_HDLC_SETUP:
        ret = cosem_setIecHdlcSetup((gxIecHdlcSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
    case DLMS_OBJECT_TYPE_IEC_LOCAL_PORT_SETUP:
        ret = cosem_setIecLocalPortSetup((gxLocalPortSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */
#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
    case DLMS_OBJECT_TYPE_IEC_TWISTED_PAIR_SETUP:
        ret = cosem_setIecTwistedPairSetup((gxIecTwistedPairSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */
#ifndef DLMS_IGNORE_IP4_SETUP
    case DLMS_OBJECT_TYPE_IP4_SETUP:
        ret = cosem_setIP4Setup(settings, (gxIp4Setup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IP4_SETUP */
#ifndef DLMS_IGNORE_IP6_SETUP
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        ret = cosem_setIP6Setup(settings, (gxIp6Setup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IP6_SETUP */
#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_SLAVE_PORT_SETUP:
        ret = cosem_setMbusSlavePortSetup((gxMbusSlavePortSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
#ifndef DLMS_IGNORE_IMAGE_TRANSFER
    case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        ret = cosem_setImageTransfer((gxImageTransfer *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */
#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        ret = cosem_setDisconnectControl((gxDisconnectControl *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */
#ifndef DLMS_IGNORE_LIMITER
    case DLMS_OBJECT_TYPE_LIMITER:
        ret = cosem_setLimiter(settings, (gxLimiter *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_LIMITER */
#ifndef DLMS_IGNORE_MBUS_CLIENT
    case DLMS_OBJECT_TYPE_MBUS_CLIENT:
        ret = cosem_setmMbusClient(settings, (gxMBusClient *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MBUS_CLIENT */
#ifndef DLMS_IGNORE_MODEM_CONFIGURATION
    case DLMS_OBJECT_TYPE_MODEM_CONFIGURATION:
        ret = cosem_setModemConfiguration((gxModemConfiguration *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */
#ifndef DLMS_IGNORE_PPP_SETUP
    case DLMS_OBJECT_TYPE_PPP_SETUP:
        ret = cosem_setPppSetup(settings, (gxPppSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PPP_SETUP */
#ifndef DLMS_IGNORE_PROFILE_GENERIC
    case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
        ret = cosem_setProfileGeneric(settings, (gxProfileGeneric *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PROFILE_GENERIC */
#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        ret = cosem_setRegisterActivation(settings, e);
        break;
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */
#ifndef DLMS_IGNORE_REGISTER_MONITOR
    case DLMS_OBJECT_TYPE_REGISTER_MONITOR:
        ret = cosem_setRegisterMonitor(settings, (gxRegisterMonitor *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_REGISTER_MONITOR */
#ifndef DLMS_IGNORE_REGISTER_TABLE
    case DLMS_OBJECT_TYPE_REGISTER_TABLE:
        ret = legacy_setRegisterTable((gxRegisterTable *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_STARTUP:
        ret = cosem_setZigBeeSasStartup((gxZigBeeSasStartup *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_JOIN:
        ret = cosem_setZigBeeSasJoin((gxZigBeeSasJoin *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_APS_FRAGMENTATION:
        ret = cosem_setZigBeeSasApsFragmentation((gxZigBeeSasApsFragmentation *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
        ret = cosem_setZigBeeNetworkControl((gxZigBeeNetworkControl *)e->target, e->index, &e->value);
        break;
#endif
#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        ret = cosem_setSapAssignment((gxSapAssignment *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
        ret = cosem_setScriptTable(settings, (gxScriptTable *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        ret = cosem_setSpecialDaysTable((gxSpecialDaysTable *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */
#ifndef DLMS_IGNORE_STATUS_MAPPING
    case DLMS_OBJECT_TYPE_STATUS_MAPPING:
        ret = legacy_setStatusMapping((gxStatusMapping *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    case DLMS_OBJECT_TYPE_TCP_UDP_SETUP:
        ret = cosem_setTcpUdpSetup(settings, (gxTcpUdpSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_TCP_UDP_SETUP */
#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
        ret = cosem_setMbusDiagnostic((gxMbusDiagnostic *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */
#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_PORT_SETUP:
        ret = cosem_setMbusPortSetup((gxMBusPortSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */
#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
        ret = cosem_setG3PlcMacLayerCounters((gxG3PlcMacLayerCounters *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS         */
#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
        ret = cosem_setG3PlcMacSetup((gxG3PlcMacSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN
    case DLMS_OBJECT_TYPE_G3_PLC_6LO_WPAN:
        ret = cosem_setG3Plc6LoWPAN((gxG3Plc6LoWPAN *)e->target,
                                    e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */
#ifndef DLMS_IGNORE_ARRAY_MANAGER
    case DLMS_OBJECT_TYPE_ARRAY_MANAGER:
        ret = cosem_setArrayManager(settings,
                                    (gxArrayManager *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_ARRAY_MANAGER */
#ifndef DLMS_IGNORE_UTILITY_TABLES
    case DLMS_OBJECT_TYPE_UTILITY_TABLES:
        ret = cosem_setUtilityTables((gxUtilityTables *)e->target,
                                     e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_UTILITY_TABLES */
#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP:
        ret = cosem_setMbusMasterPortSetup((gxMBusMasterPortSetup *)e->target,
                                           e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */
#ifndef DLMS_IGNORE_PUSH_SETUP
    case DLMS_OBJECT_TYPE_PUSH_SETUP:
        ret = cosem_setPushSetup(settings, (gxPushSetup *)e->target,
                                 e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_PUSH_SETUP */
#ifndef DLMS_IGNORE_DATA_PROTECTION
    case DLMS_OBJECT_TYPE_DATA_PROTECTION:
        ret = legacy_setDataProtection((gxDataProtection *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_DATA_PROTECTION */
#ifndef DLMS_IGNORE_CREDIT
    case DLMS_OBJECT_TYPE_CREDIT:
        ret = cosem_setCredit((gxCredit *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_CHARGE
    case DLMS_OBJECT_TYPE_CHARGE:
        ret = cosem_setCharge(settings, (gxCharge *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_GSM_DIAGNOSTIC:
        ret = cosem_setGsmDiagnostic((gxGsmDiagnostic *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */

#ifndef DLMS_IGNORE_COMPACT_DATA
    case DLMS_OBJECT_TYPE_COMPACT_DATA:
        ret = cosem_setCompactData(settings, (gxCompactData *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_COMPACT_DATA */
#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    case DLMS_OBJECT_TYPE_LLC_SSCS_SETUP:
        ret = cosem_setLlcSscsSetup(settings, (gxLlcSscsSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_NTP_SETUP
    case DLMS_OBJECT_TYPE_NTP_SETUP:
        ret = cosem_setNtpSetup((gxNtpSetup *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_IGNORE_NTP_SETUP */

#ifdef DLMS_ITALIAN_STANDARD
    case DLMS_OBJECT_TYPE_TARIFF_PLAN:
        ret = cosem_setTariffPlan((gxTariffPlan *)e->target, e->index, &e->value);
        break;
#endif /*DLMS_ITALIAN_STANDARD */
    default:
        ret = cosem_setStoredAttribute(settings, e);
    }
    return ret;
}
