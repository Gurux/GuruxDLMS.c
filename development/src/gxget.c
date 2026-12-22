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
#endif

#include "../include/gxignore.h"
#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <string.h>
#include <math.h>

#include "../include/gxget.h"
#include "../include/gxarray.h"
#include "../include/bitarray.h"
#include "../include/cosem.h"
#include "../include/dlms.h"
#include "../include/gxkey.h"
#include "../include/helpers.h"
#include "../include/serverevents.h"

#ifndef DLMS_IGNORE_COMPACT_DATA
#include "../include/gxinvoke.h"
#endif /* DLMS_IGNORE_COMPACT_DATA */

#ifdef DLMS_IGNORE_OBJECT_POINTERS
#define OBJECT_TYPE it->objectType
#define SCRIPT_LOGICAL_NAME action->scriptLogicalName
#else
#define OBJECT_TYPE it->target->objectType
#define SCRIPT_LOGICAL_NAME action->script == NULL ? EMPTY_LN : action->script->logicalName
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

int cosem_getByteBuffer(gxValueEventArg *e)
{
    if ((e->value.vt & ~DLMS_DATA_TYPE_BYREF) != DLMS_DATA_TYPE_OCTET_STRING)
    {
        e->value.vt = DLMS_DATA_TYPE_OCTET_STRING;
#ifndef DLMS_IGNORE_MALLOC
        if (e->value.byteArr == NULL)
        {
            e->value.byteArr = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
            if (e->value.byteArr == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            BYTE_BUFFER_INIT(e->value.byteArr);
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    e->byteArray = 1;
    return 0;
}

#ifndef DLMS_IGNORE_DATA
int cosem_getData(gxValueEventArg *e)
{
    int ret;
    if (e->index == 2)
    {
        /*Return plain value if request is coming from action. */
        if (e->action)
        {
            e->byteArray = 0; /* GX_COMPACT_PLAIN_VARIANT */
            ret = var_copy(&e->value, &((gxData *)e->target)->value);
        }
        else
        {
            ret = cosem_setVariant(e->value.byteArr, &((gxData *)e->target)->value);
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_DATA */
#ifndef DLMS_IGNORE_REGISTER
int cosem_getRegister(
    gxValueEventArg *e)
{
    int ret;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        /*Return plain value if request is coming from action. */
        if (e->action)
        {
            e->byteArray = 0; /* GX_COMPACT_PLAIN_VARIANT */
            ret = var_copy(&e->value, &((gxRegister *)e->target)->value);
        }
        else
        {
            ret = cosem_setVariant(e->value.byteArr, &((gxRegister *)e->target)->value);
        }
    }
    else if (e->index == 3)
    {
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            (ret = cosem_setInt8(data, ((gxRegister *)e->target)->scaler)) != 0 ||
            (ret = cosem_setEnum(data, ((gxRegister *)e->target)->unit)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_REGISTER */
#ifndef DLMS_IGNORE_REGISTER_TABLE
int cosem_getRegisterTable(gxValueEventArg *e)
{
    gxRegisterTable *object = (gxRegisterTable *)e->target;
    gxByteBuffer *bb = e->value.byteArr;
    int ret;
    switch (e->index)
    {
    case 2:
    {
        dlmsVARIANT *v;
        uint16_t pos;
        if ((ret = cosem_setArray(bb, object->tableCellValues.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != object->tableCellValues.size; ++pos)
        {
            if ((ret = va_getByIndex(&object->tableCellValues, pos, &v)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setVariant(bb, v)) != 0)
            {
                return ret;
            }
        }
    }
        return 0;
    case 3:
        if (object->tableCellDefinition.classId == 0 || object->tableCellDefinition.logicalName[4] != 255 || object->tableCellDefinition.attributeIndex < 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = cosem_setStructure(bb, 4)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt16(bb, object->tableCellDefinition.classId)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString2(bb, object->tableCellDefinition.logicalName, 6)) != 0)
        {
            return ret;
        }
        {
            uint16_t pos;
            if ((ret = cosem_setArray(bb, (uint16_t)object->tableCellDefinition.groupEValues.size)) != 0)
            {
                return ret;
            }
            for (pos = 0; pos != object->tableCellDefinition.groupEValues.size; ++pos)
            {
                if ((ret = cosem_setUInt8(bb, object->tableCellDefinition.groupEValues.data[pos])) != 0)
                {
                    return ret;
                }
            }
        }
        if ((ret = cosem_setInt8(bb, object->tableCellDefinition.attributeIndex)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setInt8(bb, object->scaler)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setEnum(bb, object->unit)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_CLOCK
int cosem_getClock(
    gxValueEventArg *e)
{
    int ret;
    if (e->index == 2)
    {
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &((gxClock *)e->target)->time);
    }
    else if (e->index == 3)
    {
        ret = cosem_setInt16(e->value.byteArr, ((gxClock *)e->target)->timeZone);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt8(e->value.byteArr, ((gxClock *)e->target)->status);
    }
    else if (e->index == 5)
    {
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &((gxClock *)e->target)->begin);
    }
    else if (e->index == 6)
    {
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &((gxClock *)e->target)->end);
    }
    else if (e->index == 7)
    {
        ret = cosem_setInt8(e->value.byteArr, ((gxClock *)e->target)->deviation);
    }
    else if (e->index == 8)
    {
        ret = cosem_setBoolean(e->value.byteArr, ((gxClock *)e->target)->enabled);
    }
    else if (e->index == 9)
    {
        ret = cosem_setEnum(e->value.byteArr, ((gxClock *)e->target)->clockBase);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_CLOCK */
#ifndef DLMS_IGNORE_ACTION_SCHEDULE
int cosem_getActionSchedule(
    gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    uint16_t pos;
    gxtime *tm;
    gxActionSchedule *object = (gxActionSchedule *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            /*Add LN. */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = hlp_setObjectCount(6, data)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            (ret = bb_set(data, obj_getLogicalName((gxObject *)object->executedScript), 6)) != 0 ||
#else
            (ret = bb_set(data, object->executedScriptLogicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            /*Add executed script selector. */
            (ret = cosem_setUInt16(data, object->executedScriptSelector)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->type);
    }
    else if (e->index == 4)
    {
        if ((ret = cosem_setArray(data, object->executionTime.size)) == 0)
        {
            for (pos = 0; pos != object->executionTime.size; ++pos)
            {
                if ((ret = cosem_setStructure(data, 2)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->executionTime, pos, (void **)&tm)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->executionTime, pos, (void **)&tm, sizeof(gxtime))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = cosem_setTimeAsOctetString(data, tm)) != 0 ||
                    (ret = cosem_setDateAsOctetString(data, tm)) != 0)
                {
                    break;
                }
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ACTION_SCHEDULE */
#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
int getActivityCalendarDayProfileTable(dlmsSettings *settings,
                                       gxValueEventArg *e,
                                       gxArray *list,
                                       gxByteBuffer *ba)
{
    uint16_t pduSize = 0;
    /*ignoreCount is used to skip already read items. */
    uint16_t ignoreCount = e->transactionStartIndex;
    gxDayProfile *dp;
    gxDayProfileAction *action;
    int ret;
    uint16_t pos, pos2;
    if ((ret = bb_capacity(ba, settings->maxPduSize)) != 0)
    {
        return ret;
    }
    if (e->transactionEndIndex == 0)
    {
        /*Add count only for first time. */
        if ((ret = cosem_setArray(ba, list->size)) != 0)
        {
            return ret;
        }
        e->transactionEndIndex = list->size;
        for (pos = 0; pos != list->size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(list, pos, (void **)&dp)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(list, pos, (void **)&dp, sizeof(gxDayProfile))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            e->transactionEndIndex += dp->daySchedules.size;
        }
    }
    for (pos = 0; pos != list->size; ++pos)
    {
        pduSize = (uint16_t)ba->size;
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(list, pos, (void **)&dp)) != 0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(list, pos, (void **)&dp, sizeof(gxDayProfile))) != 0)
        {
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (ignoreCount == 0)
        {
            if ((ret = cosem_setStructure(ba, 2)) != 0 ||
                (ret = cosem_setUInt8(ba, dp->dayId)) != 0 ||
                /*Add count */
                (ret = cosem_setArray(ba, dp->daySchedules.size)) != 0)
            {
                break;
            }
            if (settings->server)
            {
                /*If PDU is full. */
                if (!e->skipMaxPduSize && dlms_isPduFull(settings, ba, NULL))
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
            }
            ++e->transactionStartIndex;
        }
        else
        {
            --ignoreCount;
        }
        if (ret == 0)
        {
            for (pos2 = 0; pos2 != dp->daySchedules.size; ++pos2)
            {
                if (ignoreCount == 0)
                {
                    pduSize = (uint16_t)ba->size;
#ifndef DLMS_IGNORE_MALLOC
                    if ((ret = arr_getByIndex(&dp->daySchedules, pos2, (void **)&action)) != 0)
                    {
                        break;
                    }
#else
                    if ((ret = arr_getByIndex(&dp->daySchedules, pos2, (void **)&action, sizeof(gxDayProfileAction))) != 0)
                    {
                        break;
                    }
#endif /*DLMS_IGNORE_MALLOC */
                    if ((ret = cosem_setStructure(ba, 3)) != 0 ||
                        (ret = cosem_setTimeAsOctetString(ba, &action->startTime)) != 0 ||
                        (ret = cosem_setOctetString2(ba, SCRIPT_LOGICAL_NAME, 6)) != 0 ||
                        (ret = cosem_setUInt16(ba, action->scriptSelector)) != 0)
                    {
                        break;
                    }
                    if (settings->server)
                    {
                        /*If PDU is full. */
                        if (!e->skipMaxPduSize && dlms_isPduFull(settings, ba, NULL))
                        {
                            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                            break;
                        }
                    }
                    ++e->transactionStartIndex;
                }
                else
                {
                    --ignoreCount;
                }
            }
            if (ret != 0)
            {
                break;
            }
        }
        if (ret != 0)
        {
            break;
        }
    }
    if (ret == DLMS_ERROR_CODE_OUTOFMEMORY)
    {
        ba->size = pduSize;
        ret = 0;
    }
    return ret;
}

int getActivityCalendarWeekProfileTable(gxArray *list, gxByteBuffer *ba)
{
    int ret = 0;
    uint16_t pos;
    gxWeekProfile *wp;
    /*Add count */
    if ((ret = cosem_setArray(ba, list->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = cosem_setStructure(ba, 8)) != 0 ||
            (ret = arr_getByIndex(list, pos, (void **)&wp, sizeof(gxWeekProfile))) != 0 ||
            (ret = cosem_setOctetString2(ba, wp->name.value, wp->name.size)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->monday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->tuesday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->wednesday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->thursday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->friday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->saturday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->sunday)) != 0)
        {
            break;
        }
#else
        if ((ret = cosem_setStructure(ba, 8)) != 0 ||
            (ret = arr_getByIndex(list, pos, (void **)&wp)) != 0 ||
            (ret = cosem_setOctetString(ba, &wp->name)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->monday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->tuesday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->wednesday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->thursday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->friday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->saturday)) != 0 ||
            (ret = cosem_setUInt8(ba, wp->sunday)) != 0)
        {
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    return ret;
}

int getActivityCalendarSeasonProfile(gxArray *list, gxByteBuffer *ba)
{
    int ret = 0;
    uint16_t pos;
    gxSeasonProfile *sp;
    /*Add count */
    if ((ret = cosem_setArray(ba, list->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(list, pos, (void **)&sp, sizeof(gxSeasonProfile))) != 0)
        {
            break;
        }
        if ((ret = cosem_setStructure(ba, 3)) != 0 ||
            /*Add name. */
            (ret = cosem_setOctetString2(ba, sp->name.value, sp->name.size)) != 0 ||
            /*Add start time. */
            (ret = cosem_setDateTimeAsOctetString(ba, &sp->start)) != 0 ||
            /*Add week day. */
            (ret = cosem_setOctetString2(ba, sp->weekName.value, sp->weekName.size)) != 0)
        {
            break;
        }
#else
        if ((ret = cosem_setStructure(ba, 3)) != 0 ||
            (ret = arr_getByIndex(list, pos, (void **)&sp)) != 0 ||
            /*Add name. */
            (ret = cosem_setOctetString(ba, &sp->name)) != 0 ||
            /*Add start time. */
            (ret = cosem_setDateTimeAsOctetString(ba, &sp->start)) != 0 ||
            /*Add week day. */
            (ret = cosem_setOctetString(ba, &sp->weekName)) != 0)
        {
            break;
        }

#endif /*DLMS_IGNORE_MALLOC */
    }
    return ret;
}

int getActivityCalendarName(
    gxByteBuffer *name,
    gxByteBuffer *ba)
{
    return cosem_setOctetString(ba, name);
}

int cosem_getActivityCalendar(dlmsSettings *settings, gxValueEventArg *e)
{
    int ret;
    gxByteBuffer *data = e->value.byteArr;
    gxActivityCalendar *object = (gxActivityCalendar *)e->target;
    if (e->index == 2)
    {
        ret = getActivityCalendarName(&object->calendarNameActive, data);
    }
    else if (e->index == 3)
    {
        ret = getActivityCalendarSeasonProfile(&object->seasonProfileActive, data);
    }
    else if (e->index == 4)
    {
        ret = getActivityCalendarWeekProfileTable(&object->weekProfileTableActive, data);
    }
    else if (e->index == 5)
    {
        ret = getActivityCalendarDayProfileTable(settings, e, &object->dayProfileTableActive, data);
    }
    else if (e->index == 6)
    {
        ret = getActivityCalendarName(&object->calendarNamePassive, data);
    }
    else if (e->index == 7)
    {
        ret = getActivityCalendarSeasonProfile(&object->seasonProfilePassive, data);
    }
    else if (e->index == 8)
    {
        ret = getActivityCalendarWeekProfileTable(&object->weekProfileTablePassive, data);
    }
    else if (e->index == 9)
    {
        ret = getActivityCalendarDayProfileTable(settings, e, &object->dayProfileTablePassive, data);
    }
    else if (e->index == 10)
    {
        ret = cosem_setDateTimeAsOctetString(data, &object->time);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */
#ifndef DLMS_IGNORE_SERVER
/* Part zero starts access_rights. Each following part is one attribute,
 * the method array header, or one method. A block can end between parts. */
static int writeLNAccessPart(dlmsSettings *settings, gxObject *object, gxByteBuffer *data,
                             uint16_t part, unsigned char attributes, unsigned char methods)
{
    int ret;
    unsigned char index;
    if (part == 0)
    {
        ret = cosem_setStructure(data, 2);
        return ret == 0 ? cosem_setArray(data, attributes) : ret;
    }
    if (part <= attributes)
    {
        index = (unsigned char)part;
        if ((ret = cosem_setStructure(data, 3)) != 0 ||
            (ret = cosem_setInt8(data, index)) != 0 ||
            (ret = cosem_setEnum(data, (unsigned char)svr_getAttributeAccess(settings, object, index))) != 0)
        {
            return ret;
        }
#ifdef DLMS_USE_ACCESS_SELECTOR
        return svr_getAccessSelector(settings, object, index, data);
#else
        return bb_setUInt8(data, DLMS_DATA_TYPE_NONE);
#endif
    }
    if (part == attributes + 1u)
    {
        return cosem_setArray(data, methods);
    }
#ifndef INDIAN_STANDARD
    index = (unsigned char)(part - attributes - 1u);
    if ((ret = cosem_setStructure(data, 2)) != 0 ||
        (ret = cosem_setInt8(data, index)) != 0)
    {
        return ret;
    }
    return cosem_setEnum(data, (unsigned char)svr_getMethodAccess(settings, object, index));
#else
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif
}

static unsigned char lnAccessMethodCount(gxObject *object)
{
#ifdef INDIAN_STANDARD
    (void)object;
    return 0;
#else
    return obj_methodCount(object);
#endif
}

int getLNAccessRights(
    dlmsSettings *settings,
    gxObject *object,
    gxByteBuffer *data)
{
    unsigned char attributes = obj_attributeCount(object);
    unsigned char methods = lnAccessMethodCount(object);
    uint16_t part;
    int ret;
    for (part = 0; part < attributes + methods + 2u; ++part)
    {
        ret = writeLNAccessPart(settings, object, data, part, attributes, methods);
        if (ret != 0)
        {
            return ret;
        }
    }
    return 0;
}

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
static int lnViewObject(dlmsSettings *settings, gxAssociationLogicalName *association,
                        uint16_t pos, const unsigned char *current, gxObject **item)
{
    gxObject *internal;
    int ret = oa_getByIndex(&association->objectList, pos, item);
    if (ret != 0)
    {
        return ret;
    }
#ifndef DLMS_MULTIPLE_ASSOCIATION_VIEWS
    if ((*item)->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME &&
        *item != &association->base && memcmp((*item)->logicalName, current, 6) != 0)
    {
        *item = NULL;
        return 0;
    }
#else
    (void)current;
#endif
    ret = oa_findByLN(&settings->internalObjects, (*item)->objectType, (*item)->logicalName, &internal);
    if (ret == 0 && internal != NULL)
    {
        *item = NULL;
    }
    return ret;
}

static int writeLNDescriptor(gxByteBuffer *data, gxObject *item, const unsigned char *name)
{
    int ret;
    if ((ret = cosem_setStructure(data, 4)) != 0 ||
        (ret = cosem_setUInt16(data, item->objectType)) != 0 ||
        (ret = cosem_setUInt8(data, item->version)) != 0)
    {
        return ret;
    }
    return cosem_setOctetString2(data, name, 6);
}

/* The upper 16 bits identify the next list slot (zero is the synthetic
 * current association). The lower 16 bits identify the next part within
 * that slot. Only complete parts advance the cursor. No extra storage is
 * needed for a descriptor larger than the negotiated PDU. */
int getLNObjects(
    dlmsSettings *settings,
    gxValueEventArg *e,
    gxByteBuffer *data)
{
    static const unsigned char current[] = {0, 0, 40, 0, 0, 255};
    gxAssociationLogicalName *association = (gxAssociationLogicalName *)e->target;
    gxObject *item;
    uint16_t slot, part, count = 0;
    unsigned char found = 0, attributes, methods;
    uint32_t initialSize = data->size;
    uint32_t start;
    int ret;

    if ((ret = bb_capacity(data, settings->maxPduSize)) != 0)
    {
        return ret;
    }
    if (!e->transaction)
    {
        for (slot = 0; slot != association->objectList.size; ++slot)
        {
            if ((ret = lnViewObject(settings, association, slot, current, &item)) != 0)
            {
                return ret;
            }
            if (item != NULL)
            {
                ++count;
                if (item != e->target && item->objectType == DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME &&
                    memcmp(current, item->logicalName, 6) == 0)
                {
                    found = 1;
                }
            }
        }
        if (!found)
        {
            ++count;
        }
        if ((ret = cosem_setArray(data, count)) != 0)
        {
            return ret;
        }
        e->transactionStartIndex = (uint32_t)found << 16;
        e->transactionEndIndex = ((uint32_t)association->objectList.size + 1u) << 16;
    }
    slot = (uint16_t)(e->transactionStartIndex >> 16);
    part = (uint16_t)(e->transactionStartIndex & 0xFFFFu);
    while (slot <= association->objectList.size)
    {
        if (slot == 0)
        {
            item = &association->base;
        }
        else if ((ret = lnViewObject(settings, association, (uint16_t)(slot - 1), current, &item)) != 0)
        {
            return ret;
        }
        if (item != NULL)
        {
            attributes = obj_attributeCount(item);
            methods = lnAccessMethodCount(item);
            while (part < attributes + methods + 3u)
            {
                start = data->size;
                if (part == 0)
                {
                    ret = writeLNDescriptor(data, item, slot == 0 ? current : item->logicalName);
                }
                else
                {
                    ret = writeLNAccessPart(settings, item, data, (uint16_t)(part - 1), attributes, methods);
                }
                if (ret != 0 || (settings->server && !e->skipMaxPduSize && dlms_isPduFull(settings, data, NULL)))
                {
                    data->size = start;
                    if (ret != 0 && ret != DLMS_ERROR_CODE_OUTOFMEMORY)
                    {
                        return ret;
                    }
                    /* Never acknowledge an empty continuation block. */
                    if (start == initialSize || !settings->server || e->skipMaxPduSize)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    e->transactionStartIndex = ((uint32_t)slot << 16) | part;
                    return 0;
                }
                ++part;
            }
        }
        ++slot;
        part = 0;
    }
    e->transactionEndIndex = e->transactionStartIndex = 0;
    return 0;
}
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
#endif /*DLMS_IGNORE_SERVER */

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
/*
* Returns User list.
*/
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
int getUserList(
    dlmsSettings *settings,
    gxValueEventArg *e,
    gxByteBuffer *data)
{
    unsigned char len;
    uint16_t pos = 0;
    int ret;
#ifndef DLMS_IGNORE_MALLOC
    gxKey2 *it;
#else
    gxUser *it;
#endif /*DLMS_IGNORE_MALLOC */
    unsigned id;
    char *name;
    gxAssociationLogicalName *target = (gxAssociationLogicalName *)e->target;
    /* Add count only for first time. */
    (void)settings;
    if (e->transactionStartIndex == 0)
    {
        e->transactionEndIndex = target->userList.size;
        if ((ret = cosem_setArray(data, target->userList.size)) != 0)
        {
            return ret;
        }
    }
    for (pos = (uint16_t)e->transactionStartIndex; pos < target->userList.size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(&target->userList, pos, (void **)&it)) != 0)
        {
            break;
        }
        id = it->key;
        name = it->value;
        len = (unsigned char)strlen(name);
#else
        if ((ret = arr_getByIndex(&target->userList, pos, (void **)&it, sizeof(gxUser))) != 0)
        {
            break;
        }
        id = it->id;
        name = it->name;
        len = (unsigned char)strlen(it->name);
#endif /*DLMS_IGNORE_MALLOC */
        /* Count */
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            /* Id */
            (ret = cosem_setUInt8(data, (unsigned char)id)) != 0 ||
            /* Name */
            (ret = cosem_setString(data, name, len)) != 0)
        {
            return ret;
        }
        ++e->transactionStartIndex;
    }
    return 0;
}

#endif

int cosem_getAssociationLogicalName(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    int ret = 0;
    gxAssociationLogicalName *object = ((gxAssociationLogicalName *)e->target);
    gxByteBuffer *data = e->value.byteArr;
    if (object->base.version > DLMS_ASSOCIATION_LOGICAL_NAME_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->index < 1 || e->index > obj_attributeCount(e->target))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->index == 2)
    {
#ifndef DLMS_IGNORE_SERVER
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if (!settings->server && object->clientView.size != 0)
        {
            return bb_set(data, object->clientView.data, object->clientView.size);
        }
#endif
        ret = getLNObjects(settings, e, data);
#endif /*DLMS_IGNORE_SERVER */
    }
    else if (e->index == 3)
    {
        /*Add count */
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            (ret = cosem_setInt8(data, object->clientSAP)) != 0 ||
            (ret = cosem_setUInt16(data, object->serverSAP)) != 0)
        {
        }
    }
    else if (e->index == 4)
    {
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if (object->contextStructure)
        {
            if ((ret = cosem_setStructure(data, 7)) != 0 ||
                (ret = cosem_setUInt8(data, object->applicationContextName.jointIsoCtt)) != 0 ||
                (ret = cosem_setUInt8(data, object->applicationContextName.country)) != 0 ||
                (ret = cosem_setUInt16(data, object->applicationContextName.countryName)) != 0 ||
                (ret = cosem_setUInt8(data, object->applicationContextName.identifiedOrganization)) != 0 ||
                (ret = cosem_setUInt8(data, object->applicationContextName.dlmsUA)) != 0 ||
                (ret = cosem_setUInt8(data, object->applicationContextName.applicationContext)) != 0 ||
                (ret = cosem_setUInt8(data, object->applicationContextName.contextId)) != 0)
            {
                return ret;
            }
            return 0;
        }
#endif
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            /*Add count */
            (ret = bb_setUInt8(data, 0x7)) != 0 ||
            (ret = bb_setUInt8(data, 0x60)) != 0 ||
            (ret = bb_setUInt8(data, 0x85)) != 0 ||
            (ret = bb_setUInt8(data, 0x74)) != 0 ||
            /*Add data. */
            (ret = bb_setUInt8(data, object->applicationContextName.identifiedOrganization)) != 0 ||
            (ret = bb_setUInt8(data, object->applicationContextName.dlmsUA)) != 0 ||
            (ret = bb_setUInt8(data, object->applicationContextName.applicationContext)) != 0 ||
            (ret = bb_setUInt8(data, object->applicationContextName.contextId)) != 0)
        {
        }
    }
    else if (e->index == 5)
    {
        unsigned char buff[4];
        gxByteBuffer tmp;
        int current = settings != NULL && settings->server &&
            (settings->connected & DLMS_CONNECTION_STATE_DLMS) && object->clientSAP == settings->clientAddress;
        bb_attach(&tmp, buff, 0, sizeof(buff));
        /*Add count */
        if ((ret = cosem_setStructure(data, 6)) != 0 ||
            /*Add data. */
            (ret = cosem_setBitString(data, current ? settings->negotiatedConformance : object->xDLMSContextInfo.conformance, 24)) != 0 ||
            (ret = cosem_setUInt16(data, current ? settings->maxServerPDUSize : object->xDLMSContextInfo.maxReceivePduSize)) != 0 ||
            (ret = cosem_setUInt16(data, current ? settings->maxPduSize : object->xDLMSContextInfo.maxSendPduSize)) != 0 ||
            (ret = cosem_setUInt8(data, object->xDLMSContextInfo.dlmsVersionNumber)) != 0 ||
            (ret = cosem_setInt8(data, object->xDLMSContextInfo.qualityOfService)) != 0 ||
            (ret = cosem_setOctetString(data, &object->xDLMSContextInfo.cypheringInfo)) != 0)
        {
        }
    }
    else if (e->index == 6)
    {
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if (object->mechanismStructure)
        {
            if ((ret = cosem_setStructure(data, 7)) != 0 ||
                (ret = cosem_setUInt8(data, object->authenticationMechanismName.jointIsoCtt)) != 0 ||
                (ret = cosem_setUInt8(data, object->authenticationMechanismName.country)) != 0 ||
                (ret = cosem_setUInt16(data, object->authenticationMechanismName.countryName)) != 0 ||
                (ret = cosem_setUInt8(data, object->authenticationMechanismName.identifiedOrganization)) != 0 ||
                (ret = cosem_setUInt8(data, object->authenticationMechanismName.dlmsUA)) != 0 ||
                (ret = cosem_setUInt8(data, object->authenticationMechanismName.authenticationMechanismName)) != 0 ||
                (ret = cosem_setUInt8(data, object->authenticationMechanismName.mechanismId)) != 0)
            {
                return ret;
            }
            return 0;
        }
#endif
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            /*Add count */
            (ret = bb_setUInt8(data, 0x7)) != 0 ||
            /*Add data. */
            (ret = bb_setUInt8(data, 0x60)) != 0 ||
            (ret = bb_setUInt8(data, 0x85)) != 0 ||
            (ret = bb_setUInt8(data, 0x74)) != 0 ||
            (ret = bb_setUInt8(data, object->authenticationMechanismName.identifiedOrganization)) != 0 ||
            (ret = bb_setUInt8(data, object->authenticationMechanismName.dlmsUA)) != 0 ||
            (ret = bb_setUInt8(data, object->authenticationMechanismName.authenticationMechanismName)) != 0 ||
            (ret = bb_setUInt8(data, (unsigned char)object->authenticationMechanismName.mechanismId)) != 0)
        {
            return ret;
        }
    }
    else if (e->index == 7)
    {
        ret = cosem_setOctetString(e->value.byteArr, &object->secret);
    }
    else if (e->index == 8)
    {
        ret = cosem_setEnum(e->value.byteArr, object->associationStatus);
    }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 1
    else if (e->index == 9)
    {
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        ret = cosem_setOctetString2(e->value.byteArr, obj_getLogicalName((gxObject *)object->securitySetup), 6);
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->securitySetupReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
    else if (e->index == 10)
    {
        ret = getUserList(settings, e, e->value.byteArr);
    }
    else if (e->index == 11)
    {
#ifdef DLMS_IGNORE_MALLOC
        char *str;
        unsigned char len;
#endif

        /* Add structure size. */
        if ((ret = cosem_setStructure(data, 2)) != 0)
        {
            return ret;
        }
#ifdef DLMS_IGNORE_MALLOC
        str = (char *)object->currentUser.name;
        len = (unsigned char)strlen(str);
        if ((ret = cosem_setUInt8(data, object->currentUser.id)) != 0 ||
            (ret = cosem_setString(data, str, len)) != 0)
        {
            return ret;
        }
#else
        if (object->currentUser.value == NULL)
        {
            if ((ret = cosem_setUInt8(data, 0)) != 0 ||
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRING)) != 0 ||
                (ret = bb_setUInt8(data, 0)) != 0)
            {
                return ret;
            }
        }
        else
        {
            char *str = (char *)object->currentUser.value;
            unsigned char len = (unsigned char)strlen(str);
            if ((ret = cosem_setUInt8(data, object->currentUser.key)) != 0 ||
                (ret = cosem_setString(data, str, len)) != 0)
            {
                return ret;
            }
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
#endif
#endif

    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
/* Returns SN Association View. */
int getSNObjects(
    dlmsSettings *settings,
    gxValueEventArg *e,
    gxByteBuffer *ba)
{
    uint16_t pduSize = 0;
    objectArray *list = &((gxAssociationShortName *)e->target)->objectList;
    uint16_t pos;
    int ret = DLMS_ERROR_CODE_OK;
    gxObject *it;
    if ((ret = bb_capacity(ba, settings->maxPduSize)) != 0)
    {
        return ret;
    }
    /*Add count only for first time. */
    if (!e->transaction)
    {
        e->transactionEndIndex = list->size;
        /*Add count */
        if ((ret = cosem_setArray(ba, list->size)) != 0)
        {
            return ret;
        }
    }
    for (pos = (uint16_t)e->transactionStartIndex; pos != list->size; ++pos)
    {
        pduSize = (uint16_t)ba->size;
        if ((ret = oa_getByIndex(list, pos, &it)) != 0 ||
            /*Count */
            (ret = cosem_setStructure(ba, 4)) != 0 ||
            /*Base address. */
            (ret = cosem_setInt16(ba, it->shortName)) != 0 ||
            /*ClassID. */
            (ret = cosem_setUInt16(ba, it->objectType)) != 0 ||
            /*Version. */
            (ret = cosem_setUInt8(ba, (unsigned char)it->version)) != 0 ||
            /*LN. */
            (ret = cosem_setOctetString2(ba, it->logicalName, 6)) != 0)
        {
            break;
        }
        if (settings->server)
        {
            /*If PDU is full. */
            if (dlms_isPduFull(settings, ba, NULL))
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
        }
        ++e->transactionStartIndex;
    }
    if (ret == DLMS_ERROR_CODE_OUTOFMEMORY)
    {
        ba->size = pduSize;
        ret = 0;
    }
    return ret;
}

#ifndef DLMS_IGNORE_SERVER
int getSNAccessRights(
    dlmsSettings *settings,
    gxObject *object,
    gxByteBuffer *ba)
{
    int ret;
    unsigned char ch, pos, cnt;
    cnt = obj_attributeCount(object);
    if ((ret = cosem_setStructure(ba, 3)) != 0 ||
        /*Add SN. */
        (ret = cosem_setUInt16(ba, object->shortName)) != 0 ||
        /*Add attribute access modes. */
        (ret = cosem_setArray(ba, cnt)) != 0)
    {
        return ret;
    }
    for (pos = 1; pos != cnt + 1; ++pos)
    {
        ch = (unsigned char)svr_getAttributeAccess(settings, object, pos);
        if ((ret = cosem_setStructure(ba, 3)) != 0 ||
            /*Add index. */
            (ret = cosem_setInt8(ba, pos)) != 0 ||
            /*Add access. */
            (ret = cosem_setEnum(ba, ch)) != 0 ||
            /*Add None. */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_NONE)) != 0)
        {
            return ret;
        }
    }
    /* Method entries contain only the method ID and access mode. */
    cnt = obj_methodCount(object);
    if ((ret = cosem_setArray(ba, cnt)) == 0)
    {
        for (pos = 1; pos != cnt + 1; ++pos)
        {
            ch = (unsigned char)svr_getMethodAccess(settings, object, pos);
            if ((ret = cosem_setStructure(ba, 2)) != 0 ||
                /*Add index. */
                (ret = cosem_setInt8(ba, pos)) != 0 ||
                /*Add access. */
                (ret = cosem_setEnum(ba, ch)) != 0)
            {
                return ret;
            }
        }
    }
    return ret;
}

int cosem_getAssociationShortName(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    uint16_t pos;
    gxObject *it;
    gxAssociationShortName *object = (gxAssociationShortName *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = getSNObjects(settings, e, data);
    }
    else if (e->index == 3)
    {
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if (!settings->server && object->clientRights.size != 0)
        {
            return bb_set(data, object->clientRights.data, object->clientRights.size);
        }
#endif
        if ((ret = cosem_setArray(data, object->objectList.size)) == 0)
        {
            for (pos = 0; pos != object->objectList.size; ++pos)
            {
                if ((ret = oa_getByIndex(&object->objectList, pos, &it)) != 0 ||
                    (ret = getSNAccessRights(settings, it, data)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 4)
    {
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        ret = cosem_setOctetString2(e->value.byteArr, obj_getLogicalName((gxObject *)object->securitySetup), 6);
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->securitySetupReference, 6);
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP)) */
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SERVER */
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#ifndef DLMS_IGNORE_AUTO_ANSWER
int cosem_getAutoAnswer(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxAutoAnswer *object = (gxAutoAnswer *)e->target;
    gxByteBuffer *data = e->value.byteArr;
#if DLMS_AUTO_ANSWER_VERSION >= 2
    if (object->base.version >= 2)
    {
        switch (e->index)
        {
        case 7:
            if (object->allowedCallers.vt == DLMS_DATA_TYPE_NONE)
            {
                ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_ARRAY);
                return ret == 0 ? bb_setUInt8(e->value.byteArr, 0) : ret;
            }
            return var_getBytes(&object->allowedCallers, e->value.byteArr);
        default:
            break;
        }
    }
#endif
    if (e->index == 2)
    {
        ret = cosem_setEnum(data, object->mode);
    }
    else if (e->index == 3)
    {
#ifndef DLMS_IGNORE_MALLOC
        gxKey *kv;
#else
        gxTimePair *kv;
#endif /*DLMS_IGNORE_MALLOC */
        if ((ret = cosem_setArray(data, object->listeningWindow.size)) == 0)
        {
            for (pos = 0; pos != object->listeningWindow.size; ++pos)
            {
                if ((ret = cosem_setStructure(data, 2)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->listeningWindow, pos, (void **)&kv)) != 0 ||
                    (ret = cosem_setDateTimeAsOctetString(data, (gxtime *)kv->key)) != 0 ||
                    (ret = cosem_setDateTimeAsOctetString(data, (gxtime *)kv->value)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->listeningWindow, pos, (void **)&kv, sizeof(gxTimePair))) != 0 ||
                    /*start_time */
                    (ret = cosem_setDateTimeAsOctetString(data, &kv->first)) != 0 ||
                    /*end_time */
                    (ret = cosem_setDateTimeAsOctetString(data, &kv->second)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else if (e->index == 4)
    {
        ret = cosem_setEnum(data, object->status);
    }
    else if (e->index == 5)
    {
        ret = cosem_setUInt8(data, object->numberOfCalls);
    }
    else if (e->index == 6)
    {
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            (ret = cosem_setUInt8(data, object->numberOfRingsInListeningWindow)) != 0 ||
            (ret = cosem_setUInt8(data, object->numberOfRingsOutListeningWindow)) != 0)
        {
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_AUTO_ANSWER */
#ifndef DLMS_IGNORE_AUTO_CONNECT
int cosem_getAutoConnect(
    gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    uint16_t pos;
#ifndef DLMS_IGNORE_MALLOC
    gxKey *k;
    gxByteBuffer *it;
#else
    gxTimePair *k;
    gxDestination *it;
#endif /*DLMS_IGNORE_MALLOC */
    gxAutoConnect *object = (gxAutoConnect *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = cosem_setEnum(data, object->mode);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt8(data, object->repetitions);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt16(data, object->repetitionDelay);
    }
    else if (e->index == 5)
    {
        /*Add count */
        if ((ret = cosem_setArray(data, object->callingWindow.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != object->callingWindow.size; ++pos)
        {
            if ((ret = cosem_setStructure(data, 2)) != 0)
            {
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->callingWindow, pos, (void **)&k)) != 0 ||
                (ret = cosem_setDateTimeAsOctetString(data, (gxtime *)k->key)) != 0 ||
                (ret = cosem_setDateTimeAsOctetString(data, (gxtime *)k->value)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->callingWindow, pos, (void **)&k, sizeof(gxTimePair))) != 0)
            {
                break;
            }
            if ((ret = cosem_setDateTimeAsOctetString(data, &k->first)) != 0 ||
                (ret = cosem_setDateTimeAsOctetString(data, &k->second)) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
    }
    else if (e->index == 6)
    {
        /*Add count */
        if ((ret = cosem_setArray(data, object->destinations.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != object->destinations.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->destinations, pos, (void **)&it)) != 0 ||
                (ret = cosem_setOctetString(data, it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->destinations, pos, (void **)&it, sizeof(gxDestination))) != 0 ||
                (ret = cosem_setOctetString2(data, it->value, it->size)) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_AUTO_CONNECT */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
int cosem_getDemandRegister(
    gxValueEventArg *e)
{
    int ret;
    gxByteBuffer *data = e->value.byteArr;
    gxDemandRegister *object = (gxDemandRegister *)e->target;
    switch (e->index)
    {
    case 2:
        /*Return plain value if request is coming from action. */
        if (e->action)
        {
            ret = var_copy(&e->value, &object->currentAverageValue);
        }
        else
        {
            ret = cosem_setVariant(data, &object->currentAverageValue);
        }
        break;
    case 3:
        /*Return plain value if request is coming from action. */
        if (e->action)
        {
            ret = var_copy(&e->value, &object->lastAverageValue);
        }
        else
        {
            ret = cosem_setVariant(data, &object->lastAverageValue);
        }
        break;
    case 4:
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            (ret = cosem_setInt8(data, object->scaler)) != 0 ||
            (ret = cosem_setEnum(data, object->unit)) != 0)
        {
        }
        break;
    case 5:
        /*Return plain value if request is coming from action. */
        if (e->action)
        {
            e->byteArray = 0; /* GX_COMPACT_PLAIN_VARIANT */
            ret = var_copy(&e->value, &object->status);
        }
        else
        {
            ret = cosem_setVariant(data, &object->status);
        }
        break;
    case 6:
        ret = cosem_setDateTimeAsOctetString(data, &object->captureTime);
        break;
    case 7:
        ret = cosem_setDateTimeAsOctetString(data, &object->startTimeCurrent);
        break;
    case 8:
        ret = cosem_setUInt32(data, object->period);
        break;
    case 9:
        ret = cosem_setUInt16(data, object->numberOfPeriods);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_DEMAND_REGISTER */
#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP
int cosem_getMacAddressSetup(
    gxValueEventArg *e)
{
    int ret = 0;
    if (e->index == 2)
    {
        gxMacAddressSetup *object = (gxMacAddressSetup *)e->target;
        ret = cosem_setOctetString(e->value.byteArr, &object->macAddress);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
int cosem_getExtendedRegister(
    gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    gxExtendedRegister *object = (gxExtendedRegister *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        /*Return plain value if request is coming from action. */
        if (e->action)
        {
            e->byteArray = 0; /* GX_COMPACT_PLAIN_VARIANT */
            ret = var_copy(&e->value, &object->value);
        }
        else
        {
            ret = cosem_setVariant(data, &object->value);
        }
    }
    else if (e->index == 3)
    {
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            (ret = cosem_setInt8(data, object->scaler)) != 0 ||
            (ret = cosem_setEnum(data, object->unit)) != 0)
        {
            return ret;
        }
    }
    else if (e->index == 4)
    {
        /*Return plain value if request is coming from action. */
        if (e->action)
        {
            e->byteArray = 0; /* GX_COMPACT_PLAIN_VARIANT */
            ret = var_copy(&e->value, &object->status);
        }
        else
        {
            ret = cosem_setVariant(data, &object->status);
        }
    }
    else if (e->index == 5)
    {
        ret = cosem_setDateTimeAsOctetString(data, &object->captureTime);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */

#ifndef DLMS_IGNORE_GPRS_SETUP
int cosem_getQualityOfService(gxQualityOfService *service, gxByteBuffer *ba)
{
    int ret;
    if ((ret = cosem_setStructure(ba, 5)) != 0 ||
        /*Precedence */
        (ret = cosem_setUInt8(ba, service->precedence)) != 0 ||
        /*Delay */
        (ret = cosem_setUInt8(ba, service->delay)) != 0 ||
        /*Reliability */
        (ret = cosem_setUInt8(ba, service->reliability)) != 0 ||
        /*PeakThroughput */
        (ret = cosem_setUInt8(ba, service->peakThroughput)) != 0 ||
        /*MeanThroughput */
        (ret = cosem_setUInt8(ba, service->meanThroughput)) != 0)
    {
    }
    return ret;
}

int cosem_getGprsSetup(
    gxValueEventArg *e)
{
    int ret;
    gxGPRSSetup *object = (gxGPRSSetup *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = cosem_setOctetString(data, &object->apn);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt16(data, object->pinCode);
    }
    else if (e->index == 4)
    {
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            (ret = cosem_getQualityOfService(&object->defaultQualityOfService, data)) != 0 ||
            (ret = cosem_getQualityOfService(&object->requestedQualityOfService, data)) != 0)
        {
            return ret;
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_GPRS_SETUP */
#ifndef DLMS_IGNORE_SECURITY_SETUP
int cosem_getSecuritySetup(
    gxValueEventArg *e)
{
    int ret;
    gxSecuritySetup *object = (gxSecuritySetup *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = cosem_setEnum(data, object->securityPolicy);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(data, object->securitySuite);
    }
    else if (e->index == 4)
    {
        ret = cosem_setOctetString(data, &object->clientSystemTitle);
    }
    else if (e->index == 5)
    {
        ret = cosem_setOctetString(data, &object->serverSystemTitle);
    }
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
    else if (e->index == 6)
    {
        gxCertificateInfo *it;
        uint16_t pos;
        if ((ret = cosem_setArray(data, object->certificates.size)) == 0)
        {
            for (pos = 0; pos != object->certificates.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->certificates, pos, (void **)&it, sizeof(gxCertificateInfo))) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->certificates, pos, (void **)&it)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
#ifndef DLMS_IGNORE_SERVER
                if (bb_size(&it->cert) != 0)
                {
                    gx509Certificate cert;
                    gx509Certificate_init(&cert);
                    if ((ret = gx509Certificate_fromBytes(&cert,
                                                          DLMS_X509_CERTIFICATE_DATA_NONE, &it->cert)) == 0)
                    {
                        DLMS_CERTIFICATE_ENTITY entity;

                        DLMS_CERTIFICATE_TYPE type;
                        if (cert.keyUsage == DLMS_KEY_USAGE_DIGITAL_SIGNATURE)
                        {
                            type = DLMS_CERTIFICATE_TYPE_DIGITAL_SIGNATURE;
                        }
                        else if (cert.keyUsage == DLMS_KEY_USAGE_KEY_AGREEMENT)
                        {
                            type = DLMS_CERTIFICATE_TYPE_KEY_AGREEMENT;
                        }
                        else if (cert.keyUsage == (DLMS_KEY_USAGE_DIGITAL_SIGNATURE | DLMS_KEY_USAGE_KEY_AGREEMENT))
                        {
                            type = DLMS_CERTIFICATE_TYPE_TLS;
                        }
                        else
                        {
                            return DLMS_ERROR_CODE_INVALID_PARAMETER;
                        }
                        if (memcmp(object->serverSystemTitle.data, cert.systemTitle, 8) == 0)
                        {
                            entity = DLMS_CERTIFICATE_ENTITY_SERVER;
                        }
                        else
                        {
                            entity = DLMS_CERTIFICATE_ENTITY_CLIENT;
                        }
                        if ((ret = cosem_setStructure(data, 6)) == 0 &&
                            (ret = cosem_setEnum(data, entity)) == 0 &&
                            (ret = cosem_setEnum(data, type)) == 0)
                        {
                            gxByteBuffer tmp;
                            if ((ret = gx509Certificate_getSerialNumber(&it->cert, &tmp)) == 0 &&
                                (ret = cosem_setOctetString2(data, tmp.data, tmp.size)) == 0)
                            {
                                if ((ret = gx509Certificate_getIssuer(&it->cert, &tmp)) == 0 &&
                                    (ret = cosem_setOctetString2(data, tmp.data, tmp.size)) == 0)
                                {
                                    if ((ret = gx509Certificate_getSubject(&it->cert, &tmp)) == 0 &&
                                        (ret = cosem_setOctetString2(data, tmp.data, tmp.size)) == 0)
                                    {
                                        ret = cosem_setOctetString2(data, NULL, 0);
                                    }
                                }
                            }
                        }
                    }
                }
                if (bb_size(&it->cert) == 0)
#endif /*DLMS_IGNORE_SERVER */
                {
                }
#ifndef DLMS_IGNORE_CLIENT
                {
                    uint16_t len;

                    if ((ret = cosem_setStructure(data, 6)) != 0 ||
                        (ret = cosem_setEnum(data, it->entity)) != 0 ||
                        (ret = cosem_setEnum(data, it->type)) != 0)
                    {
                        break;
                    }
#ifndef DLMS_IGNORE_MALLOC
                    len = it->serialNumber == NULL ? 0 : (uint16_t)strlen(it->serialNumber);
#else
                    len = (uint16_t)strlen(it->serialNumber);
#endif
                    if ((ret = cosem_setOctetString2(data, (unsigned char *)it->serialNumber, len)) != 0)
                    {
                        break;
                    }
                    len = (uint16_t)strlen(it->issuer);
                    if ((ret = cosem_setOctetString2(data, (unsigned char *)it->issuer, len)) != 0)
                    {
                        break;
                    }
                    len = (uint16_t)strlen(it->subject);
                    if ((ret = cosem_setOctetString2(data, (unsigned char *)it->subject, len)) != 0)
                    {
                        break;
                    }
                    len = (uint16_t)strlen(it->subjectAltName);
                    if ((ret = cosem_setOctetString2(data, (unsigned char *)it->subjectAltName, len)) != 0)
                    {
                        break;
                    }
                }
#endif /*DLMS_IGNORE_CLIENT */
            }
        }
    }
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

#endif /*DLMS_IGNORE_SECURITY_SETUP */
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
int cosem_getIecHdlcSetup(
    gxValueEventArg *e)
{
    int ret;
    gxIecHdlcSetup *object = (gxIecHdlcSetup *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setEnum(e->value.byteArr, object->communicationSpeed);
        break;
    case 3:
        ret = cosem_setUInt8(e->value.byteArr, object->windowSizeTransmit);
        break;
    case 4:
        ret = cosem_setUInt8(e->value.byteArr, object->windowSizeReceive);
        break;
    case 5:
        ret = cosem_setUInt16(e->value.byteArr, object->maximumInfoLengthTransmit);
        break;
    case 6:
        ret = cosem_setUInt16(e->value.byteArr, object->maximumInfoLengthReceive);
        break;
    case 7:
        ret = cosem_setUInt16(e->value.byteArr, object->interCharachterTimeout);
        break;
    case 8:
        ret = cosem_setUInt16(e->value.byteArr, object->inactivityTimeout);
        break;
    case 9:
        ret = cosem_setUInt16(e->value.byteArr, object->deviceAddress);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
int cosem_getIecLocalPortSetup(
    gxValueEventArg *e)
{
    int ret;
    gxLocalPortSetup *object = (gxLocalPortSetup *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setEnum(e->value.byteArr, object->defaultMode);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->defaultBaudrate);
    }
    else if (e->index == 4)
    {
        ret = cosem_setEnum(e->value.byteArr, object->proposedBaudrate);
    }
    else if (e->index == 5)
    {
        ret = cosem_setEnum(e->value.byteArr, object->responseTime);
    }
    else if (e->index == 6)
    {
        ret = cosem_setOctetString(e->value.byteArr, &object->deviceAddress);
    }
    else if (e->index == 7)
    {
        ret = cosem_setOctetString(e->value.byteArr, &object->password1);
    }
    else if (e->index == 8)
    {
        ret = cosem_setOctetString(e->value.byteArr, &object->password2);
    }
    else if (e->index == 9)
    {
        ret = cosem_setOctetString(e->value.byteArr, &object->password5);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /* DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */

#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
int cosem_getIecTwistedPairSetup(
    gxValueEventArg *e)
{
    unsigned char ch;
    uint32_t pos;
    int ret = 0;
    gxIecTwistedPairSetup *object = (gxIecTwistedPairSetup *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = cosem_setEnum(e->value.byteArr, object->mode);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->speed);
    }
    else if (e->index == 4)
    {
        if ((ret = cosem_setArray(data, (unsigned short)object->primaryAddresses.size)) == 0)
        {
            for (pos = 0; pos != object->primaryAddresses.size; ++pos)
            {
                if ((ret = bb_getUInt8ByIndex(&object->primaryAddresses, pos, &ch)) != 0 ||
                    (ret = cosem_setUInt8(data, ch)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 5)
    {
        if ((ret = cosem_setArray(data, (unsigned short)object->tabis.size)) == 0)
        {
            for (pos = 0; pos != object->tabis.size; ++pos)
            {
                if ((ret = bb_getUInt8ByIndex(&object->tabis, pos, &ch)) != 0 ||
                    (ret = cosem_setInt8(data, (char)ch)) != 0)
                {
                    break;
                }
            }
        }
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */

#ifndef DLMS_IGNORE_IP4_SETUP
int cosem_getIP4Setup(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    dlmsVARIANT *tmp;
#endif /*!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */
    gxip4SetupIpOption *it;
    gxIp4Setup *object = (gxIp4Setup *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (object->dataLinkLayer == NULL)
        {
            ret = cosem_setOctetString2(data, EMPTY_LN, 6);
        }
        else
        {
            ret = cosem_setOctetString2(data, object->dataLinkLayer->logicalName, 6);
            /*Error code is returned at the end of the function. */
        }
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->dataLinkLayerReference, 6);
        {
            /*Error code is returned at the end of the function. */
        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt32(data, object->ipAddress);
    }
    else if (e->index == 4)
    {
        if ((ret = cosem_setArray(data, object->multicastIPAddress.size)) == 0)
        {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
            uint32_t *v;
            for (pos = 0; pos != object->multicastIPAddress.size; ++pos)
            {
                if ((ret = arr_getByIndex2(&object->multicastIPAddress, pos, (void **)&v, sizeof(uint32_t))) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT32)) != 0 ||
                    (ret = bb_setUInt32(data, *v)) != 0)
                {
                    break;
                }
            }
#else
            for (pos = 0; pos != object->multicastIPAddress.size; ++pos)
            {
                if ((ret = va_getByIndex(&object->multicastIPAddress, pos, &tmp)) != 0 ||
                    (ret = var_getBytes(tmp, data)) != 0)
                {
                    break;
                }
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
    }
    else if (e->index == 5)
    {
        if ((ret = cosem_setArray(data, object->ipOptions.size)) == 0)
        {
            for (pos = 0; pos != object->ipOptions.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->ipOptions, pos, (void **)&it, sizeof(gxip4SetupIpOption))) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 3)) != 0 ||
                    /*Type */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, it->type)) != 0 ||
                    /*Len */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, (unsigned char)it->length)) != 0 ||
                    /*Data */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, (unsigned char)it->data.size)) != 0 ||
                    (ret = bb_set(data, it->data.value, it->data.size)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->ipOptions, pos, (void **)&it)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 3)) != 0 ||
                    /*Type */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, it->type)) != 0 ||
                    /*Len */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, (unsigned char)it->length)) != 0 ||
                    /*Data */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, (unsigned char)bb_size(&it->data))) != 0 ||
                    (ret = bb_set2(data, &it->data, 0, bb_size(&it->data))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->subnetMask);
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->gatewayIPAddress);
    }
    else if (e->index == 8)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->useDHCP);
    }
    else if (e->index == 9)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->primaryDNSAddress);
    }
    else if (e->index == 10)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->secondaryDNSAddress);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IP4_SETUP */

#ifndef DLMS_IGNORE_IP6_SETUP

int getIpv6Address(IN6_ADDR *address, gxValueEventArg *e)
{
    unsigned char *tmp;
    IN6_ADDR empty = {0};
#if defined(_WIN32) || defined(_WIN64) /*Windows includes */
    tmp = address->u.Byte;
#else /*Linux includes. */
#if __has_include(<netinet/in.h>)
    tmp = address->s6_addr;
#else
    tmp = address->u.Byte;
#endif
#endif
    if (memcmp(tmp, &empty, sizeof(IN6_ADDR)) == 0)
    {
        /*According to the Blue Book, an empty octet string must be returned when the IP address is unset. */
        return cosem_setOctetString2(e->value.byteArr, tmp, 0);
    }
    return cosem_setOctetString2(e->value.byteArr, tmp, 16);
}

int getAddressList(gxArray *list, gxValueEventArg *e)
{
    IN6_ADDR *it;
    int ret = 0;
    uint16_t pos;
    if ((ret = cosem_setArray(e->value.byteArr, list->size)) == 0)
    {
        for (pos = 0; pos != list->size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(list, pos, (void **)&it, sizeof(IN6_ADDR))) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if ((ret = getIpv6Address(it, e)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int cosem_getIP6Setup(
    gxValueEventArg *e)
{
    int ret = 0;
    gxIp6Setup *object = (gxIp6Setup *)e->target;
    switch (e->index)
    {
    case 2:
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (object->dataLinkLayer == NULL)
        {
            ret = cosem_setOctetString2(e->value.byteArr, EMPTY_LN, 6);
        }
        else
        {
            ret = cosem_setOctetString2(e->value.byteArr, object->dataLinkLayer->logicalName, 6);
            /*Error code is returned at the end of the function. */
        }
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->dataLinkLayerReference, 6);
        {
            /*Error code is returned at the end of the function. */
        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    break;
    case 3:
        ret = cosem_setEnum(e->value.byteArr, object->addressConfigMode);
        break;
    case 4:
        ret = getAddressList(&object->unicastIPAddress, e);
        break;
    case 5:
        ret = getAddressList(&object->multicastIPAddress, e);
        break;
    case 6:
        ret = getAddressList(&object->gatewayIPAddress, e);
        break;
    case 7:
        ret = getIpv6Address(&object->primaryDNSAddress, e);
        break;
    case 8:
        ret = getIpv6Address(&object->secondaryDNSAddress, e);
        break;
    case 9:
        ret = cosem_setUInt8(e->value.byteArr, object->trafficClass);
        break;
    case 10:
    {
        gxNeighborDiscoverySetup *it;
        uint16_t pos;
        if ((ret = cosem_setArray(e->value.byteArr, object->neighborDiscoverySetup.size)) == 0)
        {
            for (pos = 0; pos != object->neighborDiscoverySetup.size; ++pos)
            {
                if ((ret = arr_getByIndex2(&object->neighborDiscoverySetup, pos, (void **)&it, sizeof(gxNeighborDiscoverySetup))) != 0)
                {
                    break;
                }
                if ((ret = cosem_setStructure(e->value.byteArr, 3)) != 0 ||
                    (ret = cosem_setUInt8(e->value.byteArr, it->maxRetry)) != 0 ||
                    (ret = cosem_setUInt16(e->value.byteArr, it->retryWaitTime)) != 0 ||
                    (ret = cosem_setUInt32(e->value.byteArr, it->sendPeriod)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IP6_SETUP */

#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
int cosem_getMbusSlavePortSetup(
    gxValueEventArg *e)
{
    int ret;
    gxMbusSlavePortSetup *object = (gxMbusSlavePortSetup *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setEnum(e->value.byteArr, object->defaultBaud);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->availableBaud);
    }
    else if (e->index == 4)
    {
        ret = cosem_setEnum(e->value.byteArr, object->addressState);
    }
    else if (e->index == 5)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->busAddress);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
#ifndef DLMS_IGNORE_IMAGE_TRANSFER
int cosem_getImageTransfer(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxImageActivateInfo *ai;
    gxImageTransfer *object = (gxImageTransfer *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->imageBlockSize);
    }
    else if (e->index == 3)
    {
        if ((ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
            (ret = hlp_setObjectCount(object->imageTransferredBlocksStatus.size, e->value.byteArr)) != 0)
        {
            return ret;
        }
        if (object->imageTransferredBlocksStatus.size != 0)
        {
            ret = bb_set(e->value.byteArr, object->imageTransferredBlocksStatus.data,
                         ba_getByteCount(object->imageTransferredBlocksStatus.size));
        }
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->imageFirstNotTransferredBlockNumber);
    }
    else if (e->index == 5)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->imageTransferEnabled);
    }
    else if (e->index == 6)
    {
        ret = cosem_setEnum(e->value.byteArr, object->imageTransferStatus);
    }
    else if (e->index == 7)
    {
        /*ImageActivateInfo is returned only after verification is succeeded. */
        if (object->imageTransferStatus != DLMS_IMAGE_TRANSFER_STATUS_VERIFICATION_SUCCESSFUL)
        {
            if ((ret = cosem_setArray(data, 0)) != 0)
            {
                return ret;
            }
        }
        else
        {
            if ((ret = cosem_setArray(data, object->imageActivateInfo.size)) == 0)
            {
                for (pos = 0; pos != object->imageActivateInfo.size; ++pos)
                {
#ifdef DLMS_IGNORE_MALLOC
                    if ((ret = arr_getByIndex(&object->imageActivateInfo, pos, (void **)&ai, sizeof(gxImageActivateInfo))) != 0 ||
#else
                    if ((ret = arr_getByIndex(&object->imageActivateInfo, pos, (void **)&ai)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                        (ret = bb_setUInt8(data, 3)) != 0 ||
                        /*Size */
                        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT32)) != 0 ||
                        (ret = bb_setUInt32(data, ai->size)) != 0 ||
                        /*Add identification. */
                        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                        (ret = hlp_setObjectCount(ai->identification.size, data)) != 0 ||
                        (ret = bb_set(data, ai->identification.data, ai->identification.size)) != 0 ||
                        /*Add signature. */
                        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                        (ret = hlp_setObjectCount(ai->signature.size, data)) != 0 ||
                        (ret = bb_set(data, ai->signature.data, ai->signature.size)) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */

#if (!defined(DLMS_IGNORE_COMPACT_DATA) && DLMS_COMPACT_DATA_VERSION >= 1) || (!defined(DLMS_IGNORE_PUSH_SETUP) && DLMS_PUSH_SETUP_VERSION >= 1)
/* Replay an explicit selection. Unrestricted descriptors need no backing store. */
static int write_capture_options(gxByteBuffer *out, gxByteBuffer *options, uint16_t index, unsigned char columns)
{
    static const unsigned char empty[] = {2, 2, 22, 0, 0, 1, 0};
    gxByteBuffer view = *options;
    uint16_t item, length;
    view.position = 0;
    while (view.position < view.size)
    {
        if (bb_getUInt16(&view, &item) != 0 || bb_getUInt16(&view, &length) != 0 ||
            length > view.size - view.position)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (item == index)
        {
            return bb_set(out, view.data + view.position, length);
        }
        view.position += length;
    }
    return bb_set(out, empty, columns ? 7 : 5);
}
#endif

#if !(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA))
/**
 * Encode capture descriptors incrementally into a caller-owned output buffer.
 * @param settings Initialized session; server PDU size limits are respected.
 * @param list Capture descriptors owned by the caller.
 * @param ba Initialized output buffer. Attached storage is never grown to fit
 * the whole list; completed rows are retained when a block fills.
 * @param e Transfer state. A null target selects standard four-field descriptors.
 *          transactionStartIndex advances only for complete rows.
 * @return Zero for a completed/partial block, or an array/buffer error.
 * @note Nonblocking; caller synchronizes list, event and buffer access.
 */
int getColumns(
    dlmsSettings *settings,
    gxArray *list,
    gxByteBuffer *ba,
    gxValueEventArg *e)
{
    unsigned char compact = e->target != NULL && e->target->objectType == DLMS_OBJECT_TYPE_COMPACT_DATA &&
                            e->target->version != 0;
    uint16_t pduSize = 0;
    int ret = 0;
    uint32_t pos;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    gxTarget *it;
#else
    gxKey *it;
    /* Attached PDU buffers stream one descriptor at a time. */
    if (!bb_isAttached(ba) && (ret = bb_capacity(ba, (list->size * (compact ? 24 : 19)) + 2)) != 0)
    {
        return ret;
    }
#endif /*DLMS_IGNORE_MALLOC */
    /*Add count only for first time. */
    if (!e->transaction)
    {
        e->transactionEndIndex = list->size;
        if ((ret = cosem_setArray(ba, list->size)) != 0)
        {
            return ret;
        }
    }
    for (pos = e->transactionStartIndex; pos != list->size; ++pos)
    {
        pduSize = (uint16_t)ba->size;
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(list, (uint16_t)pos, (void **)&it, sizeof(gxTarget))) != 0)
        {
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            break;
        }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if ((ret = bb_setUInt8(ba, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(ba, compact ? 5 : 4)) != 0 ||
            /*ClassID */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(ba, OBJECT_TYPE)) != 0 ||
            /*LN */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(ba, 6)) != 0 ||
#ifdef DLMS_IGNORE_OBJECT_POINTERS
            (ret = bb_set(ba, it->logicalName, 6)) != 0 ||
#else
            (ret = bb_set(ba, it->target->logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            /*Attribute Index */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_INT8)) != 0 ||
            (ret = bb_setInt8(ba, it->attributeIndex)) != 0 ||
            /*Data Index */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(ba, it->dataIndex)) != 0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(list, (uint16_t)pos, (void **)&it)) != 0 ||
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(ba, compact ? 5 : 4)) != 0 ||
            /*ClassID */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(ba, ((gxObject *)it->key)->objectType)) != 0 ||
            /*LN */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(ba, 6)) != 0 ||
            (ret = bb_set(ba, ((gxObject *)it->key)->logicalName, 6)) != 0 ||
            /*Attribute Index */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_INT8)) != 0 ||
            (ret = bb_setInt8(ba, ((gxTarget *)it->value)->attributeIndex)) != 0 ||
            /*Data Index */
            (ret = bb_setUInt8(ba, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(ba, ((gxTarget *)it->value)->dataIndex)) != 0)
        {
            break;
        }
#endif /*defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) */
#if !defined(DLMS_IGNORE_COMPACT_DATA) && DLMS_COMPACT_DATA_VERSION >= 1
        if (compact && (ret = write_capture_options(ba, &((gxCompactData *)e->target)->captureOptions,
            (uint16_t)pos, 0)) != 0)
        {
            break;
        }
#endif
        if (settings->server)
        {
            /*If PDU is full. */
            if (dlms_isPduFull(settings, ba, NULL))
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
        }
        ++e->transactionStartIndex;
    }
    if (ret == DLMS_ERROR_CODE_OUTOFMEMORY)
    {
        ba->size = pduSize;
        ret = 0;
    }
    return ret;
}

#endif /*!(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA)) */

#ifndef DLMS_IGNORE_PROFILE_GENERIC

#ifndef DLMS_IGNORE_MALLOC
/** Encode one row in requested column order. Arrays borrow descriptors and row
 * values; the caller owns the output buffer. Return a DLMS error on mismatch.
 */
int cosem_getRow(
    gxArray *table,
    int index,
    gxArray *captureObjects,
    gxArray *columns,
    gxByteBuffer *data)
{
    int colPos;

    int ret, pos;
    dlmsVARIANT *col;
    variantArray *row;
    if ((ret = arr_getByIndex(table, (uint16_t)index, (void **)&row)) != 0)
    {
        return ret;
    }
    if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0)
    {
        return ret;
    }
    if (columns->size != 0)
    {
        if ((ret = hlp_setObjectCount(columns->size, data)) != 0)
        {
            return ret;
        }
    }
    else
    {
        if ((ret = hlp_setObjectCount(captureObjects->size, data)) != 0)
        {
            return ret;
        }
    }
    for (colPos = 0; colPos != (columns->size != 0 ? columns->size : captureObjects->size); ++colPos)
    {
        pos = colPos;
        if (columns->size != 0)
        {
            for (pos = 0; pos != captureObjects->size; ++pos)
            {
                if (captureObjects->data[pos] == columns->data[colPos])
                {
                    break;
                }
            }
            if (pos == captureObjects->size)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        if ((ret = va_getByIndex(row, pos, &col)) != 0)
        {
            return ret;
        }
        if (col->vt == DLMS_DATA_TYPE_DATETIME)
        {
            if ((ret = var_getBytes2(col, DLMS_DATA_TYPE_OCTET_STRING, data)) != 0)
            {
                return ret;
            }
        }
        else
        {
            if ((ret = dlms_setData(data, col->vt, col)) != 0)
            {
                return ret;
            }
        }
    }
    return 0;
}

/** Append whole rows up to the PDU budget and advance the selected-row cursor.
 * The array header is emitted once. A single oversized row is left for the
 * server's byte-level block segmentation so each successful call makes progress.
 */
int profileGeneric_getData(
    dlmsSettings *settings,
    gxValueEventArg *e,
    gxArray *table,
    gxArray *captureObjects,
    gxByteBuffer *data)
{
    gxArray columns;
    uint16_t pduSize = 0;
    int ret = 0, pos, emitted = 0;
    /*Add count only for first time. */
    if (!e->transaction)
    {
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_ARRAY)) != 0)
        {
            return ret;
        }
        if (e->transactionEndIndex != 0)
        {
            if ((ret = hlp_setObjectCount(e->transactionEndIndex - e->transactionStartIndex, data)) != 0)
            {
                return ret;
            }
        }
        else
        {
            e->transactionEndIndex = table->size;
            if ((ret = hlp_setObjectCount(e->transactionEndIndex, data)) != 0)
            {
                return ret;
            }
        }
    }
    arr_init(&columns);
    if (e->selector == 1 || e->selector == 2)
    {
        if ((ret = cosem_getColumns(captureObjects, e->selector, &e->parameters, &columns)) != 0)
        {
            return ret;
        }
    }
    else if (e->dataIndex != 0)
    {
        unsigned char selectedColumns = (unsigned char)((e->dataIndex >> 8) & 0xF);
        if (selectedColumns != 0)
        {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
            gxTarget *k;
#else
            gxKey *k;
#endif /*defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) */
            for (pos = 0; pos != selectedColumns; ++pos)
            {
                if ((ret = arr_getByIndex(captureObjects, pos, (void **)&k)) != 0 ||
                    (ret = arr_push(&columns, k)) != 0)
                {
                    return ret;
                }
            }
        }
    }
    for (pos = (int)e->transactionStartIndex; pos < (int)e->transactionEndIndex; ++pos)
    {
        pduSize = (uint16_t)data->size;
        if ((ret = cosem_getRow(table, pos, captureObjects, &columns, data)) != 0)
        {
            break;
        }
        /*If PDU is full. */
        if (emitted != 0 &&
            data->size > (uint16_t)(settings->maxPduSize - PDU_MAX_HEADER_SIZE))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        ++e->transactionStartIndex;
        ++emitted;
    }
    arr_empty(&columns);
    if (ret == DLMS_ERROR_CODE_OUTOFMEMORY)
    {
        data->size = pduSize;
        ret = 0;
    }
    return ret;
}

/** Serialize selected profile rows. Temporary arrays borrow rows and capture
 * descriptors; only their pointer storage is released. The transaction cursor
 * is an index in the selected row view and is preserved across PDU blocks.
 */
int getProfileGenericData(
    dlmsSettings *settings,
    gxProfileGeneric *object,
    gxValueEventArg *e,
    gxByteBuffer *reply)
{
    int ret = 0;
    uint16_t pos, column = 0;
    uint16_t objectType = 0, dataIndex = 0;
    signed char attributeIndex = 0;
    unsigned char logicalName[6];
    uint32_t first = 0, last = object->buffer.size;
    gxArray rows;
    variantArray *row;
    dlmsVARIANT *it, *descriptor;
    dlmsVARIANT converted;
    gxtime start, end, captured;
    unsigned char range = e->selector == 1 && e->parameters.vt != DLMS_DATA_TYPE_NONE;
    arr_init(&rows);
    var_init(&converted);
    if (e->selector > 2)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->selector != 0 && e->parameters.vt != DLMS_DATA_TYPE_NONE &&
        (e->parameters.vt != DLMS_DATA_TYPE_STRUCTURE || e->parameters.Arr == NULL || e->parameters.Arr->size != 4))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (range)
    {
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &descriptor)) != 0)
        {
            return ret;
        }
        if (descriptor->vt != DLMS_DATA_TYPE_STRUCTURE || descriptor->Arr == NULL || descriptor->Arr->size != 4)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = va_getByIndex(descriptor->Arr, 1, &it)) != 0)
        {
            return ret;
        }
        if (it->vt != DLMS_DATA_TYPE_OCTET_STRING || it->byteArr == NULL || it->byteArr->size != 6)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        memcpy(logicalName, it->byteArr->data, 6);
        if ((ret = va_getByIndex(descriptor->Arr, 0, &it)) != 0)
        {
            return ret;
        }
        objectType = (uint16_t)var_toInteger(it);
        if ((ret = va_getByIndex(descriptor->Arr, 2, &it)) != 0)
        {
            return ret;
        }
        attributeIndex = (signed char)var_toInteger(it);
        if ((ret = va_getByIndex(descriptor->Arr, 3, &it)) != 0)
        {
            return ret;
        }
        dataIndex = (uint16_t)var_toInteger(it);
        /* Locate the restricting object, which need not be the first column. */
        for (column = 0; column != object->captureObjects.size; ++column)
        {
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
            gxTarget *target;
            ret = arr_getByIndex(&object->captureObjects, column, (void **)&target);
#ifdef DLMS_IGNORE_OBJECT_POINTERS
            if (ret == 0 && target->objectType == objectType && target->attributeIndex == attributeIndex &&
                target->dataIndex == dataIndex && memcmp(target->logicalName, logicalName, 6) == 0)
#else
            if (ret == 0 && target->target->objectType == objectType && target->attributeIndex == attributeIndex &&
                target->dataIndex == dataIndex && memcmp(target->target->logicalName, logicalName, 6) == 0)
#endif
#else
            gxKey *target;
            ret = arr_getByIndex(&object->captureObjects, column, (void **)&target);
            if (ret == 0 && ((gxObject *)target->key)->objectType == objectType &&
                ((gxTarget *)target->value)->attributeIndex == attributeIndex &&
                ((gxTarget *)target->value)->dataIndex == dataIndex &&
                memcmp(((gxObject *)target->key)->logicalName, logicalName, 6) == 0)
#endif
            {
                break;
            }
        }
        if (column == object->captureObjects.size)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        for (pos = 1; pos != 3; ++pos)
        {
            if ((ret = va_getByIndex(e->parameters.Arr, pos, &it)) != 0)
            {
                return ret;
            }
            if (it->vt == DLMS_DATA_TYPE_UINT32)
            {
                time_initUnix(pos == 1 ? &start : &end, it->ulVal);
            }
            else if (it->vt == DLMS_DATA_TYPE_DATETIME && it->dateTime != NULL)
            {
                if (pos == 1)
                {
                    start = *it->dateTime;
                }
                else
                {
                    end = *it->dateTime;
                }
            }
            else if (it->vt == DLMS_DATA_TYPE_OCTET_STRING && it->byteArr != NULL)
            {
                uint32_t position = it->byteArr->position;
                ret = dlms_changeType(it->byteArr, DLMS_DATA_TYPE_DATETIME, &converted);
                it->byteArr->position = position;
                if (ret == 0)
                {
                    if (pos == 1)
                    {
                        start = *converted.dateTime;
                    }
                    else
                    {
                        end = *converted.dateTime;
                    }
                }
                var_clear(&converted);
                if (ret != 0)
                {
                    return ret;
                }
            }
            else
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
    }
    else if (e->selector == 2 && e->parameters.vt != DLMS_DATA_TYPE_NONE)
    {
        if ((ret = va_getByIndex(e->parameters.Arr, 0, &it)) != 0)
        {
            return ret;
        }
        first = (uint32_t)var_toInteger(it);
        if (first == 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        --first;
        if ((ret = va_getByIndex(e->parameters.Arr, 1, &it)) != 0)
        {
            return ret;
        }
        last = (uint32_t)var_toInteger(it);
        if (last == 0 || last > object->buffer.size)
        {
            last = object->buffer.size;
        }
    }
    for (pos = 0; pos != object->buffer.size; ++pos)
    {
        if ((ret = arr_getByIndex(&object->buffer, pos, (void **)&row)) != 0)
        {
            break;
        }
        if (range)
        {
            if ((ret = va_getByIndex(row, column, &it)) != 0)
            {
                break;
            }
            if (it->vt == DLMS_DATA_TYPE_DATETIME && it->dateTime != NULL)
            {
                captured = *it->dateTime;
            }
            else if (it->vt == DLMS_DATA_TYPE_OCTET_STRING && it->byteArr != NULL)
            {
                uint32_t position = it->byteArr->position;
                ret = dlms_changeType(it->byteArr, DLMS_DATA_TYPE_DATETIME, &converted);
                it->byteArr->position = position;
                if (ret == 0)
                {
                    captured = *converted.dateTime;
                }
                var_clear(&converted);
                if (ret != 0)
                {
                    break;
                }
            }
            else if (it->vt == DLMS_DATA_TYPE_UINT32)
            {
                time_initUnix(&captured, it->ulVal);
            }
            else
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            if (time_compare(&captured, &start) < 0 || time_compare(&captured, &end) > 0)
            {
                continue;
            }
        }
        else if (pos < first || pos >= last)
        {
            continue;
        }
        if ((ret = arr_push(&rows, row)) != 0)
        {
            break;
        }
    }
    if (ret == 0)
    {
        ret = profileGeneric_getData(settings, e, &rows, &object->captureObjects, reply);
    }
    arr_empty(&rows);
    return ret;
}
#endif /*DLMS_IGNORE_MALLOC */

int cosem_getProfileGeneric(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    unsigned char empty[6] = {0};
    int ret = 0;
    gxProfileGeneric *object = (gxProfileGeneric *)e->target;
    if (e->index == 2)
    {
#ifndef DLMS_IGNORE_MALLOC
        ret = getProfileGenericData(settings, object, e, e->value.byteArr);
#else
        ret = DLMS_ERROR_CODE_NOT_IMPLEMENTED;
#endif /*DLMS_IGNORE_MALLOC */
    }
    else if (e->index == 3)
    {
        ret = getColumns(settings, &object->captureObjects, e->value.byteArr, e);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->capturePeriod);
    }
    else if (e->index == 5)
    {
        ret = cosem_setEnum(e->value.byteArr, object->sortMethod);
    }
    else if (e->index == 6)
    {
        gxByteBuffer *data = e->value.byteArr;
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 4)) != 0)
        {
            return ret;
        }
        if (object->sortObject == NULL)
        {
            /*ClassID */
            if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                (ret = bb_setUInt16(data, 0)) != 0 ||
                /*LN */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                (ret = bb_setUInt8(data, 6)) != 0 ||
                (ret = bb_set(data, empty, 6)) != 0 ||
                /*Selected Attribute Index */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_INT8)) != 0 ||
                (ret = bb_setUInt8(data, 0)) != 0 ||
                /*Selected Data Index */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                (ret = bb_setUInt16(data, 0)) != 0)
            {
                return ret;
            }
        }
        else
        {
            /*ClassID */
            if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                (ret = bb_setUInt16(data, object->sortObject->objectType)) != 0 ||
                /*LN */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                (ret = bb_setUInt8(data, 6)) != 0 ||
                (ret = bb_set(data, object->sortObject->logicalName, 6)) != 0 ||
                /*Selected Attribute Index */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_INT8)) != 0 ||
                (ret = bb_setUInt8(data, object->sortObjectAttributeIndex)) != 0 ||
                /*Selected Data Index */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                (ret = bb_setUInt16(data, object->sortObjectDataIndex)) != 0)
            {
                return ret;
            }
        }
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->entriesInUse);
    }
    else if (e->index == 8)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->profileEntries);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
int cosem_getDisconnectControl(
    gxValueEventArg *e)
{
    int ret = 0;
    gxDisconnectControl *object = (gxDisconnectControl *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->outputState);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->controlState);
    }
    else if (e->index == 4)
    {
        ret = cosem_setEnum(e->value.byteArr, object->controlMode);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */
#ifndef DLMS_IGNORE_LIMITER
int cosem_getLimiter(
    gxValueEventArg *e)
{
    int ret = 0, pos;
    gxLimiter *object = (gxLimiter *)e->target;
    gxByteBuffer *data = e->value.byteArr;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    uint16_t *it;
#else
    dlmsVARIANT *it;
#endif /*defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) */
    if (e->index == 2)
    {
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 3)) != 0 ||
            /*objectType */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0)
        {
            return ret;
        }
        if (object->monitoredValue == NULL)
        {
            if ((ret = bb_setUInt16(data, 0)) != 0 ||
                /*LN. */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                (ret = bb_setUInt8(data, 6)) != 0 ||
                (ret = bb_set(data, EMPTY_LN, 6)) != 0 ||
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_INT8)) != 0 ||
                (ret = bb_setUInt8(data, 0)) != 0)
            {
                return ret;
            }
        }
        else
        {
            if ((ret = bb_setUInt16(data, object->monitoredValue->objectType)) != 0 ||
                /*LN. */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                (ret = bb_setUInt8(data, 6)) != 0 ||
                (ret = bb_set(data, object->monitoredValue->logicalName, 6)) != 0 ||
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_INT8)) != 0 ||
                (ret = bb_setUInt8(data, object->selectedAttributeIndex)) != 0)
            {
                return ret;
            }
        }
    }
    else if (e->index == 3)
    {
        ret = cosem_setVariant(e->value.byteArr, &object->thresholdActive);
    }
    else if (e->index == 4)
    {
        ret = cosem_setVariant(e->value.byteArr, &object->thresholdNormal);
    }
    else if (e->index == 5)
    {
        ret = cosem_setVariant(e->value.byteArr, &object->thresholdEmergency);
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->minOverThresholdDuration);
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->minUnderThresholdDuration);
    }
    else if (e->index == 8)
    {
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 3)) != 0 ||
            /*Id */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(data, object->emergencyProfile.id)) != 0 ||
            /*Datetime */
            (ret = cosem_setDateTimeAsOctetString(data, &object->emergencyProfile.activationTime)) != 0 ||
            /*Duration */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT32)) != 0 ||
            (ret = bb_setUInt32(data, object->emergencyProfile.duration)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (e->index == 9)
    {
        if ((ret = cosem_setArray(data, object->emergencyProfileGroupIDs.size)) == 0)
        {
            for (pos = 0; pos != object->emergencyProfileGroupIDs.size; ++pos)
            {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
                if ((ret = arr_getByIndex2(&object->emergencyProfileGroupIDs, pos, (void **)&it, sizeof(uint16_t))) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, *it)) != 0)
                {
                    break;
                }
#else
                if ((ret = va_getByIndex(&object->emergencyProfileGroupIDs, pos, &it)) != 0 ||
                    (ret = var_getBytes(it, data)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else if (e->index == 10)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->emergencyProfileActive);
    }
    else if (e->index == 11)
    {
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 2)) != 0 ||
            /*Action over threshold */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 2)) != 0 ||
            /*LN */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(data, 6)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            (ret = bb_set(data, obj_getLogicalName((gxObject *)object->actionOverThreshold.script), 6)) != 0 ||
#else
            (ret = bb_set(data, object->actionOverThreshold.logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            /*Script selector */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(data, object->actionOverThreshold.scriptSelector)) != 0 ||
            /*Action under threshold */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 2)) != 0 ||
            /*LN */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(data, 6)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            (ret = bb_set(data, obj_getLogicalName((gxObject *)object->actionUnderThreshold.script), 6)) != 0 ||
#else
            (ret = bb_set(data, object->actionUnderThreshold.logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            /*Script selector */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(data, object->actionUnderThreshold.scriptSelector)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_LIMITER */
#ifndef DLMS_IGNORE_MBUS_CLIENT
int cosem_getmMbusClient(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxMBusClient *object = (gxMBusClient *)e->target;
    gxByteBuffer *data = e->value.byteArr;
#ifdef DLMS_IGNORE_MALLOC
    gxCaptureDefinition *it;
#else
    gxKey *it;
#endif /*DLMS_IGNORE_MALLOC */
#if DLMS_MBUS_CLIENT_VERSION >= 2
    if (object->base.version >= 2)
    {
        switch (e->index)
        {
        case 15:
            return cosem_setUInt8(e->value.byteArr, object->configurationExtension);
        case 16:
            if (object->invocationStatus.vt == DLMS_DATA_TYPE_NONE)
            {
                ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_ARRAY);
                return ret == 0 ? bb_setUInt8(e->value.byteArr, 0) : ret;
            }
            return var_getBytes(&object->invocationStatus, e->value.byteArr);
        default:
            break;
        }
    }
#endif
    if (e->index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (object->mBusPort == NULL)
        {
            ret = cosem_setOctetString2(e->value.byteArr, EMPTY_LN, 6);
        }
        else
        {
            ret = cosem_setOctetString2(e->value.byteArr, object->mBusPort->logicalName, 6);
        }
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->mBusPortReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (e->index == 3)
    {
        if ((ret = cosem_setArray(data, object->captureDefinition.size)) == 0)
        {
            for (pos = 0; pos != object->captureDefinition.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->captureDefinition, pos, (void **)&it, sizeof(gxCaptureDefinition))) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    /* */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(it->data.size, data)) != 0 ||
                    (ret = bb_set(data, it->data.value, it->data.size)) != 0 ||
                    /* */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(it->value.size, data)) != 0 ||
                    (ret = bb_set(data, it->value.value, it->value.size)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->captureDefinition, pos, (void **)&it)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    /* */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(((gxByteBuffer *)it->key)->size, data)) != 0 ||
                    (ret = bb_set2(data, (gxByteBuffer *)it->key, 0, bb_size((gxByteBuffer *)it->key))) != 0 ||
                    /* */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(((gxByteBuffer *)it->value)->size, data)) != 0 ||
                    (ret = bb_set2(data, (gxByteBuffer *)it->value, 0, bb_size((gxByteBuffer *)it->value))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->capturePeriod);
    }
    else if (e->index == 5)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->primaryAddress);
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->identificationNumber);
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->manufacturerID);
    }
    else if (e->index == 8)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->dataHeaderVersion);
    }
    else if (e->index == 9)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->deviceType);
    }
    else if (e->index == 10)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->accessNumber);
    }
    else if (e->index == 11)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->status);
    }
    else if (e->index == 12)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->alarm);
    }
    else if (e->index == 13 && object->base.version != 0)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->configuration);
    }
    else if (e->index == 14 && object->base.version != 0)
    {
        ret = cosem_setEnum(e->value.byteArr, object->encryptionKeyStatus);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MBUS_CLIENT */
#ifndef DLMS_IGNORE_MODEM_CONFIGURATION

int cosem_add(gxByteBuffer *data, const char *value, unsigned char len)
{
    int ret;
    if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
        (ret = hlp_setObjectCount(len, data)) != 0 ||
        (ret = bb_set(data, (unsigned char *)value, len)) != 0)
    {
        return ret;
    }
    return 0;
}

int cosem_getModemConfiguration(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxModemInitialisation *mi;
#ifdef DLMS_IGNORE_MALLOC
    gxModemProfile *ba;
#else
    gxByteBuffer *ba;
#endif /*DLMS_IGNORE_MALLOC */
    gxModemConfiguration *target = ((gxModemConfiguration *)e->target);
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = cosem_setEnum(e->value.byteArr, target->communicationSpeed);
    }
    else if (e->index == 3)
    {
        if ((ret = cosem_setArray(data, target->initialisationStrings.size)) == 0)
        {
            for (pos = 0; pos != target->initialisationStrings.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&target->initialisationStrings, pos, (void **)&mi, sizeof(gxModemInitialisation))) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 3)) != 0 ||
                    /*Add request. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(mi->request.size, data)) != 0 ||
                    (ret = bb_set(data, mi->request.value, mi->request.size)) != 0 ||
                    /*Add response. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(mi->response.size, data)) != 0 ||
                    (ret = bb_set(data, mi->response.value, mi->response.size)) != 0 ||
                    /*Add delay. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, mi->delay)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&target->initialisationStrings, pos, (void **)&mi)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 3)) != 0 ||
                    /*Add request. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(mi->request.size, data)) != 0 ||
                    (ret = bb_set(data, mi->request.data, mi->request.size)) != 0 ||
                    /*Add response. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(mi->response.size, data)) != 0 ||
                    (ret = bb_set(data, mi->response.data, mi->response.size)) != 0 ||
                    /*Add delay. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, mi->delay)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else if (e->index == 4)
    {
        /*Modem profile is defined on DLMS standard. Add default values. */
        if (settings->server && target->modemProfile.size == 0)
        {
            if ((ret = cosem_setArray(data, 17)) != 0 ||
                (ret = cosem_add(data, "OK", 2) != 0) ||
                (ret = cosem_add(data, "CONNECT", 7) != 0) ||
                (ret = cosem_add(data, "RING", 4) != 0) ||
                (ret = cosem_add(data, "NO CARRIER", 10) != 0) ||
                (ret = cosem_add(data, "ERROR", 5) != 0) ||
                (ret = cosem_add(data, "CONNECT 1200", 12) != 0) ||
                (ret = cosem_add(data, "NO DIAL TONE", 12) != 0) ||
                (ret = cosem_add(data, "BUSY", 4) != 0) ||
                (ret = cosem_add(data, "NO ANSWER", 9) != 0) ||
                (ret = cosem_add(data, "CONNECT 600", 11) != 0) ||
                (ret = cosem_add(data, "CONNECT 2400", 12) != 0) ||
                (ret = cosem_add(data, "CONNECT 4800", 12) != 0) ||
                (ret = cosem_add(data, "CONNECT 9600", 12) != 0) ||
                (ret = cosem_add(data, "CONNECT 14 400", 14) != 0) ||
                (ret = cosem_add(data, "CONNECT 28 800", 14) != 0) ||
                (ret = cosem_add(data, "CONNECT 33 600", 14) != 0) ||
                (ret = cosem_add(data, "CONNECT 56 000", 14) != 0))
            {
                return ret;
            }
        }
        else
        {
            if ((ret = cosem_setArray(data, target->modemProfile.size)) == 0)
            {
                for (pos = 0; pos != target->modemProfile.size; ++pos)
                {
#ifdef DLMS_IGNORE_MALLOC
                    if ((ret = arr_getByIndex(&target->modemProfile, pos, (void **)&ba, sizeof(gxModemProfile))) != 0 ||
                        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                        (ret = hlp_setObjectCount(ba->size, data)) != 0 ||
                        (ret = bb_set(data, ba->value, ba->size)) != 0)
                    {
                        break;
                    }
#else
                    if ((ret = arr_getByIndex(&target->modemProfile, pos, (void **)&ba)) != 0 ||
                        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                        (ret = hlp_setObjectCount(ba->size, data)) != 0 ||
                        (ret = bb_set(data, ba->data, ba->size)) != 0)
                    {
                        break;
                    }
#endif /*DLMS_IGNORE_MALLOC */
                }
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */
#ifndef DLMS_IGNORE_PPP_SETUP
int cosem_getPppSetup(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxpppSetupLcpOption *lcpItem;
    gxpppSetupIPCPOption *ipcpItem;
    gxPppSetup *object = (gxPppSetup *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
#ifdef DLMS_IGNORE_MALLOC
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (object->phy == NULL)
        {
            ret = cosem_setOctetString2(e->value.byteArr, EMPTY_LN, 6);
        }
        else
        {
            ret = cosem_setOctetString2(e->value.byteArr, object->phy->logicalName, 6);
        }
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->PHYReference, sizeof(object->PHYReference));
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#else
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (object->phy == NULL)
        {
            ret = cosem_setOctetString2(e->value.byteArr, EMPTY_LN, 6);
        }
        else
        {
            ret = cosem_setOctetString2(e->value.byteArr, object->phy->logicalName, 6);
        }
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->PHYReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#endif /*DLMS_IGNORE_MALLOC */
    }
    else if (e->index == 3)
    {
        if ((ret = cosem_setArray(data, object->lcpOptions.size)) == 0)
        {
            for (pos = 0; pos != object->lcpOptions.size; ++pos)
            {

#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->lcpOptions, pos, (void **)&lcpItem, sizeof(gxpppSetupLcpOption))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->lcpOptions, pos, (void **)&lcpItem)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 3)) != 0 ||
                    /*Add type. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, lcpItem->type)) != 0 ||
                    /*Add length. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, (unsigned char)lcpItem->length)) != 0 ||
                    (ret = var_getBytes(&lcpItem->data, data)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 4)
    {
        if ((ret = cosem_setArray(data, object->ipcpOptions.size)) == 0)
        {
            for (pos = 0; pos != object->ipcpOptions.size; ++pos)
            {

#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->ipcpOptions, pos, (void **)&ipcpItem, sizeof(gxpppSetupIPCPOption))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->ipcpOptions, pos, (void **)&ipcpItem)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 3)) != 0 ||
                    /*Add type. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, ipcpItem->type)) != 0 ||
                    /*Add length. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                    (ret = bb_setUInt8(data, (unsigned char)ipcpItem->length)) != 0 ||
                    (ret = var_getBytes(&ipcpItem->data, data)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 5)
    {
        if (bb_size(&object->userName) == 0)
        {
            ret = bb_setUInt8(data, DLMS_DATA_TYPE_NONE);
        }
        else
        {
            if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                (ret = bb_setUInt8(data, 2)) != 0 ||
                /*Add user name. */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                (ret = hlp_setObjectCount(object->userName.size, data)) != 0 ||
                (ret = bb_set2(data, &object->userName, 0, bb_size(&object->userName))) != 0 ||
                /*Add pw. */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                (ret = hlp_setObjectCount(object->password.size, data)) != 0 ||
                (ret = bb_set2(data, &object->password, 0, bb_size(&object->password))) != 0)
            {
                return ret;
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PPP_SETUP */
#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
int cosem_getRegisterActivation(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    int ret;
    uint16_t pos;
#ifdef DLMS_IGNORE_OBJECT_POINTERS
    gxObjectDefinition *od;
#else
    gxObject *od;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    gxRegisterActivation *object = (gxRegisterActivation *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        /*Add count only for first time. */
        uint16_t pduSize = 0;
        if (!e->transaction)
        {
            e->transactionEndIndex = object->registerAssignment.size;
            ret = cosem_setArray(data, object->registerAssignment.size);
        }
        else
        {
            ret = 0;
        }
        if (ret == 0)
        {
            for (pos = (uint16_t)e->transactionStartIndex; pos != object->registerAssignment.size; ++pos)
            {
                pduSize = (uint16_t)data->size;
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES))
                if ((ret = oa_getByIndex(&object->registerAssignment, pos, &od)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, od->objectType)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, 6)) != 0 ||
                    (ret = bb_set(data, od->logicalName, 6)) != 0)
                {
                    break;
                }
#else
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = arr_getByIndex2(&object->registerAssignment, pos, (void **)&od, sizeof(gxObjectDefinition))) != 0 ||
#elif defined(DLMS_IGNORE_MALLOC)
                if ((ret = arr_getByIndexRef(&object->registerAssignment, pos, (void **)&od)) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->registerAssignment, pos, (void **)&od)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, od->objectType)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, 6)) != 0 ||
                    (ret = bb_set(data, od->logicalName, 6)) != 0)
                {
                    break;
                }
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_MALLOC)) */
                if (settings->server)
                {
                    /*If PDU is full. */
                    if (!e->skipMaxPduSize && dlms_isPduFull(settings, data, NULL))
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                }
                ++e->transactionStartIndex;
            }
            if (ret == DLMS_ERROR_CODE_OUTOFMEMORY)
            {
                data->size = pduSize;
                ret = 0;
            }
        }
    }
    else if (e->index == 3)
    {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxRegisterActivationMask *a;
#else
        gxKey *a;
#endif /*DLMS_IGNORE_MALLOC */
        uint32_t pos2;
        if ((ret = cosem_setArray(data, object->maskList.size)) == 0)
        {
            for (pos = 0; pos != object->maskList.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->maskList, pos, (void **)&a, sizeof(gxRegisterActivationMask))) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0)
                {
                    break;
                }
                if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, a->length)) != 0 ||
                    (ret = bb_set(data, a->name, a->length)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_ARRAY)) != 0 ||
                    (ret = bb_setUInt8(data, a->count)) != 0)
                {
                    break;
                }
                for (pos2 = 0; pos2 != a->count; ++pos2)
                {
                    if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
                        (ret = bb_setUInt8(data, a->indexes[pos2])) != 0)
                    {
                        return ret;
                    }
                }
#elif defined(DLMS_COSEM_EXACT_DATA_TYPES)
                if ((ret = arr_getByIndex(&object->maskList, pos, (void **)&a)) != 0 ||
                    (ret = cosem_setStructure(data, 2)) != 0 ||
                    (ret = cosem_setOctetString(data, &a->name)) != 0 ||
                    (ret = cosem_setArray(data, a->indexes.size)) != 0)
                {
                    break;
                }
                for (pos2 = 0; pos2 < a->indexes.size; ++pos2)
                {
                    if ((ret = cosem_setUInt8(data, a->indexes.data[pos2])) != 0)
                    {
                        break;
                    }
                }
                if (ret != 0)
                {
                    break;
                }
#else
                    if ((ret = arr_getByIndex(&object->maskList, pos, (void **)&a)) != 0 ||
                        (ret = cosem_setStructure(data, 2)) != 0 ||
                        (ret = cosem_setOctetString(data, ((gxByteBuffer *)a->key))) != 0 ||
                        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_ARRAY)) != 0 ||
                        (ret = bb_setUInt8(data, (unsigned char)bb_size((gxByteBuffer *)a->value))) != 0)
                    {
                        break;
                    }
                    for (pos2 = 0; pos2 != bb_size((gxByteBuffer *)a->value); ++pos2)
                    {
                        if ((ret = cosem_setUInt8(data, ((gxByteBuffer *)a->value)->data[pos2])) != 0)
                        {
                            break;
                        }
                    }
                    if (ret != 0)
                    {
                        break;
                    }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else if (e->index == 4)
    {
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = hlp_setObjectCount(object->activeMask.size, data)) != 0 ||
            (ret = bb_set2(data, &object->activeMask, 0, bb_size(&object->activeMask))) != 0)
        {
            return ret;
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */
#ifndef DLMS_IGNORE_REGISTER_MONITOR
int cosem_getRegisterMonitor(
    gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    uint16_t pos;
    dlmsVARIANT_PTR tmp;
    gxActionSet *actionSet;
    gxRegisterMonitor *object = (gxRegisterMonitor *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        /*Add count */
        if ((ret = cosem_setArray(data, object->thresholds.size)) == 0)
        {
            for (pos = 0; pos != object->thresholds.size; ++pos)
            {

                if ((ret = va_getByIndex(&object->thresholds, pos, &tmp)) != 0 ||
                    (ret = var_getBytes(tmp, data)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 3)
    {
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 3)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            /*Object type */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(data, object->monitoredValue.target != NULL ? object->monitoredValue.target->objectType : 0)) != 0 ||
            /*LN */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = hlp_setObjectCount(6, data)) != 0 ||
            (ret = bb_set(data, obj_getLogicalName(object->monitoredValue.target), 6)) != 0 ||
#else
            /*Object type */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
            (ret = bb_setUInt16(data, object->monitoredValue.objectType)) != 0 ||
            /*LN */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = hlp_setObjectCount(6, data)) != 0 ||
            (ret = bb_set(data, object->monitoredValue.logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            /*attribute index. */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_INT8)) != 0 ||
            (ret = bb_setUInt8(data, object->monitoredValue.attributeIndex)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (e->index == 4)
    {
        /*Add count */
        if ((ret = cosem_setArray(data, object->actions.size)) == 0)
        {
            for (pos = 0; pos != object->actions.size; ++pos)
            {
                if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||

#ifdef DLMS_IGNORE_MALLOC
                    (ret = arr_getByIndex(&object->actions, pos, (void **)&actionSet, sizeof(gxActionSet))) != 0 ||
#else
                    (ret = arr_getByIndex(&object->actions, pos, (void **)&actionSet)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */

                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    /*Add LN. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, 6)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = bb_set(data, obj_getLogicalName((gxObject *)actionSet->actionUp.script), 6)) != 0 ||
#else
                    (ret = bb_set(data, actionSet->actionUp.logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    /*Add script selector. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, actionSet->actionUp.scriptSelector)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    /*Add LN. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, 6)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = bb_set(data, obj_getLogicalName((gxObject *)actionSet->actionDown.script), 6)) != 0 ||
#else
                    (ret = bb_set(data, actionSet->actionDown.logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    /*Add script selector. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, actionSet->actionDown.scriptSelector)) != 0)
                {
                    break;
                }
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_REGISTER_MONITOR */
#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
int cosem_getSapAssignment(
    gxValueEventArg *e)
{
    int ret;
    uint16_t pos;
    gxSapItem *it;
    gxSapAssignment *object = (gxSapAssignment *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        if ((ret = cosem_setArray(data, object->sapAssignmentList.size)) == 0)
        {
            for (pos = 0; pos != object->sapAssignmentList.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    (ret = arr_getByIndex(&object->sapAssignmentList, pos, (void **)&it, sizeof(gxSapItem))) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, it->id)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(it->name.size, data)) != 0 ||
                    (ret = bb_set(data, it->name.value, it->name.size)) != 0)
                {
                    break;
                }
#else
                if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    (ret = arr_getByIndex(&object->sapAssignmentList, pos, (void **)&it)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, it->id)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(it->name.size, data)) != 0 ||
                    (ret = bb_set2(data, &it->name, 0, bb_size(&it->name))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */
/* Some meters pad a mask to a whole number of octets per flag.
 * Preserve the received width, but always encode the current mask. */
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) && (!defined(DLMS_IGNORE_SCHEDULE) || !defined(DLMS_IGNORE_ACCOUNT) || !defined(DLMS_IGNORE_CREDIT) || !defined(DLMS_IGNORE_CHARGE))
static int writeMask(gxByteBuffer *data, unsigned char value, unsigned char width, unsigned char fallback)
{
    int ret;
    unsigned int pos;
    if (width == 0)
    {
        width = fallback;
    }
    if (width > 56)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (width <= 8)
    {
        return cosem_setBitString(data, value, width);
    }
    ret = cosem_setBitString(data, value, 8);
    if (ret == 0)
    {
        data->data[data->size - 2] = width;
        for (pos = 8; pos < width && ret == 0; pos += 8)
        {
            ret = bb_setUInt8(data, 0);
        }
    }
    return ret;
}
#define GX_WRITE_MASK(buffer, item, member, bits, fallback) writeMask(buffer, (unsigned char)(item)->member, (item)->bits, fallback)
#else
#define GX_WRITE_MASK(buffer, item, member, bits, fallback) cosem_setBitString(buffer, (item)->member, fallback)
#endif
#ifndef DLMS_IGNORE_SCHEDULE
int cosem_getSchedule(
    gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    uint16_t pos;
    gxScheduleEntry *se;
    gxSchedule *object = (gxSchedule *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        bitArray ba;

        if ((ret = cosem_setArray(data, object->entries.size)) != 0)
        {
            return ret;
        }
        ba_init(&ba);
        for (pos = 0; pos != object->entries.size; ++pos)
        {
            if ((ret = cosem_setStructure(data, 10)) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
                (ret = arr_getByIndex(&object->entries, pos, (void **)&se, sizeof(gxScheduleEntry))) != 0 ||
#else
                (ret = arr_getByIndex(&object->entries, pos, (void **)&se)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                /*Add index. */
                (ret = cosem_setUInt16(data, se->index)) != 0 ||
                /*Add enable. */
                (ret = cosem_setBoolean(data, se->enable)) != 0 ||
            /*Add logical Name. */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                (ret = cosem_setOctetString2(data, obj_getLogicalName((gxObject *)se->scriptTable), 6)) != 0 ||
#else
                (ret = cosem_setOctetString2(data, se->logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                /*Add script selector. */
                (ret = cosem_setUInt16(data, se->scriptSelector)) != 0 ||
                /*Add switch time. */
                (ret = cosem_setTimeAsOctetString(data, &se->switchTime)) != 0 ||
                /*Add validity window. */
                (ret = cosem_setUInt16(data, se->validityWindow)) != 0 ||
                /*Add exec week days. */
                (ret = GX_WRITE_MASK(data, se, execWeekdays, weekdayBits, 7)) != 0 ||
                /*Add exec spec days. */
                (ret = bb_setUInt8(data, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
                (ret = hlp_setObjectCount(se->execSpecDays.size, data)) != 0 ||
                (ret = bb_set(data, se->execSpecDays.data, ba_getByteCount(se->execSpecDays.size))) != 0 ||
                /*Add begin date. */
                (ret = cosem_setDateAsOctetString(data, &se->beginDate)) != 0 ||
                /*Add end date. */
                (ret = cosem_setDateAsOctetString(data, &se->endDate)) != 0)
            {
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
#endif /*DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
int cosem_getScriptTable(
    gxValueEventArg *e)
{
    int ret;
    uint16_t pos, pos2;
    gxScript *it;
    gxScriptAction *a;
    gxScriptTable *object = (gxScriptTable *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        if ((ret = cosem_setArray(data, object->scripts.size)) == 0)
        {
            for (pos = 0; pos != object->scripts.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->scripts, pos, (void **)&it, sizeof(gxScript))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->scripts, pos, (void **)&it)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(data, 2)) != 0 ||
                    /*Script_identifier: */
                    (ret = cosem_setUInt16(data, it->id)) != 0 ||
                    (ret = cosem_setArray(data, it->actions.size)) != 0)
                {
                    break;
                }
                for (pos2 = 0; pos2 != it->actions.size; ++pos2)
                {
#ifdef DLMS_IGNORE_MALLOC
                    if ((ret = arr_getByIndex(&it->actions, pos2, (void **)&a, sizeof(gxScriptAction))) != 0 ||
#else
                    if ((ret = arr_getByIndex(&it->actions, pos2, (void **)&a)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                        (ret = cosem_setStructure(data, 5)) != 0 ||
                        /*service_id */
                        (ret = cosem_setEnum(data, a->type)) != 0 ||
                    /*class_id */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                        (ret = cosem_setUInt16(data, a->target == NULL ? 0 : a->target->objectType)) != 0 ||
#else
                        (ret = cosem_setUInt16(data, a->objectType)) != 0 ||
#endif              /*DLMS_IGNORE_OBJECT_POINTERS */
                    /*logical_name */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                        (ret = cosem_setOctetString2(data, obj_getLogicalName(a->target), 6)) != 0 ||
#else
                        (ret = cosem_setOctetString2(data, a->logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                        /*index */
                        (ret = cosem_setInt8(data, a->index)) != 0 ||
                        /*parameter */
                        (ret = cosem_setVariant(data, &a->parameter)) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
int cosem_getSpecialDaysTable(
    gxValueEventArg *e)
{
    int ret;
    uint16_t pos;
    dlmsVARIANT tmp;
    gxSpecialDay *sd;
    gxSpecialDaysTable *object = (gxSpecialDaysTable *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        if ((ret = var_init(&tmp)) != 0 ||
            (ret = cosem_setArray(data, object->entries.size)) == 0)
        {
            for (pos = 0; pos != object->entries.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->entries, pos, (void **)&sd, sizeof(gxSpecialDay))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->entries, pos, (void **)&sd)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(data, 3)) != 0 ||
                    /*Index */
                    (ret = cosem_setUInt16(data, sd->index)) != 0 ||
                    /*Date */
                    (ret = cosem_setDateAsOctetString(data, &sd->date)) != 0 ||
                    /*DayId */
                    (ret = cosem_setUInt8(data, sd->dayId)) != 0)
                {
                    break;
                }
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
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
int cosem_getTcpUdpSetup(
    gxValueEventArg *e)
{
    int ret;
    gxTcpUdpSetup *object = (gxTcpUdpSetup *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->port);
    }
    else if (e->index == 3)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        ret = cosem_setOctetString2(e->value.byteArr, obj_getLogicalName(object->ipSetup), 6);
#else
        ret = cosem_setOctetString2(e->value.byteArr, object->ipReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->maximumSegmentSize);
    }
    else if (e->index == 5)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->maximumSimultaneousConnections);
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->inactivityTimeout);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_TCP_UDP_SETUP */

#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
int cosem_getMbusDiagnostic(
    gxValueEventArg *e)
{
    int pos, ret;
    dlmsVARIANT tmp;
    gxBroadcastFrameCounter *item;
    gxMbusDiagnostic *object = (gxMbusDiagnostic *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->receivedSignalStrength);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->channelId);
    }
    else if (e->index == 4)
    {
        ret = cosem_setEnum(e->value.byteArr, object->linkStatus);
    }
    else if (e->index == 5)
    {
        if ((ret = var_init(&tmp)) != 0 ||
            (ret = cosem_setArray(e->value.byteArr, object->broadcastFrames.size)) == 0)
        {
            for (pos = 0; pos != object->broadcastFrames.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->broadcastFrames, pos, (void **)&item, sizeof(gxBroadcastFrameCounter))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->broadcastFrames, pos, (void **)&item)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(e->value.byteArr, 3)) != 0 ||
                    (ret = cosem_setUInt8(e->value.byteArr, item->clientId)) != 0 ||
                    (ret = cosem_setUInt32(e->value.byteArr, item->counter)) != 0 ||
                    (ret = cosem_setDateTime(e->value.byteArr, &item->timeStamp)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->transmissions);
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->receivedFrames);
    }
    else if (e->index == 8)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->failedReceivedFrames);
    }
    else if (e->index == 9)
    {
        if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0 ||
            (ret = cosem_setUInt8(e->value.byteArr, object->captureTime.attributeId)) != 0 ||
            (ret = cosem_setDateTime(e->value.byteArr, &object->captureTime.timeStamp)) != 0)
        {
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */

#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
int cosem_getMbusPortSetup(
    gxValueEventArg *e)
{
    int pos, ret;
    gxMBusPortSetup *object = (gxMBusPortSetup *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setOctetString2(e->value.byteArr, object->profileSelection, 6);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->portCommunicationStatus);
    }
    else if (e->index == 4)
    {
        ret = cosem_setEnum(e->value.byteArr, object->dataHeaderType);
    }
    else if (e->index == 5)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->primaryAddress);
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->identificationNumber);
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->manufacturerId);
    }
    else if (e->index == 8)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->mBusVersion);
    }
    else if (e->index == 9)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->deviceType);
    }
    else if (e->index == 10)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->maxPduSize);
    }
    else if (e->index == 11)
    {
#ifndef DLMS_IGNORE_MALLOC
        gxKey *kv;
#else
        gxTimePair *kv;
#endif /*DLMS_IGNORE_MALLOC */
        if ((ret = cosem_setArray(e->value.byteArr, object->listeningWindow.size)) == 0)
        {
            for (pos = 0; pos != object->listeningWindow.size; ++pos)
            {
                if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->listeningWindow, pos, (void **)&kv)) != 0 ||
                    (ret = cosem_setDateTimeAsOctetString(e->value.byteArr, (gxtime *)kv->key)) != 0 ||
                    (ret = cosem_setDateTimeAsOctetString(e->value.byteArr, (gxtime *)kv->value)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->listeningWindow, pos, (void **)&kv, sizeof(gxTimePair))) != 0 ||
                    /*start_time */
                    (ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &kv->first)) != 0 ||
                    /*end_time */
                    (ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &kv->second)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */

#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
int cosem_getG3PlcMacLayerCounters(
    gxValueEventArg *e)
{
    int ret;
    gxG3PlcMacLayerCounters *object = (gxG3PlcMacLayerCounters *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->txDataPacketCount);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->rxDataPacketCount);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->txCmdPacketCount);
    }
    else if (e->index == 5)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->rxCmdPacketCount);
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->cSMAFailCount);
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->cSMANoAckCount);
    }
    else if (e->index == 8)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->badCrcCount);
    }
    else if (e->index == 9)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->txDataBroadcastCount);
    }
    else if (e->index == 10)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->rxDataBroadcastCount);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
int cosem_getG3PlcMacSetupNeighbourTables(
    gxArray *tables,
    uint16_t address,
    uint16_t count,
    gxValueEventArg *e)
{
    int ret;
    uint16_t pos;
    gxNeighbourTable *it;
    if ((ret = cosem_setArray(e->value.byteArr, count)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos < tables->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        gxNeighbourTableTransmitterGain *txCoeff;
        gxNeighbourTableToneMap *toneMap;
#endif

#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(tables, pos, (void **)&it)) != 0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(tables, pos, (void **)&it, sizeof(gxNeighbourTable))) != 0)
        {
            break;
        }
        txCoeff = &it->txCoeff[0];
        toneMap = &it->toneMap[0];
#endif /*DLMS_IGNORE_MALLOC         */
        if (address != 0 && it->shortAddress != address)
        {
            /*If values are read using the filter. */
            continue;
        }
        /* Count */
        if ((ret = cosem_setStructure(e->value.byteArr, 11)) != 0 ||
            (ret = cosem_setUInt16(e->value.byteArr, it->shortAddress)) != 0 ||
            (ret = cosem_setBoolean(e->value.byteArr, it->payloadModulationScheme)) != 0 ||
            (ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
#ifndef DLMS_IGNORE_MALLOC
            (ret = hlp_setObjectCount(it->toneMap.size, e->value.byteArr)) != 0 ||
            (ret = bb_set(e->value.byteArr, it->toneMap.data, ba_getByteCount(it->toneMap.size))) != 0 ||
#else
            (ret = hlp_setObjectCount(toneMap->size, e->value.byteArr)) != 0 ||
            (ret = bb_set(e->value.byteArr, toneMap->value, ba_getByteCount(toneMap->size))) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
            (ret = cosem_setEnum(e->value.byteArr, it->modulation)) != 0 ||
            (ret = cosem_setInt8(e->value.byteArr, it->txGain)) != 0 ||
            (ret = cosem_setEnum(e->value.byteArr, it->txRes)) != 0 ||
            (ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
#ifndef DLMS_IGNORE_MALLOC
            (ret = hlp_setObjectCount(it->txCoeff.size, e->value.byteArr)) != 0 ||
            (ret = bb_set(e->value.byteArr, it->txCoeff.data, ba_getByteCount(it->txCoeff.size))) != 0 ||
#else
            (ret = hlp_setObjectCount(txCoeff->size, e->value.byteArr)) != 0 ||
            (ret = bb_set(e->value.byteArr, txCoeff->value, ba_getByteCount(txCoeff->size))) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
            (ret = cosem_setUInt8(e->value.byteArr, it->lqi)) != 0 ||
            (ret = cosem_setInt8(e->value.byteArr, it->phaseDifferential)) != 0 ||
            (ret = cosem_setUInt8(e->value.byteArr, it->tmrValidTime)) != 0 ||
            (ret = cosem_setUInt8(e->value.byteArr, it->noData)) != 0)
        {
            break;
        }
    }
    return ret;
}

int cosem_getG3PlcMacSetupPosTables(
    gxArray *tables,
    uint16_t address,
    uint16_t count,
    gxValueEventArg *e)
{
    int ret;
    uint16_t pos;
    gxMacPosTable *it;
    if ((ret = cosem_setArray(e->value.byteArr, count)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos < tables->size; ++pos)
    {
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(tables, pos, (void **)&it)) != 0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(tables, pos, (void **)&it, sizeof(gxMacPosTable))) != 0)
        {
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
        if (address != 0 && it->shortAddress != address)
        {
            /*If values are read using the filter. */
            continue;
        }
        /* Count */
        if ((ret = cosem_setStructure(e->value.byteArr, 3)) != 0 ||
            /* Id */
            (ret = cosem_setUInt16(e->value.byteArr, it->shortAddress)) != 0 ||
            (ret = cosem_setUInt8(e->value.byteArr, it->lqi)) != 0 ||
            (ret = cosem_setUInt8(e->value.byteArr, it->validTime)) != 0)
        {
            break;
        }
    }
    return ret;
}

int cosem_getG3PlcMacSetup(
    gxValueEventArg *e)
{
    int ret;
    uint16_t pos;
    gxG3PlcMacSetup *object = (gxG3PlcMacSetup *)e->target;
#if DLMS_G3_PLC_MAC_SETUP_VERSION >= 4
    if (object->base.version >= 4)
    {
        switch (e->index)
        {
        case 27:
            return cosem_setUInt8(e->value.byteArr, object->macPosRecentEntryThreshold);
        case 28:
            return cosem_setUInt16(e->value.byteArr, object->macPosRecentEntries);
        case 29:
            return cosem_setUInt8(e->value.byteArr, object->macPreambleLength);
        default:
            break;
        }
    }
#endif
    if (e->index == 2)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->shortAddress);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->rcCoord);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->panId);
    }
    else if (e->index == 5)
    {
        gxG3MacKeyTable *it;
        if ((ret = cosem_setArray(e->value.byteArr, object->keyTable.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->keyTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->keyTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->keyTable, pos, (void **)&it, sizeof(gxG3MacKeyTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            /* Count */
            if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0 ||
                /* Id */
                (ret = cosem_setUInt8(e->value.byteArr, (unsigned char)it->id)) != 0 ||
                /* Key */
                (ret = cosem_setOctetString2(e->value.byteArr, it->key, MAX_G3_MAC_KEY_TABLE_KEY_SIZE)) != 0)
            {
                break;
            }
        }
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->frameCounter);
    }
    else if (e->index == 7)
    {
        if ((ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_BIT_STRING)) == 0 &&
            (ret = hlp_setObjectCount(ba_size(&object->toneMask), e->value.byteArr)) == 0 &&
            (ret = bb_set(e->value.byteArr, object->toneMask.data, ba_getByteCount(object->toneMask.size))) == 0)
        {
        }
    }
    else if (e->index == 8)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->tmrTtl);
    }
    else if (e->index == 9)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->maxFrameRetries);
    }
    else if (e->index == 10)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->neighbourTableEntryTtl);
    }
    else if (e->index == 11)
    {
        ret = cosem_getG3PlcMacSetupNeighbourTables(&object->neighbourTable,
                                                    0, object->neighbourTable.size, e);
    }
    else if (e->index == 12)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->highPriorityWindowSize);
    }
    else if (e->index == 13)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->cscmFairnessLimit);
    }
    else if (e->index == 14)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->beaconRandomizationWindowLength);
    }
    else if (e->index == 15)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->macA);
    }
    else if (e->index == 16)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->macK);
    }
    else if (e->index == 17)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->minCwAttempts);
    }
    else if (e->index == 18)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->cenelecLegacyMode);
    }
    else if (e->index == 19)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->fccLegacyMode);
    }
    else if (e->index == 20)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->maxBe);
    }
    else if (e->index == 21)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->maxCsmaBackoffs);
    }
    else if (e->index == 22)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->minBe);
    }
    else if (e->index == 23)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->macBroadcastMaxCwEnabled);
    }
    else if (e->index == 24)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->macTransmitAtten);
    }
    else if (e->index == 25)
    {
        ret = cosem_getG3PlcMacSetupPosTables(&object->macPosTable,
                                              0, object->macPosTable.size, e);
    }
    else if (object->base.version > 2 && e->index == 26)
    {
        /*macDuplicateDetectionTTL is added in version 3. */
        ret = cosem_setUInt8(e->value.byteArr, object->macDuplicateDetectionTTL);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#if !defined(DLMS_IGNORE_G3_PLC_6LO_WPAN) || defined(DLMS_ITALIAN_STANDARD)

#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
int cosem_getUInt16Array(gxArray *arr, gxByteBuffer *byteArr)
{
    int ret;
    uint16_t pos;
    uint16_t *it;
    if ((ret = cosem_setArray(byteArr, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos < arr->size; ++pos)
    {
        if ((ret = arr_getByIndex2(arr, pos, (void **)&it, sizeof(uint16_t))) != 0)
        {
            break;
        }
        if ((ret = cosem_setUInt16(byteArr, *it)) != 0)
        {
            break;
        }
    }
    return ret;
}
#endif

#if !defined(DLMS_IGNORE_MALLOC) && (!defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_ITALIAN_STANDARD))
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
static int write_variant_uint16_array(variantArray *arr, gxByteBuffer *byteArr)
#else
int cosem_getUInt16Array(variantArray *arr, gxByteBuffer *byteArr)
#endif
{
    int ret;
    uint16_t pos;
    dlmsVARIANT *it;
    if ((ret = cosem_setArray(byteArr, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos < arr->size; ++pos)
    {
        if ((ret = va_getByIndex(arr, pos, &it)) != 0)
        {
            break;
        }
        if ((ret = cosem_setUInt16(byteArr, it->uiVal)) != 0)
        {
            break;
        }
    }
    return ret;
}
#endif /*DLMS_IGNORE_MALLOC */

#endif
#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN
int cosem_getG3Plc6LoWPAN(
    gxValueEventArg *e)
{
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    uint32_t pos;
#else
    uint16_t pos;
#endif
    int ret = 0;
    gxG3Plc6LoWPAN *object = (gxG3Plc6LoWPAN *)e->target;
#if DLMS_G3_PLC_6LO_WPAN_VERSION >= 4
    if (object->base.version >= 4)
    {
        switch (e->index)
        {
        case 24:
            return cosem_setUInt16(e->value.byteArr, object->delayLowLqi);
        case 25:
            return cosem_setUInt16(e->value.byteArr, object->delayHighLqi);
        case 26:
            return cosem_setUInt8(e->value.byteArr, object->rreqJitterLowLqi);
        case 27:
            return cosem_setUInt8(e->value.byteArr, object->rreqJitterHighLqi);
        case 28:
            return cosem_setBoolean(e->value.byteArr, object->trickleDataEnabled);
        case 29:
            return cosem_setUInt8(e->value.byteArr, object->trickleLqiThresholdLow);
        case 30:
            return cosem_setUInt8(e->value.byteArr, object->trickleStep);
        case 31:
            return cosem_setUInt16(e->value.byteArr, object->trickleImin);
        case 32:
            return cosem_setUInt8(e->value.byteArr, object->trickleMaxKi);
        case 33:
            return cosem_setBoolean(e->value.byteArr, object->trickleAdaptiveImin);
        case 34:
            return cosem_setBoolean(e->value.byteArr, object->trickleAdaptiveKi);
        case 35:
            return cosem_setBoolean(e->value.byteArr, object->clusterTrickleEnabled);
        case 36:
            return cosem_setUInt8(e->value.byteArr, object->clusterMinLqi);
        case 37:
            return cosem_setUInt8(e->value.byteArr, object->clusterTrickleK);
        case 38:
            return cosem_setUInt8(e->value.byteArr, object->clusterRreqRouteCostDeviation);
        case 39:
            return cosem_setUInt16(e->value.byteArr, object->clusterTrickleI);
        case 40:
            return cosem_setUInt8(e->value.byteArr, object->trickleLqiThresholdHigh);
        default:
            break;
        }
    }
#endif
    if (e->index == 2)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->maxHops);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->weakLqiValue);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->securityLevel);
    }
    else if (e->index == 5)
    {
        unsigned char ch;
        if ((ret = cosem_setArray(e->value.byteArr, (uint16_t)object->prefixTable.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->prefixTable.size; ++pos)
        {
            if ((ret = bb_getUInt8ByIndex(&object->prefixTable, pos, &ch)) != 0)
            {
                break;
            }
            if ((ret = cosem_setUInt8(e->value.byteArr, ch)) != 0)
            {
                break;
            }
        }
    }
    else if (e->index == 6)
    {
        gxRoutingConfiguration *it;
        if ((ret = cosem_setArray(e->value.byteArr, object->routingConfiguration.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->routingConfiguration.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->routingConfiguration, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->routingConfiguration, pos, (void **)&it, sizeof(gxRoutingConfiguration))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if ((ret = cosem_setStructure(e->value.byteArr, 14)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->netTraversalTime)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->routingTableEntryTtl)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->kr)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->km)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->kc)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->kq)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->kh)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->krt)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->rReqRetries)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->rReqReqWait)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->blacklistTableEntryTtl)) != 0 ||
                (ret = cosem_setBoolean(e->value.byteArr, it->unicastRreqGenEnable)) != 0 ||
                (ret = cosem_setBoolean(e->value.byteArr, it->rlcEnabled)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->addRevLinkCost)) != 0)
            {
                break;
            }
        }
    }
    else if (e->index == 7)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->broadcastLogTableEntryTtl);
    }
    else if (e->index == 8)
    {
        gxRoutingTable *it;
        if ((ret = cosem_setArray(e->value.byteArr, object->routingTable.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->routingTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->routingTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->routingTable, pos, (void **)&it, sizeof(gxRoutingTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if ((ret = cosem_setStructure(e->value.byteArr, 6)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->destinationAddress)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->nextHopAddress)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->routeCost)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->hopCount)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->weakLinkCount)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->validTime)) != 0)
            {
                break;
            }
        }
    }
    else if (e->index == 9)
    {
        gxContextInformationTable *it;
        if ((ret = cosem_setArray(e->value.byteArr, object->contextInformationTable.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->contextInformationTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->contextInformationTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->contextInformationTable, pos, (void **)&it, sizeof(gxContextInformationTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if (it->contextLength > sizeof(it->context))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if ((ret = cosem_setStructure(e->value.byteArr, 5)) != 0 ||
                (ret = cosem_setBitString(e->value.byteArr, it->cid, 4)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->contextLength)) != 0 ||
                (ret = cosem_setOctetString2(e->value.byteArr, it->context, it->contextLength)) != 0 ||
                (ret = cosem_setBoolean(e->value.byteArr, it->compression)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->validLifetime)) != 0)
            {
                break;
            }
        }
    }
    else if (e->index == 10)
    {
        gxBlacklistTable *it;
        if ((ret = cosem_setArray(e->value.byteArr, object->blacklistTable.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->blacklistTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->blacklistTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->blacklistTable, pos, (void **)&it, sizeof(gxBlacklistTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->neighbourAddress)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->validTime)) != 0)
            {
                break;
            }
        }
    }
    else if (e->index == 11)
    {
        gxBroadcastLogTable *it;
        if ((ret = cosem_setArray(e->value.byteArr, object->broadcastLogTable.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->broadcastLogTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->broadcastLogTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->broadcastLogTable, pos, (void **)&it, sizeof(gxBroadcastLogTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if ((ret = cosem_setStructure(e->value.byteArr, 3)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->sourceAddress)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->sequenceNumber)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->validTime)) != 0)
            {
                break;
            }
        }
    }
    else if (e->index == 12)
    {
        ret = cosem_getUInt16Array(&object->groupTable, e->value.byteArr);
    }
    else if (e->index == 13)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->maxJoinWaitTime);
    }
    else if (e->index == 14)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->pathDiscoveryTime);
    }
    else if (e->index == 15)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->activeKeyIndex);
    }
    else if (e->index == 16)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->metricType);
    }
    else if (e->index == 17)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->coordShortAddress);
    }
    else if (e->index == 18)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->disableDefaultRouting);
    }
    else if (e->index == 19)
    {
        ret = cosem_setEnum(e->value.byteArr, object->deviceType);
    }
    else if (e->index == 20)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->defaultCoordRouteEnabled);
    }
    else if (e->index == 21)
    {
        ret = cosem_getUInt16Array(&object->destinationAddress, e->value.byteArr);
    }
    else if (e->index == 22)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->lowLQI);
    }
    else if (e->index == 23)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->highLQI);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */

#ifndef DLMS_IGNORE_FUNCTION_CONTROL
int cosem_getFunctionControl(
    gxValueEventArg *e)
{
    uint16_t pos, pos2, count;
    int ret = 0;
    gxFunctionControl *object = (gxFunctionControl *)e->target;
    if (e->index == 2)
    {
        functionStatus *status;
        if ((ret = cosem_setArray(e->value.byteArr, (uint16_t)object->activationStatus.size)) == 0)
        {
            for (pos = 0; pos < object->activationStatus.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->activationStatus, pos, (void **)&status)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->activationStatus, pos, (void **)&status, sizeof(functionStatus))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */

                if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = cosem_setOctetString(e->value.byteArr, &status->name)) != 0)
                {
                    break;
                }
#else
                if ((ret = cosem_setOctetString2(e->value.byteArr, status->name, status->size)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = cosem_setBoolean(e->value.byteArr, status->status)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 3)
    {
        functionalBlock *block;
        gxObject *target;
        if ((ret = cosem_setArray(e->value.byteArr, (uint16_t)object->functions.size)) == 0)
        {
            for (pos = 0; pos < object->functions.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->functions, pos, (void **)&block)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->functions, pos, (void **)&block, sizeof(functionalBlock))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */

                if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = cosem_setOctetString(e->value.byteArr, &block->name)) != 0)
                {
                    break;
                }
#else
                if ((ret = cosem_setOctetString2(e->value.byteArr, block->name, block->nameSize)) != 0)
                {
                    break;
                }
#endif
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
                count = (uint16_t)block->functionSpecifications.size;
#else
                count = (uint16_t)block->functionSpecificationsSize;
#endif
                if ((ret = cosem_setArray(e->value.byteArr, count)) != 0)
                {
                    break;
                }
                for (pos2 = 0; pos2 < count; ++pos2)
                {
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
                    if ((ret = oa_getByIndex(&block->functionSpecifications, pos2, &target)) != 0)
                    {
                        break;
                    }
#else
                    target = block->functionSpecifications[pos2];
#endif /*DLMS_IGNORE_MALLOC */
                    if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0)
                    {
                        break;
                    }
                    if ((ret = cosem_setUInt16(e->value.byteArr, target->objectType)) != 0 ||
                        (ret = cosem_setOctetString2(e->value.byteArr, target->logicalName, 6)) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */

#ifndef DLMS_IGNORE_ARRAY_MANAGER
int cosem_getArrayManager(
    gxValueEventArg *e)
{
    uint16_t pos;
    int ret = 0;
    gxArrayManager *object = (gxArrayManager *)e->target;
    if (e->index == 2)
    {
        gxArrayManagerItem *it;
        if ((ret = cosem_setArray(e->value.byteArr, object->elements.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos < object->elements.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->elements, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->elements, pos, (void **)&it, sizeof(gxArrayManagerItem))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if ((ret = cosem_setStructure(e->value.byteArr, 2)) != 0 ||
                (ret = cosem_setUInt8(e->value.byteArr, it->id)) != 0 ||
                (ret = cosem_setStructure(e->value.byteArr, 3)) != 0 ||
                (ret = cosem_setUInt16(e->value.byteArr, it->element.target->objectType)) != 0 ||
                (ret = cosem_setOctetString2(e->value.byteArr, it->element.target->logicalName, 6)) != 0 ||
                (ret = cosem_setInt8(e->value.byteArr, it->element.attributeIndex)) != 0)
            {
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
#endif /*DLMS_IGNORE_ARRAY_MANAGER */

#ifndef DLMS_IGNORE_UTILITY_TABLES
int cosem_getUtilityTables(
    gxValueEventArg *e)
{
    int ret = 0;
    gxUtilityTables *object = (gxUtilityTables *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->tableId);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->buffer.size);
    }
    else if (e->index == 4)
    {
        ret = cosem_setOctetString(e->value.byteArr, &object->buffer);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_UTILITY_TABLES */

#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
int cosem_getMbusMasterPortSetup(
    gxValueEventArg *e)
{
    int ret;
    gxMBusMasterPortSetup *object = (gxMBusMasterPortSetup *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setEnum(e->value.byteArr, object->commSpeed);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */

#ifndef DLMS_IGNORE_PUSH_SETUP
int cosem_getPushSetup(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    gxTarget *it;
    gxTimePair *d;
#else
    gxKey *it;
#endif /*DLMS_IGNORE_MALLOC */
    gxPushSetup *object = (gxPushSetup *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (object->base.version > DLMS_PUSH_SETUP_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->index < 1 || e->index > obj_attributeCount(e->target))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->index == 2)
    {
        if ((ret = cosem_setArray(data, object->pushObjectList.size)) == 0)
        {
            for (pos = 0; pos != object->pushObjectList.size; ++pos)
            {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->pushObjectList, pos, (void **)&it, sizeof(gxTarget))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->pushObjectList, pos, (void **)&it)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(data, object->base.version == 0 ? 4 :
#if DLMS_PUSH_SETUP_VERSION >= 2
                        object->base.version == 1 ? 5 : 6
#else
                        5
#endif
                        )) != 0 ||
                    /*Type. */
                    (ret = cosem_setUInt16(data, OBJECT_TYPE)) != 0 ||
                /*LN */
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = cosem_setOctetString2(data, it->logicalName, 6)) != 0 ||
#else
                    (ret = cosem_setOctetString2(data, it->target->logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    /*attributeIndex */
                    (ret = cosem_setInt8(data, it->attributeIndex)) != 0 ||
                    /*dataIndex */
                    (ret = cosem_setUInt16(data, it->dataIndex)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->pushObjectList, pos, (void **)&it)) != 0 ||
                    (ret = cosem_setStructure(data, object->base.version == 0 ? 4 :
#if DLMS_PUSH_SETUP_VERSION >= 2
                        object->base.version == 1 ? 5 : 6
#else
                        5
#endif
                        )) != 0 ||
                    /*Type. */
                    (ret = cosem_setUInt16(data, ((gxObject *)it->key)->objectType)) != 0 ||
                    /*LN */
                    (ret = cosem_setOctetString2(data, ((gxObject *)it->key)->logicalName, 6)) != 0 ||
                    /*attributeIndex */
                    (ret = cosem_setInt8(data, ((gxTarget *)it->value)->attributeIndex)) != 0 ||
                    /*dataIndex */
                    (ret = cosem_setUInt16(data, ((gxTarget *)it->value)->dataIndex)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
#if DLMS_PUSH_SETUP_VERSION >= 1
                if (object->base.version >= 1 &&
                    (ret = write_capture_options(data, &object->captureOptions, (uint16_t)pos, object->base.version >= 2)) != 0)
                {
                    break;
                }
#endif
            }
        }
    }
    else if (e->index == 3)
    {
        if ((ret = cosem_setStructure(data, 3)) != 0 ||
            /*Service */
            (ret = cosem_setEnum(data, object->service)) != 0 ||
            (ret = cosem_setOctetString(data, &object->destination)) != 0 ||
            /*Message */
            (ret = cosem_setEnum(data, object->message)) != 0)
        {
        }
    }
    else if (e->index == 4)
    {
        if ((ret = cosem_setArray(data, object->communicationWindow.size)) == 0)
        {
            for (pos = 0; pos != object->communicationWindow.size; ++pos)
            {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->communicationWindow, pos, (void **)&d, sizeof(gxTimePair))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->communicationWindow, pos, (void **)&d)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(data, 2)) != 0 ||
                    /*Start date time. */
                    (ret = cosem_setDateTimeAsOctetString(data, &d->first)) != 0 ||
                    /*End date time. */
                    (ret = cosem_setDateTimeAsOctetString(data, &d->second)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->communicationWindow, pos, (void **)&it)) != 0 ||
                    (ret = cosem_setStructure(data, 2)) != 0 ||
                    /*Start date time. */
                    (ret = cosem_setDateTimeAsOctetString(data, (gxtime *)it->key)) != 0 ||
                    /*End date time. */
                    (ret = cosem_setDateTimeAsOctetString(data, (gxtime *)it->value)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    else if (e->index == 5)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->randomisationStartInterval);
    }
    else if (e->index == 6)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->numberOfRetries);
    }
    else if (e->index == 7)
    {
        if (object->base.version < 2)
        {
            ret = cosem_setUInt16(e->value.byteArr, object->repetitionDelay);
        }
#if DLMS_PUSH_SETUP_VERSION >= 2
        else
        {
            if ((ret = cosem_setStructure(e->value.byteArr, 3)) == 0 &&
                (ret = cosem_setUInt16(e->value.byteArr, object->repetitionDelay2.min)) == 0 &&
                (ret = cosem_setUInt16(e->value.byteArr, object->repetitionDelay2.exponent)) == 0 &&
                (ret = cosem_setUInt16(e->value.byteArr, object->repetitionDelay2.max)) == 0)
            {
            }
        }
#endif
    }
#if DLMS_PUSH_SETUP_VERSION >= 1
    else if (e->index == 8)
    {
#ifdef DLMS_IGNORE_MALLOC
        ret = cosem_setOctetString2(data, object->portReference, 6);
#else
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if (object->emptyPortReference && object->portReference == NULL)
        {
            return cosem_setOctetString2(data, NULL, 0);
        }
#endif
        ret = cosem_setOctetString2(data, obj_getLogicalName(object->portReference), 6);
#endif /*DLMS_IGNORE_MALLOC */
    }
    else if (e->index == 9)
    {
        ret = cosem_setInt8(e->value.byteArr, object->pushClientSAP);
    }
    else if (e->index == 10)
    {
        gxPushProtectionParameters *it2;

        if ((ret = cosem_setArray(data, object->pushProtectionParameters.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != object->pushProtectionParameters.size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->pushProtectionParameters, pos, (void **)&it2, sizeof(gxPushProtectionParameters))) != 0 ||
#else
            if ((ret = arr_getByIndex(&object->pushProtectionParameters, pos, (void **)&it2)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                (ret = cosem_setStructure(data, 2)) != 0 ||
                (ret = cosem_setEnum(data, it2->protectionType)) != 0 ||
                (ret = cosem_setStructure(data, 5)) != 0 ||
                (ret = cosem_setOctetString(data, &it2->transactionId)) != 0 ||
                (ret = cosem_setOctetString2(data, it2->originatorSystemTitle, 8)) != 0 ||
                (ret = cosem_setOctetString2(data, it2->recipientSystemTitle, 8)) != 0 ||
                (ret = cosem_setOctetString(data, &it2->otherInformation)) != 0 ||
                (ret = cosem_setStructure(data, 2)) != 0 ||
                (ret = cosem_setEnum(data, it2->keyInfo.dataProtectionKeyType)) != 0)
            {
                break;
            }
            if (it2->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_IDENTIFIED)
            {
                if ((ret = cosem_setStructure(data, 1)) != 0 ||
                    (ret = cosem_setEnum(data, it2->keyInfo.identifiedKey.keyType)) != 0)
                {
                    break;
                }
            }
            else if (it2->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_WRAPPED)
            {
                if ((ret = cosem_setStructure(data, 2)) != 0 ||
                    (ret = cosem_setEnum(data, it2->keyInfo.wrappedKey.keyType)) != 0 ||
                    (ret = cosem_setOctetString(data, &it2->keyInfo.wrappedKey.key)) != 0)
                {
                    break;
                }
            }
            else if (it2->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_AGREED)
            {
                if ((ret = cosem_setStructure(data, 2)) != 0 ||
                    (ret = cosem_setOctetString(data, &it2->keyInfo.agreedKey.parameters)) != 0 ||
                    (ret = cosem_setOctetString(data, &it2->keyInfo.agreedKey.data)) != 0)
                {
                    break;
                }
            }
        }
    }
#if DLMS_PUSH_SETUP_VERSION >= 2
    else if (e->index == 11)
    {
        ret = cosem_setEnum(e->value.byteArr, object->pushOperationMethod);
    }
    else if (e->index == 12)
    {
        if ((ret = cosem_setStructure(e->value.byteArr, 2)) == 0 &&
            (ret = cosem_setDateTime(e->value.byteArr, &object->confirmationParameters.startDate)) == 0 &&
            (ret = cosem_setUInt32(e->value.byteArr, object->confirmationParameters.interval)) == 0)
        {
        }
    }
    else if (e->index == 13)
    {
        ret = cosem_setDateTime(e->value.byteArr, &object->lastConfirmationDateTime);
    }
#endif
#endif

    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PUSH_SETUP */
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
int cosem_getZigbeeNetworkControl(
    gxValueEventArg *e)
{
    gxZigBeeNetworkControl *object = (gxZigBeeNetworkControl *)e->target;
    int ret = 0;
    uint16_t pos;
    gxActiveDevice *it;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        ret = cosem_setBoolean(e->value.byteArr, object->enableDisableJoining);
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->joinTimeout);
    }
    else if (e->index == 4)
    {
        if ((ret = cosem_setArray(data, object->activeDevices.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != object->activeDevices.size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->activeDevices, pos, (void **)&it, sizeof(gxActiveDevice))) != 0 ||
#else
            if ((ret = arr_getByIndex(&object->activeDevices, pos, (void **)&it)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                (ret = cosem_setStructure(data, 14)) != 0 ||
                /*mac address. */
                (ret = cosem_setOctetString(data, &it->macAddress)) != 0 ||
                /*status */
                (ret = cosem_setBitString(data, it->status, 8)) != 0 ||
                /*max RSSI */
                (ret = cosem_setInt8(data, it->maxRSSI)) != 0 ||
                /*average RSSI */
                (ret = cosem_setInt8(data, it->averageRSSI)) != 0 ||
                /*min RSSI */
                (ret = cosem_setInt8(data, it->minRSSI)) != 0 ||
                /*max LQI */
                (ret = cosem_setUInt8(data, it->maxLQI)) != 0 ||
                /*average LQI */
                (ret = cosem_setUInt8(data, it->averageLQI)) != 0 ||
                /*min LQI */
                (ret = cosem_setUInt8(data, it->minLQI)) != 0 ||
                /*last communication date time */
                (ret = cosem_setDateTimeAsOctetString(data, &it->lastCommunicationDateTime)) != 0 ||
                /*number of hops */
                (ret = cosem_setUInt8(data, it->numberOfHops)) != 0 ||
                /*transmission failures */
                (ret = cosem_setUInt8(data, it->transmissionFailures)) != 0 ||
                /*transmission successes */
                (ret = cosem_setUInt8(data, it->transmissionSuccesses)) != 0 ||
                /*application version */
                (ret = cosem_setUInt8(data, it->applicationVersion)) != 0 ||
                /*stack version */
                (ret = cosem_setUInt8(data, it->stackVersion)) != 0)
            {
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
#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */
#ifndef DLMS_IGNORE_CHARGE
int getUnitCharge(gxUnitCharge *target, gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxChargeTable *it;
    gxByteBuffer *data = e->value.byteArr;
    if ((ret = cosem_setStructure(data, 3)) != 0 ||
        /*------------- */
        /*charge per unit scaling */
        (ret = cosem_setStructure(data, 2)) != 0 ||
        /*commodity scale */
        (ret = cosem_setInt8(data, target->chargePerUnitScaling.commodityScale)) != 0 ||
        /*price scale */
        (ret = cosem_setInt8(data, target->chargePerUnitScaling.priceScale)) != 0 ||
        /*------------- */
        /*commodity */
        (ret = cosem_setStructure(data, 3)) != 0 ||
    /*type */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        (ret = cosem_setUInt16(data, target->commodity.target == 0 ? 0 : target->commodity.target->objectType)) != 0 ||
#else
        (ret = cosem_setUInt16(data, target->commodity.type)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
       /*logicalName */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        (ret = cosem_setOctetString2(data, obj_getLogicalName(target->commodity.target), 6)) != 0 ||
#else
        (ret = cosem_setOctetString2(data, target->commodity.logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /*attributeIndex */
        (ret = cosem_setInt8(data, target->commodity.attributeIndex)) != 0 ||
        /*------------- */
        /*chargeTables */
        (ret = cosem_setArray(data, target->chargeTables.size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != target->chargeTables.size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(&target->chargeTables, pos, (void **)&it, sizeof(gxChargeTable))) != 0 ||
            (ret = cosem_setStructure(data, 2)) != 0 ||
            /*index */
            (ret = cosem_setOctetString2(data, it->index.data, it->index.size)) != 0 ||
            /*chargePerUnit */
            (ret = cosem_setInt16(data, it->chargePerUnit)) != 0)
        {
            break;
        }
#else
        if ((ret = arr_getByIndex(&target->chargeTables, pos, (void **)&it)) != 0 ||
            (ret = cosem_setStructure(data, 2)) != 0 ||
            /*index */
            (ret = cosem_setOctetString(data, &it->index)) != 0 ||
            /*chargePerUnit */
            (ret = cosem_setInt16(data, it->chargePerUnit)) != 0)
        {
            break;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    return ret;
}

int cosem_getCharge(
    gxValueEventArg *e)
{
    gxCharge *object = (gxCharge *)e->target;
    int ret = 0;
    if (e->index == 2)
    {
        ret = cosem_setInt32(e->value.byteArr, object->totalAmountPaid);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->chargeType);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->priority);
    }
    else if (e->index == 5)
    {
        ret = getUnitCharge(&object->unitChargeActive, e);
    }
    else if (e->index == 6)
    {
        ret = getUnitCharge(&object->unitChargePassive, e);
    }
    else if (e->index == 7)
    {
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &object->unitChargeActivationTime);
    }
    else if (e->index == 8)
    {
        ret = cosem_setUInt32(e->value.byteArr, object->period);
    }
    else if (e->index == 9)
    {
        ret = GX_WRITE_MASK(e->value.byteArr, object, chargeConfiguration, chargeBits, 2);
    }
    else if (e->index == 10)
    {
        ret = cosem_setDateTime(e->value.byteArr, &object->lastCollectionTime);
    }
    else if (e->index == 11)
    {
        ret = cosem_setInt32(e->value.byteArr, object->lastCollectionAmount);
    }
    else if (e->index == 12)
    {
        ret = cosem_setInt32(e->value.byteArr, object->totalAmountRemaining);
    }
    else if (e->index == 13)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->proportion);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
int cosem_getTokenGateway(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxByteBuffer *data = e->value.byteArr;
#ifdef DLMS_IGNORE_MALLOC
    gxTokenGatewayDescription *it;
#else
    gxByteBuffer *it;
#endif /*DLMS_IGNORE_MALLOC */
    gxTokenGateway *object = (gxTokenGateway *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setOctetString2(data, object->token.data, (uint16_t)object->token.size);
        break;
    case 3:
        ret = cosem_setDateTimeAsOctetString(data, &object->time);
        break;
    case 4:
        if ((ret = cosem_setArray(data, object->descriptions.size)) == 0)
        {
            for (pos = 0; pos != object->descriptions.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->descriptions, pos, (void **)&it, sizeof(gxTokenGatewayDescription))) != 0)
                {
                    break;
                }
                if ((ret = cosem_setOctetString2(data, it->value, it->size)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->descriptions, pos, (void **)&it)) != 0 ||
                    (ret = cosem_setOctetString(data, it)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
        break;
    case 5:
        ret = cosem_setEnum(e->value.byteArr, object->deliveryMethod);
        break;
    case 6:
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            (ret = cosem_setEnum(data, object->status)) != 0 ||
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
            (ret = hlp_setObjectCount(object->dataValue.size, data)) != 0 ||
            (ret = bb_set(data, object->dataValue.data, ba_getByteCount(object->dataValue.size))) != 0)
        {
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */
#ifndef DLMS_IGNORE_CREDIT
int cosem_getCredit(
    gxValueEventArg *e)
{
    gxCredit *object = (gxCredit *)e->target;
    int ret = 0;
    if (e->index == 2)
    {
        ret = cosem_setInt32(e->value.byteArr, object->currentCreditAmount);
    }
    else if (e->index == 3)
    {
        ret = cosem_setEnum(e->value.byteArr, object->type);
    }
    else if (e->index == 4)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->priority);
    }
    else if (e->index == 5)
    {
        ret = cosem_setInt32(e->value.byteArr, object->warningThreshold);
    }
    else if (e->index == 6)
    {
        ret = cosem_setInt32(e->value.byteArr, object->limit);
    }
    else if (e->index == 7)
    {
        ret = GX_WRITE_MASK(e->value.byteArr, object, creditConfiguration, creditBits, 5);
    }
    else if (e->index == 8)
    {
        ret = cosem_setEnum(e->value.byteArr, object->status);
    }
    else if (e->index == 9)
    {
        ret = cosem_setInt32(e->value.byteArr, object->presetCreditAmount);
    }
    else if (e->index == 10)
    {
        ret = cosem_setInt32(e->value.byteArr, object->creditAvailableThreshold);
    }
    else if (e->index == 11)
    {
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &object->period);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_ACCOUNT
int cosem_getAccount(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    unsigned char *it;
    gxCreditChargeConfiguration *ccc;
    gxTokenGatewayConfiguration *gwc;
    gxAccount *object = (gxAccount *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if (e->index == 2)
    {
        if ((ret = cosem_setStructure(data, 2)) != 0 ||
            /*payment mode */
            (ret = cosem_setEnum(data, object->paymentMode & 0x3)) != 0 ||
            /*account status */
            (ret = cosem_setEnum(data, object->accountStatus & 0x3)) != 0)
        {
        }
    }
    else if (e->index == 3)
    {
        ret = cosem_setUInt8(e->value.byteArr, object->currentCreditInUse);
    }
    else if (e->index == 4)
    {
        ret = GX_WRITE_MASK(e->value.byteArr, object, currentCreditStatus, statusBits, 7);
    }
    else if (e->index == 5)
    {
        ret = cosem_setInt32(e->value.byteArr, object->availableCredit);
    }
    else if (e->index == 6)
    {
        ret = cosem_setInt32(e->value.byteArr, object->amountToClear);
    }
    else if (e->index == 7)
    {
        ret = cosem_setInt32(e->value.byteArr, object->clearanceThreshold);
    }
    else if (e->index == 8)
    {
        ret = cosem_setInt32(e->value.byteArr, object->aggregatedDebt);
    }
    else if (e->index == 9)
    {
        if ((ret = cosem_setArray(data, object->creditReferences.size)) == 0)
        {
            for (pos = 0; pos != object->creditReferences.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->creditReferences, pos, (void **)&it, 6)) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->creditReferences, pos, (void **)&it)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setOctetString2(data, it, 6)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 10)
    {
        if ((ret = cosem_setArray(data, object->chargeReferences.size)) == 0)
        {
            for (pos = 0; pos != object->chargeReferences.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->chargeReferences, pos, (void **)&it, 6)) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->chargeReferences, pos, (void **)&it)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setOctetString2(data, it, 6)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 11)
    {
        if ((ret = cosem_setArray(data, object->creditChargeConfigurations.size)) == 0)
        {
            for (pos = 0; pos != object->creditChargeConfigurations.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->creditChargeConfigurations, pos, (void **)&ccc, sizeof(gxCreditChargeConfiguration))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->creditChargeConfigurations, pos, (void **)&ccc)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(data, 3)) != 0 ||
                    /*credit reference */
                    (ret = cosem_setOctetString2(data, ccc->creditReference, 6)) != 0 ||
                    /*charge reference */
                    (ret = cosem_setOctetString2(data, ccc->chargeReference, 6)) != 0 ||
                    /*collection configuration */
                    (ret = GX_WRITE_MASK(data, ccc, collectionConfiguration, collectionBits, 3)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 12)
    {
        if ((ret = cosem_setArray(data, object->tokenGatewayConfigurations.size)) == 0)
        {
            for (pos = 0; pos != object->tokenGatewayConfigurations.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->tokenGatewayConfigurations, pos, (void **)&gwc, sizeof(gxTokenGatewayConfiguration))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->tokenGatewayConfigurations, pos, (void **)&gwc)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(data, 2)) != 0 ||
                    /*credit reference */
                    (ret = cosem_setOctetString2(data, gwc->creditReference, 6)) != 0 ||
                    /*token proportion */
                    (ret = cosem_setUInt8(data, gwc->tokenProportion)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (e->index == 13)
    {
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &object->accountActivationTime);
    }
    else if (e->index == 14)
    {
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &object->accountClosureTime);
    }
    else if (e->index == 15)
    {
        if ((ret = cosem_setStructure(data, 3)) != 0 ||
            /*Name */
            (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRING_UTF8)) != 0)
        {
            return ret;
        }
#ifndef DLMS_IGNORE_MALLOC
        if ((ret = hlp_setObjectCount(object->currency.name.size, data)) != 0 ||
            (ret = bb_set(data, object->currency.name.data, object->currency.name.size)) != 0)
        {
            return ret;
        }
#else
        if ((ret = hlp_setObjectCount(object->currency.name.size, data)) != 0 ||
            (ret = bb_set(data, (unsigned char *)object->currency.name.value, object->currency.name.size)) != 0)
        {
            return ret;
        }
#endif /*DLMS_IGNORE_MALLOC */
        /*scale */
        if ((ret = cosem_setInt8(data, object->currency.scale)) != 0 ||
            /*unit */
            (ret = cosem_setEnum(data, object->currency.unit)) != 0)
        {
            return ret;
        }
    }
    else if (e->index == 16)
    {
        ret = cosem_setInt32(e->value.byteArr, object->lowCreditThreshold);
    }
    else if (e->index == 17)
    {
        ret = cosem_setInt32(e->value.byteArr, object->nextCreditAvailableThreshold);
    }
    else if (e->index == 18)
    {
        ret = cosem_setUInt16(e->value.byteArr, object->maxProvision);
    }
    else if (e->index == 19)
    {
        ret = cosem_setInt32(e->value.byteArr, object->maxProvisionPeriod);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ACCOUNT */

#ifndef DLMS_IGNORE_COMPACT_DATA

/*Convert compact data buffer to array of values. */
int compactData_getValues(
    dlmsSettings *settings,
    gxByteBuffer *templateDescription,
    gxByteBuffer *buffer,
    variantArray *values)
{
    int ret;
    gxDataInfo info;
    dlmsVARIANT tmp;
    gxByteBuffer data;
    /*If templateDescription or buffer is not given. */
    (void)settings;
    if (values == NULL || bb_size(templateDescription) == 0 || bb_size(buffer) == 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    va_clear(values);
    BYTE_BUFFER_INIT(&data);
    bb_set(&data, templateDescription->data, templateDescription->size);
    hlp_setObjectCount(buffer->size, &data);
    bb_set(&data, buffer->data, buffer->size);
    var_init(&tmp);
    di_init(&info);
    info.type = DLMS_DATA_TYPE_COMPACT_ARRAY;
    if ((ret = dlms_getData(&data, &info, &tmp)) == 0 && tmp.Arr != NULL)
    {
        va_attach2(values, tmp.Arr);
    }
    var_clear(&tmp);
    bb_clear(&data);
    return ret;
}

int cosem_getCompactData(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    gxCompactData *object = (gxCompactData *)e->target;
    int ret = 0;
    if (object->base.version > DLMS_COMPACT_DATA_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (e->index)
    {
    case 2:
        if (object->captureMethod == DLMS_CAPTURE_METHOD_IMPLICIT)
        {
#ifndef DLMS_IGNORE_SERVER
            if (object->captureObjects.size != 0)
            {
                /*Some meters implment only template description and not capture objects. */
                /*Then the buffer must update in svr_preRead. */
                ret = cosem_captureCompactData(settings, object);
            }
#endif /*DLMS_IGNORE_SERVER */
        }
        if (ret == 0)
        {
            ret = cosem_setOctetString(e->value.byteArr, &object->buffer);
        }
        break;
    case 3:
        ret = getColumns(settings, &object->captureObjects, e->value.byteArr, e);
        break;
    case 4:
        ret = cosem_setUInt8(e->value.byteArr, object->templateId);
        break;
    case 5:
        ret = cosem_setOctetString(e->value.byteArr, &object->templateDescription);
        break;
    case 6:
        ret = cosem_setEnum(e->value.byteArr, object->captureMethod);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_COAP_SETUP
int cosem_getCoAPSetup(gxValueEventArg *e)
{
    gxCoAPSetup *object = (gxCoAPSetup *)e->target;
    switch (e->index)
    {
    case 2:
        return cosem_setOctetString2(e->value.byteArr, object->udpReference, 6);
    case 3:
        return cosem_setUInt16(e->value.byteArr, object->ackTimeout);
    case 4:
        return cosem_setUInt16(e->value.byteArr, object->ackRandomFactor);
    case 5:
        return cosem_setUInt16(e->value.byteArr, object->maxRetransmit);
    case 6:
        return cosem_setUInt16(e->value.byteArr, object->nStart);
    case 7:
        return cosem_setUInt16(e->value.byteArr, object->delayAckTimeout);
    case 8:
        return cosem_setUInt16(e->value.byteArr, object->exponentialBackOff);
    case 9:
        return cosem_setUInt16(e->value.byteArr, object->probingRate);
    case 10:
        return cosem_setOctetString2(e->value.byteArr, object->coAPUriPath.data, object->coAPUriPath.size);
    case 11:
        return cosem_setEnum(e->value.byteArr, object->transportMode);
    case 12:
        return cosem_setVariant(e->value.byteArr, &object->wrapperVersion);
    case 13:
        return cosem_setUInt8(e->value.byteArr, object->tokenLength);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
int cosem_getCoAPDiagnostic(gxValueEventArg *e)
{
    gxCoAPDiagnostic *object = (gxCoAPDiagnostic *)e->target;
    int ret = 0;
    switch (e->index)
    {
    case 2:
        if ((ret = cosem_setStructure(e->value.byteArr, 10)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.tx)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.rx)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.txResend)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.txReset)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.rxReset)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.txAck)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.rxAck)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.rxDrop)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.txNonPiggybacked)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->messagesCounter.maxRtxExceeded)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_setStructure(e->value.byteArr, 8)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.rxRequests)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.txRequests)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.rxResponse)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.txResponse)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.txClientError)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.rxClientError)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.txServerError)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->requestResponseCounter.rxServerError)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_setStructure(e->value.byteArr, 3)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->btCounter.blockWiseTransferStarted)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->btCounter.blockWiseTransferCompleted)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(e->value.byteArr, object->btCounter.blockWiseTransferTimeout)) != 0)
        {
            return ret;
        }
        return 0;
    case 5:
        if ((ret = cosem_setStructure(e->value.byteArr, 2)) == 0 && (ret = cosem_setUInt8(e->value.byteArr, object->captureTime.attributeId)) == 0)
        {
            ret = cosem_setDateTime(e->value.byteArr, &object->captureTime.timeStamp);
        }
        return ret;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif
#ifndef DLMS_IGNORE_SMTP_SETUP
int cosem_getSmtpSetup(gxValueEventArg *e)
{
    gxSmtpSetup *object = (gxSmtpSetup *)e->target;
    switch (e->index)
    {
    case 2:
        return cosem_setUInt16(e->value.byteArr, object->serverPort);
    case 3:
        return cosem_setOctetString2(e->value.byteArr, object->userName.data, object->userName.size);
    case 4:
        return cosem_setOctetString2(e->value.byteArr, object->loginPassword.data, object->loginPassword.size);
    case 5:
        return cosem_setOctetString2(e->value.byteArr, object->serverAddress.data, object->serverAddress.size);
    case 6:
        return cosem_setOctetString2(e->value.byteArr, object->senderAddress.data, object->senderAddress.size);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
int cosem_getMeasurementSampleSize(DLMS_DATA_TYPE type)
{
    switch (type)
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

static int cosem_getMeasurementWaveform(gxByteBuffer *bb, gxMeasurementDataMonitoring *object)
{
    int ret, width = cosem_getMeasurementSampleSize(object->waveformDataType);
    if (width == 0 || object->waveformData.size % width != 0)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_COMPACT_ARRAY)) != 0 ||
        (ret = bb_setUInt8(bb, (unsigned char)object->waveformDataType)) != 0 ||
        (ret = hlp_setObjectCount(object->waveformData.size, bb)) != 0 ||
        (ret = bb_set(bb, object->waveformData.data, object->waveformData.size)) != 0)
    {
    }
    return ret;
}

#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
static int cosem_getSensorManagerRawValueActions(gxByteBuffer *bb, gxArray *list)
{
    int ret;
    uint16_t pos;
    gxSensorActionSet *it;
    if ((ret = cosem_setArray(bb, list->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(list, pos, (void **)&it, sizeof(gxSensorActionSet))) != 0)
        {
            return ret;
        }
#else
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            return ret;
        }
#endif
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString2(bb, it->actionUp.logicalName, 6)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt16(bb, it->actionUp.scriptSelector)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString2(bb, it->actionDown.logicalName, 6)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt16(bb, it->actionDown.scriptSelector)) != 0)
        {
            return ret;
        }
    }
    return 0;
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
static int cosem_getSensorManagerProcessedValueActions(gxByteBuffer *bb, gxArray *list)
{
    int ret;
    uint16_t pos;
    gxSensorActionSet *it;
    if ((ret = cosem_setArray(bb, list->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(list, pos, (void **)&it, sizeof(gxSensorActionSet))) != 0)
        {
            return ret;
        }
#else
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            return ret;
        }
#endif
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString2(bb, it->actionUp.logicalName, 6)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt16(bb, it->actionUp.scriptSelector)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString2(bb, it->actionDown.logicalName, 6)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt16(bb, it->actionDown.scriptSelector)) != 0)
        {
            return ret;
        }
    }
    return 0;
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_ATTESTATION
static int cosem_getAttestationCertificates(gxByteBuffer *bb, gxArray *list)
{
    int ret;
    uint16_t pos;
    gxAttestationCertificate *it;
    if ((ret = cosem_setArray(bb, list->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != list->size; ++pos)
    {
#ifdef DLMS_IGNORE_MALLOC
        if ((ret = arr_getByIndex(list, pos, (void **)&it, sizeof(gxAttestationCertificate))) != 0)
        {
            return ret;
        }
#else
        if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0)
        {
            return ret;
        }
#endif
        if ((ret = cosem_setStructure(bb, 4)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setEnum(bb, it->certificateEntity)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString(bb, &it->serialNumber)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString(bb, &it->issuer)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString(bb, &it->subject)) != 0)
        {
            return ret;
        }
    }
    return 0;
}

#endif /*DLMS_IGNORE_ATTESTATION */
#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
int cosem_getMeasurementDataMonitoring(gxValueEventArg *e)
{
    gxMeasurementDataMonitoring *it = (gxMeasurementDataMonitoring *)e->target;
    gxByteBuffer *bb = e->value.byteArr;
    int ret;
    switch (e->index)
    {
    case 2:
        if ((ret = cosem_getMeasurementWaveform(bb, it)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_setUInt64(bb, &it->triggerTime)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setEnum(bb, it->triggerSource.origin)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt16(bb, it->triggerSource.cause)) != 0)
        {
            return ret;
        }
        return 0;
    case 5:
        if ((ret = cosem_setEnum(bb, it->status)) != 0)
        {
            return ret;
        }
        return 0;
    case 6:
        if ((ret = cosem_setUInt32(bb, it->samplingRate)) != 0)
        {
            return ret;
        }
        return 0;
    case 7:
        if ((ret = cosem_setUInt32(bb, it->numberOfSamplesBeforeTrigger)) != 0)
        {
            return ret;
        }
        return 0;
    case 8:
        if ((ret = cosem_setUInt32(bb, it->numberOfSamplesAfterTrigger)) != 0)
        {
            return ret;
        }
        return 0;
    case 9:
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setInt8(bb, it->scaler)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setEnum(bb, it->unit)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
int cosem_getSensorManager(gxValueEventArg *e)
{
    gxSensorManager *it = (gxSensorManager *)e->target;
    gxByteBuffer *bb = e->value.byteArr;
    int ret;
    switch (e->index)
    {
    case 2:
        if ((ret = cosem_setOctetString(bb, &it->serialNumber)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_setOctetString(bb, &it->metrologicalIdentification)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_setEnum(bb, it->outputType)) != 0)
        {
            return ret;
        }
        return 0;
    case 5:
        if ((ret = cosem_setOctetString(bb, &it->adjustmentMethod)) != 0)
        {
            return ret;
        }
        return 0;
    case 6:
        if ((ret = cosem_setEnum(bb, it->sealingMethod)) != 0)
        {
            return ret;
        }
        return 0;
    case 7:
        if ((ret = cosem_setVariant(bb, &it->rawValue)) != 0)
        {
            return ret;
        }
        return 0;
    case 8:
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setInt8(bb, it->scaler)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setEnum(bb, it->unit)) != 0)
        {
            return ret;
        }
        return 0;
    case 9:
        if ((ret = cosem_setVariant(bb, &it->status)) != 0)
        {
            return ret;
        }
        return 0;
    case 10:
        if ((ret = cosem_setDateTime(bb, &it->captureTime)) != 0)
        {
            return ret;
        }
        return 0;
    case 11:
        if (it->rawValueThresholds.vt == DLMS_DATA_TYPE_NONE)
        {
            if ((ret = cosem_setArray(bb, 0)) != 0)
            {
                return ret;
            }
        }
        else
        {
            if ((ret = cosem_setVariant(bb, &it->rawValueThresholds)) != 0)
            {
                return ret;
            }
        }
        return 0;
    case 12:
        if ((ret = cosem_getSensorManagerRawValueActions(bb, &it->rawValueActions)) != 0)
        {
            return ret;
        }
        return 0;
    case 13:
        if ((ret = cosem_setStructure(bb, 3)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt16(bb, it->processedValue.objectType)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setOctetString2(bb, it->processedValue.logicalName, 6)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setInt8(bb, it->processedValue.attributeIndex)) != 0)
        {
            return ret;
        }
        return 0;
    case 14:
        if (it->processedValueThresholds.vt == DLMS_DATA_TYPE_NONE)
        {
            if ((ret = cosem_setArray(bb, 0)) != 0)
            {
                return ret;
            }
        }
        else
        {
            if ((ret = cosem_setVariant(bb, &it->processedValueThresholds)) != 0)
            {
                return ret;
            }
        }
        return 0;
    case 15:
        if ((ret = cosem_getSensorManagerProcessedValueActions(bb, &it->processedValueActions)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
int cosem_getIEC6205541Attributes(gxValueEventArg *e)
{
    gxIEC6205541Attributes *it = (gxIEC6205541Attributes *)e->target;
    gxByteBuffer *bb = e->value.byteArr;
    int ret;
    uint16_t pos;
    switch (e->index)
    {
    case 2:
        if ((ret = cosem_setStructure(bb, 3)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt32(bb, it->meterPan.issuerId)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt64(bb, &it->meterPan.decoderReferenceNumber)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt8(bb, it->meterPan.panCheckDigit)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_setString2(bb, &it->commodity)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_setArray(bb, (uint16_t)it->tokenCarrierTypes.size)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != it->tokenCarrierTypes.size; ++pos)
        {
            if ((ret = cosem_setUInt8(bb, it->tokenCarrierTypes.data[pos])) != 0)
            {
                return ret;
            }
        }
        return 0;
    case 5:
        if ((ret = cosem_setUInt8(bb, it->encryptionAlgorithm)) != 0)
        {
            return ret;
        }
        return 0;
    case 6:
        if ((ret = cosem_setUInt32(bb, it->supplyGroupCode)) != 0)
        {
            return ret;
        }
        return 0;
    case 7:
        if ((ret = cosem_setUInt8(bb, it->tariffIndex)) != 0)
        {
            return ret;
        }
        return 0;
    case 8:
        if ((ret = cosem_setUInt8(bb, it->keyRevisionNumber)) != 0)
        {
            return ret;
        }
        return 0;
    case 9:
        if ((ret = cosem_setUInt8(bb, it->keyType)) != 0)
        {
            return ret;
        }
        return 0;
    case 10:
        if ((ret = cosem_setUInt8(bb, it->keyExpiryNumber)) != 0)
        {
            return ret;
        }
        return 0;
    case 11:
        if ((ret = cosem_setUInt8(bb, it->kctSupported)) != 0)
        {
            return ret;
        }
        return 0;
    case 12:
        if ((ret = cosem_setString2(bb, &it->stsCertificate)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
int cosem_getAttestation(gxValueEventArg *e)
{
    gxAttestation *it = (gxAttestation *)e->target;
    gxByteBuffer *bb = e->value.byteArr;
    int ret;
    switch (e->index)
    {
    case 2:
        if ((ret = cosem_setOctetString(bb, &it->attestationToken)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_getAttestationCertificates(bb, &it->certificates)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = cosem_setOctetString(bb, &it->qualificationDeclaration)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
int cosem_getIsoIec14908Identification(gxValueEventArg *e)
{
    gxIsoIec14908Identification *object = (gxIsoIec14908Identification *)e->target;
    if (e->index < 2 || e->index > (6))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt8(e->value.byteArr, object->nodeId);
    case 3:
        return cosem_setUInt8(e->value.byteArr, object->subnetId);
    case 4:
        return cosem_setOctetString(e->value.byteArr, &object->domainId);
    case 5:
        return cosem_setOctetString(e->value.byteArr, &object->programId);
    case 6:
        return cosem_setOctetString(e->value.byteArr, &object->uniqueNodeId);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
int cosem_getIsoIec14908ProtocolSetup(gxValueEventArg *e)
{
    gxIsoIec14908ProtocolSetup *object = (gxIsoIec14908ProtocolSetup *)e->target;
    if (e->index < 2 || e->index > (2))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt16(e->value.byteArr, object->inactivityTimeout);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
int cosem_getIsoIec14908Status(gxValueEventArg *e)
{
    gxIsoIec14908Status *object = (gxIsoIec14908Status *)e->target;
    if (e->index < 2 || e->index > (11))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt16(e->value.byteArr, object->transmissionErrors);
    case 3:
        return cosem_setUInt16(e->value.byteArr, object->transmitTxFailure);
    case 4:
        return cosem_setUInt16(e->value.byteArr, object->transmitTxRetries);
    case 5:
        return cosem_setUInt16(e->value.byteArr, object->receiveTxFull);
    case 6:
        return cosem_setUInt16(e->value.byteArr, object->lostMessages);
    case 7:
        return cosem_setUInt16(e->value.byteArr, object->missedMessages);
    case 8:
        return cosem_setUInt16(e->value.byteArr, object->layer2Received);
    case 9:
        return cosem_setUInt16(e->value.byteArr, object->layer3Received);
    case 10:
        return cosem_setUInt32(e->value.byteArr, object->messagesReceived);
    case 11:
        return cosem_setUInt32(e->value.byteArr, object->messagesValidated);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
int cosem_getIsoIec14908Diagnostic(gxValueEventArg *e)
{
    gxIsoIec14908Diagnostic *object = (gxIsoIec14908Diagnostic *)e->target;
    if (e->index < 2 || e->index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setEnum(e->value.byteArr, object->plcSignalQualityStatus);
    case 3:
        return cosem_setEnum(e->value.byteArr, object->comModuleState);
    case 4:
        return cosem_setUInt8(e->value.byteArr, object->receivedMessageStatus);
    case 5:
        return cosem_setUInt16(e->value.byteArr, object->noReceiveBuffer);
    case 6:
        return cosem_setUInt16(e->value.byteArr, object->transmitNoData);
    case 7:
        return cosem_setUInt16(e->value.byteArr, object->backlogOverflows);
    case 8:
        return cosem_setUInt16(e->value.byteArr, object->lateAck);
    case 9:
        return cosem_setUInt16(e->value.byteArr, object->frequencyInvalid);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
int cosem_getHsplcMacSetup(gxValueEventArg *e)
{
    gxHsplcMacSetup *object = (gxHsplcMacSetup *)e->target;
    if (e->index < 2 || e->index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt64(e->value.byteArr, &object->groupId);
    case 3:
        return cosem_setUInt64(e->value.byteArr, &object->secondaryGroupId);
    case 4:
        return cosem_setUInt64(e->value.byteArr, &object->stationId);
    case 5:
        return cosem_setUInt64(e->value.byteArr, &object->parentStationId);
    case 6:
        return cosem_setBoolean(e->value.byteArr, object->repeaterStatus);
    case 7:
        return cosem_setEnum(e->value.byteArr, object->encryptionMode);
    case 8:
        return cosem_setOctetString(e->value.byteArr, &object->initialEncryptionKey);
    case 9:
        return cosem_setBoolean(e->value.byteArr, object->rtsCts);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
int cosem_getHsplcCpasSetup(gxValueEventArg *e)
{
    gxHsplcCpasSetup *object = (gxHsplcCpasSetup *)e->target;
    if (e->index < 2 || e->index > (4))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt64(e->value.byteArr, &object->cpasAddress);
    case 3:
        return cosem_setUInt16(e->value.byteArr, object->cpasEtherType);
    case 4:
        return cosem_setUInt64(e->value.byteArr, &object->masterStationCpasAddress);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
int cosem_getHsplcIpSsasSetup(gxValueEventArg *e)
{
    gxHsplcIpSsasSetup *object = (gxHsplcIpSsasSetup *)e->target;
    if (e->index < 2 || e->index > (3))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setEnum(e->value.byteArr, object->ipHeaderCompType);
    case 3:
        return cosem_setUInt16(e->value.byteArr, object->ipAliveTime);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
int cosem_getHsplcHdlcSsasSetup(gxValueEventArg *e)
{
    gxHsplcHdlcSsasSetup *object = (gxHsplcHdlcSsasSetup *)e->target;
    if (e->index < 2 || e->index > (2))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt64(e->value.byteArr, &object->masterStationId);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
int cosem_getG3PlcHybridRfMacLayerCounters(gxValueEventArg *e)
{
    gxG3PlcHybridRfMacLayerCounters *object = (gxG3PlcHybridRfMacLayerCounters *)e->target;
    if (e->index < 2 || e->index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt32(e->value.byteArr, object->macRetryCountRf);
    case 3:
        return cosem_setUInt32(e->value.byteArr, object->macMultipleRetryCountRf);
    case 4:
        return cosem_setUInt32(e->value.byteArr, object->macTxFailCountRf);
    case 5:
        return cosem_setUInt32(e->value.byteArr, object->macTxSuccessCountRf);
    case 6:
        return cosem_setUInt32(e->value.byteArr, object->macFcsErrorCountRf);
    case 7:
        return cosem_setUInt32(e->value.byteArr, object->macSecurityFailureCountRf);
    case 8:
        return cosem_setUInt32(e->value.byteArr, object->macDuplicateFrameCountRf);
    case 9:
        return cosem_setUInt32(e->value.byteArr, object->macRxSuccessCountRf);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
int plc_encodeG3PlcHybridRfMacSetup8(gxG3PlcHybridRfMacSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address)
{
    int ret = 0;
    uint16_t pos, count = 0;
    gxHybridRfPosEntry *row;
    for (pos = 0; pos != object->macPosTableRf.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->macPosTableRf, pos, (void **)&row, sizeof(gxHybridRfPosEntry))) != 0)
        {
            return ret;
        }
        if (!filter || row->shortAddress == address)
        {
            ++count;
        }
    }
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_ARRAY)) != 0 || (ret = hlp_setObjectCount(count, bb)) != 0)
    {
        return ret;
    }
    for (pos = 0; !ret && pos != object->macPosTableRf.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->macPosTableRf, pos, (void **)&row, sizeof(gxHybridRfPosEntry))) != 0)
        {
            break;
        }
        if (filter && row->shortAddress != address)
        {
            continue;
        }
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRUCTURE)) != 0 || (ret = hlp_setObjectCount(object->base.version == 0 ? 7 : 12, bb)) != 0)
        {
            break;
        }
        if (!ret)
        {
            ret = cosem_setUInt16(bb, row->shortAddress);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->forwardLqi);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->reverseLqi);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->dutyCycle);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->forwardTxPowerOffset);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->reverseTxPowerOffset);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->posValidTime);
        }
        if (object->base.version != 0)
        {
            if (!ret)
            {
                ret = cosem_setUInt16(bb, row->slotNumber);
            }
        }
        if (object->base.version != 0)
        {
            if (!ret)
            {
                ret = cosem_setUInt8(bb, row->offset);
            }
        }
        if (object->base.version != 0)
        {
            if (!ret)
            {
                ret = cosem_setUInt8(bb, row->clockDrift);
            }
        }
        if (object->base.version != 0)
        {
            if (!ret)
            {
                ret = cosem_setUInt8(bb, row->timingAccuracy);
            }
        }
        if (object->base.version != 0)
        {
            if (!ret)
            {
                ret = cosem_setUInt8(bb, row->reverseLqiValidTime);
            }
        }
    }
    (void)address;
    return ret;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
static int plc_writeBitsG3PlcHybridRfMacSetup(gxByteBuffer *bb, bitArray *value)
{
    int ret;
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_BIT_STRING)) != 0 || (ret = hlp_setObjectCount(value->size, bb)) != 0)
    {
        return ret;
    }
    return bb_set(bb, value->data, (value->size + 7) / 8);
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
int cosem_getG3PlcHybridRfMacSetup(gxValueEventArg *e)
{
    gxG3PlcHybridRfMacSetup *object = (gxG3PlcHybridRfMacSetup *)e->target;
    if (e->index < 2 || e->index > (object->base.version == 0 ? 15 : 38))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return cosem_setUInt8(e->value.byteArr, object->macMaxBeRf);
    case 3:
        return cosem_setUInt8(e->value.byteArr, object->macMaxCsmaBackoffsRf);
    case 4:
        return cosem_setUInt8(e->value.byteArr, object->macMaxFrameRetriesRf);
    case 5:
        return cosem_setUInt8(e->value.byteArr, object->macMinBeRf);
    case 6:
        return cosem_setUInt32(e->value.byteArr, object->macFrameCounterRf);
    case 7:
        return object->base.version == 0 ? cosem_setBitString(e->value.byteArr, object->macDuplicateDetectionTtlRf, 8) : cosem_setUInt8(e->value.byteArr, object->macDuplicateDetectionTtlRf);
    case 8:
        return plc_encodeG3PlcHybridRfMacSetup8(object, e->value.byteArr, 0, 0);
    case 9:
        return cosem_setUInt8(e->value.byteArr, object->macOperatingModeRf);
    case 10:
        return cosem_setUInt16(e->value.byteArr, object->macChannelNumberRf);
    case 11:
        return cosem_setUInt8(e->value.byteArr, object->macDutyCycleUsageRf);
    case 12:
        return cosem_setUInt16(e->value.byteArr, object->macDutyCyclePeriodRf);
    case 13:
        return cosem_setUInt16(e->value.byteArr, object->macDutyCycleLimitRf);
    case 14:
        return cosem_setUInt8(e->value.byteArr, object->macDutyCycleThresholdRf);
    case 15:
        return cosem_setBoolean(e->value.byteArr, object->macDisablePhyRf);
    case 16:
        return cosem_setEnum(e->value.byteArr, object->macFrequencyBandRf);
    case 17:
        return cosem_setUInt8(e->value.byteArr, object->macTransmitAttenRf);
    case 18:
        return cosem_setUInt8(e->value.byteArr, object->macAdaptivePowerStepRf);
    case 19:
        return cosem_setUInt8(e->value.byteArr, object->macAdaptivePowerHighBoundRf);
    case 20:
        return cosem_setUInt8(e->value.byteArr, object->macAdaptivePowerLowBoundRf);
    case 21:
        return cosem_setUInt16(e->value.byteArr, object->macPosRecentEntriesRf);
    case 22:
        return cosem_setBoolean(e->value.byteArr, object->macHoppingEnabledRf);
    case 23:
        return cosem_setUInt16(e->value.byteArr, object->macBroadcastIntervalDurationRf);
    case 24:
        return cosem_setUInt8(e->value.byteArr, object->macBroadcastSlotDurationRf);
    case 25:
        return cosem_setUInt8(e->value.byteArr, object->macUnicastSlotDurationRf);
    case 26:
        return plc_writeBitsG3PlcHybridRfMacSetup(e->value.byteArr, &object->macExtendedBitmapRf);
    case 27:
        return cosem_setUInt16(e->value.byteArr, object->macBeaconRandomizationWindowLengthRf);
    case 28:
        return cosem_setUInt8(e->value.byteArr, object->macAdditionalChannelScanTimeRf);
    case 29:
        return cosem_setUInt8(e->value.byteArr, object->macMaxCcaAttemptsRetriesRf);
    case 30:
        return cosem_setUInt16(e->value.byteArr, object->macMinInterTxIntervalRf);
    case 31:
        return cosem_setUInt16(e->value.byteArr, object->macInitialRetryTimeRf);
    case 32:
        return cosem_setUInt16(e->value.byteArr, object->macMaximumRetryTimeRf);
    case 33:
        return cosem_setUInt8(e->value.byteArr, object->macMaxClockDriftRf);
    case 34:
        return cosem_setUInt16(e->value.byteArr, object->macFhUnicastScheduleAddressRf);
    case 35:
        return cosem_setUInt16(e->value.byteArr, object->macFhUnicastSlotNumberRf);
    case 36:
        return cosem_setUInt8(e->value.byteArr, object->macFhUnicastOffsetRf);
    case 37:
        return cosem_setUInt8(e->value.byteArr, object->macMinGuardTimeRf);
    case 38:
        return cosem_setUInt8(e->value.byteArr, object->macMaxBcastResyncWaitUnitRf);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
int plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup2(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address)
{
    int ret = 0;
    uint16_t pos, count = 0;
    gxHybridRoutingTable *row;
    for (pos = 0; pos != object->adpRoutingTable.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable))) != 0)
        {
            return ret;
        }
        if (!filter)
        {
            ++count;
        }
    }
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_ARRAY)) != 0 || (ret = hlp_setObjectCount(count, bb)) != 0)
    {
        return ret;
    }
    for (pos = 0; !ret && pos != object->adpRoutingTable.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable))) != 0)
        {
            break;
        }
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRUCTURE)) != 0 || (ret = hlp_setObjectCount(object->base.version == 0 ? 7 : 8, bb)) != 0)
        {
            break;
        }
        if (!ret)
        {
            ret = cosem_setUInt16(bb, row->destinationAddress);
        }
        if (!ret)
        {
            ret = cosem_setUInt16(bb, row->nextHopAddress);
        }
        if (!ret)
        {
            ret = cosem_setUInt16(bb, row->routeCost);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->hopCount);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->weakLinkCount);
        }
        if (!ret)
        {
            ret = cosem_setUInt16(bb, row->validTime);
        }
        if (!ret)
        {
            ret = cosem_setEnum(bb, row->mediaType);
        }
        if (object->base.version != 0)
        {
            if (!ret)
            {
                ret = cosem_setBoolean(bb, row->isRouter);
            }
        }
    }
    (void)address;
    return ret;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
int plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup3(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address)
{
    int ret = 0;
    uint16_t pos, count = 0;
    gxHybridBlacklistEntry *row;
    for (pos = 0; pos != object->adpBlacklistTable.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->adpBlacklistTable, pos, (void **)&row, sizeof(gxHybridBlacklistEntry))) != 0)
        {
            return ret;
        }
        if (!filter)
        {
            ++count;
        }
    }
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_ARRAY)) != 0 || (ret = hlp_setObjectCount(count, bb)) != 0)
    {
        return ret;
    }
    for (pos = 0; !ret && pos != object->adpBlacklistTable.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->adpBlacklistTable, pos, (void **)&row, sizeof(gxHybridBlacklistEntry))) != 0)
        {
            break;
        }
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRUCTURE)) != 0 || (ret = hlp_setObjectCount(3, bb)) != 0)
        {
            break;
        }
        if (!ret)
        {
            ret = cosem_setUInt16(bb, row->blacklistedNeighbourAddress);
        }
        if (!ret)
        {
            ret = cosem_setUInt16(bb, row->validTime);
        }
        if (!ret)
        {
            ret = cosem_setEnum(bb, row->mediaType);
        }
    }
    (void)address;
    return ret;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
int plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup6(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, gxByteBuffer *bb, unsigned char filter, uint16_t address)
{
    int ret = 0;
    uint16_t pos, count = 0;
    gxHybridRoutingConfiguration *row;
    for (pos = 0; pos != object->adpRoutingConfigurationRf.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->adpRoutingConfigurationRf, pos, (void **)&row, sizeof(gxHybridRoutingConfiguration))) != 0)
        {
            return ret;
        }
        if (!filter)
        {
            ++count;
        }
    }
    if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_ARRAY)) != 0 || (ret = hlp_setObjectCount(count, bb)) != 0)
    {
        return ret;
    }
    for (pos = 0; !ret && pos != object->adpRoutingConfigurationRf.size; ++pos)
    {
        if ((ret = arr_getByIndex2(&object->adpRoutingConfigurationRf, pos, (void **)&row, sizeof(gxHybridRoutingConfiguration))) != 0)
        {
            break;
        }
        if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_STRUCTURE)) != 0 || (ret = hlp_setObjectCount(4, bb)) != 0)
        {
            break;
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->kq);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->kh);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->krt);
        }
        if (!ret)
        {
            ret = cosem_setUInt8(bb, row->kdc);
        }
    }
    (void)address;
    return ret;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
int cosem_getG3PlcHybrid6LoWPANAdaptationLayerSetup(gxValueEventArg *e)
{
    gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object = (gxG3PlcHybrid6LoWPANAdaptationLayerSetup *)e->target;
    if (e->index < 2 || e->index > (object->base.version == 0 ? 7 : 19))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (e->index)
    {
    case 2:
        return plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup2(object, e->value.byteArr, 0, 0);
    case 3:
        return plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup3(object, e->value.byteArr, 0, 0);
    case 4:
        return cosem_setUInt8(e->value.byteArr, object->adpLowLqiValueRf);
    case 5:
        return cosem_setUInt8(e->value.byteArr, object->adpHighLqiValueRf);
    case 6:
        return plc_encodeG3PlcHybrid6LoWPANAdaptationLayerSetup6(object, e->value.byteArr, 0, 0);
    case 7:
        return cosem_setBoolean(e->value.byteArr, object->adpUseBackupMedia);
    case 8:
        return cosem_setUInt8(e->value.byteArr, object->adpWeakLqiValueRf);
    case 9:
        return cosem_setUInt8(e->value.byteArr, object->adpTrickleLqiThresholdLowRf);
    case 10:
        return cosem_setUInt16(e->value.byteArr, object->adpDelayLowLqiRf);
    case 11:
        return cosem_setUInt16(e->value.byteArr, object->adpDelayHighLqiRf);
    case 12:
        return cosem_setUInt8(e->value.byteArr, object->adpRreqJitterLowLqiRf);
    case 13:
        return cosem_setUInt8(e->value.byteArr, object->adpRreqJitterHighLqiRf);
    case 14:
        return cosem_setUInt16(e->value.byteArr, object->adpClusterTrickleIRf);
    case 15:
        return cosem_setUInt8(e->value.byteArr, object->adpClusterTrickleKRf);
    case 16:
        return cosem_setUInt8(e->value.byteArr, object->adpClusterMinLqiRf);
    case 17:
        return cosem_setBoolean(e->value.byteArr, object->adpLastGasp);
    case 18:
        return cosem_setUInt8(e->value.byteArr, object->adpProbingInterval);
    case 19:
        return cosem_setUInt8(e->value.byteArr, object->adpTrickleLqiThresholdHighRf);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif

#if !defined(DLMS_IGNORE_WI_SUN_SETUP) || !defined(DLMS_IGNORE_WI_SUN_DIAGNOSTIC) || !defined(DLMS_IGNORE_RPL_DIAGNOSTIC) || !defined(DLMS_IGNORE_MPL_DIAGNOSTIC) || !defined(DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP) || !defined(DLMS_IGNORE_SCHC_LPWAN_SETUP) || !defined(DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC) || !defined(DLMS_IGNORE_LORA_WAN_SETUP) || !defined(DLMS_IGNORE_LORA_WAN_DIAGNOSTIC)

static int gxnet_skipDescription(gxByteBuffer *b, unsigned int depth)
{
    unsigned char t;
    uint16_t n, pos;
    int ret;
    if (depth > 32 || (ret = bb_getUInt8(b, &t)) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (t == 1)
    {
        if ((ret = bb_getUInt16(b, &n)) != 0)
        {
            return ret;
        }
        return gxnet_skipDescription(b, depth + 1);
    }
    if (t == 2)
    {
        if ((ret = hlp_getObjectCount2(b, &n)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != n; ++pos)
        {
            if ((ret = gxnet_skipDescription(b, depth + 1)) != 0)
            {
                return ret;
            }
        }
    }
    else if (t != 0 && t != 3 && t != 4 && t != 5 && t != 6 && t != 9 && t != 10 && t != 12 && t != 13 && t != 15 && t != 16 && t != 17 && t != 18 && t != 20 && t != 21 && t != 22 && t != 23 && t != 24 && t != 25 && t != 26 && t != 27)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return 0;
}
static int gxnet_skip(gxByteBuffer *b, unsigned int depth)
{
    unsigned char t;
    uint16_t n, pos;
    unsigned long len = 0;
    int ret;
    if (depth > 32 || (ret = bb_getUInt8(b, &t)) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (t)
    {
    case 0:
        break;
    case 1:
    case 2:
        if ((ret = hlp_getObjectCount2(b, &n)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != n; ++pos)
        {
            if ((ret = gxnet_skip(b, depth + 1)) != 0)
            {
                return ret;
            }
        }
        return 0;
    case 19:
        if ((ret = gxnet_skipDescription(b, depth + 1)) != 0)
        {
            return ret;
        }
        if ((ret = hlp_getObjectCount2(b, &n)) != 0)
        {
            return ret;
        }
        len = n;
        break;
    case 4:
        if ((ret = hlp_getObjectCount2(b, &n)) != 0)
        {
            return ret;
        }
        len = (n + 7ul) / 8;
        break;
    case 9:
    case 10:
    case 12:
        if ((ret = hlp_getObjectCount2(b, &n)) != 0)
        {
            return ret;
        }
        len = n;
        break;
    case 3:
    case 13:
    case 15:
    case 17:
    case 22:
    case 28:
    case 31:
        len = 1;
        break;
    case 16:
    case 18:
    case 29:
    case 32:
        len = 2;
        break;
    case 5:
    case 6:
    case 23:
    case 27:
    case 30:
    case 33:
        len = 4;
        break;
    case 20:
    case 21:
    case 24:
        len = 8;
        break;
    case 25:
        len = 12;
        break;
    case 26:
        len = 5;
        break;
    default:
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (len > bb_available(b))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    b->position += len;
    return 0;
}
static int gxnet_copy(gxByteBuffer *dest, gxByteBuffer *b, unsigned long start, unsigned long size, unsigned char apply)
{
    if (dest != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (size > bb_getCapacity(dest))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (bb_isAttached(dest) && size > bb_getCapacity(dest))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
        if (apply)
        {
            bb_empty(dest);
            return bb_set(dest, b->data + start, size);
        }
    }
    return 0;
}
static int gxnet_readBytes(gxByteBuffer *b, gxByteBuffer *dest, unsigned char type, unsigned char apply)
{
    int ret;
    unsigned char t;
    uint16_t n;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != type)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (n > b->size - b->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = gxnet_copy(dest, b, b->position, n, apply);
    b->position += n;
    return ret;
}
static int gxnet_readRaw(gxByteBuffer *b, gxByteBuffer *dest, unsigned char apply)
{
    unsigned long start = b->position;
    int ret = gxnet_skip(b, 0);
    if (ret == 0)
    {
        ret = gxnet_copy(dest, b, start, b->position - start, apply);
    }
    return ret;
}
static int gxnet_writeBits(gxByteBuffer *b, bitArray *value)
{
    int ret;
    if ((ret = bb_setUInt8(b, DLMS_DATA_TYPE_BIT_STRING)) != 0 || (ret = hlp_setObjectCount(value->size, b)) != 0)
    {
        return ret;
    }
    return bb_set(b, value->data, ba_getByteCount(value->size));
}
static int gxnet_readBits(gxByteBuffer *b, bitArray *dest, unsigned char apply)
{
    unsigned char t;
    uint16_t n;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_BIT_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (ba_getByteCount(n) > b->size - b->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (dest != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > ba_getCapacity(dest))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (ba_isAttached(dest) && n > ba_getCapacity(dest))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
        if (apply && (ret = ba_copy(dest, b->data + b->position, n)) != 0)
        {
            return ret;
        }
    }
    b->position += ba_getByteCount(n);
    return 0;
}
static int gxnet_readVersion(gxByteBuffer *b, gxNetworkVersion *dest, unsigned char apply)
{
    unsigned char t;
    int ret;
    if (b->position == b->size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    t = b->data[b->position];
    if (t != DLMS_DATA_TYPE_OCTET_STRING && t != DLMS_DATA_TYPE_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    ret = gxnet_readBytes(b, dest == NULL ? NULL : &dest->value, t, apply);
    if (ret == 0 && apply)
    {
        dest->type = t;
    }
    return ret;
}
static int gxnet_writeVersion(gxByteBuffer *b, gxNetworkVersion *value)
{
    int ret;
    unsigned char t = value->type == 0 ? DLMS_DATA_TYPE_OCTET_STRING : value->type;
    if (t != DLMS_DATA_TYPE_OCTET_STRING && t != DLMS_DATA_TYPE_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = bb_setUInt8(b, t)) != 0 || (ret = hlp_setObjectCount(value->value.size, b)) != 0)
    {
        return ret;
    }
    return bb_set(b, value->value.data, value->value.size);
}

#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
static int gxnet_writeWiSunChannelPlan(gxByteBuffer *b, gxWiSunChannelPlan *object);
static int gxnet_readWiSunChannelPlan(gxByteBuffer *b, gxWiSunChannelPlan *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
static int gxnet_writeWiSunChannelRange(gxByteBuffer *b, gxWiSunChannelRange *object);
static int gxnet_readWiSunChannelRange(gxByteBuffer *b, gxWiSunChannelRange *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
static int gxnet_writeWiSunExcludedChannels(gxByteBuffer *b, gxWiSunExcludedChannels *object);
static int gxnet_readWiSunExcludedChannels(gxByteBuffer *b, gxWiSunExcludedChannels *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
static int gxnet_writeWiSunChannelExclusions(gxByteBuffer *b, gxWiSunChannelExclusions *object);
static int gxnet_readWiSunChannelExclusions(gxByteBuffer *b, gxWiSunChannelExclusions *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
static int gxnet_writeWiSunInterface(gxByteBuffer *b, gxWiSunInterface *object);
static int gxnet_readWiSunInterface(gxByteBuffer *b, gxWiSunInterface *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
static int gxnet_writeWiSunNeighbour(gxByteBuffer *b, gxWiSunNeighbour *object);
static int gxnet_readWiSunNeighbour(gxByteBuffer *b, gxWiSunNeighbour *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
static int gxnet_writeWiSunTransmission(gxByteBuffer *b, gxWiSunTransmission *object);
static int gxnet_readWiSunTransmission(gxByteBuffer *b, gxWiSunTransmission *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
static int gxnet_writeSchcFieldDescriptor(gxByteBuffer *b, gxSchcFieldDescriptor *object);
static int gxnet_readSchcFieldDescriptor(gxByteBuffer *b, gxSchcFieldDescriptor *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
static int gxnet_writeSchcCompressionRule(gxByteBuffer *b, gxSchcCompressionRule *object);
static int gxnet_readSchcCompressionRule(gxByteBuffer *b, gxSchcCompressionRule *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
static int gxnet_writeSchcFragmentationRule(gxByteBuffer *b, gxSchcFragmentationRule *object);
static int gxnet_readSchcFragmentationRule(gxByteBuffer *b, gxSchcFragmentationRule *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
static int gxnet_writeSchcFragmentationParameters(gxByteBuffer *b, gxSchcFragmentationParameters *object);
static int gxnet_readSchcFragmentationParameters(gxByteBuffer *b, gxSchcFragmentationParameters *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
static int gxnet_writeLoRaWanDeviceOperation(gxByteBuffer *b, gxLoRaWanDeviceOperation *object);
static int gxnet_readLoRaWanDeviceOperation(gxByteBuffer *b, gxLoRaWanDeviceOperation *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
static int gxnet_writeLoRaWanModemVersions(gxByteBuffer *b, gxLoRaWanModemVersions *object);
static int gxnet_readLoRaWanModemVersions(gxByteBuffer *b, gxLoRaWanModemVersions *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
static int gxnet_writeLoRaWanMulticastParameters(gxByteBuffer *b, gxLoRaWanMulticastParameters *object);
static int gxnet_readLoRaWanMulticastParameters(gxByteBuffer *b, gxLoRaWanMulticastParameters *object, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP

static int gxnet_writeArrayWiSunChannelRange(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArrayWiSunChannelRange(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeArrayWiSunInterface(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArrayWiSunInterface(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeArrayWiSunNeighbour(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArrayWiSunNeighbour(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeArrayWiSunTransmission(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArrayWiSunTransmission(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeArraySchcFieldDescriptor(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArraySchcFieldDescriptor(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeArraySchcFragmentationRule(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArraySchcFragmentationRule(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeArraySchcCompressionRule(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArraySchcCompressionRule(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP

static int gxnet_writeArrayLoRaWanMulticastParameters(gxByteBuffer *b, gxArray *arr);
static int gxnet_readArrayLoRaWanMulticastParameters(gxByteBuffer *b, gxArray *arr, unsigned char apply);
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP

static int gxnet_writeWiSunChannelPlan(gxByteBuffer *b, gxWiSunChannelPlan *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 2)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->regulatoryDomainIdentifier)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->operatingClassDesignator)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readWiSunChannelPlan(gxByteBuffer *b, gxWiSunChannelPlan *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 2)) != 0)
    {
        return ret;
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->regulatoryDomainIdentifier = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->operatingClassDesignator = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP

static int gxnet_writeWiSunChannelRange(gxByteBuffer *b, gxWiSunChannelRange *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 2)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->startChannelNumber)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->endChannelNumber)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readWiSunChannelRange(gxByteBuffer *b, gxWiSunChannelRange *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 2)) != 0)
    {
        return ret;
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->startChannelNumber = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->endChannelNumber = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP

static int gxnet_writeWiSunExcludedChannels(gxByteBuffer *b, gxWiSunExcludedChannels *object)
{
    int ret;
    if (object->type == DLMS_DATA_TYPE_NONE)
    {
        return bb_setUInt8(b, DLMS_DATA_TYPE_NONE);
    }
    if (object->type == DLMS_DATA_TYPE_BIT_STRING)
    {
        return gxnet_writeBits(b, &object->mask);
    }
    if (object->type != DLMS_DATA_TYPE_STRUCTURE || object->ranges.size > 127)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = cosem_setStructure(b, 2)) != 0 || (ret = cosem_setInt8(b, (signed char)object->ranges.size)) != 0)
    {
        return ret;
    }
    return gxnet_writeArrayWiSunChannelRange(b, &object->ranges);
}
static int gxnet_readWiSunExcludedChannels(gxByteBuffer *b, gxWiSunExcludedChannels *object, unsigned char apply)
{
    int ret = 0;
    signed char count;
    unsigned char t;
    unsigned long pos;
    if (b->position == b->size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    t = b->data[b->position];
    if (t == DLMS_DATA_TYPE_NONE)
    {
        ++b->position;
    }
    else if (t == DLMS_DATA_TYPE_BIT_STRING)
    {
        ret = gxnet_readBits(b, object == NULL ? NULL : &object->mask, apply);
    }
    else if (t == DLMS_DATA_TYPE_STRUCTURE)
    {
        if ((ret = cosem_checkStructure(b, 2)) != 0 || (ret = cosem_getInt8(b, &count)) != 0)
        {
            return ret;
        }
        pos = b->position;
        ret = gxnet_readArrayWiSunChannelRange(b, object == NULL ? NULL : &object->ranges, apply);
        if (ret == 0)
        {
            uint16_t n;
            gxByteBuffer tmp = *b;
            tmp.position = pos + 1;
            if ((ret = hlp_getObjectCount2(&tmp, &n)) != 0 || count < 0 || n != (uint16_t)count)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
        }
    }
    else
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (ret == 0 && apply)
    {
        object->type = t;
    }
    return ret;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP

static int gxnet_writeWiSunChannelExclusions(gxByteBuffer *b, gxWiSunChannelExclusions *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 2)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->numberOfChannels)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_writeBits(b, &object->excludedChannels)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readWiSunChannelExclusions(gxByteBuffer *b, gxWiSunChannelExclusions *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 2)) != 0)
    {
        return ret;
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->numberOfChannels = v;
        }
    }
    if ((ret = gxnet_readBits(b, (object == NULL ? NULL : &object->excludedChannels), apply)) != 0)
    {
        return ret;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP

int gxnet_getWiSunSetup(gxWiSunSetup *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setOctetString(b, &object->networkName);
    case 3:
        return cosem_setEnum(b, object->routingMethod);
    case 4:
        return cosem_setUInt16(b, object->panId);
    case 5:
        return cosem_setUInt8(b, object->discoveryMinimumInterval);
    case 6:
        return cosem_setUInt8(b, object->discoveryMaximumInterval);
    case 7:
        return cosem_setUInt8(b, object->dataMessageMinimumInterval);
    case 8:
        return cosem_setUInt8(b, object->dataMessageMaximumInterval);
    case 9:
        return cosem_setUInt8(b, object->defaultDioIntervalMinimum);
    case 10:
        return cosem_setUInt8(b, object->defaultDioIntervalDoublings);
    case 11:
        return gxnet_writeWiSunChannelPlan(b, &object->channelPlan);
    case 12:
        return cosem_setEnum(b, object->channelFunction);
    case 13:
        return gxnet_writeWiSunExcludedChannels(b, &object->excludedChannels);
    case 14:
        return cosem_setEnum(b, object->joinState);
    case 15:
        return gxnet_writeWiSunChannelExclusions(b, &object->regulatoryChannelExclusions);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readWiSunSetup(gxByteBuffer *b, gxWiSunSetup *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
        if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->networkName), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->routingMethod = v;
        }
    }
        return 0;
    case 4:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->panId = v;
        }
    }
        return 0;
    case 5:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->discoveryMinimumInterval = v;
        }
    }
        return 0;
    case 6:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->discoveryMaximumInterval = v;
        }
    }
        return 0;
    case 7:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dataMessageMinimumInterval = v;
        }
    }
        return 0;
    case 8:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dataMessageMaximumInterval = v;
        }
    }
        return 0;
    case 9:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->defaultDioIntervalMinimum = v;
        }
    }
        return 0;
    case 10:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->defaultDioIntervalDoublings = v;
        }
    }
        return 0;
    case 11:
        if ((ret = gxnet_readWiSunChannelPlan(b, (object == NULL ? NULL : &object->channelPlan), apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 12:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->channelFunction = v;
        }
    }
        return 0;
    case 13:
        if ((ret = gxnet_readWiSunExcludedChannels(b, (object == NULL ? NULL : &object->excludedChannels), apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 14:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->joinState = v;
        }
    }
        return 0;
    case 15:
        if ((ret = gxnet_readWiSunChannelExclusions(b, (object == NULL ? NULL : &object->regulatoryChannelExclusions), apply)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setWiSunSetup(gxWiSunSetup *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readWiSunSetup(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readWiSunSetup(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeWiSunInterface(gxByteBuffer *b, gxWiSunInterface *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 12)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setOctetString(b, &object->description)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setOctetString(b, &object->physicalAddress)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->inOctets)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->inUnicastPackets)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->inNonUnicastPackets)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->inErrors)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->inUnknownProtocols)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->outOctets)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->outUnicastPackets)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->outNonUnicastPackets)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->outErrors)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->outQueueLength)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readWiSunInterface(gxByteBuffer *b, gxWiSunInterface *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 12)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->description), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->physicalAddress), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
    {
        return ret;
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inOctets = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inUnicastPackets = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inNonUnicastPackets = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inErrors = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inUnknownProtocols = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->outOctets = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->outUnicastPackets = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->outNonUnicastPackets = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->outErrors = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->outQueueLength = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeWiSunNeighbour(gxByteBuffer *b, gxWiSunNeighbour *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 5)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setOctetString(b, &object->neighbourId)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->neighbourType)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->deviceRank)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->rssi)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->etxToParent)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readWiSunNeighbour(gxByteBuffer *b, gxWiSunNeighbour *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 5)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->neighbourId), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
    {
        return ret;
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->neighbourType = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->deviceRank = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->rssi = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->etxToParent = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeWiSunTransmission(gxByteBuffer *b, gxWiSunTransmission *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 4)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setOctetString(b, &object->neighbourId)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->numberOfReceptions)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->numberOfSuccessfulTransmissions)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->numberOfFailedTransmissions)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readWiSunTransmission(gxByteBuffer *b, gxWiSunTransmission *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 4)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->neighbourId), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
    {
        return ret;
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->numberOfReceptions = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->numberOfSuccessfulTransmissions = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->numberOfFailedTransmissions = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

int gxnet_getWiSunDiagnostic(gxWiSunDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setOctetString(b, &object->systemDescription);
    case 3:
        return cosem_setInt8(b, object->interfaceNumber);
    case 4:
        return gxnet_writeArrayWiSunInterface(b, &object->interfaceTable);
    case 5:
        return gxnet_writeArrayWiSunNeighbour(b, &object->neighbourTableInformation);
    case 6:
        return gxnet_writeArrayWiSunTransmission(b, &object->transmissionInformation);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readWiSunDiagnostic(gxByteBuffer *b, gxWiSunDiagnostic *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
        if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->systemDescription), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
    {
        signed char v;
        if ((ret = cosem_getInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->interfaceNumber = v;
        }
    }
        return 0;
    case 4:
        if ((ret = gxnet_readArrayWiSunInterface(b, (object == NULL ? NULL : &object->interfaceTable), apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 5:
        if ((ret = gxnet_readArrayWiSunNeighbour(b, (object == NULL ? NULL : &object->neighbourTableInformation), apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 6:
        if ((ret = gxnet_readArrayWiSunTransmission(b, (object == NULL ? NULL : &object->transmissionInformation), apply)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setWiSunDiagnostic(gxWiSunDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readWiSunDiagnostic(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readWiSunDiagnostic(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC

int gxnet_getRplDiagnostic(gxRplDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setUInt8(b, object->rplInstanceId);
    case 3:
        return cosem_setUInt8(b, object->dodagVersionNumber);
    case 4:
        return cosem_setInt16(b, object->dodagRank);
    case 5:
        return cosem_setBoolean(b, object->grounded);
    case 6:
        return cosem_setEnum(b, object->modeOfOperation);
    case 7:
        return cosem_setUInt8(b, object->dodagPreference);
    case 8:
        return cosem_setUInt8(b, object->dodagDestinationAdvertisementTriggerSequenceNumber);
    case 9:
        return cosem_setOctetString(b, &object->dodagId);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readRplDiagnostic(gxByteBuffer *b, gxRplDiagnostic *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->rplInstanceId = v;
        }
    }
        return 0;
    case 3:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dodagVersionNumber = v;
        }
    }
        return 0;
    case 4:
    {
        int16_t v;
        if ((ret = cosem_getInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dodagRank = v;
        }
    }
        return 0;
    case 5:
    {
        unsigned char v;
        if ((ret = cosem_getBoolean(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->grounded = v;
        }
    }
        return 0;
    case 6:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->modeOfOperation = v;
        }
    }
        return 0;
    case 7:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dodagPreference = v;
        }
    }
        return 0;
    case 8:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dodagDestinationAdvertisementTriggerSequenceNumber = v;
        }
    }
        return 0;
    case 9:
        if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->dodagId), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setRplDiagnostic(gxRplDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readRplDiagnostic(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readRplDiagnostic(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC

int gxnet_getMplDiagnostic(gxMplDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setBoolean(b, object->proactiveForwarding);
    case 3:
        return cosem_setUInt8(b, object->z);
    case 4:
        return cosem_setUInt8(b, object->timeUnit);
    case 5:
        return cosem_setUInt16(b, object->seedEntryLifetime);
    case 6:
        return cosem_setUInt8(b, object->dataMessageK);
    case 7:
        return cosem_setUInt16(b, object->dataMessageMinimumInterval);
    case 8:
        return cosem_setUInt8(b, object->dataMessageMaximumInterval);
    case 9:
        return cosem_setUInt16(b, object->dataMessageTimerExpirations);
    case 10:
        return cosem_setUInt8(b, object->controlMessageK);
    case 11:
        return cosem_setUInt16(b, object->controlMessageMinimumInterval);
    case 12:
        return cosem_setUInt8(b, object->controlMessageMaximumInterval);
    case 13:
        return cosem_setUInt16(b, object->controlMessageTimerExpirations);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readMplDiagnostic(gxByteBuffer *b, gxMplDiagnostic *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
    {
        unsigned char v;
        if ((ret = cosem_getBoolean(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->proactiveForwarding = v;
        }
    }
        return 0;
    case 3:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->z = v;
        }
    }
        return 0;
    case 4:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->timeUnit = v;
        }
    }
        return 0;
    case 5:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->seedEntryLifetime = v;
        }
    }
        return 0;
    case 6:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dataMessageK = v;
        }
    }
        return 0;
    case 7:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dataMessageMinimumInterval = v;
        }
    }
        return 0;
    case 8:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dataMessageMaximumInterval = v;
        }
    }
        return 0;
    case 9:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->dataMessageTimerExpirations = v;
        }
    }
        return 0;
    case 10:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->controlMessageK = v;
        }
    }
        return 0;
    case 11:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->controlMessageMinimumInterval = v;
        }
    }
        return 0;
    case 12:
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->controlMessageMaximumInterval = v;
        }
    }
        return 0;
    case 13:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->controlMessageTimerExpirations = v;
        }
    }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setMplDiagnostic(gxMplDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readMplDiagnostic(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readMplDiagnostic(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP

int gxnet_getZigBeeTunnelSetup(gxZigBeeTunnelSetup *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setUInt16(b, object->maximumIncomingTransferSize);
    case 3:
        return cosem_setUInt16(b, object->maximumOutgoingTransferSize);
    case 4:
        return cosem_setOctetString(b, &object->protocolAddress);
    case 5:
        return cosem_setUInt16(b, object->closeTunnelTimeout);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readZigBeeTunnelSetup(gxByteBuffer *b, gxZigBeeTunnelSetup *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->maximumIncomingTransferSize = v;
        }
    }
        return 0;
    case 3:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->maximumOutgoingTransferSize = v;
        }
    }
        return 0;
    case 4:
        if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->protocolAddress), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 5:
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->closeTunnelTimeout = v;
        }
    }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setZigBeeTunnelSetup(gxZigBeeTunnelSetup *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readZigBeeTunnelSetup(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readZigBeeTunnelSetup(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeSchcFieldDescriptor(gxByteBuffer *b, gxSchcFieldDescriptor *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 7)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->fieldId)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->fieldLength)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->fieldPosition)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->directionIndicator)) != 0)
    {
        return ret;
    }
    if ((ret = (object->targetValue.size == 0 ? bb_setUInt8(b, DLMS_DATA_TYPE_NONE) : bb_set(b, object->targetValue.data, object->targetValue.size))) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->matchingOperator)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->compressionDecompressionAction)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readSchcFieldDescriptor(gxByteBuffer *b, gxSchcFieldDescriptor *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 7)) != 0)
    {
        return ret;
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->fieldId = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->fieldLength = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->fieldPosition = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->directionIndicator = v;
        }
    }
    if ((ret = gxnet_readRaw(b, (object == NULL ? NULL : &object->targetValue), apply)) != 0)
    {
        return ret;
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->matchingOperator = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->compressionDecompressionAction = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeSchcCompressionRule(gxByteBuffer *b, gxSchcCompressionRule *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 2)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->ruleId)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_writeArraySchcFieldDescriptor(b, &object->fieldDescriptors)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readSchcCompressionRule(gxByteBuffer *b, gxSchcCompressionRule *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 2)) != 0)
    {
        return ret;
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->ruleId = v;
        }
    }
    if ((ret = gxnet_readArraySchcFieldDescriptor(b, (object == NULL ? NULL : &object->fieldDescriptors), apply)) != 0)
    {
        return ret;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeSchcFragmentationRule(gxByteBuffer *b, gxSchcFragmentationRule *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 10)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->ruleId)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->ruleIdLength)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->datagramTagLength)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->windowLength)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->fragmentCompressedNumberLength)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->rcsAlgorithm)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->reliabilityMode)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->retransmissionTimer)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->inactivityTimer)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->maximumAckRequests)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readSchcFragmentationRule(gxByteBuffer *b, gxSchcFragmentationRule *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 10)) != 0)
    {
        return ret;
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->ruleId = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->ruleIdLength = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->datagramTagLength = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->windowLength = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->fragmentCompressedNumberLength = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->rcsAlgorithm = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->reliabilityMode = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->retransmissionTimer = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inactivityTimer = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->maximumAckRequests = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeSchcFragmentationParameters(gxByteBuffer *b, gxSchcFragmentationParameters *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 8)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->ruleIdScheme)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->maximumPacketSize)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->paddingLayer2WordSize)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->paddingBitsValue)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->delayAfterTransmission)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setBoolean(b, object->interleavedPacketTransmission)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->windowSize)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_writeArraySchcFragmentationRule(b, &object->ruleParameters)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readSchcFragmentationParameters(gxByteBuffer *b, gxSchcFragmentationParameters *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 8)) != 0)
    {
        return ret;
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->ruleIdScheme = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->maximumPacketSize = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->paddingLayer2WordSize = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->paddingBitsValue = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->delayAfterTransmission = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getBoolean(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->interleavedPacketTransmission = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->windowSize = v;
        }
    }
    if ((ret = gxnet_readArraySchcFragmentationRule(b, (object == NULL ? NULL : &object->ruleParameters), apply)) != 0)
    {
        return ret;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

int gxnet_getSchcLpwanSetup(gxSchcLpwanSetup *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setOctetString2(b, object->lpwanReference, 6);
    case 3:
        return gxnet_writeArraySchcCompressionRule(b, &object->compressionDecompressionRules);
    case 4:
        return gxnet_writeSchcFragmentationParameters(b, &object->fragmentationReassemblyParameters);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readSchcLpwanSetup(gxByteBuffer *b, gxSchcLpwanSetup *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
    {
        unsigned char v[6];
        uint16_t n;
        if ((ret = cosem_getOctetString2(b, v, 6, &n)) != 0)
        {
            return ret;
        }
        if (n != 6)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if (apply)
        {
            memcpy(object->lpwanReference, v, 6);
        }
    }
        return 0;
    case 3:
        if ((ret = gxnet_readArraySchcCompressionRule(b, (object == NULL ? NULL : &object->compressionDecompressionRules), apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 4:
        if ((ret = gxnet_readSchcFragmentationParameters(b, (object == NULL ? NULL : &object->fragmentationReassemblyParameters), apply)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setSchcLpwanSetup(gxSchcLpwanSetup *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readSchcLpwanSetup(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readSchcLpwanSetup(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC

int gxnet_getSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setUInt32(b, object->packetsTxCounter);
    case 3:
        return cosem_setUInt32(b, object->packetsRxCounter);
    case 4:
        return cosem_setUInt32(b, object->fragmentsTxCounter);
    case 5:
        return cosem_setUInt32(b, object->fragmentsRxCounter);
    case 6:
        return cosem_setUInt32(b, object->ackTxCounter);
    case 7:
        return cosem_setUInt32(b, object->ackRxCounter);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readSchcLpwanDiagnostic(gxByteBuffer *b, gxSchcLpwanDiagnostic *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->packetsTxCounter = v;
        }
    }
        return 0;
    case 3:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->packetsRxCounter = v;
        }
    }
        return 0;
    case 4:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->fragmentsTxCounter = v;
        }
    }
        return 0;
    case 5:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->fragmentsRxCounter = v;
        }
    }
        return 0;
    case 6:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->ackTxCounter = v;
        }
    }
        return 0;
    case 7:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->ackRxCounter = v;
        }
    }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readSchcLpwanDiagnostic(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readSchcLpwanDiagnostic(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP

static int gxnet_writeLoRaWanDeviceOperation(gxByteBuffer *b, gxLoRaWanDeviceOperation *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 3)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->totalJoinRequestCounter)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->timeSinceLastJoinRequest)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->timeSinceLastJoinAccept)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readLoRaWanDeviceOperation(gxByteBuffer *b, gxLoRaWanDeviceOperation *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 3)) != 0)
    {
        return ret;
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->totalJoinRequestCounter = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->timeSinceLastJoinRequest = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->timeSinceLastJoinAccept = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP

static int gxnet_writeLoRaWanModemVersions(gxByteBuffer *b, gxLoRaWanModemVersions *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 4)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_writeVersion(b, &object->hardwareVersion)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_writeVersion(b, &object->softwareVersion)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_writeVersion(b, &object->regionalParametersVersion)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_writeVersion(b, &object->protocolVersion)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readLoRaWanModemVersions(gxByteBuffer *b, gxLoRaWanModemVersions *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 4)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readVersion(b, (object == NULL ? NULL : &object->hardwareVersion), apply)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readVersion(b, (object == NULL ? NULL : &object->softwareVersion), apply)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readVersion(b, (object == NULL ? NULL : &object->regionalParametersVersion), apply)) != 0)
    {
        return ret;
    }
    if ((ret = gxnet_readVersion(b, (object == NULL ? NULL : &object->protocolVersion), apply)) != 0)
    {
        return ret;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP

static int gxnet_writeLoRaWanMulticastParameters(gxByteBuffer *b, gxLoRaWanMulticastParameters *object)
{
    int ret;
    if ((ret = cosem_setStructure(b, 9)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->address)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setOctetString(b, &object->key)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->minimumFrameCounter)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->maximumFrameCounter)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setDateTime(b, &object->startTime)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt16(b, object->duration)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setEnum(b, object->deviceClass)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt8(b, object->downlinkDataRate)) != 0)
    {
        return ret;
    }
    if ((ret = cosem_setUInt32(b, object->downlinkFrequency)) != 0)
    {
        return ret;
    }
    return 0;
}
static int gxnet_readLoRaWanMulticastParameters(gxByteBuffer *b, gxLoRaWanMulticastParameters *object, unsigned char apply)
{
    int ret;
    if ((ret = cosem_checkStructure(b, 9)) != 0)
    {
        return ret;
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->address = v;
        }
    }
    if ((ret = gxnet_readBytes(b, (object == NULL ? NULL : &object->key), DLMS_DATA_TYPE_OCTET_STRING, apply)) != 0)
    {
        return ret;
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->minimumFrameCounter = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->maximumFrameCounter = v;
        }
    }
    {
        gxtime v;
        if ((ret = cosem_getDateTime(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->startTime = v;
        }
    }
    {
        uint16_t v;
        if ((ret = cosem_getUInt16(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->duration = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->deviceClass = v;
        }
    }
    {
        unsigned char v;
        if ((ret = cosem_getUInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->downlinkDataRate = v;
        }
    }
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->downlinkFrequency = v;
        }
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP

int gxnet_getLoRaWanSetup(gxLoRaWanSetup *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setEnum(b, object->deviceClass);
    case 3:
        return cosem_setEnum(b, object->state);
    case 4:
        return cosem_setInt8(b, object->maximumTransmitEirpSetting);
    case 5:
        return cosem_setBoolean(b, object->adaptiveDataRateMode);
    case 6:
        return cosem_setEnum(b, object->regionalParameters);
    case 7:
        return gxnet_writeLoRaWanDeviceOperation(b, &object->deviceOperation);
    case 8:
        return gxnet_writeLoRaWanModemVersions(b, &object->modemVersions);
    case 9:
        return cosem_setUInt32(b, object->deviceAddress);
    case 10:
        return cosem_setEnum(b, object->joinStrategy);
    case 11:
        return gxnet_writeArrayLoRaWanMulticastParameters(b, &object->multicastParameters);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readLoRaWanSetup(gxByteBuffer *b, gxLoRaWanSetup *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->deviceClass = v;
        }
    }
        return 0;
    case 3:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->state = v;
        }
    }
        return 0;
    case 4:
    {
        signed char v;
        if ((ret = cosem_getInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->maximumTransmitEirpSetting = v;
        }
    }
        return 0;
    case 5:
    {
        unsigned char v;
        if ((ret = cosem_getBoolean(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->adaptiveDataRateMode = v;
        }
    }
        return 0;
    case 6:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->regionalParameters = v;
        }
    }
        return 0;
    case 7:
        if ((ret = gxnet_readLoRaWanDeviceOperation(b, (object == NULL ? NULL : &object->deviceOperation), apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 8:
        if ((ret = gxnet_readLoRaWanModemVersions(b, (object == NULL ? NULL : &object->modemVersions), apply)) != 0)
        {
            return ret;
        }
        return 0;
    case 9:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->deviceAddress = v;
        }
    }
        return 0;
    case 10:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->joinStrategy = v;
        }
    }
        return 0;
    case 11:
        if ((ret = gxnet_readArrayLoRaWanMulticastParameters(b, (object == NULL ? NULL : &object->multicastParameters), apply)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setLoRaWanSetup(gxLoRaWanSetup *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readLoRaWanSetup(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readLoRaWanSetup(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC

int gxnet_getLoRaWanDiagnostic(gxLoRaWanDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    switch (index)
    {
    case 2:
        return cosem_setEnum(b, object->internalErrorCode);
    case 3:
        return cosem_setUInt32(b, object->outFramesUnconfirmedCounter);
    case 4:
        return cosem_setUInt32(b, object->outFramesConfirmedCounter);
    case 5:
        return cosem_setUInt32(b, object->inFramesUnconfirmedCounter);
    case 6:
        return cosem_setUInt32(b, object->inFramesConfirmedCounter);
    case 7:
        return cosem_setUInt32(b, object->inMacCommandCounter);
    case 8:
        return cosem_setUInt32(b, object->inMacAnswerErrorCounter);
    case 9:
        return cosem_setUInt32(b, object->inMacIgnoredCounter);
    case 10:
        return cosem_setInt8(b, object->packetErrorRate);
    case 11:
        return cosem_setInt8(b, object->meanRssiRx1);
    case 12:
        return cosem_setInt8(b, object->meanSnrRx1);
    case 13:
        return cosem_setInt8(b, object->meanRssiRx2);
    case 14:
        return cosem_setInt8(b, object->meanSnrRx2);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
static int gxnet_readLoRaWanDiagnostic(gxByteBuffer *b, gxLoRaWanDiagnostic *object, unsigned char index, unsigned char apply)
{
    int ret;
    switch (index)
    {
    case 2:
    {
        unsigned char v;
        if ((ret = cosem_getEnum(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->internalErrorCode = v;
        }
    }
        return 0;
    case 3:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->outFramesUnconfirmedCounter = v;
        }
    }
        return 0;
    case 4:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->outFramesConfirmedCounter = v;
        }
    }
        return 0;
    case 5:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inFramesUnconfirmedCounter = v;
        }
    }
        return 0;
    case 6:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inFramesConfirmedCounter = v;
        }
    }
        return 0;
    case 7:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inMacCommandCounter = v;
        }
    }
        return 0;
    case 8:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inMacAnswerErrorCounter = v;
        }
    }
        return 0;
    case 9:
    {
        uint32_t v;
        if ((ret = cosem_getUInt32(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->inMacIgnoredCounter = v;
        }
    }
        return 0;
    case 10:
    {
        signed char v;
        if ((ret = cosem_getInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->packetErrorRate = v;
        }
    }
        return 0;
    case 11:
    {
        signed char v;
        if ((ret = cosem_getInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->meanRssiRx1 = v;
        }
    }
        return 0;
    case 12:
    {
        signed char v;
        if ((ret = cosem_getInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->meanSnrRx1 = v;
        }
    }
        return 0;
    case 13:
    {
        signed char v;
        if ((ret = cosem_getInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->meanRssiRx2 = v;
        }
    }
        return 0;
    case 14:
    {
        signed char v;
        if ((ret = cosem_getInt8(b, &v)) != 0)
        {
            return ret;
        }
        if (apply)
        {
            object->meanSnrRx2 = v;
        }
    }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}
int gxnet_setLoRaWanDiagnostic(gxLoRaWanDiagnostic *object, unsigned char index, gxByteBuffer *b)
{
    int ret;
    gxByteBuffer check = *b;
    if ((ret = gxnet_readLoRaWanDiagnostic(&check, object, index, 0)) != 0)
    {
        return ret;
    }
    return gxnet_readLoRaWanDiagnostic(b, object, index, 1);
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP

static int gxnet_writeArrayWiSunChannelRange(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxWiSunChannelRange *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunChannelRange), 1)) != 0 ||
            (ret = gxnet_writeWiSunChannelRange(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArrayWiSunChannelRange(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxWiSunChannelRange *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArrayWiSunChannelRange(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxWiSunChannelRange *)gxcalloc(1, sizeof(gxWiSunChannelRange));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initWiSunChannelRange(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearWiSunChannelRange(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunChannelRange), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readWiSunChannelRange(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunChannelRange), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearWiSunChannelRange(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeArrayWiSunInterface(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxWiSunInterface *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunInterface), 1)) != 0 ||
            (ret = gxnet_writeWiSunInterface(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArrayWiSunInterface(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxWiSunInterface *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArrayWiSunInterface(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxWiSunInterface *)gxcalloc(1, sizeof(gxWiSunInterface));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initWiSunInterface(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearWiSunInterface(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunInterface), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readWiSunInterface(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunInterface), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearWiSunInterface(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeArrayWiSunNeighbour(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxWiSunNeighbour *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunNeighbour), 1)) != 0 ||
            (ret = gxnet_writeWiSunNeighbour(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArrayWiSunNeighbour(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxWiSunNeighbour *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArrayWiSunNeighbour(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxWiSunNeighbour *)gxcalloc(1, sizeof(gxWiSunNeighbour));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initWiSunNeighbour(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearWiSunNeighbour(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunNeighbour), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readWiSunNeighbour(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunNeighbour), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearWiSunNeighbour(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC

static int gxnet_writeArrayWiSunTransmission(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxWiSunTransmission *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunTransmission), 1)) != 0 ||
            (ret = gxnet_writeWiSunTransmission(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArrayWiSunTransmission(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxWiSunTransmission *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArrayWiSunTransmission(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxWiSunTransmission *)gxcalloc(1, sizeof(gxWiSunTransmission));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initWiSunTransmission(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearWiSunTransmission(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunTransmission), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readWiSunTransmission(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxWiSunTransmission), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearWiSunTransmission(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeArraySchcFieldDescriptor(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxSchcFieldDescriptor *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFieldDescriptor), 1)) != 0 ||
            (ret = gxnet_writeSchcFieldDescriptor(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArraySchcFieldDescriptor(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxSchcFieldDescriptor *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArraySchcFieldDescriptor(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxSchcFieldDescriptor *)gxcalloc(1, sizeof(gxSchcFieldDescriptor));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initSchcFieldDescriptor(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearSchcFieldDescriptor(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFieldDescriptor), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readSchcFieldDescriptor(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFieldDescriptor), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearSchcFieldDescriptor(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeArraySchcFragmentationRule(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxSchcFragmentationRule *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFragmentationRule), 1)) != 0 ||
            (ret = gxnet_writeSchcFragmentationRule(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArraySchcFragmentationRule(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxSchcFragmentationRule *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArraySchcFragmentationRule(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxSchcFragmentationRule *)gxcalloc(1, sizeof(gxSchcFragmentationRule));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initSchcFragmentationRule(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearSchcFragmentationRule(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFragmentationRule), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readSchcFragmentationRule(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcFragmentationRule), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearSchcFragmentationRule(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP

static int gxnet_writeArraySchcCompressionRule(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxSchcCompressionRule *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcCompressionRule), 1)) != 0 ||
            (ret = gxnet_writeSchcCompressionRule(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArraySchcCompressionRule(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxSchcCompressionRule *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArraySchcCompressionRule(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxSchcCompressionRule *)gxcalloc(1, sizeof(gxSchcCompressionRule));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initSchcCompressionRule(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearSchcCompressionRule(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcCompressionRule), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readSchcCompressionRule(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxSchcCompressionRule), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearSchcCompressionRule(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP

static int gxnet_writeArrayLoRaWanMulticastParameters(gxByteBuffer *b, gxArray *arr)
{
    uint16_t pos;
    gxLoRaWanMulticastParameters *it;
    int ret;
    if ((ret = cosem_setArray(b, arr->size)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != arr->size; ++pos)
    {
        if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxLoRaWanMulticastParameters), 1)) != 0 ||
            (ret = gxnet_writeLoRaWanMulticastParameters(b, it)) != 0)
        {
            return ret;
        }
    }
    return 0;
}
static int gxnet_readArrayLoRaWanMulticastParameters(gxByteBuffer *b, gxArray *arr, unsigned char apply)
{
    uint16_t n, pos;
    unsigned char t;
    gxLoRaWanMulticastParameters *it;
    int ret;
    if ((ret = bb_getUInt8(b, &t)) != 0 || t != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(b, &n)) != 0)
    {
        return ret;
    }
    if (arr != NULL)
    {
#ifdef DLMS_IGNORE_MALLOC
        if (n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (arr_isAttached(arr) && n > arr_getCapacity(arr))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#endif
    }
    if (apply)
    {
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(arr))
        {
            gxnet_clearArrayLoRaWanMulticastParameters(arr);
            if ((ret = arr_capacity(arr, n)) != 0)
            {
                return ret;
            }
        }
#endif
    }
    for (pos = 0; pos != n; ++pos)
    {
        it = NULL;
        if (arr != NULL)
        {
#ifndef DLMS_IGNORE_MALLOC
            if (!arr_isAttached(arr))
            {
                if (apply)
                {
                    it = (gxLoRaWanMulticastParameters *)gxcalloc(1, sizeof(gxLoRaWanMulticastParameters));
                    if (it == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    gxnet_initLoRaWanMulticastParameters(it);
                    if ((ret = arr_push(arr, it)) != 0)
                    {
                        gxnet_clearLoRaWanMulticastParameters(it);
                        gxfree(it);
                        return ret;
                    }
                }
            }
            else
#endif
                if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxLoRaWanMulticastParameters), 0)) != 0)
            {
                return ret;
            }
        }
        if ((ret = gxnet_readLoRaWanMulticastParameters(b, it, apply)) != 0)
        {
            return ret;
        }
    }
    if (apply)
    {
        /* Remove owned nested contents from unused attached slots. */
        for (pos = n; pos < arr->size; ++pos)
        {
            if ((ret = arr_getByIndex4(arr, pos, (void **)&it, sizeof(gxLoRaWanMulticastParameters), 1)) != 0)
            {
                return ret;
            }
            gxnet_clearLoRaWanMulticastParameters(it);
        }
        arr->size = n;
    }
    return 0;
}

#endif

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
int cosem_getZigBeeSasStartup(gxValueEventArg *e)
{
    gxZigBeeSasStartup *object = (gxZigBeeSasStartup *)e->target;
    switch (e->index)
    {
    case 2:
        return cosem_setUInt16(e->value.byteArr, object->shortAddress);
    case 3:
        return cosem_setOctetString(e->value.byteArr, &object->extendedPanId);
    case 4:
        return cosem_setUInt16(e->value.byteArr, object->panId);
    case 5:
        return cosem_setUInt32(e->value.byteArr, object->channelMask);
    case 6:
        return cosem_setUInt8(e->value.byteArr, object->protocolVersion);
    case 7:
        return cosem_setEnum(e->value.byteArr, object->stackProfile);
    case 8:
        return cosem_setUInt8(e->value.byteArr, object->startUpControl);
    case 9:
        return cosem_setOctetString(e->value.byteArr, &object->trustCenterAddress);
    case 10:
        return cosem_setOctetString(e->value.byteArr, &object->linkKey);
    case 11:
        return cosem_setOctetString(e->value.byteArr, &object->networkKey);
    case 12:
        return cosem_setBoolean(e->value.byteArr, object->useInsecureJoin);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
int cosem_getZigBeeSasJoin(gxValueEventArg *e)
{
    gxZigBeeSasJoin *object = (gxZigBeeSasJoin *)e->target;
    switch (e->index)
    {
    case 2:
        return cosem_setUInt8(e->value.byteArr, object->scanAttempts);
    case 3:
        return cosem_setUInt16(e->value.byteArr, object->timeBetweenScans);
    case 4:
        return cosem_setUInt16(e->value.byteArr, object->rejoinInterval);
    case 5:
        return cosem_setUInt16(e->value.byteArr, object->rejoinRetryInterval);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
int cosem_getZigBeeSasApsFragmentation(gxValueEventArg *e)
{
    gxZigBeeSasApsFragmentation *object = (gxZigBeeSasApsFragmentation *)e->target;
    switch (e->index)
    {
    case 2:
        return cosem_setUInt16(e->value.byteArr, object->apsInterframeDelay);
    case 3:
        return cosem_setUInt16(e->value.byteArr, object->apsMaxWindowSize);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
int cosem_getWirelessModeQChannel(gxValueEventArg *e)
{
    gxWirelessModeQChannel *object = (gxWirelessModeQChannel *)e->target;
    switch (e->index)
    {
    case 2:
        return cosem_setEnum(e->value.byteArr, object->addressState);
    case 3:
        return cosem_setOctetString(e->value.byteArr, &object->deviceAddress);
    case 4:
        return cosem_setOctetString(e->value.byteArr, &object->addressMask);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif

#if !defined(DLMS_IGNORE_DATA_PROTECTION)
static int legacy_arrayItem(gxArray *list, uint16_t index, void **item, uint16_t size)
{
#ifdef DLMS_IGNORE_MALLOC
    return arr_getByIndex4(list, index, item, size, 0);
#else
    (void)size;
    return arr_getByIndex(list, index, item);
#endif
}
#endif
#ifndef DLMS_IGNORE_STATUS_MAPPING
int cosem_getStatusMapping(gxValueEventArg *e)
{
    gxStatusMapping *object = (gxStatusMapping *)e->target;
    gxByteBuffer *bb = e->value.byteArr;
    int ret;
    switch (e->index)
    {
    case 2:
        if ((ret = cosem_setVariant(bb, &object->statusWord)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
        if ((ret = cosem_setStructure(bb, 2)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setUInt8(bb, object->mappingTable.referenceTableId)) != 0)
        {
            return ret;
        }
        if ((ret = cosem_setVariant(bb, &object->mappingTable.referenceTableMapping)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_DATA_PROTECTION
int cosem_getDataProtection(gxValueEventArg *e)
{
    gxDataProtection *object = (gxDataProtection *)e->target;
    gxByteBuffer *bb = e->value.byteArr;
    int ret;
    switch (e->index)
    {
    case 2:
        if ((ret = cosem_setOctetString(bb, &object->protection_buffer)) != 0)
        {
            return ret;
        }
        return 0;
    case 3:
    {
        gxDataProtectionObject *item0;
        uint16_t pos0;
        if ((ret = cosem_setArray(bb, object->protectionObjectList.size)) != 0)
        {
            return ret;
        }
        for (pos0 = 0; pos0 != object->protectionObjectList.size; ++pos0)
        {
            if ((ret = legacy_arrayItem(&object->protectionObjectList, pos0, (void **)&item0, sizeof(gxDataProtectionObject))) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 5)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setUInt16(bb, item0->type)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString2(bb, item0->logicalName, 6)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setInt8(bb, item0->attributeIndex)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setUInt16(bb, item0->dataIndex)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 2)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setEnum(bb, item0->restriction.type)) != 0)
            {
                return ret;
            }
            switch (item0->restriction.type)
            {
            case 0:
                if ((ret = bb_setUInt8(bb, DLMS_DATA_TYPE_NONE)) != 0)
                {
                    return ret;
                }
                break;
            case 1:
                if ((ret = cosem_setStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->restriction.fromDate)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->restriction.toDate)) != 0)
                {
                    return ret;
                }
                break;
            case 2:
                if ((ret = cosem_setStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setUInt32(bb, item0->restriction.fromEntry)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setUInt32(bb, item0->restriction.toEntry)) != 0)
                {
                    return ret;
                }
                break;
            default:
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
    }
        return 0;
    case 4:
    {
        gxProtectionParameter *item0;
        uint16_t pos0;
        if ((ret = cosem_setArray(bb, object->protectionParametersGet.size)) != 0)
        {
            return ret;
        }
        for (pos0 = 0; pos0 != object->protectionParametersGet.size; ++pos0)
        {
            if ((ret = legacy_arrayItem(&object->protectionParametersGet, pos0, (void **)&item0, sizeof(gxProtectionParameter))) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 2)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setEnum(bb, item0->type)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 5)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.id)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.originator)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.recipient)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.information)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 2)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setEnum(bb, item0->options.info.type)) != 0)
            {
                return ret;
            }
            switch (item0->options.info.type)
            {
            case 0:
                if ((ret = cosem_setEnum(bb, item0->options.info.identifiedOptions)) != 0)
                {
                    return ret;
                }
                break;
            case 1:
                if ((ret = cosem_setStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setEnum(bb, item0->options.info.wrappedKeyoptions.id)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->options.info.wrappedKeyoptions.data)) != 0)
                {
                    return ret;
                }
                break;
            case 2:
                if ((ret = cosem_setStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->options.info.agreedOptions.parameters)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->options.info.agreedOptions.cipheredData)) != 0)
                {
                    return ret;
                }
                break;
            default:
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
    }
        return 0;
    case 5:
    {
        gxProtectionParameter *item0;
        uint16_t pos0;
        if ((ret = cosem_setArray(bb, object->protectionParametersSet.size)) != 0)
        {
            return ret;
        }
        for (pos0 = 0; pos0 != object->protectionParametersSet.size; ++pos0)
        {
            if ((ret = legacy_arrayItem(&object->protectionParametersSet, pos0, (void **)&item0, sizeof(gxProtectionParameter))) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 2)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setEnum(bb, item0->type)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 5)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.id)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.originator)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.recipient)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setOctetString(bb, &item0->options.information)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setStructure(bb, 2)) != 0)
            {
                return ret;
            }
            if ((ret = cosem_setEnum(bb, item0->options.info.type)) != 0)
            {
                return ret;
            }
            switch (item0->options.info.type)
            {
            case 0:
                if ((ret = cosem_setEnum(bb, item0->options.info.identifiedOptions)) != 0)
                {
                    return ret;
                }
                break;
            case 1:
                if ((ret = cosem_setStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setEnum(bb, item0->options.info.wrappedKeyoptions.id)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->options.info.wrappedKeyoptions.data)) != 0)
                {
                    return ret;
                }
                break;
            case 2:
                if ((ret = cosem_setStructure(bb, 2)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->options.info.agreedOptions.parameters)) != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setOctetString(bb, &item0->options.info.agreedOptions.cipheredData)) != 0)
                {
                    return ret;
                }
                break;
            default:
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
    }
        return 0;
    case 6:
        if ((ret = cosem_setEnum(bb, object->requiredProtection)) != 0)
        {
            return ret;
        }
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_DATA_PROTECTION */

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
int cosem_getCommunicationPortProtection(gxValueEventArg *e)
{
    gxCommunicationPortProtection *object = (gxCommunicationPortProtection *)e->target;
    switch (e->index)
    {
    case 2:
        return cosem_setEnum(e->value.byteArr, object->protectionMode);
    case 3:
        return cosem_setUInt16(e->value.byteArr, object->allowedFailedAttempts);
    case 4:
        return cosem_setUInt32(e->value.byteArr, object->initialLockoutTime);
    case 5:
        return cosem_setUInt8(e->value.byteArr, object->steepnessFactor);
    case 6:
        return cosem_setUInt32(e->value.byteArr, object->maxLockoutTime);
    case 7:
        return cosem_setOctetString(e->value.byteArr, &object->port);
    case 8:
        return cosem_setEnum(e->value.byteArr, object->protectionStatus);
    case 9:
        return cosem_setUInt32(e->value.byteArr, object->failedAttempts);
    case 10:
        return cosem_setUInt32(e->value.byteArr, object->cumulativeFailedAttempts);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

/* Keep these getters separate so serializer-only builds can omit the server. */
int cosem_getStoredAttribute(gxValueEventArg *e)
{
    int ret;
    switch (e->target->objectType)
    {
#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    case DLMS_OBJECT_TYPE_IEC_61334_4_32_LLC_SETUP:
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST)
        if (e->target->version == 1 && e->index == 3)
        {
            dlmsVARIANT *list = &((gxIec61334432LlcSetup *)e->target)->replyStatusList;
            if (list->vt == DLMS_DATA_TYPE_NONE)
            {
                ret = cosem_setArray(e->value.byteArr, 0);
            }
            else
            {
                ret = dlms_setData(e->value.byteArr, DLMS_DATA_TYPE_ARRAY, list);
            }
            break;
        }
#endif
        if (e->index == 3 && e->target->version <= 1)
        {
            /* No pending replies when the queue is disabled. */
            ret = cosem_setArray(e->value.byteArr, 0);
            break;
        }
        if (e->index != 2 || e->target->version > 1)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        {
            uint16_t length = ((gxIec61334432LlcSetup *)e->target)->maxFrameLength;
            if (e->target->version == 0 && (length < 26 || length > 242))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            ret = e->target->version == 0 ? cosem_setUInt8(e->value.byteArr, (unsigned char)length)
                                          : cosem_setUInt16(e->value.byteArr, length);
        }
        break;
#endif
#ifndef DLMS_IGNORE_FUNCTION_CONTROL
    case DLMS_OBJECT_TYPE_FUNCTION_CONTROL:
        ret = cosem_getFunctionControl(e);
        break;
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */
#ifndef DLMS_IGNORE_PARAMETER_MONITOR
    case DLMS_OBJECT_TYPE_PARAMETER_MONITOR:
        ret = cosem_getParameterMonitor(e);
        break;
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
    case DLMS_OBJECT_TYPE_TOKEN_GATEWAY:
        ret = cosem_getTokenGateway(e);
        break;
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS:
        ret = cosem_getPrimeNbOfdmPlcPhysicalLayerCounters(e);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_SETUP:
        ret = cosem_getPrimeNbOfdmPlcMacSetup(e);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS:
        ret = cosem_getPrimeNbOfdmPlcMacFunctionalParameters(e);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_COUNTERS:
        ret = cosem_getPrimeNbOfdmPlcMacCounters(e);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA:
        ret = cosem_getPrimeNbOfdmPlcMacNetworkAdministrationData(e);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
    case DLMS_OBJECT_TYPE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION:
        ret = cosem_getPrimeNbOfdmPlcApplicationsIdentification(e);
        break;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
    case DLMS_OBJECT_TYPE_ARBITRATOR:
        ret = cosem_getArbitrator(e);
        break;
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE1_SETUP:
        ret = cosem_getIec8802LlcType1Setup(e);
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE2_SETUP:
        ret = cosem_getIec8802LlcType2Setup(e);
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
    case DLMS_OBJECT_TYPE_IEC_8802_LLC_TYPE3_SETUP:
        ret = cosem_getIec8802LlcType3Setup(e);
        break;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
    case DLMS_OBJECT_TYPE_SFSK_ACTIVE_INITIATOR:
        ret = cosem_getSFSKActiveInitiator(e);
        break;
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
    case DLMS_OBJECT_TYPE_SFSK_MAC_COUNTERS:
        ret = cosem_getFSKMacCounters(e);
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    case DLMS_OBJECT_TYPE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS:
        ret = cosem_getSFSKMacSynchronizationTimeouts(e);
        break;
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
    case DLMS_OBJECT_TYPE_SFSK_PHY_MAC_SETUP:
        ret = cosem_getSFSKPhyMacSetUp(e);
        break;
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
    case DLMS_OBJECT_TYPE_SFSK_REPORTING_SYSTEM_LIST:
        ret = cosem_getSFSKReportingSystemList(e);
        break;
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */
#ifndef DLMS_IGNORE_LTE_MONITORING
    case DLMS_OBJECT_TYPE_LTE_MONITORING:
        ret = cosem_getLteMonitoring(e);
        break;
#endif /*DLMS_IGNORE_LTE_MONITORING */
#ifndef DLMS_IGNORE_SCHEDULE
    case DLMS_OBJECT_TYPE_SCHEDULE:
        ret = cosem_getSchedule(e);
        break;
#endif /*DLMS_IGNORE_SCHEDULE */
#ifndef DLMS_IGNORE_ACCOUNT
    case DLMS_OBJECT_TYPE_ACCOUNT:
        ret = cosem_getAccount(e);
        break;
#endif /*DLMS_IGNORE_ACCOUNT */
    default:
        /*Unknown type. */
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

int cosem_getValue(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    int ret;
    if (e == NULL || e->target == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (e->action && e->index == 2 &&
        (e->target->objectType == DLMS_OBJECT_TYPE_DATA || e->target->objectType == DLMS_OBJECT_TYPE_REGISTER ||
         e->target->objectType == DLMS_OBJECT_TYPE_EXTENDED_REGISTER))
    {
        /* These getters return a plain variant for an internal capture/read.
         * Do not allocate an AXDR buffer whose pointer a BYREF scalar copy
         * would overwrite. Release any prior owned result before replacement. */
        if ((ret = var_clear(&e->value)) != 0)
        {
            return ret;
        }
        e->byteArray = 0;
    }
    else if ((ret = cosem_getByteBuffer(e)) != 0)
    {
        return ret;
    }
    if (e->index == 1)
    {
        if ((ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(e->value.byteArr, 6)) != 0 ||
            (ret = bb_set(e->value.byteArr, e->target->logicalName, 6)) != 0)
        {
        }
        return ret;
    }
    switch (e->target->objectType)
    {

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    case DLMS_OBJECT_TYPE_COMMUNICATION_PORT_PROTECTION:
        ret = cosem_getCommunicationPortProtection(e);
        break;
#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
    case DLMS_OBJECT_TYPE_WIRELESS_MODE_Q_CHANNEL:
        ret = cosem_getWirelessModeQChannel(e);
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
    case DLMS_OBJECT_TYPE_WI_SUN_SETUP:
        ret = gxnet_getWiSunSetup((gxWiSunSetup *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_WI_SUN_DIAGNOSTIC:
        ret = gxnet_getWiSunDiagnostic((gxWiSunDiagnostic *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_RPL_DIAGNOSTIC:
        ret = gxnet_getRplDiagnostic((gxRplDiagnostic *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MPL_DIAGNOSTIC:
        ret = gxnet_getMplDiagnostic((gxMplDiagnostic *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_TUNNEL_SETUP:
        ret = gxnet_getZigBeeTunnelSetup((gxZigBeeTunnelSetup *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_SETUP:
        ret = gxnet_getSchcLpwanSetup((gxSchcLpwanSetup *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_SCHC_LPWAN_DIAGNOSTIC:
        ret = gxnet_getSchcLpwanDiagnostic((gxSchcLpwanDiagnostic *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
    case DLMS_OBJECT_TYPE_LORA_WAN_SETUP:
        ret = gxnet_getLoRaWanSetup((gxLoRaWanSetup *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_LORA_WAN_DIAGNOSTIC:
        ret = gxnet_getLoRaWanDiagnostic((gxLoRaWanDiagnostic *)e->target, e->index, e->value.byteArr);
        break;
#endif

#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_IDENTIFICATION:
        ret = cosem_getIsoIec14908Identification(e);
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_PROTOCOL_SETUP:
        ret = cosem_getIsoIec14908ProtocolSetup(e);
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_STATUS:
        ret = cosem_getIsoIec14908Status(e);
        break;
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_ISO_IEC_14908_DIAGNOSTIC:
        ret = cosem_getIsoIec14908Diagnostic(e);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_MAC_SETUP:
        ret = cosem_getHsplcMacSetup(e);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_CPAS_SETUP:
        ret = cosem_getHsplcCpasSetup(e);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_IP_SSAS_SETUP:
        ret = cosem_getHsplcIpSsasSetup(e);
        break;
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
    case DLMS_OBJECT_TYPE_HS_PLC_HDLC_SSAS_SETUP:
        ret = cosem_getHsplcHdlcSsasSetup(e);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS:
        ret = cosem_getG3PlcHybridRfMacLayerCounters(e);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_RF_MAC_SETUP:
        ret = cosem_getG3PlcHybridRfMacSetup(e);
        break;
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP:
        ret = cosem_getG3PlcHybrid6LoWPANAdaptationLayerSetup(e);
        break;
#endif

#ifndef DLMS_IGNORE_MEASUREMENT_DATA_MONITORING
    case DLMS_OBJECT_TYPE_MEASUREMENT_DATA_MONITORING:
        ret = cosem_getMeasurementDataMonitoring(e);
        break;
#endif /*DLMS_IGNORE_MEASUREMENT_DATA_MONITORING */
#ifndef DLMS_IGNORE_SENSOR_MANAGER
    case DLMS_OBJECT_TYPE_SENSOR_MANAGER:
        ret = cosem_getSensorManager(e);
        break;
#endif /*DLMS_IGNORE_SENSOR_MANAGER */
#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    case DLMS_OBJECT_TYPE_IEC_62055_41_ATTRIBUTES:
        ret = cosem_getIEC6205541Attributes(e);
        break;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */
#ifndef DLMS_IGNORE_ATTESTATION
    case DLMS_OBJECT_TYPE_ATTESTATION:
        ret = cosem_getAttestation(e);
        break;
#endif /*DLMS_IGNORE_ATTESTATION */

#ifndef DLMS_IGNORE_COAP_SETUP
    case DLMS_OBJECT_TYPE_COAP_SETUP:
        ret = cosem_getCoAPSetup(e);
        break;
#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_COAP_DIAGNOSTIC:
        ret = cosem_getCoAPDiagnostic(e);
        break;
#endif
#ifndef DLMS_IGNORE_SMTP_SETUP
    case DLMS_OBJECT_TYPE_SMTP_SETUP:
        ret = cosem_getSmtpSetup(e);
        break;
#endif

#ifndef DLMS_IGNORE_DATA
    case DLMS_OBJECT_TYPE_DATA:
        ret = cosem_getData(e);
        break;
#endif /*DLMS_IGNORE_DATA */
#ifndef DLMS_IGNORE_REGISTER
    case DLMS_OBJECT_TYPE_REGISTER:
        ret = cosem_getRegister(e);
        break;
#endif /*DLMS_IGNORE_REGISTER */
#ifndef DLMS_IGNORE_CLOCK
    case DLMS_OBJECT_TYPE_CLOCK:
        ret = cosem_getClock(e);
        break;
#endif /*DLMS_IGNORE_CLOCK */
#ifndef DLMS_IGNORE_ACTION_SCHEDULE
    case DLMS_OBJECT_TYPE_ACTION_SCHEDULE:
        ret = cosem_getActionSchedule(e);
        break;
#endif /*DLMS_IGNORE_ACTION_SCHEDULE */
#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR
    case DLMS_OBJECT_TYPE_ACTIVITY_CALENDAR:
        ret = cosem_getActivityCalendar(settings, e);
        break;
#endif /*DLMS_IGNORE_ACTIVITY_CALENDAR */
#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    case DLMS_OBJECT_TYPE_ASSOCIATION_LOGICAL_NAME:
        ret = cosem_getAssociationLogicalName(settings, e);
        break;
#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
#ifndef DLMS_IGNORE_SERVER
    case DLMS_OBJECT_TYPE_ASSOCIATION_SHORT_NAME:
        ret = cosem_getAssociationShortName(settings, e);
        break;
#endif /*DLMS_IGNORE_SERVER */
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */
#ifndef DLMS_IGNORE_AUTO_ANSWER
    case DLMS_OBJECT_TYPE_AUTO_ANSWER:
        ret = cosem_getAutoAnswer(e);
        break;
#endif /*DLMS_IGNORE_AUTO_ANSWER */
#ifndef DLMS_IGNORE_AUTO_CONNECT
    case DLMS_OBJECT_TYPE_AUTO_CONNECT:
        ret = cosem_getAutoConnect(e);
        break;
#endif /*DLMS_IGNORE_AUTO_CONNECT */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
    case DLMS_OBJECT_TYPE_DEMAND_REGISTER:
        ret = cosem_getDemandRegister(e);
        break;
#endif /*DLMS_IGNORE_DEMAND_REGISTER */
#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP
    case DLMS_OBJECT_TYPE_MAC_ADDRESS_SETUP:
        ret = cosem_getMacAddressSetup(e);
        break;
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */
#ifndef DLMS_IGNORE_EXTENDED_REGISTER
    case DLMS_OBJECT_TYPE_EXTENDED_REGISTER:
        ret = cosem_getExtendedRegister(e);
        break;
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */
#ifndef DLMS_IGNORE_GPRS_SETUP
    case DLMS_OBJECT_TYPE_GPRS_SETUP:
        ret = cosem_getGprsSetup(e);
        break;
#endif /*DLMS_IGNORE_GPRS_SETUP */
#ifndef DLMS_IGNORE_SECURITY_SETUP
    case DLMS_OBJECT_TYPE_SECURITY_SETUP:
        ret = cosem_getSecuritySetup(e);
        break;
#endif /*DLMS_IGNORE_SECURITY_SETUP */
#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
    case DLMS_OBJECT_TYPE_IEC_HDLC_SETUP:
        ret = cosem_getIecHdlcSetup(e);
        break;
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
    case DLMS_OBJECT_TYPE_IEC_LOCAL_PORT_SETUP:
        ret = cosem_getIecLocalPortSetup(e);
        break;
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */
#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
    case DLMS_OBJECT_TYPE_IEC_TWISTED_PAIR_SETUP:
        ret = cosem_getIecTwistedPairSetup(e);
        break;
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */
#ifndef DLMS_IGNORE_IP4_SETUP
    case DLMS_OBJECT_TYPE_IP4_SETUP:
        ret = cosem_getIP4Setup(e);
        break;
#endif /*DLMS_IGNORE_IP4_SETUP */
#ifndef DLMS_IGNORE_IP6_SETUP
    case DLMS_OBJECT_TYPE_IP6_SETUP:
        ret = cosem_getIP6Setup(e);
        break;
#endif /*DLMS_IGNORE_IP6_SETUP */
#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_SLAVE_PORT_SETUP:
        ret = cosem_getMbusSlavePortSetup(e);
        break;
#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
#ifndef DLMS_IGNORE_IMAGE_TRANSFER
    case DLMS_OBJECT_TYPE_IMAGE_TRANSFER:
        ret = cosem_getImageTransfer(e);
        break;
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */
#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    case DLMS_OBJECT_TYPE_DISCONNECT_CONTROL:
        ret = cosem_getDisconnectControl(e);
        break;
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */
#ifndef DLMS_IGNORE_LIMITER
    case DLMS_OBJECT_TYPE_LIMITER:
        ret = cosem_getLimiter(e);
        break;
#endif /*DLMS_IGNORE_LIMITER */
#ifndef DLMS_IGNORE_MBUS_CLIENT
    case DLMS_OBJECT_TYPE_MBUS_CLIENT:
        ret = cosem_getmMbusClient(e);
        break;
#endif /*DLMS_IGNORE_MBUS_CLIENT */
#ifndef DLMS_IGNORE_MODEM_CONFIGURATION
    case DLMS_OBJECT_TYPE_MODEM_CONFIGURATION:
        ret = cosem_getModemConfiguration(settings, e);
        break;
#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */
#ifndef DLMS_IGNORE_PPP_SETUP
    case DLMS_OBJECT_TYPE_PPP_SETUP:
        ret = cosem_getPppSetup(e);
        break;
#endif /*DLMS_IGNORE_PPP_SETUP */
#ifndef DLMS_IGNORE_PROFILE_GENERIC
    case DLMS_OBJECT_TYPE_PROFILE_GENERIC:
        ret = cosem_getProfileGeneric(settings, e);
        break;
#endif /*DLMS_IGNORE_PROFILE_GENERIC */
#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
    case DLMS_OBJECT_TYPE_REGISTER_ACTIVATION:
        ret = cosem_getRegisterActivation(settings, e);
        break;
#endif /*DLMS_IGNORE_REGISTER_ACTIVATION */
#ifndef DLMS_IGNORE_REGISTER_MONITOR
    case DLMS_OBJECT_TYPE_REGISTER_MONITOR:
        ret = cosem_getRegisterMonitor(e);
        break;
#endif /*DLMS_IGNORE_REGISTER_MONITOR */
#ifndef DLMS_IGNORE_REGISTER_TABLE
    case DLMS_OBJECT_TYPE_REGISTER_TABLE:
        ret = cosem_getRegisterTable(e);
        break;
#endif /*DLMS_IGNORE_REGISTER_TABLE */
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_STARTUP:
        ret = cosem_getZigBeeSasStartup(e);
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_JOIN:
        ret = cosem_getZigBeeSasJoin(e);
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    case DLMS_OBJECT_TYPE_ZIG_BEE_SAS_APS_FRAGMENTATION:
        ret = cosem_getZigBeeSasApsFragmentation(e);
        break;
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
    case DLMS_OBJECT_TYPE_ZIG_BEE_NETWORK_CONTROL:
        ret = cosem_getZigbeeNetworkControl(e);
        break;
#endif /*DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL */
#ifndef DLMS_IGNORE_SAP_ASSIGNMENT
    case DLMS_OBJECT_TYPE_SAP_ASSIGNMENT:
        ret = cosem_getSapAssignment(e);
        break;
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */
#ifndef DLMS_IGNORE_SCRIPT_TABLE
    case DLMS_OBJECT_TYPE_SCRIPT_TABLE:
        ret = cosem_getScriptTable(e);
        break;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */
#ifndef DLMS_IGNORE_SPECIAL_DAYS_TABLE
    case DLMS_OBJECT_TYPE_SPECIAL_DAYS_TABLE:
        ret = cosem_getSpecialDaysTable(e);
        break;
#endif /*DLMS_IGNORE_SPECIAL_DAYS_TABLE */
#ifndef DLMS_IGNORE_STATUS_MAPPING
    case DLMS_OBJECT_TYPE_STATUS_MAPPING:
        ret = cosem_getStatusMapping(e);
        break;
#endif /*DLMS_IGNORE_STATUS_MAPPING */
#ifndef DLMS_IGNORE_TCP_UDP_SETUP
    case DLMS_OBJECT_TYPE_TCP_UDP_SETUP:
        ret = cosem_getTcpUdpSetup(e);
        break;
#endif /*DLMS_IGNORE_TCP_UDP_SETUP */
#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_MBUS_DIAGNOSTIC:
        ret = cosem_getMbusDiagnostic(e);
        break;
#endif /*DLMS_IGNORE_MBUS_DIAGNOSTIC */
#ifndef DLMS_IGNORE_MBUS_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_PORT_SETUP:
        ret = cosem_getMbusPortSetup(e);
        break;
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */
#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_LAYER_COUNTERS:
        ret = cosem_getG3PlcMacLayerCounters(e);
        break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
    case DLMS_OBJECT_TYPE_G3_PLC_MAC_SETUP:
        ret = cosem_getG3PlcMacSetup(e);
        break;
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN
    case DLMS_OBJECT_TYPE_G3_PLC_6LO_WPAN:
        ret = cosem_getG3Plc6LoWPAN(e);
        break;
#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */
#ifndef DLMS_IGNORE_ARRAY_MANAGER
    case DLMS_OBJECT_TYPE_ARRAY_MANAGER:
        ret = cosem_getArrayManager(e);
        break;
#endif /*DLMS_IGNORE_ARRAY_MANAGER */
#ifndef DLMS_IGNORE_UTILITY_TABLES
    case DLMS_OBJECT_TYPE_UTILITY_TABLES:
        ret = cosem_getUtilityTables(e);
        break;
#endif /*DLMS_IGNORE_UTILITY_TABLES */
#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
    case DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP:
        ret = cosem_getMbusMasterPortSetup(e);
        break;
#endif /* */
#ifndef DLMS_IGNORE_PUSH_SETUP
    case DLMS_OBJECT_TYPE_PUSH_SETUP:
        ret = cosem_getPushSetup(e);
        break;
#endif /*DLMS_IGNORE_PUSH_SETUP */
#ifndef DLMS_IGNORE_DATA_PROTECTION
    case DLMS_OBJECT_TYPE_DATA_PROTECTION:
        ret = cosem_getDataProtection(e);
        break;
#endif /*DLMS_IGNORE_DATA_PROTECTION */
#ifndef DLMS_IGNORE_CREDIT
    case DLMS_OBJECT_TYPE_CREDIT:
        ret = cosem_getCredit(e);
        break;
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_CHARGE
    case DLMS_OBJECT_TYPE_CHARGE:
        ret = cosem_getCharge(e);
        break;
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
    case DLMS_OBJECT_TYPE_GSM_DIAGNOSTIC:
        ret = cosem_getGsmDiagnostic(e);
        break;
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */
#ifndef DLMS_IGNORE_COMPACT_DATA
    case DLMS_OBJECT_TYPE_COMPACT_DATA:
        ret = cosem_getCompactData(settings, e);
        break;
#endif /*DLMS_IGNORE_COMPACT_DATA */
#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
    case DLMS_OBJECT_TYPE_LLC_SSCS_SETUP:
        ret = cosem_getLlcSscsSetup(e);
        break;
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_NTP_SETUP
    case DLMS_OBJECT_TYPE_NTP_SETUP:
        ret = cosem_getNtpSetup(e);
        break;
#endif /*DLMS_IGNORE_NTP_SETUP */
#ifdef DLMS_ITALIAN_STANDARD
    case DLMS_OBJECT_TYPE_TARIFF_PLAN:
        ret = cosem_getTariffPlan(e);
        break;
#endif /*DLMS_ITALIAN_STANDARD */
    default:
        ret = cosem_getStoredAttribute(e);
    }
    return ret;
}

#ifdef DLMS_ITALIAN_STANDARD

unsigned char getInterval(gxInterval *interval)
{
    unsigned char b = (unsigned char)(interval->startHour & 0x1F);
    b |= (unsigned char)(interval->intervalTariff << 5);
    b |= (unsigned char)(interval->useInterval ? 0x80 : 0);
    return b;
}

int getIntervals(gxInterval *interval, gxByteBuffer *data)
{
    int ret;
    if ((ret = cosem_setArray(data, 5)) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(data, getInterval(interval))) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(data, getInterval(interval + 1))) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(data, getInterval(interval + 2))) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(data, getInterval(interval + 3))) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(data, getInterval(interval + 4))) != 0)
    {
        return ret;
    }
    return ret;
}

int getSeason(gxBandDescriptor *season, gxByteBuffer *data)
{
    int ret;
    if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
        (ret = bb_setUInt8(data, 5)) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(data, season->dayOfMonth)) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT8)) != 0 ||
        (ret = bb_setUInt8(data, season->month)) != 0 ||
        (ret = getIntervals(season->workingDayIntervals, data)) != 0 ||
        (ret = getIntervals(season->saturdayIntervals, data)) != 0 ||
        (ret = getIntervals(season->holidayIntervals, data)) != 0)
    {
        return ret;
    }
    return ret;
}

/** Write a 16-bit all-disabled mask for an uninitialized holiday field. */
static int write_weekly_activation(gxByteBuffer *data, const bitArray *activation)
{
    int ret;
    if (activation->size == 0)
    {
        return cosem_setBitString(data, DLMS_WEEKLY_ACTIVATION_NONE, 16);
    }
    if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_BIT_STRING)) == 0 &&
        (ret = hlp_setObjectCount(activation->size, data)) == 0)
    {
        ret = bb_set(data, activation->data, ba_getByteCount(activation->size));
    }
    return ret;
}

int cosem_getTariffPlan(gxValueEventArg *e)
{
    int ret;
    gxTariffPlan *object = (gxTariffPlan *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setOctetString(e->value.byteArr, &object->calendarName);
        break;
    case 3:
        ret = cosem_setBoolean(e->value.byteArr, object->enabled);
        break;
    case 4:
    {
        if ((ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_STRUCTURE)) == 0 &&
            (ret = bb_setUInt8(e->value.byteArr, 4)) == 0 &&
            (ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_UINT8)) == 0 &&
            (ret = bb_setUInt8(e->value.byteArr, object->plan.defaultTariffBand)) == 0 &&
            (ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_ARRAY)) == 0 &&
            (ret = bb_setUInt8(e->value.byteArr, 2)) == 0 &&
            (ret = getSeason(&object->plan.winterSeason, e->value.byteArr)) == 0 &&
            (ret = getSeason(&object->plan.summerSeason, e->value.byteArr)) == 0 &&
            (ret = write_weekly_activation(e->value.byteArr, &object->plan.weeklyActivation)) == 0)
        {
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
            ret = write_variant_uint16_array(&object->plan.specialDays, e->value.byteArr);
#else
            ret = cosem_getUInt16Array(&object->plan.specialDays, e->value.byteArr);
#endif
        }
    }
    break;
    case 5:
    {
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        if (object->activationOctets)
        {
            if ((ret = cosem_setStructure(e->value.byteArr, 2)) == 0 &&
                (ret = cosem_setTimeAsOctetString(e->value.byteArr, &object->activationTime)) == 0)
            {
                /* Preserve unspecified hundredths on imported octet strings. */
                e->value.byteArr->data[e->value.byteArr->size - 1] =
                    (object->activationTime.skip & DATETIME_SKIPS_MS) ? 0xFF :
                    (unsigned char)(object->activationTime.millisecond / 10);
                ret = cosem_setDateAsOctetString(e->value.byteArr, &object->activationTime);
            }
            return ret;
        }
#endif
        if ((ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            /*Count */
            (ret = bb_setUInt8(e->value.byteArr, 2)) != 0 ||
            /*Time */
            (ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_TIME)) != 0 ||
            (ret = var_getTime(&object->activationTime, e->value.byteArr)) != 0 ||
            /*Date */
            (ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_DATE)) != 0 ||
            (ret = var_getDate(&object->activationTime, e->value.byteArr)) != 0)
        {
            return ret;
        }
    }
    break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_ITALIAN_STANDARD */

#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
int cosem_getGsmDiagnostic(
    gxValueEventArg *e)
{
    gxAdjacentCell *it;
    gxByteBuffer *data = e->value.byteArr;
    gxGsmDiagnostic *object = (gxGsmDiagnostic *)e->target;
    int ret;
    uint16_t pos;
    switch (e->index)
    {
    case 2:
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        ret = cosem_setString2(e->value.byteArr, &object->operatorName);
#else
        ret = cosem_setString(e->value.byteArr, object->operatorName,
                              object->operatorName != NULL ? (uint16_t)strlen(object->operatorName) : 0);
#endif /*DLMS_IGNORE_MALLOC */
        break;
    case 3:
        ret = cosem_setEnum(e->value.byteArr, object->status);
        break;
    case 4:
        ret = cosem_setEnum(e->value.byteArr, object->circuitSwitchStatus);
        break;
    case 5:
        ret = cosem_setEnum(e->value.byteArr, object->packetSwitchStatus);
        break;
    case 6:
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) == 0)
        {
            if (object->base.version == 0)
            {
                if ((ret = bb_setUInt8(data, 4)) != 0 ||
                    /*cellId. */
                    (ret = cosem_setUInt16(data, (uint16_t)object->cellInfo.cellId)) != 0)
                {
                    return ret;
                }
            }
            else
            {
                if ((ret = bb_setUInt8(data, 7)) != 0 ||
                    /*cellId. */
                    (ret = cosem_setUInt32(data, object->cellInfo.cellId)) != 0)
                {
                    return ret;
                }
            }
            /*LocationId. */
            if ((ret = cosem_setUInt16(data, object->cellInfo.locationId)) != 0 ||
                /*SignalQuality. */
                (ret = cosem_setUInt8(data, object->cellInfo.signalQuality)) != 0 ||
                /*Ber. */
                (ret = cosem_setUInt8(data, object->cellInfo.ber)) != 0)
            {
                return ret;
            }
            if (object->base.version > 0)
            {
                if (/*mobileCountryCode. */
                    (ret = cosem_setUInt16(data, object->cellInfo.mobileCountryCode)) != 0 ||
                    /*MobileNetworkCode. */
                    (ret = cosem_setUInt16(data, object->cellInfo.mobileNetworkCode)) != 0 ||
                    /*ChannelNumber. */
                    (ret = cosem_setUInt32(data, object->cellInfo.channelNumber)) != 0)
                {
                }
            }
        }
        break;
    case 7:
        if ((ret = cosem_setArray(data, object->adjacentCells.size)) == 0)
        {
            for (pos = 0; pos != object->adjacentCells.size; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->adjacentCells, pos, (void **)&it, sizeof(gxAdjacentCell))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->adjacentCells, pos, (void **)&it)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = cosem_setStructure(data, 2)) != 0)
                {
                    break;
                }
                if (object->base.version == 0)
                {
                    /*cellId. */
                    if ((ret = cosem_setUInt16(data, (uint16_t)it->cellId)) != 0)
                    {
                        break;
                    }
                }
                else
                {
                    /*cellId. */
                    if ((ret = cosem_setUInt32(data, it->cellId)) != 0)
                    {
                        break;
                    }
                }
                /*SignalQuality. */
                if ((ret = cosem_setUInt8(data, it->signalQuality)) != 0)
                {
                    break;
                }
            }
        }
        break;
    case 8:
        ret = cosem_setDateTime(e->value.byteArr, &object->captureTime);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
int cosem_getParameterMonitor(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxByteBuffer *data = e->value.byteArr;
    gxParameterMonitor *object = (gxParameterMonitor *)e->target;
#if DLMS_PARAMETER_MONITOR_VERSION >= 1
    if (object->base.version >= 1)
    {
        switch (e->index)
        {
        case 5:
            if (object->parameterListName.vt == DLMS_DATA_TYPE_NONE)
            {
                ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_OCTET_STRING);
                return ret == 0 ? bb_setUInt8(e->value.byteArr, 0) : ret;
            }
            return var_getBytes(&object->parameterListName, e->value.byteArr);
        case 6:
            return cosem_setEnum(e->value.byteArr, object->hashAlgorithmId);
        case 7:
            if (object->parameterValueDigest.vt == DLMS_DATA_TYPE_NONE)
            {
                ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_OCTET_STRING);
                return ret == 0 ? bb_setUInt8(e->value.byteArr, 0) : ret;
            }
            return var_getBytes(&object->parameterValueDigest, e->value.byteArr);
        case 8:
            if (object->parameterValues.vt == DLMS_DATA_TYPE_NONE)
            {
                ret = bb_setUInt8(e->value.byteArr, DLMS_DATA_TYPE_STRUCTURE);
                return ret == 0 ? bb_setUInt8(e->value.byteArr, 0) : ret;
            }
            return var_getBytes(&object->parameterValues, e->value.byteArr);
        default:
            break;
        }
    }
#endif
    switch (e->index)
    {
    case 2:
    {
        if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
            (ret = bb_setUInt8(data, 4)) != 0)
        {
            return ret;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (object->changedParameter.target == NULL)
        {
            if ((ret = cosem_setUInt16(data, 0)) != 0 ||
                (ret = cosem_setOctetString2(data, EMPTY_LN, 6)) != 0 ||
                (ret = cosem_setInt8(data, 0)) != 0 ||
                (ret = bb_setUInt8(data, 0)) != 0)
            {
                /*Error code is returned at the end of the function. */
            }
        }
        else
        {
            if ((ret = cosem_setUInt16(data, object->changedParameter.target->objectType)) != 0 ||
                (ret = cosem_setOctetString2(data, object->changedParameter.target->logicalName, 6)) != 0 ||
                (ret = cosem_setInt8(data, object->changedParameter.attributeIndex)) != 0 ||
                (ret = cosem_setVariant(data, &object->changedParameter.value)) != 0)
            {
                /*Error code is returned at the end of the function. */
            }
        }
#else
        if ((ret = cosem_setUInt16(data, object->changedParameter.type)) != 0 ||
            (ret = cosem_setOctetString2(data, object->changedParameter.logicalName, 6)) != 0 ||
            (ret = cosem_setInt8(data, object->changedParameter.attributeIndex)) != 0 ||
            (ret = cosem_setVariant(data, &object->changedParameter.value)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    break;
    case 3:
        ret = cosem_setDateTimeAsOctetString(e->value.byteArr, &object->captureTime);
        break;
    case 4:
    {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxTarget *it;
#else
        gxKey *it;
#endif /*DLMS_IGNORE_MALLOC */
        if ((ret = cosem_setArray(data, object->parameters.size)) == 0)
        {
            for (pos = 0; pos != object->parameters.size; ++pos)
            {
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->parameters, pos, (void **)&it, sizeof(gxTarget))) != 0 ||
#else
                if ((ret = arr_getByIndex(&object->parameters, pos, (void **)&it)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    (ret = bb_setUInt8(data, 3)) != 0 ||
                    /*Type. */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_UINT16)) != 0 ||
                    (ret = bb_setUInt16(data, OBJECT_TYPE)) != 0 ||
                    /*LN */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, 6)) != 0 ||
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = bb_set(data, it->logicalName, 6)) != 0 ||
#else
                    (ret = bb_set(data, it->target->logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    /*attributeIndex */
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_INT8)) != 0 ||
                    (ret = bb_setUInt8(data, it->attributeIndex)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->parameters, pos, (void **)&it)) != 0 ||
                    (ret = cosem_setStructure(data, 3)) != 0 ||
                    /*Type. */
                    (ret = cosem_setUInt16(data, ((gxObject *)it->key)->objectType)) != 0 ||
                    /*LN */
                    (ret = cosem_setOctetString2(data, ((gxObject *)it->key)->logicalName, 6)) != 0 ||
                    /*attributeIndex */
                    (ret = cosem_setInt8(data, ((gxTarget *)it->value)->attributeIndex)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
        }
    }
    break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
int cosem_getLlcSscsSetup(
    gxValueEventArg *e)
{
    int ret;
    gxLlcSscsSetup *object = (gxLlcSscsSetup *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setUInt16(e->value.byteArr, object->serviceNodeAddress);
        break;
    case 3:
        ret = cosem_setUInt16(e->value.byteArr, object->baseNodeAddress);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
int cosem_getPrimeNbOfdmPlcPhysicalLayerCounters(
    gxValueEventArg *e)
{
    int ret;
    gxPrimeNbOfdmPlcPhysicalLayerCounters *object = (gxPrimeNbOfdmPlcPhysicalLayerCounters *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setUInt16(e->value.byteArr, object->crcIncorrectCount);
        break;
    case 3:
        ret = cosem_setUInt16(e->value.byteArr, object->crcFailedCount);
        break;
    case 4:
        ret = cosem_setUInt16(e->value.byteArr, object->txDropCount);
        break;
    case 5:
        ret = cosem_setUInt16(e->value.byteArr, object->rxDropCount);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
int cosem_getPrimeNbOfdmPlcMacSetup(
    gxValueEventArg *e)
{
    int ret;
    gxPrimeNbOfdmPlcMacSetup *object = (gxPrimeNbOfdmPlcMacSetup *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setUInt8(e->value.byteArr, object->macMinSwitchSearchTime);
        break;
    case 3:
        ret = cosem_setUInt8(e->value.byteArr, object->macMaxPromotionPdu);
        break;
    case 4:
        ret = cosem_setUInt8(e->value.byteArr, object->macPromotionPduTxPeriod);
        break;
    case 5:
        ret = cosem_setUInt8(e->value.byteArr, object->macBeaconsPerFrame);
        break;
    case 6:
        ret = cosem_setUInt8(e->value.byteArr, object->macScpMaxTxAttempts);
        break;
    case 7:
        ret = cosem_setUInt8(e->value.byteArr, object->macCtlReTxTimer);
        break;
    case 8:
        ret = cosem_setUInt8(e->value.byteArr, object->macMaxCtlReTx);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
int cosem_getPrimeNbOfdmPlcMacFunctionalParameters(
    gxValueEventArg *e)
{
    int ret;
    gxPrimeNbOfdmPlcMacFunctionalParameters *object = (gxPrimeNbOfdmPlcMacFunctionalParameters *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setInt16(e->value.byteArr, object->lnId);
        break;
    case 3:
        ret = cosem_setUInt8(e->value.byteArr, object->lsId);
        break;
    case 4:
        ret = cosem_setUInt8(e->value.byteArr, object->sId);
        break;
    case 5:
    {
        ret = cosem_setOctetString(e->value.byteArr, &object->sna);
    }
    break;
    case 6:
        ret = cosem_setEnum(e->value.byteArr, object->state);
        break;
    case 7:
        ret = cosem_setInt16(e->value.byteArr, object->scpLength);
        break;
    case 8:
        ret = cosem_setUInt8(e->value.byteArr, object->nodeHierarchyLevel);
        break;
    case 9:
        ret = cosem_setUInt8(e->value.byteArr, object->beaconSlotCount);
        break;
    case 10:
        ret = cosem_setUInt8(e->value.byteArr, object->beaconRxSlot);
        break;
    case 11:
        ret = cosem_setUInt8(e->value.byteArr, object->beaconTxSlot);
        break;
    case 12:
        ret = cosem_setUInt8(e->value.byteArr, object->beaconRxFrequency);
        break;
    case 13:
        ret = cosem_setUInt8(e->value.byteArr, object->beaconTxFrequency);
        break;
    case 14:
        ret = cosem_setUInt16(e->value.byteArr, (uint16_t)object->capabilities);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
int cosem_getPrimeNbOfdmPlcMacCounters(
    gxValueEventArg *e)
{
    int ret;
    gxPrimeNbOfdmPlcMacCounters *object = (gxPrimeNbOfdmPlcMacCounters *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setUInt32(e->value.byteArr, object->txDataPktCount);
        break;
    case 3:
        ret = cosem_setUInt32(e->value.byteArr, object->rxDataPktCount);
        break;
    case 4:
        ret = cosem_setUInt32(e->value.byteArr, object->txCtrlPktCount);
        break;
    case 5:
        ret = cosem_setUInt32(e->value.byteArr, object->rxCtrlPktCount);
        break;
    case 6:
        ret = cosem_setUInt32(e->value.byteArr, object->csmaFailCount);
        break;
    case 7:
        ret = cosem_setUInt32(e->value.byteArr, object->csmaChBusyCount);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA

int cosem_getMulticastEntries(gxValueEventArg *e)
{
    gxMacMulticastEntry *it;
    int ret;
    uint16_t pos;
    gxPrimeNbOfdmPlcMacNetworkAdministrationData *object = (gxPrimeNbOfdmPlcMacNetworkAdministrationData *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if ((ret = cosem_setArray(data, object->multicastEntries.size)) == 0)
    {
        for (pos = 0; pos != object->multicastEntries.size; ++pos)
        {
            if ((ret = cosem_setStructure(data, 2)) != 0)
            {
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->multicastEntries, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->multicastEntries, pos, (void **)&it, sizeof(gxMacMulticastEntry))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */

            if ((ret = cosem_setInt8(data, it->id)) != 0 ||
                (ret = cosem_setInt16(data, it->members)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int cosem_getSwitchTable(gxValueEventArg *e)
{
    uint16_t *it;
    int ret;
    uint16_t pos;
    gxPrimeNbOfdmPlcMacNetworkAdministrationData *object = (gxPrimeNbOfdmPlcMacNetworkAdministrationData *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if ((ret = cosem_setArray(data, object->switchTable.size)) == 0)
    {
        for (pos = 0; pos != object->switchTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->switchTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->switchTable, pos, (void **)&it, sizeof(short))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            if ((ret = cosem_setInt16(data, *it)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int cosem_getDirectTable(gxValueEventArg *e)
{
    gxMacDirectTable *it;
    int ret;
    uint16_t pos;
    gxPrimeNbOfdmPlcMacNetworkAdministrationData *object = (gxPrimeNbOfdmPlcMacNetworkAdministrationData *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if ((ret = cosem_setArray(data, object->directTable.size)) == 0)
    {
        for (pos = 0; pos != object->directTable.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->directTable, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->directTable, pos, (void **)&it, sizeof(gxMacDirectTable))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */

            if ((ret = cosem_setStructure(data, 7)) != 0 ||
                (ret = cosem_setInt16(data, it->sourceSId)) != 0 ||
                (ret = cosem_setInt16(data, it->sourceLnId)) != 0 ||
                (ret = cosem_setInt16(data, it->sourceLcId)) != 0 ||
                (ret = cosem_setInt16(data, it->destinationSId)) != 0 ||
                (ret = cosem_setInt16(data, it->destinationLnId)) != 0 ||
                (ret = cosem_setInt16(data, it->destinationLcId)) != 0 ||
                (ret = cosem_setOctetString2(data, it->did, sizeof(it->did))) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int cosem_getAvailableSwitches(gxValueEventArg *e)
{
    gxMacAvailableSwitch *it;
    int ret;
    uint16_t pos;
    gxPrimeNbOfdmPlcMacNetworkAdministrationData *object = (gxPrimeNbOfdmPlcMacNetworkAdministrationData *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if ((ret = cosem_setArray(data, object->availableSwitches.size)) == 0)
    {
        for (pos = 0; pos != object->availableSwitches.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->availableSwitches, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->availableSwitches, pos, (void **)&it, sizeof(gxMacAvailableSwitch))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */

            if ((ret = cosem_setStructure(data, 5)) != 0 ||
                (ret = cosem_setOctetString2(data, it->sna.data, (uint16_t)it->sna.size)) != 0 ||
                (ret = cosem_setInt16(data, it->lsId)) != 0 ||
                (ret = cosem_setInt8(data, it->level)) != 0 ||
                (ret = cosem_setInt8(data, it->rxLevel)) != 0 ||
                (ret = cosem_setInt8(data, it->rxSnr)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int cosem_getCommunications(gxValueEventArg *e)
{
    gxMacPhyCommunication *it;
    int ret;
    uint16_t pos;
    gxPrimeNbOfdmPlcMacNetworkAdministrationData *object = (gxPrimeNbOfdmPlcMacNetworkAdministrationData *)e->target;
    gxByteBuffer *data = e->value.byteArr;
    if ((ret = cosem_setArray(data, object->communications.size)) == 0)
    {
        for (pos = 0; pos != object->communications.size; ++pos)
        {
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(&object->communications, pos, (void **)&it)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->communications, pos, (void **)&it, sizeof(gxMacPhyCommunication))) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */

            if ((ret = cosem_setStructure(data, 9)) != 0 ||
                (ret = cosem_setOctetString2(data, it->eui, sizeof(it->eui))) != 0 ||
                (ret = cosem_setInt8(data, it->txPower)) != 0 ||
                (ret = cosem_setInt8(data, it->txCoding)) != 0 ||
                (ret = cosem_setInt8(data, it->rxCoding)) != 0 ||
                (ret = cosem_setInt8(data, it->rxLvl)) != 0 ||
                (ret = cosem_setInt8(data, it->snr)) != 0 ||
                (ret = cosem_setInt8(data, it->txPowerModified)) != 0 ||
                (ret = cosem_setInt8(data, it->txCodingModified)) != 0 ||
                (ret = cosem_setInt8(data, it->rxCodingModified)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int cosem_getPrimeNbOfdmPlcMacNetworkAdministrationData(
    gxValueEventArg *e)
{
    int ret;
    switch (e->index)
    {
    case 2:
        ret = cosem_getMulticastEntries(e);
        break;
    case 3:
        ret = cosem_getSwitchTable(e);
        break;
    case 4:
        ret = cosem_getDirectTable(e);
        break;
    case 5:
        ret = cosem_getAvailableSwitches(e);
        break;
    case 6:
        ret = cosem_getCommunications(e);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
int cosem_getPrimeNbOfdmPlcApplicationsIdentification(
    gxValueEventArg *e)
{
    int ret;
    gxPrimeNbOfdmPlcApplicationsIdentification *object = (gxPrimeNbOfdmPlcApplicationsIdentification *)e->target;
    switch (e->index)
    {
    case 2:
    {
        ret = cosem_setOctetString2(e->value.byteArr, object->firmwareVersion.data, (uint16_t)object->firmwareVersion.size);
    }
    break;
    case 3:
        ret = cosem_setUInt16(e->value.byteArr, object->vendorId);
        break;
    case 4:
        ret = cosem_setUInt16(e->value.byteArr, object->productId);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */
#ifndef DLMS_IGNORE_ARBITRATOR
int cosem_getArbitrator(gxValueEventArg *e)
{
    int ret;
    uint16_t pos;
    gxActionItem *it;
    gxByteBuffer *data = e->value.byteArr;
    gxArbitrator *object = (gxArbitrator *)e->target;
    switch (e->index)
    {
    case 2:
    {
        if ((ret = cosem_setArray(data, object->actions.size)) == 0)
        {
            for (pos = 0; pos != object->actions.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->actions, pos, (void **)&it)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->actions, pos, (void **)&it, sizeof(gxActionItem))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_STRUCTURE)) != 0 ||
                    /*Count */
                    (ret = bb_setUInt8(data, 2)) != 0 ||
                    (ret = bb_setUInt8(data, DLMS_DATA_TYPE_OCTET_STRING)) != 0 ||
                    (ret = bb_setUInt8(data, 6)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = bb_set(data, obj_getLogicalName((gxObject *)it->script), 6)) != 0 ||
#else
                    (ret = bb_set(data, it->logicalName, 6)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    (ret = cosem_setUInt16(data, it->scriptSelector)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 3:
    {
        bitArray *a;
        if ((ret = cosem_setArray(data, object->permissionsTable.size)) == 0)
        {
            for (pos = 0; pos != object->permissionsTable.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->permissionsTable, pos, (void **)&a)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->permissionsTable, pos, (void **)&a, sizeof(bitArray))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(a->size, data)) != 0)
                {
                    break;
                }
                ret = bb_set(e->value.byteArr, a->data, ba_getByteCount(a->size));
            }
        }
    }
    break;
    case 4:
    {
        dlmsVARIANT *v;
        if ((ret = cosem_setArray(data, object->weightingsTable.size)) == 0)
        {
            for (pos = 0; pos != object->weightingsTable.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->weightingsTable, pos, (void **)&v)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->weightingsTable, pos, (void **)&v, sizeof(dlmsVARIANT))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = cosem_setVariant(data, v)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 5:
    {
        bitArray *a;
        if ((ret = cosem_setArray(data, object->mostRecentRequestsTable.size)) == 0)
        {
            for (pos = 0; pos != object->mostRecentRequestsTable.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->mostRecentRequestsTable, pos, (void **)&a)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->mostRecentRequestsTable, pos, (void **)&a, sizeof(bitArray))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = bb_setUInt8(data, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
                    (ret = hlp_setObjectCount(a->size, data)) != 0)
                {
                    break;
                }
                ret = bb_set(e->value.byteArr, a->data, ba_getByteCount(a->size));
            }
        }
    }
    break;
    case 6:
        ret = cosem_setUInt8(data, object->lastOutcome);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ARBITRATOR */

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
int cosem_getIec8802LlcType1Setup(
    gxValueEventArg *e)
{
    int ret = 0;
    gxByteBuffer *data = e->value.byteArr;
    gxIec8802LlcType1Setup *object = (gxIec8802LlcType1Setup *)e->target;
    if (e->index == 2)
    {
        ret = cosem_setUInt16(data, object->maximumOctetsUiPdu);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
int cosem_getIec8802LlcType2Setup(
    gxValueEventArg *e)
{
    int ret = 0;
    gxByteBuffer *data = e->value.byteArr;
    gxIec8802LlcType2Setup *object = (gxIec8802LlcType2Setup *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setUInt8(data, object->transmitWindowSizeK);
        break;
    case 3:
        ret = cosem_setUInt8(data, object->transmitWindowSizeRW);
        break;
    case 4:
        ret = cosem_setUInt16(data, object->maximumOctetsPdu);
        break;
    case 5:
        ret = cosem_setUInt8(data, object->maximumNumberTransmissions);
        break;
    case 6:
        ret = cosem_setUInt16(data, object->acknowledgementTimer);
        break;
    case 7:
        ret = cosem_setUInt16(data, object->bitTimer);
        break;
    case 8:
        ret = cosem_setUInt16(data, object->rejectTimer);
        break;
    case 9:
        ret = cosem_setUInt16(data, object->busyStateTimer);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
int cosem_getIec8802LlcType3Setup(
    gxValueEventArg *e)
{
    int ret = 0;
    gxByteBuffer *data = e->value.byteArr;
    gxIec8802LlcType3Setup *object = (gxIec8802LlcType3Setup *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setUInt16(data, object->maximumOctetsACnPdu);
        break;
    case 3:
        ret = cosem_setUInt8(data, object->maximumTransmissions);
        break;
    case 4:
        ret = cosem_setUInt16(data, object->acknowledgementTime);
        break;
    case 5:
        ret = cosem_setUInt16(data, object->receiveLifetime);
        break;
    case 6:
        ret = cosem_setUInt16(data, object->transmitLifetime);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
int cosem_getSFSKActiveInitiator(
    gxValueEventArg *e)
{
    int ret;
    gxByteBuffer *data = e->value.byteArr;
    gxSFSKActiveInitiator *object = (gxSFSKActiveInitiator *)e->target;
    if (e->index == 2)
    {
        if ((ret = cosem_setStructure(data, 3)) == 0 &&
            (ret = cosem_setOctetString(data, &object->systemTitle)) == 0 &&
            (ret = cosem_setUInt16(data, object->macAddress)) == 0 &&
            (ret = cosem_setUInt8(data, object->lSapSelector)) == 0)
        {
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
int cosem_getFSKMacCounters(
    gxValueEventArg *e)
{
    int ret = 0;
    uint16_t pos;
    gxByteBuffer *data = e->value.byteArr;
    gxFSKMacCounters *object = (gxFSKMacCounters *)e->target;
    switch (e->index)
    {
    case 2:
    {
        gxUint16PairUint32 *it;
        if ((ret = cosem_setArray(data, object->synchronizationRegister.size)) == 0)
        {
            for (pos = 0; pos != object->synchronizationRegister.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->synchronizationRegister, pos, (void **)&it)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->synchronizationRegister, pos, (void **)&it, sizeof(gxFSKMacCounters))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = cosem_setStructure(data, 2)) != 0 ||
                    (ret = cosem_setUInt16(data, it->first)) != 0 ||
                    (ret = cosem_setUInt32(data, it->second)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 3:
    {
        if ((ret = cosem_setStructure(data, 5)) == 0 &&
            (ret = cosem_setUInt32(data, object->physicalLayerDesynchronization)) == 0 &&
            (ret = cosem_setUInt32(data, object->timeOutNotAddressedDesynchronization)) == 0 &&
            (ret = cosem_setUInt32(data, object->timeOutFrameNotOkDesynchronization)) == 0 &&
            (ret = cosem_setUInt32(data, object->writeRequestDesynchronization)) == 0 &&
            (ret = cosem_setUInt32(data, object->wrongInitiatorDesynchronization)) == 0)
        {
        }
    }
    break;
    case 4:
    {
        gxUint16PairUint32 *it;
        if ((ret = cosem_setArray(data, object->broadcastFramesCounter.size)) == 0)
        {
            for (pos = 0; pos != object->broadcastFramesCounter.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->broadcastFramesCounter, pos, (void **)&it)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->broadcastFramesCounter, pos, (void **)&it, sizeof(gxFSKMacCounters))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = cosem_setStructure(data, 2)) != 0 ||
                    (ret = cosem_setUInt16(data, it->first)) != 0 ||
                    (ret = cosem_setUInt32(data, it->second)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 5:
        ret = cosem_setUInt32(data, object->repetitionsCounter);
        break;
    case 6:
        ret = cosem_setUInt32(data, object->transmissionsCounter);
        break;
    case 7:
        ret = cosem_setUInt32(data, object->crcOkFramesCounter);
        break;
    case 8:
        ret = cosem_setUInt32(data, object->crcNOkFramesCounter);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */

#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
int cosem_getSFSKMacSynchronizationTimeouts(
    gxValueEventArg *e)
{
    int ret = 0;
    gxByteBuffer *data = e->value.byteArr;
    gxSFSKMacSynchronizationTimeouts *object = (gxSFSKMacSynchronizationTimeouts *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setUInt16(data, object->searchInitiatorTimeout);
        break;
    case 3:
        ret = cosem_setUInt16(data, object->synchronizationConfirmationTimeout);
        break;
    case 4:
        ret = cosem_setUInt16(data, object->timeOutNotAddressed);
        break;
    case 5:
        ret = cosem_setUInt16(data, object->timeOutFrameNotOK);
        break;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
int cosem_getSFSKPhyMacSetUp(
    gxValueEventArg *e)
{
    int ret = 0;
    gxByteBuffer *data = e->value.byteArr;
    gxSFSKPhyMacSetUp *object = (gxSFSKPhyMacSetUp *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setEnum(data, object->initiatorElectricalPhase);
        break;
    case 3:
        ret = cosem_setEnum(data, object->deltaElectricalPhase);
        break;
    case 4:
        ret = cosem_setUInt8(data, object->maxReceivingGain);
        break;
    case 5:
        ret = cosem_setUInt8(data, object->maxTransmittingGain);
        break;
    case 6:
        ret = cosem_setUInt8(data, object->searchInitiatorThreshold);
        break;
    case 7:
    {
        if ((ret = cosem_setStructure(data, 2)) == 0 &&
            (ret = cosem_setUInt32(data, object->markFrequency)) == 0 &&
            (ret = cosem_setUInt32(data, object->spaceFrequency)) == 0)
        {
        }
        break;
    }
    case 8:
        ret = cosem_setUInt16(data, object->macAddress);
        break;
    case 9:
    {
        uint16_t pos;
        uint16_t *it;
        if ((ret = cosem_setArray(data, object->macGroupAddresses.size)) == 0)
        {
            for (pos = 0; pos != object->macGroupAddresses.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->macGroupAddresses, pos, (void **)&it)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->macGroupAddresses, pos, (void **)&it, sizeof(uint16_t))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = cosem_setUInt16(data, *it)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 10:
        ret = cosem_setEnum(data, object->repeater);
        break;
    case 11:
        ret = cosem_setBoolean(data, object->repeaterStatus);
        break;
    case 12:
        ret = cosem_setUInt8(data, object->minDeltaCredit);
        break;
    case 13:
        ret = cosem_setUInt16(data, object->initiatorMacAddress);
        break;
    case 14:
        ret = cosem_setBoolean(data, object->synchronizationLocked);
        break;
    case 15:
        ret = cosem_setEnum(data, object->transmissionSpeed);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */
#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
int cosem_getSFSKReportingSystemList(
    gxValueEventArg *e)
{
    int ret = DLMS_ERROR_CODE_OK;
    gxByteBuffer *data = e->value.byteArr;
    gxSFSKReportingSystemList *object = (gxSFSKReportingSystemList *)e->target;
    if (e->index == 2)
    {
        uint16_t pos;
        gxByteBuffer *it;
        if ((ret = cosem_setArray(data, object->reportingSystemList.size)) == 0)
        {
            for (pos = 0; pos != object->reportingSystemList.size; ++pos)
            {
#ifndef DLMS_IGNORE_MALLOC
                if ((ret = arr_getByIndex(&object->reportingSystemList, pos, (void **)&it)) != 0)
                {
                    break;
                }
#else
                if ((ret = arr_getByIndex(&object->reportingSystemList, pos, (void **)&it, sizeof(uint16_t))) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_MALLOC */
                if ((ret = cosem_setOctetString(data, it)) != 0)
                {
                    break;
                }
            }
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST */

#ifndef DLMS_IGNORE_LTE_MONITORING
int cosem_getLteMonitoring(
    gxValueEventArg *e)
{
    int ret;
    gxByteBuffer *data = e->value.byteArr;
    gxLteMonitoring *object = (gxLteMonitoring *)e->target;
    if (e->index == 2)
    {
        if ((ret = cosem_setStructure(data, 9)) == 0 &&
            (ret = cosem_setUInt16(data, object->networkParameters.t3402)) == 0 &&
            (ret = cosem_setUInt16(data, object->networkParameters.t3412)) == 0 &&
            (ret = cosem_setUInt32(data, object->networkParameters.t3412ext2)) == 0 &&
            (ret = cosem_setUInt16(data, object->networkParameters.t3324)) == 0 &&
            (ret = cosem_setUInt32(data, object->networkParameters.teDRX)) == 0 &&
            (ret = cosem_setUInt16(data, object->networkParameters.tPTW)) == 0 &&
            (ret = cosem_setInt8(data, object->networkParameters.qRxlevMin)) == 0 &&
            (ret = cosem_setInt8(data, object->networkParameters.qRxlevMinCE)) == 0 &&
            (ret = cosem_setInt8(data, object->networkParameters.qRxLevMinCE1)) == 0)
        {
        }
    }
    else if (e->index == 3)
    {
        if ((ret = cosem_setStructure(data, 4)) == 0 &&
            (ret = cosem_setInt8(data, object->qualityOfService.signalQuality)) == 0 &&
            (ret = cosem_setInt8(data, object->qualityOfService.signalLevel)) == 0 &&
            (ret = cosem_setInt8(data, object->qualityOfService.signalToNoiseRatio)) == 0 &&
            (ret = cosem_setEnum(data, object->qualityOfService.coverageEnhancement)) == 0)
        {
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_LTE_MONITORING */

#ifndef DLMS_IGNORE_NTP_SETUP

int getAuthenticationKeys(gxArray *list, gxValueEventArg *e)
{
    int ret = 0;
#ifdef DLMS_IGNORE_MALLOC
    gxNtpKey *it;
#else
    gxKey3 *it;
#endif /*DLMS_IGNORE_MALLOC */
    uint16_t pos;
    if ((ret = cosem_setArray(e->value.byteArr, list->size)) == 0)
    {
        for (pos = 0; pos != list->size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex(list, pos, (void **)&it, sizeof(gxNtpKey))) != 0 ||
                (ret = cosem_setStructure(e->value.byteArr, 2)) != 0 ||
                (ret = cosem_setUInt32(e->value.byteArr, it->id)) != 0 ||
                (ret = cosem_setOctetString2(e->value.byteArr, it->key, it->size)) != 0)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(list, pos, (void **)&it)) != 0 ||
                (ret = cosem_setStructure(e->value.byteArr, 2)) != 0 ||
                (ret = cosem_setUInt32(e->value.byteArr, it->key)) != 0 ||
                (ret = cosem_setOctetString2(e->value.byteArr, ((gxByteBuffer *)it->value)->data, ((gxByteBuffer *)it->value)->size)) != 0)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
    }
    return ret;
}

int cosem_getNtpSetup(
    gxValueEventArg *e)
{
    int ret = 0;
    gxNtpSetup *object = (gxNtpSetup *)e->target;
    switch (e->index)
    {
    case 2:
        ret = cosem_setBoolean(e->value.byteArr, object->activated);
        break;
    case 3:
        ret = cosem_setOctetString2(e->value.byteArr, object->serverAddress.data, object->serverAddress.size);
        break;
    case 4:
        ret = cosem_setUInt16(e->value.byteArr, object->port);
        break;
    case 5:
        ret = cosem_setEnum(e->value.byteArr, object->authentication);
        break;
    case 6:
        ret = getAuthenticationKeys(&object->keys, e);
        break;
    case 7:
        ret = cosem_setOctetString2(e->value.byteArr, object->clientKey.data, object->clientKey.size);
        break;
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_NTP_SETUP */
