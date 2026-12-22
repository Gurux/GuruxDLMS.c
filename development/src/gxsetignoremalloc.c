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

#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif

#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <string.h>
#include <math.h>

#include "../include/gxset.h"
#include "../include/dlms.h"
#include "../include/gxkey.h"
#include "../include/cosem.h"
#include "../include/gxget.h"
#include "../include/server.h"

/* Get item from the buffer if DLMS_IGNORE_MALLOC is defined. */
/* Otherwice create the object dynamically. */
int cosem_getArrayItem(gxArray *arr, uint16_t index, void **value, uint16_t itemSize)
{
#ifdef DLMS_IGNORE_MALLOC
    return arr_getByIndex2(arr, index, value, itemSize);
#else
    unsigned char *it = gxcalloc(1, itemSize);
    int ret;
    (void)index;
    if (it == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    *value = it;
    ret = arr_push(arr, it);
    if (ret != 0)
    {
        gxfree(it);
        *value = NULL;
    }
    return ret;
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
}

int cosem_verifyArray(gxByteBuffer *bb, gxArray *arr, uint16_t *count)
{
    int ret;

#ifdef DLMS_IGNORE_MALLOC
    *count = arr_getCapacity(arr);
    ret = cosem_checkArray(bb, count);
    if (ret == 0)
    {
        arr->size = *count;
    }
    return ret;
#else
    *count = 0xFFFF;
    ret = cosem_checkArray(bb, count);
    if (ret == 0)
    {
        ret = arr_capacity(arr, *count);
    }
    return ret;
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
}

int cosem_getVariantArrayItem(variantArray *arr, uint16_t index, dlmsVARIANT **value)
{
#ifdef DLMS_IGNORE_MALLOC
    return va_getByIndex(arr, index, value);
#else
    dlmsVARIANT *it = gxmalloc(sizeof(dlmsVARIANT));
    (void)index;
    var_init(it);
    *value = it;
    return va_push(arr, it);
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
}

int cosem_verifyVariantArray(gxByteBuffer *bb, variantArray *arr, uint16_t *count)
{
    int ret;

#ifdef DLMS_IGNORE_MALLOC
    *count = va_getCapacity(arr);
    ret = cosem_checkArray(bb, count);
    if (ret == 0)
    {
        arr->size = *count;
    }
    return ret;
#else
    *count = 0xFFFF;
    ret = cosem_checkArray(bb, count);
    if (ret == 0)
    {
        va_capacity(arr, *count);
    }
    return ret;
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
}

int cosem_verifyObjectArray(gxByteBuffer *bb, objectArray *arr, uint16_t *count)
{
    int ret;

#ifdef DLMS_IGNORE_MALLOC
    *count = oa_getCapacity(arr);
    ret = cosem_checkArray(bb, count);
    if (ret == 0)
    {
        arr->size = *count;
    }
    return ret;
#else
    *count = 0xFFFF;
    ret = cosem_checkArray(bb, count);
    if (ret == 0)
    {
        oa_capacity(arr, *count);
    }
    return ret;
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
}

int cosem_updateVariant(dlmsVARIANT *target, gxValueEventArg *e)
{
    int ret;
    /*If data is coming in action it's plain value. */
    if (e->action)
    {
#ifndef DLMS_IGNORE_MALLOC
        ret = var_copy(target, &e->value);
#else
        if (e->value.vt == (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF) ||
            e->value.vt == (DLMS_DATA_TYPE_STRING | DLMS_DATA_TYPE_BYREF) ||
            e->value.vt == (DLMS_DATA_TYPE_STRING_UTF8 | DLMS_DATA_TYPE_BYREF))
        {
            if ((target->vt & e->value.vt) == 0)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else
            {
                gxByteBuffer tmp;
                bb_attach(&tmp, target->pVal, target->size, target->capacity);
                bb_clear(&tmp);
                if ((ret = bb_set(&tmp, e->value.pVal, e->value.size)) == 0)
                {
                    target->size = e->value.size;
                }
            }
        }
        else
        {
            *target = e->value;
            ret = 0;
        }
#endif /*DLMS_IGNORE_MALLOC */
    }
    else
    {
        ret = cosem_getVariant(e->value.byteArr, target);
    }
    return ret;
}

#ifndef DLMS_IGNORE_DATA
int cosem_setData(gxValueEventArg *e)
{
    int ret;
    if (e->index == 2)
    {
        ret = cosem_updateVariant(&((gxData *)e->target)->value, e);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_DATA */

#ifndef DLMS_IGNORE_REGISTER
int cosem_setRegister(gxRegister *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    if (index == 2)
    {
        ret = cosem_getVariant(value->byteArr, &object->value);
    }
    else if (index == 3)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getInt8(value->byteArr, &object->scaler)) != 0 ||
            (ret = cosem_getEnum(value->byteArr, &object->unit)) != 0)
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
int cosem_setRegistertable(gxRegisterTable *object, unsigned char index, dlmsVARIANT *value)
{
    return legacy_setRegisterTable(object, index, value);
}
#endif /*DLMS_IGNORE_REGISTER_TABLE */

#ifndef DLMS_IGNORE_CLOCK
int cosem_setClock(dlmsSettings *settings, gxClock *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret;
    switch (index)
    {
    case 2:
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->time);
#ifndef DLMS_IGNORE_SERVER
        if (ret == 0)
        {
            /*If user set's new time transform it to the same time zone as the server is. */
            if (settings->server)
            {
                /*Convert time to UCT if time zone is given. */
                time_toUTC(&object->time);
                clock_updateDST(object, &object->time);
            }
        }
#endif /* DLMS_IGNORE_SERVER */
        break;
    case 3:
        ret = cosem_getInt16(value->byteArr, &object->timeZone);
        break;
    case 4:
        if ((ret = cosem_getUInt8(value->byteArr, &ch)) == 0)
        {
            object->status = (DLMS_CLOCK_STATUS)ch;
        }
        break;
    case 5:
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->begin);
#ifndef DLMS_IGNORE_SERVER
        if (ret == 0)
        {
            /*If user set's new time transform it to the same time zone as the server is. */
            if (settings->server)
            {
                /*Convert time to UCT if time zone is given. */
                time_toUTC(&object->time);
                clock_updateDST(object, &object->time);
            }
        }
#endif /* DLMS_IGNORE_SERVER */
        break;
    case 6:
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->end);
#ifndef DLMS_IGNORE_SERVER
        if (ret == 0)
        {
            /*If user set's new time transform it to the same time zone as the server is. */
            if (settings->server)
            {
                /*Convert time to UCT if time zone is given. */
                time_toUTC(&object->time);
                clock_updateDST(object, &object->time);
            }
        }
#endif /* DLMS_IGNORE_SERVER */
        break;
    case 7:
        ret = cosem_getInt8(value->byteArr, &object->deviation);
#ifndef DLMS_IGNORE_SERVER
        if (settings->server)
        {
            clock_updateDST(object, &object->time);
        }
#endif /* DLMS_IGNORE_SERVER */
        break;
    case 8:
        ret = cosem_getBoolean(value->byteArr, &object->enabled);
#ifndef DLMS_IGNORE_SERVER
        if (settings->server)
        {
            clock_updateDST(object, &object->time);
        }
#endif /*DLMS_IGNORE_SERVER */
        break;
    case 9:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->clockBase = (DLMS_CLOCK_BASE)ch;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_CLOCK */

#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR

/* The season profiles list is sorted according to season_start (in increasing order). */
int cosem_orderSeasonProfile(gxArray *profile)
{
    int ret = 0;
    uint16_t pos, pos2, minPos;
    gxSeasonProfile *sp, *sp2;
    uint32_t tmp, next1, next2;
    for (pos = 0; pos < profile->size - 1; ++pos)
    {
        if ((ret = arr_getByIndex2(profile, pos, (void **)&sp, sizeof(gxSeasonProfile))) != 0)
        {
            break;
        }
        next1 = time_toUnixTime2(&sp->start);
        next2 = next1;
        minPos = pos; /* GX_STATIC_SEASON_SORT: initialize the current minimum. */
        for (pos2 = pos + 1; pos2 < profile->size; ++pos2)
        {
            if ((ret = arr_getByIndex2(profile, pos2, (void **)&sp2, sizeof(gxSeasonProfile))) != 0)
            {
                break;
            }
            tmp = time_toUnixTime2(&sp2->start);
            if (tmp < next2)
            {
                next2 = tmp;
                minPos = pos2;
            }
        }
        if (ret != 0)
        {
            break;
        }
        if (next2 < next1)
        {
#ifdef DLMS_IGNORE_MALLOC
            gxSeasonProfile tmp;
            if ((ret = arr_swap(profile, pos, minPos, sizeof(gxSeasonProfile), (void *)&tmp)) != 0)
#else
            if ((ret = arr_swap(profile, pos, minPos)) != 0)
#endif
            {
                break;
            }
        }
    }
    return ret;
}

int updateSeasonProfile(gxArray *profile, dlmsVARIANT *data)
{
    uint16_t count;

    int ret, pos;
    gxSeasonProfile *sp = NULL;
    obj_clearSeasonProfile(profile);
    if ((ret = cosem_verifyArray(data->byteArr, profile, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
            if ((ret = cosem_getArrayItem(profile, pos, (void **)&sp, sizeof(gxSeasonProfile))) != 0 ||
                (ret = cosem_checkStructure(data->byteArr, 3)) != 0 ||
                (ret = cosem_getOctetString(data->byteArr, &sp->name)) != 0 ||
                (ret = cosem_getDateTimeFromOctetString(data->byteArr, &sp->start)) != 0 ||
                (ret = cosem_getOctetString(data->byteArr, &sp->weekName)) != 0)
            {
                break;
            }
#else
            if ((ret = cosem_getArrayItem(profile, pos, (void **)&sp, sizeof(gxSeasonProfile))) != 0 ||
                (ret = cosem_checkStructure(data->byteArr, 3)) != 0 ||
                (ret = cosem_getOctetString2(data->byteArr, sp->name.value, sizeof(sp->name.value), &sp->name.size)) != 0 ||
                (ret = cosem_getDateTimeFromOctetString(data->byteArr, &sp->start)) != 0 ||
                (ret = cosem_getOctetString2(data->byteArr, sp->weekName.value, sizeof(sp->weekName.value), &sp->weekName.size)) != 0)
            {
                break;
            }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
        }
    }
    if (ret == 0)
    {
        ret = cosem_orderSeasonProfile(profile);
    }
    return ret;
}

int updateWeekProfileTable(gxArray *profile, dlmsVARIANT *data)
{
    uint16_t count;

    int ret, pos;
    gxWeekProfile *wp = NULL;
    obj_clearWeekProfileTable(profile);
    if ((ret = cosem_verifyArray(data->byteArr, profile, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(profile, pos, (void **)&wp, sizeof(gxWeekProfile))) != 0 ||
                (ret = cosem_checkStructure(data->byteArr, 8)) != 0 ||
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
                (ret = cosem_getOctetString(data->byteArr, &wp->name)) != 0 ||
#else
                (ret = cosem_getOctetString2(data->byteArr, wp->name.value, sizeof(wp->name.value), &wp->name.size)) != 0 ||
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
                (ret = cosem_getUInt8(data->byteArr, &wp->monday)) != 0 ||
                (ret = cosem_getUInt8(data->byteArr, &wp->tuesday)) != 0 ||
                (ret = cosem_getUInt8(data->byteArr, &wp->wednesday)) != 0 ||
                (ret = cosem_getUInt8(data->byteArr, &wp->thursday)) != 0 ||
                (ret = cosem_getUInt8(data->byteArr, &wp->friday)) != 0 ||
                (ret = cosem_getUInt8(data->byteArr, &wp->saturday)) != 0 ||
                (ret = cosem_getUInt8(data->byteArr, &wp->sunday)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int updateDayProfileTable(dlmsSettings *settings, gxArray *profile, dlmsVARIANT *data)
{
    uint16_t count;
    uint16_t count2;

    int ret, pos, pos2;
    gxDayProfile *dp = NULL;
    gxDayProfileAction *ac = NULL;
    (void)settings;
    obj_clearDayProfileTable(profile);

    if ((ret = cosem_verifyArray(data->byteArr, profile, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
#if !defined(DLMS_IGNORE_OBJECT_POINTERS)
            unsigned char ln[6];
#endif

            if ((ret = cosem_getArrayItem(profile, pos, (void **)&dp, sizeof(gxDayProfile))) != 0)
            {
                break;
            }
            count2 = arr_getCapacity(&dp->daySchedules);
            if ((ret = cosem_checkStructure(data->byteArr, 2)) != 0 ||
                (ret = cosem_getUInt8(data->byteArr, &dp->dayId)) != 0 ||
                (ret = cosem_verifyArray(data->byteArr, &dp->daySchedules, &count2)) != 0)
            {
                break;
            }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            for (pos2 = 0; pos2 != count2; ++pos2)
            {
                if ((ret = cosem_getArrayItem(&dp->daySchedules, pos2, (void **)&ac, sizeof(gxDayProfileAction))) != 0 ||
                    (ret = cosem_checkStructure(data->byteArr, 3)) != 0 ||
                    (ret = cosem_getTimeFromOctetString(data->byteArr, &ac->startTime)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = cosem_getOctetString2(data->byteArr, ln, 6, NULL)) != 0 ||
#else
                    (ret = cosem_getOctetString2(data->byteArr, ac->scriptLogicalName, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    (ret = cosem_getUInt16(data->byteArr, &ac->scriptSelector)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SCRIPT_TABLE, ln, &ac->script)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            }
        }
    }
    return ret;
}

int cosem_setActivityCalendar(dlmsSettings *settings, gxActivityCalendar *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    if (index == 2)
    {
        ret = cosem_getOctetString(value->byteArr, &object->calendarNameActive);
    }
    else if (index == 3)
    {
        ret = updateSeasonProfile(&object->seasonProfileActive, value);
    }
    else if (index == 4)
    {
        ret = updateWeekProfileTable(&object->weekProfileTableActive, value);
    }
    else if (index == 5)
    {
        ret = updateDayProfileTable(settings, &object->dayProfileTableActive, value);
    }
    else if (index == 6)
    {
        ret = cosem_getOctetString(value->byteArr, &object->calendarNamePassive);
    }
    else if (index == 7)
    {
        ret = updateSeasonProfile(&object->seasonProfilePassive, value);
    }
    else if (index == 8)
    {
        ret = updateWeekProfileTable(&object->weekProfileTablePassive, value);
    }
    else if (index == 9)
    {
        ret = updateDayProfileTable(settings, &object->dayProfileTablePassive, value);
    }
    else if (index == 10)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->time);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /* DLMS_IGNORE_ACTIVITY_CALENDAR */

#ifndef DLMS_IGNORE_ACTION_SCHEDULE
int cosem_setActionSchedule(
    dlmsSettings *settings,
    gxActionSchedule *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret, pos;
    gxtime *tm;
    unsigned char ch;
    (void)settings;
    if (index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char ln[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
#else
            (ret = cosem_getOctetString2(value->byteArr, object->executedScriptLogicalName, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            (ret = cosem_getUInt16(value->byteArr, &object->executedScriptSelector)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (ret == 0)
        {
            if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SCRIPT_TABLE, ln, (gxObject **)&object->executedScript)) != 0)
            {
                /*Error code is returned at the end of the function. */
            }
        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->type = (DLMS_SINGLE_ACTION_SCHEDULE_TYPE)ch;
        }
    }
    else if (index == 4)
    {
        gxtime t;
        uint16_t count;

        arr_clear(&object->executionTime);

        if ((ret = cosem_verifyArray(value->byteArr, &object->executionTime, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->executionTime, pos, (void **)&tm, sizeof(gxtime))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getTimeFromOctetString(value->byteArr, &t)) != 0 ||
                    (ret = cosem_getDateFromOctetString(value->byteArr, tm)) != 0)
                {
                    break;
                }
#ifdef DLMS_USE_EPOCH_TIME
                time_clearTime(tm);
                time_clearDate(&t);
                time_addHours(tm, time_getHours(&t));
                time_addMinutes(tm, time_getMinutes(&t));
                time_addSeconds(tm, time_getSeconds(&t));
                tm->skip |= t.skip;
#else
                time_clearTime(tm);
                time_clearDate(&t);
                tm->value.tm_hour = t.value.tm_hour;
                tm->value.tm_min = t.value.tm_min;
                tm->value.tm_sec = t.value.tm_sec;
                tm->skip |= t.skip;
#endif /* DLMS_USE_EPOCH_TIME */
                tm->deviation = (short)0x8000;
                tm->skip |= DATETIME_SKIPS_DEVITATION;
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

int cosem_updateAttributeAccessModes(gxObject *object, gxByteBuffer *data)
{
    signed char id;
    unsigned char value, selector;
    int ret;
    uint16_t pos, cnt, pos2, cnt2;
    if ((ret = cosem_getStructure(data, &cnt)) != 0)
    {
        return ret;
    }
    /*Some meters omit access rights entirely. */
    if (cnt != 2)
    {
        return cnt == 0 ? 0 : DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /*If access modes are not retrieved yet. */
    if (object->access == NULL)
    {
#ifndef DLMS_IGNORE_MALLOC
        object->access = (gxAccess *)gxcalloc(1, sizeof(gxAccess));
        if (object->access == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif /*DLMS_IGNORE_MALLOC */
    }
    /*Attached access buffers may have capacity but no initialized contents yet. */
    cnt = obj_attributeCount(object);
    cnt2 = obj_methodCount(object);
    if ((ret = bb_capacity(&object->access->attributeAccessModes, cnt)) != 0 ||
        (ret = bb_capacity(&object->access->methodAccessModes, cnt2)) != 0)
    {
        return ret;
    }
    object->access->attributeAccessModes.size = cnt;
    object->access->methodAccessModes.size = cnt2;
    memset(object->access->attributeAccessModes.data, 0, cnt);
    if (cnt2 != 0)
    {
        memset(object->access->methodAccessModes.data, 0, cnt2);
    }
    /*Get attribute access list. */
    cnt = 0xFFFF;
    if ((ret = cosem_checkArray(data, &cnt)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != cnt; ++pos)
    {
        if ((ret = cosem_checkStructure(data, 3)) != 0 ||
            (ret = cosem_getInt8(data, &id)) != 0 ||
            (ret = cosem_getEnum(data, &value)) != 0)
        {
            break;
        }
        if (!(id > (char)object->access->attributeAccessModes.size))
        {
            if (id < 1)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if ((ret = bb_setUInt8ByIndex(&object->access->attributeAccessModes, (unsigned char)(id - 1), value)) != 0)
            {
                break;
            }
        }
        /*Get selector(s) */
        if ((ret = bb_getUInt8(data, &selector)) != 0)
        {
            break;
        }
        if (selector != DLMS_DATA_TYPE_NONE)
        {
            /*Skip selector. */
            --data->position;
            /*Selectors are not saved nowhere. */
            cnt2 = 0xFFFF;
            if ((ret = cosem_checkArray(data, &cnt2)) != 0)
            {
                break;
            }
            for (pos2 = 0; pos2 != cnt2; ++pos2)
            {
                if ((ret = cosem_getInt8(data, &id)) != 0)
                {
                    break;
                }
            }
            if (ret != 0)
            {
                return ret;
            }
        }
    }
    if (ret != 0)
    {
        return ret;
    }
    /*Get method access list. */
    cnt = 0xFFFF;
    if ((ret = cosem_checkArray(data, &cnt)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != cnt; ++pos)
    {
        if ((ret = cosem_checkStructure(data, 2)) != 0 ||
            (ret = cosem_getInt8(data, &id)) != 0)
        {
            break;
        }
        if ((ret = bb_getUInt8(data, &value)) != 0)
        {
            return ret;
        }
        /*Version 0 returns boolean, versions 1-3 return enum (including bitmasks). */
        if (value != DLMS_DATA_TYPE_ENUM && value != DLMS_DATA_TYPE_BOOLEAN)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = bb_getUInt8(data, &value)) != 0)
        {
            return ret;
        }
        if (!(id > (char)object->access->methodAccessModes.size))
        {
            if (id < 1)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if ((ret = bb_setUInt8ByIndex(&object->access->methodAccessModes, (unsigned char)(id - 1), value)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
static int readAssociationName(gxByteBuffer *data, unsigned char *ln)
{
    uint16_t size;
    int ret = cosem_getOctetString2(data, ln, 6, &size);
    if (ret == 0 && size != 6)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

int cosem_parseLNObjects(dlmsSettings *settings, gxByteBuffer *data, objectArray *objects)
{
#ifdef DLMS_IGNORE_MALLOC
    gxObject *object;
    uint16_t pos, count = 0xFFFF, classId;
    unsigned char version, ln[6];
    int ret;
    if ((ret = cosem_checkArray(data, &count)) != 0 ||
        (ret = oa_capacity(objects, count)) != 0)
    {
        return ret;
    }
    objects->size = 0;
    for (pos = 0; pos != count; ++pos)
    {
        if ((ret = cosem_checkStructure(data, 4)) != 0 ||
            (ret = cosem_getUInt16(data, &classId)) != 0 ||
            (ret = cosem_getUInt8(data, &version)) != 0 ||
            (ret = readAssociationName(data, ln)) != 0 ||
            (ret = oa_findByLN(&settings->objects, (DLMS_OBJECT_TYPE)classId, ln, &object)) != 0)
        {
            return ret;
        }
        if (object == NULL)
        {
            return DLMS_ERROR_CODE_UNAVAILABLE_OBJECT;
        }
        object->version = version;
        if ((ret = cosem_updateAttributeAccessModes(object, data)) != 0)
        {
            return ret;
        }
        objects->data[objects->size++] = object;
    }
    return 0;
#else
    gxObject *object;
    int ret;
    uint16_t pos, count = 0xFFFF;
    unsigned char version;
    uint16_t class_id;
    unsigned char ln[6];
    if ((ret = cosem_checkArray(data, &count)) == 0 && count != 0)
    {
        if ((ret = oa_capacity(objects, count)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_checkStructure(data, 4)) != 0 ||
                (ret = cosem_getUInt16(data, &class_id)) != 0 ||
                (ret = cosem_getUInt8(data, &version)) != 0 ||
                (ret = readAssociationName(data, ln)) != 0)
            {
                break;
            }
            /* A separate association view borrows registered objects. Only
             * newly created objects belong to the session release list. */
            object = NULL;
            if (objects != &settings->objects &&
                (ret = oa_findByLN(&settings->objects, (DLMS_OBJECT_TYPE)class_id, ln, &object)) != 0)
            {
                return ret;
            }
            if (object == NULL)
            {
                ret = cosem_createObject((DLMS_OBJECT_TYPE)class_id, &object);
                if (ret == DLMS_ERROR_CODE_UNAVAILABLE_OBJECT)
                {
                    /* Consume this class's access rights before reading the next row. */
                    if ((ret = cosem_skipVariant(data)) != 0)
                    {
                        return ret;
                    }
                    continue;
                }
                if (ret != 0)
                {
                    return ret;
                }
                if ((ret = cosem_setLogicalName(object, ln)) != 0 ||
                    (ret = oa_push(&settings->releasedObjects, object)) != 0)
                {
                    obj_clear(object);
                    gxfree(object);
                    return ret;
                }
            }
            object->version = version;
            if ((ret = cosem_updateAttributeAccessModes(object, data)) != 0 ||
                (ret = oa_push(objects, object)) != 0)
            {
                return ret;
            }
        }
    }
    return ret;
#endif /*DLMS_IGNORE_MALLOC */
}

int cosem_setAssociationLogicalName(
    dlmsSettings *settings,
    gxAssociationLogicalName *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
    int pos;
#endif
    unsigned char ch;

    if (object->base.version > DLMS_ASSOCIATION_LOGICAL_NAME_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (index < 1 || index > obj_attributeCount(&object->base))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (index == 2)
    {
        /* Static and exact clients pass the encoded view, not a decoded variant array. */
        if (settings == NULL || value == NULL ||
            (value->vt != DLMS_DATA_TYPE_OCTET_STRING &&
             value->vt != (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF)) ||
            value->byteArr == NULL || value->byteArr->data == NULL ||
            value->byteArr->position >= value->byteArr->size ||
            value->byteArr->size > bb_getCapacity(value->byteArr))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        oa_empty(&object->objectList);
        ret = cosem_parseLNObjects(settings, value->byteArr, &object->objectList);
    }
    else if (index == 3)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getInt8(value->byteArr, &object->clientSAP)) != 0 ||
            (ret = cosem_getUInt16(value->byteArr, &object->serverSAP)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (index == 4)
    {
        /*Value of the object identifier encoded in BER */
        if ((ret = bb_getUInt8(value->byteArr, &ch)) == 0)
        {
            if (ch == 0x60)
            {
                object->applicationContextName.jointIsoCtt = 0;
                object->applicationContextName.country = 0;
                object->applicationContextName.countryName = 0;
                if ((ret = bb_getUInt8ByIndex(value->byteArr, 3, &object->applicationContextName.identifiedOrganization)) == 0 &&
                    (ret = bb_getUInt8ByIndex(value->byteArr, 4, &object->applicationContextName.dlmsUA)) == 0 &&
                    (ret = bb_getUInt8ByIndex(value->byteArr, 5, &object->applicationContextName.applicationContext)) == 0 &&
                    (ret = bb_getUInt8ByIndex(value->byteArr, 6, &object->applicationContextName.contextId)) == 0)
                {
                }
            }
            else
            {
                /*Get Tag. */
                if (ch != 2 ||
                    /*Get Len. */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 7 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->applicationContextName.jointIsoCtt)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->applicationContextName.country)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x12 ||
                    (ret = bb_getUInt16(value->byteArr, &object->applicationContextName.countryName)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->applicationContextName.identifiedOrganization)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->applicationContextName.dlmsUA)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->applicationContextName.applicationContext)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->applicationContextName.contextId)) != 0)
                {
                    if (ret == 0)
                    {
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                }
            }
        }
    }
    else if (index == 5)
    {
        uint32_t conformance;
        /*Get structure count. */
        if ((ret = cosem_checkStructure(value->byteArr, 6)) != 0 ||
            (ret = cosem_getIntegerFromBitString(value->byteArr, &conformance)) != 0 ||
            (ret = cosem_getUInt16(value->byteArr, &object->xDLMSContextInfo.maxReceivePduSize)) != 0 ||
            (ret = cosem_getUInt16(value->byteArr, &object->xDLMSContextInfo.maxSendPduSize)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->xDLMSContextInfo.dlmsVersionNumber)) != 0 ||
            (ret = cosem_getInt8(value->byteArr, &object->xDLMSContextInfo.qualityOfService)) != 0 ||
            (ret = cosem_getOctetString(value->byteArr, &object->xDLMSContextInfo.cypheringInfo)) != 0)
        {
            return ret;
        }
        object->xDLMSContextInfo.conformance = (DLMS_CONFORMANCE)conformance;
    }
    else if (index == 6)
    {
        /*Value of the object identifier encoded in BER */
        if ((ret = bb_getUInt8(value->byteArr, &ch)) == 0)
        {
            if (ch == 0x60)
            {
                object->authenticationMechanismName.jointIsoCtt = 0;
                object->authenticationMechanismName.country = 0;
                object->authenticationMechanismName.countryName = 0;
                if ((ret = bb_getUInt8ByIndex(value->byteArr, 3, &object->authenticationMechanismName.identifiedOrganization)) == 0 &&
                    (ret = bb_getUInt8ByIndex(value->byteArr, 4, &object->authenticationMechanismName.dlmsUA)) == 0 &&
                    (ret = bb_getUInt8ByIndex(value->byteArr, 5, &object->authenticationMechanismName.authenticationMechanismName)) == 0 &&
                    (ret = bb_getUInt8ByIndex(value->byteArr, 6, &ch)) == 0)
                {
                    object->authenticationMechanismName.mechanismId = (DLMS_AUTHENTICATION)ch;
                }
            }
            else
            {
                /*Get Tag. */
                if (ch != 2 ||
                    /*Get Len. */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 7 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->authenticationMechanismName.jointIsoCtt)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->authenticationMechanismName.country)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x12 ||
                    (ret = bb_getUInt16(value->byteArr, &object->authenticationMechanismName.countryName)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->authenticationMechanismName.identifiedOrganization)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->authenticationMechanismName.dlmsUA)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &object->authenticationMechanismName.authenticationMechanismName)) != 0 ||
                    /*Get tag */
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0 ||
                    ch != 0x11 ||
                    (ret = bb_getUInt8(value->byteArr, &ch)) != 0)
                {
                    if (ret == 0)
                    {
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                }
                else
                {
                    object->authenticationMechanismName.mechanismId = (DLMS_AUTHENTICATION)ch;
                }
            }
        }
    }
    else if (index == 7)
    {
        ret = cosem_getOctetString(value->byteArr, &object->secret);
    }
    else if (index == 8)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->associationStatus = (DLMS_ASSOCIATION_STATUS)ch;
        }
    }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 1
    else if (index == 9)
    {
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        unsigned char ln[6];
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
        {
            ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SECURITY_SETUP, ln, (gxObject **)&object->securitySetup);
        }
#else
        ret = cosem_getOctetString2(value->byteArr, object->securitySetupReference, 6, NULL);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
    else if (index == 10)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->userList, &count)) == 0)
        {
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_MALLOC)
            gxUser *it;
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->userList, pos, (void **)&it, sizeof(gxUser))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->id)) != 0 ||
                    (ret = cosem_getString2(value->byteArr, it->name, sizeof(it->name))) != 0)
                {
                    break;
                }
            }
#else
            gxKey2 *it;
            for (pos = 0; pos != count; ++pos)
            {
                it = (gxKey2 *)gxmalloc(sizeof(gxKey2));
                if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->key)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &ch)) != 0)
                {
                    break;
                }
                if (ch != DLMS_DATA_TYPE_OCTET_STRING)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                else
                {
                    /*Get length. */
                    if ((ret = cosem_getUInt8(value->byteArr, &ch)) == 0)
                    {
                        it->value = gxmalloc(ch + 1);
                        if ((ret = cosem_getString2(value->byteArr, it->value, ch)) != 0)
                        {
                            gxfree(it->value);
                            gxfree(it);
                            break;
                        }
                        arr_push(&object->userList, it);
                    }
                }
            }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
        }
    }
    else if (index == 11)
    {
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
        unsigned char ch;
        if (object->currentUser.value != NULL)
        {
            gxfree(object->currentUser.value);
        }
        if ((ret = cosem_checkStructure(value->byteArr, 2)) == 0 &&
            (ret = cosem_getUInt8(value->byteArr, &object->currentUser.key)) == 0 &&
            (ret = bb_getUInt8(value->byteArr, &ch)) == 0)
        {
            if (ch != DLMS_DATA_TYPE_STRING)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else
            {
                /*Get length. */
                if ((ret = bb_getUInt8(value->byteArr, &ch)) == 0)
                {
                    object->currentUser.value = gxmalloc(ch + 1);
                    if ((ret = bb_get(value->byteArr, object->currentUser.value, ch)) != 0)
                    {
                        gxfree(object->currentUser.value);
                    }
                }
            }
        }
#else
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->currentUser.id)) != 0 ||
            (ret = cosem_getString2(value->byteArr, object->currentUser.name, sizeof(object->currentUser.name))) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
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
int cosem_parseSNObjects(dlmsSettings *settings, gxByteBuffer *data, objectArray *objects)
{
#ifdef DLMS_IGNORE_MALLOC
    (void)settings;
    (void)data;
    (void)objects;
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
#else
    gxDataInfo info;
    short sn;
    DLMS_OBJECT_TYPE class_id;
    dlmsVARIANT value;
    dlmsVARIANT *it1 = NULL, *it2 = NULL, *it3 = NULL, *ln = NULL;
    gxObject *object;
    int ret;
    uint16_t count, pos;
    unsigned char size, version;
    var_init(&value);
    /*Get array tag. */
    if ((ret = bb_getUInt8(data, &size)) != DLMS_ERROR_CODE_OK)
    {
        return ret;
    }
    /*Check that data is in the array */
    if (size != 0x01)
    {
        return DLMS_ERROR_CODE_INVALID_RESPONSE;
    }
    /*get object count */
    if ((ret = hlp_getObjectCount2(data, &count)) != 0)
    {
        return ret;
    }
    /* The high capacity bit marks caller-owned storage. */
    if (count > 0x7FFF)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (count != 0 && (ret = oa_capacity(objects, count)) != 0)
    {
        return ret;
    }
    for (pos = 0; pos != count; ++pos)
    {
        var_clear(&value);
        object = NULL;
        di_init(&info);
        if ((ret = dlms_getData(data, &info, &value)) != 0)
        {
            break;
        }
        if (!info.complete || value.vt != DLMS_DATA_TYPE_STRUCTURE ||
            value.Arr == NULL || value.Arr->size > va_getCapacity(value.Arr) || value.Arr->size != 4 || value.Arr->data == NULL)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        if ((ret = va_getByIndex(value.Arr, 0, &it1)) != 0 ||
            (ret = va_getByIndex(value.Arr, 1, &it2)) != 0 ||
            (ret = va_getByIndex(value.Arr, 2, &it3)) != 0 ||
            (ret = va_getByIndex(value.Arr, 3, &ln)) != 0)
        {
            break;
        }
        if (it1 == NULL || it2 == NULL || it3 == NULL ||
            it1->vt != DLMS_DATA_TYPE_INT16 ||
            it2->vt != DLMS_DATA_TYPE_UINT16 ||
            it3->vt != DLMS_DATA_TYPE_UINT8 ||
            !validateLogicalName(ln))
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        sn = (short)var_toInteger(it1);
        class_id = (DLMS_OBJECT_TYPE)var_toInteger(it2);
        version = (unsigned char)var_toInteger(it3);
        ret = cosem_createObject(class_id, &object);
        /*If known object. */
        if (ret == 0)
        {
            object->shortName = sn;
            object->version = version;
            cosem_setLogicalName(object, ln->byteArr->data);
            if ((ret = oa_push(&settings->releasedObjects, object)) != 0)
            {
                obj_clear(object);
                gxfree(object);
                break;
            }
            if ((ret = oa_push(objects, object)) != 0)
            {
                break;
            }
        }
        else
        {
            if (ret != DLMS_ERROR_CODE_UNAVAILABLE_OBJECT)
            {
                break;
            }
            ret = 0;
        }
    }
    var_clear(&value);
    return ret;
#endif /*DLMS_IGNORE_MALLOC */
}

int cosem_setAssociationShortName(
    dlmsSettings *settings,
    gxAssociationShortName *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret = DLMS_ERROR_CODE_OK;
    (void)settings;
    if (index == 2)
    {
    }
    else if (index == 3)
    {
        return cosem_updateSNAccessRights(object, value);
    }
    else if (index == 4)
    {
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        unsigned char ln[6];
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
        {
            ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SECURITY_SETUP, ln, (gxObject **)&object->securitySetup);
        }
#else
        ret = cosem_getOctetString2(value->byteArr, object->securitySetupReference, 6, NULL);
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP)) */
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#ifndef DLMS_IGNORE_AUTO_ANSWER
int cosem_setAutoAnswer(gxAutoAnswer *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
#if DLMS_AUTO_ANSWER_VERSION >= 2
    if (object->base.version >= 2)
    {
        switch (index)
        {
        case 7:
            if (value->byteArr == NULL || value->byteArr->position >= value->byteArr->size ||
                value->byteArr->data[value->byteArr->position] != DLMS_DATA_TYPE_ARRAY)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return cosem_getVariant(value->byteArr, &object->allowedCallers);
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->mode = (DLMS_AUTO_ANSWER_MODE)ch;
        }
    }
    else if (index == 3)
    {
        gxTimePair *it;
        uint16_t count;

        arr_clearKeyValuePair(&object->listeningWindow);

        if ((ret = cosem_verifyArray(value->byteArr, &object->listeningWindow, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->listeningWindow, pos, (void **)&it, sizeof(gxTimePair))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &it->first)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &it->second)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 4)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->status = (DLMS_AUTO_ANSWER_STATUS)ch;
        }
    }
    else if (index == 5)
    {
        ret = cosem_getUInt8(value->byteArr, &object->numberOfCalls);
    }
    else if (index == 6)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->numberOfRingsInListeningWindow)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->numberOfRingsOutListeningWindow)) != 0)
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
#endif /*DLMS_IGNORE_AUTO_ANSWER */

#ifndef DLMS_IGNORE_AUTO_CONNECT
int cosem_setAutoConnect(gxAutoConnect *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->mode = (DLMS_AUTO_CONNECT_MODE)ch;
        }
    }
    else if (index == 3)
    {
        ret = cosem_getUInt8(value->byteArr, &object->repetitions);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt16(value->byteArr, &object->repetitionDelay);
    }
    else if (index == 5)
    {
        gxTimePair *k;
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->callingWindow, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->callingWindow, pos, (void **)&k, sizeof(gxTimePair)) != 0) ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &k->first)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &k->second)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 6)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->destinations, &count)) == 0)
        {
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_MALLOC)
            gxDestination *d;
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->destinations, pos, (void **)&d, sizeof(gxDestination)) != 0) ||
                    (ret = cosem_getOctetString2(value->byteArr, d->value, sizeof(d->value), &d->size)) != 0)
                {
                    break;
                }
            }
#else
            gxByteBuffer *it;
            for (pos = 0; pos != count; ++pos)
            {
                it = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
                BYTE_BUFFER_INIT(it);
                if ((ret = cosem_getOctetString(value->byteArr, it)) != 0 ||
                    (ret = arr_push(&object->destinations, it)) != 0)
                {
                    break;
                }
            }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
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
int cosem_setDemandRegister(gxDemandRegister *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    if (index == 2)
    {
        ret = cosem_getVariant(value->byteArr, &object->currentAverageValue);
    }
    else if (index == 3)
    {
        ret = cosem_getVariant(value->byteArr, &object->lastAverageValue);
    }
    else if (index == 4)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getInt8(value->byteArr, &object->scaler)) != 0 ||
            (ret = cosem_getEnum(value->byteArr, &object->unit)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (index == 5)
    {
        ret = cosem_getVariant(value->byteArr, &object->status);
    }
    else if (index == 6)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->captureTime);
    }
    else if (index == 7)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->startTimeCurrent);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt32(value->byteArr, &object->period);
    }
    else if (index == 9)
    {
        ret = cosem_getUInt16(value->byteArr, &object->numberOfPeriods);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_DEMAND_REGISTER */

#ifndef DLMS_IGNORE_MAC_ADDRESS_SETUP
int cosem_setMacAddressSetup(gxMacAddressSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    if (index == 2)
    {
        ret = cosem_getOctetString3(value->byteArr, &object->macAddress, 0);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MAC_ADDRESS_SETUP */

#ifndef DLMS_IGNORE_EXTENDED_REGISTER
int cosem_setExtendedRegister(gxExtendedRegister *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    if (index == 2)
    {
        ret = cosem_getVariant(value->byteArr, &object->value);
    }
    else if (index == 3)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getInt8(value->byteArr, &object->scaler)) != 0 ||
            (ret = cosem_getEnum(value->byteArr, &object->unit)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (index == 4)
    {
        ret = cosem_getVariant(value->byteArr, &object->status);
    }
    else if (index == 5)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->captureTime);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_EXTENDED_REGISTER */

#ifndef DLMS_IGNORE_GPRS_SETUP
int cosem_setGprsSetup(gxGPRSSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    if (index == 2)
    {
        ret = cosem_getOctetString(value->byteArr, &object->apn);
    }
    else if (index == 3)
    {
        ret = cosem_getUInt16(value->byteArr, &object->pinCode);
    }
    else if (index == 4)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_checkStructure(value->byteArr, 5)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->defaultQualityOfService.precedence)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->defaultQualityOfService.delay)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->defaultQualityOfService.reliability)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->defaultQualityOfService.peakThroughput)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->defaultQualityOfService.meanThroughput)) != 0 ||
            (ret = cosem_checkStructure(value->byteArr, 5)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->requestedQualityOfService.precedence)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->requestedQualityOfService.delay)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->requestedQualityOfService.reliability)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->requestedQualityOfService.peakThroughput)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->requestedQualityOfService.meanThroughput)) != 0)
        {
            return ret;
        }
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return DLMS_ERROR_CODE_OK;
}
#endif /*DLMS_IGNORE_GPRS_SETUP */

#ifndef DLMS_IGNORE_SECURITY_SETUP
int cosem_setSecuritySetup(dlmsSettings *settings, gxSecuritySetup *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret;
    (void)settings;
    switch (index)
    {
        uint16_t count;

    case 2:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->securityPolicy = (DLMS_SECURITY_POLICY)ch;
        }
        break;
    case 3:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->securitySuite = (DLMS_SECURITY_SUITE)ch;
        }
        break;
    case 4:
        ret = cosem_getOctetString(value->byteArr, &object->clientSystemTitle);
        break;
    case 5:
        ret = cosem_getOctetString(value->byteArr, &object->serverSystemTitle);
        break;
    case 6:
        obj_clearCertificateInfo(&object->certificates);
        if ((ret = cosem_verifyArray(value->byteArr, &object->certificates, &count)) == 0)
        {
#ifdef DLMS_IGNORE_SERVER
            int pos;
            gxCertificateInfo *it = NULL;
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->certificates, pos, (void **)&it, sizeof(gxCertificateInfo))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 6)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, (unsigned char *)&it->entity)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, (unsigned char *)&it->type)) != 0 ||
                    (ret = cosem_getString2(value->byteArr, it->serialNumber, sizeof(it->serialNumber))) != 0 ||
                    (ret = cosem_getString2(value->byteArr, it->issuer, sizeof(it->issuer))) != 0 ||
                    (ret = cosem_getString2(value->byteArr, it->subject, sizeof(it->subject))) != 0 ||
                    (ret = cosem_getString2(value->byteArr, it->subject, sizeof(it->subjectAltName))) != 0)
                {
                    break;
                }
            }
#else
#endif /*DLMS_IGNORE_SERVER */
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SECURITY_SETUP */

#ifndef DLMS_IGNORE_IEC_HDLC_SETUP
int cosem_setIecHdlcSetup(gxIecHdlcSetup *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret;
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->communicationSpeed = (DLMS_BAUD_RATE)ch;
        }
    }
    else if (index == 3)
    {
        ret = cosem_getUInt8(value->byteArr, &object->windowSizeTransmit);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt8(value->byteArr, &object->windowSizeReceive);
    }
    else if (index == 5)
    {
        ret = cosem_getUInt16(value->byteArr, &object->maximumInfoLengthTransmit);
    }
    else if (index == 6)
    {
        ret = cosem_getUInt16(value->byteArr, &object->maximumInfoLengthReceive);
    }
    else if (index == 7)
    {
        ret = cosem_getUInt16(value->byteArr, &object->interCharachterTimeout);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt16(value->byteArr, &object->inactivityTimeout);
    }
    else if (index == 9)
    {
        ret = cosem_getUInt16(value->byteArr, &object->deviceAddress);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
int cosem_setIecLocalPortSetup(gxLocalPortSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->defaultMode = (DLMS_OPTICAL_PROTOCOL_MODE)ch;
        }
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->defaultBaudrate = (DLMS_BAUD_RATE)ch;
        }
    }
    else if (index == 4)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->proposedBaudrate = (DLMS_BAUD_RATE)ch;
        }
    }
    else if (index == 5)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->responseTime = (DLMS_LOCAL_PORT_RESPONSE_TIME)ch;
        }
    }
    else if (index == 6)
    {
        ret = cosem_getOctetString(value->byteArr, &object->deviceAddress);
    }
    else if (index == 7)
    {
        ret = cosem_getOctetString(value->byteArr, &object->password1);
    }
    else if (index == 8)
    {
        ret = cosem_getOctetString(value->byteArr, &object->password2);
    }
    else if (index == 9)
    {
        ret = cosem_getOctetString(value->byteArr, &object->password5);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_LOCAL_PORT_SETUP */
#ifndef DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP
int cosem_setIecTwistedPairSetup(gxIecTwistedPairSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    uint16_t count, pos;
    unsigned char ch;
    signed char it;
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->mode = (DLMS_IEC_TWISTED_PAIR_SETUP_MODE)ch;
        }
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->speed = (DLMS_BAUD_RATE)ch;
        }
    }
    else if (index == 4)
    {
        bb_clear(&object->primaryAddresses);
        if ((ret = cosem_checkArray(value->byteArr, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getUInt8(value->byteArr, &ch)) != 0 ||
                    (ret = bb_setUInt8(&object->primaryAddresses, ch)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        bb_clear(&object->tabis);
        if ((ret = cosem_checkArray(value->byteArr, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getInt8(value->byteArr, &it)) != 0 ||
                    (ret = bb_setUInt8(&object->tabis, it)) != 0)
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
#endif /*DLMS_IGNORE_IEC_TWISTED_PAIR_SETUP */

#ifndef DLMS_IGNORE_IP4_SETUP
int cosem_setIP4Setup(dlmsSettings *settings, gxIp4Setup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos;
    gxip4SetupIpOption *ipItem;
    (void)settings;
    if (index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char ln[6];
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
        {
            if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_NONE, ln, &object->dataLinkLayer)) != 0)
            {
                return ret;
            }
        }
#else
        ret = cosem_getOctetString2(value->byteArr, object->dataLinkLayerReference, 6, NULL);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        ret = cosem_getUInt32(value->byteArr, &object->ipAddress);
    }
    else if (index == 4)
    {
        uint32_t *v;
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->multicastIPAddress, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->multicastIPAddress, pos, (void **)&v, sizeof(uint32_t))) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, v)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->ipOptions, &count)) == 0)
        {
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
            for (pos = 0; pos != count; ++pos)
            {
                ipItem = (gxip4SetupIpOption *)gxmalloc(sizeof(gxip4SetupIpOption));
                BYTE_BUFFER_INIT(&ipItem->data);
                if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, (unsigned char *)&ipItem->type)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &ipItem->length)) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, &ipItem->data)) != 0 ||
                    (ret = arr_push(&object->multicastIPAddress, ipItem)) != 0)
                {
                    break;
                }
            }
#else
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->ipOptions, pos, (void **)&ipItem, sizeof(gxip4SetupIpOption))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, (unsigned char *)&ipItem->type)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &ipItem->length)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, ipItem->data.value, sizeof(ipItem->data.value), &ipItem->data.size)) != 0)
                {
                    break;
                }
            }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
        }
    }
    else if (index == 6)
    {
        ret = cosem_getUInt32(value->byteArr, &object->subnetMask);
    }
    else if (index == 7)
    {
        ret = cosem_getUInt32(value->byteArr, &object->gatewayIPAddress);
    }
    else if (index == 8)
    {
        ret = cosem_getBoolean(value->byteArr, &object->useDHCP);
    }
    else if (index == 9)
    {
        ret = cosem_getUInt32(value->byteArr, &object->primaryDNSAddress);
    }
    else if (index == 10)
    {
        ret = cosem_getUInt32(value->byteArr, &object->secondaryDNSAddress);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IP4_SETUP */

#ifndef DLMS_IGNORE_IP6_SETUP

int cosem_copyIP6Address(IN6_ADDR *target, gxByteBuffer *bb)
{
    if (target == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    memset(target, 0, sizeof(IN6_ADDR));
    if (bb_size(bb) != 0)
    {
        if (bb->size != sizeof(IN6_ADDR))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        memcpy(target, bb->data, bb->size);
    }
    return 0;
}

int cosem_setIP6Setup(dlmsSettings *settings, gxIp6Setup *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
    IN6_ADDR *v;
    (void)settings;
    if (index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char ln[6];
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
        {
            if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_NONE, ln, &object->dataLinkLayer)) != 0)
            {
                return ret;
            }
        }
#else
        ret = cosem_getOctetString2(value->byteArr, object->dataLinkLayerReference, 6, NULL);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->addressConfigMode = (DLMS_IP6_ADDRESS_CONFIG_MODE)ch;
        }
    }
    else if (index == 4)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->unicastIPAddress, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->unicastIPAddress, pos, (void **)&v, sizeof(IN6_ADDR))) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, (unsigned char *)v, sizeof(IN6_ADDR), NULL)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->multicastIPAddress, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->multicastIPAddress, pos, (void **)&v, sizeof(IN6_ADDR))) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, (unsigned char *)v, sizeof(IN6_ADDR), NULL)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 6)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->gatewayIPAddress, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->gatewayIPAddress, pos, (void **)&v, sizeof(IN6_ADDR))) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, (unsigned char *)v, sizeof(IN6_ADDR), NULL)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 7)
    {
        ret = cosem_getOctetString2(value->byteArr, (unsigned char *)&object->primaryDNSAddress, sizeof(IN6_ADDR), NULL);
    }
    else if (index == 8)
    {
        ret = cosem_getOctetString2(value->byteArr, (unsigned char *)&object->secondaryDNSAddress, sizeof(IN6_ADDR), NULL);
    }
    else if (index == 9)
    {
        ret = cosem_getUInt8(value->byteArr, &object->trafficClass);
    }
    else if (index == 10)
    {
        uint16_t count;
        gxNeighborDiscoverySetup *it;
        if ((ret = cosem_verifyArray(value->byteArr, &object->neighborDiscoverySetup, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->neighborDiscoverySetup, pos, (void **)&it, sizeof(gxNeighborDiscoverySetup))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->maxRetry)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->retryWaitTime)) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, &it->sendPeriod)) != 0)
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
#endif /*DLMS_IGNORE_IP6_SETUP */
#ifndef DLMS_IGNORE_UTILITY_TABLES
int cosem_setUtilityTables(gxUtilityTables *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    if (index == 2)
    {
        ret = cosem_getUInt16(value->byteArr, &object->tableId);
    }
    else if (index == 3)
    {
        /*Skip length. */
        ret = 0;
    }
    else if (index == 4)
    {
        ret = cosem_getOctetString(value->byteArr, &object->buffer);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_UTILITY_TABLES */

#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
int cosem_setMbusSlavePortSetup(gxMbusSlavePortSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->defaultBaud = (DLMS_BAUD_RATE)ch;
        }
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->availableBaud = (DLMS_BAUD_RATE)ch;
        }
    }
    else if (index == 4)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->addressState = (DLMS_ADDRESS_STATE)ch;
        }
    }
    else if (index == 5)
    {
        ret = cosem_getUInt8(value->byteArr, &object->busAddress);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
int cosem_setDisconnectControl(gxDisconnectControl *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret;
    if (index == 2)
    {
        ret = cosem_getBoolean(value->byteArr, &object->outputState);
    }
    else if (index == 3)
    {
        if (value->vt == DLMS_DATA_TYPE_ENUM)
        {
            object->controlState = (DLMS_CONTROL_STATE)value->bVal;
            ret = 0;
        }
        else if ((value->vt == DLMS_DATA_TYPE_OCTET_STRING) ||
                 (value->vt == (DLMS_DATA_TYPE_BYREF | DLMS_DATA_TYPE_OCTET_STRING)))
        {
            if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
            {
                object->controlState = (DLMS_CONTROL_STATE)ch;
            }
        }
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    else if (index == 4)
    {
        if (value->vt == DLMS_DATA_TYPE_ENUM)
        {
            object->controlMode = (DLMS_CONTROL_MODE)value->bVal;
            ret = 0;
        }
        else if ((value->vt == DLMS_DATA_TYPE_OCTET_STRING) ||
                 (value->vt == (DLMS_DATA_TYPE_BYREF | DLMS_DATA_TYPE_OCTET_STRING)))
        {
            if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
            {
                object->controlMode = (DLMS_CONTROL_MODE)ch;
            }
        }
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */
#ifndef DLMS_IGNORE_LIMITER
int cosem_setLimiter(dlmsSettings *settings, gxLimiter *object, unsigned char index, dlmsVARIANT *value)
{
    DLMS_OBJECT_TYPE ot = DLMS_OBJECT_TYPE_NONE;
    int ret, pos;
    uint16_t *it;
    if (index == 2)
    {
        unsigned char ln[6];
        ot = 0;
        if ((ret = cosem_checkStructure(value->byteArr, 3)) == 0 &&
            (ret = cosem_getUInt16(value->byteArr, (uint16_t *)&ot)) == 0 &&
            (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->selectedAttributeIndex)) == 0)
        {
            ret = cosem_findObjectByLN(settings, ot, ln, &object->monitoredValue);
        }
    }
    else if (index == 3)
    {
        ret = cosem_getVariantExact(value->byteArr, &object->thresholdActive);
    }
    else if (index == 4)
    {
        ret = cosem_getVariantExact(value->byteArr, &object->thresholdNormal);
    }
    else if (index == 5)
    {
        ret = cosem_getVariantExact(value->byteArr, &object->thresholdEmergency);
    }
    else if (index == 6)
    {
        ret = cosem_getUInt32(value->byteArr, &object->minOverThresholdDuration);
    }
    else if (index == 7)
    {
        ret = cosem_getUInt32(value->byteArr, &object->minUnderThresholdDuration);
    }
    else if (index == 8)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
            (ret = cosem_getUInt16(value->byteArr, &object->emergencyProfile.id)) != 0 ||
            (ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->emergencyProfile.activationTime)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->emergencyProfile.duration)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (index == 9)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->emergencyProfileGroupIDs, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->emergencyProfileGroupIDs, pos, (void **)&it, sizeof(uint16_t))) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, it)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 10)
    {
        ret = cosem_getBoolean(value->byteArr, &object->emergencyProfileActive);
    }
    else if (index == 11)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char lnOver[6];
        unsigned char lnUnder[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if ((ret = cosem_checkStructure(value->byteArr, 2)) == 0 &&
            (ret = cosem_checkStructure(value->byteArr, 2)) == 0 &&
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            (ret = cosem_getOctetString2(value->byteArr, lnOver, 6, NULL)) == 0 &&
#else
            (ret = cosem_getOctetString2(value->byteArr, object->actionOverThreshold.logicalName, 6, NULL)) == 0 &&
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            (ret = cosem_getUInt16(value->byteArr, &object->actionOverThreshold.scriptSelector)) == 0 &&
            (ret = cosem_checkStructure(value->byteArr, 2)) == 0 &&
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            (ret = cosem_getOctetString2(value->byteArr, lnUnder, 6, NULL)) == 0 &&
#else
            (ret = cosem_getOctetString2(value->byteArr, object->actionUnderThreshold.logicalName, 6, NULL)) == 0 &&
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            (ret = cosem_getUInt16(value->byteArr, &object->actionUnderThreshold.scriptSelector)) == 0)
        {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SCRIPT_TABLE, lnOver, (gxObject **)&object->actionOverThreshold.script)) == 0 &&
                (ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SCRIPT_TABLE, lnUnder, (gxObject **)&object->actionUnderThreshold.script)) == 0)
            {
            }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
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
int cosem_setmMbusClient(dlmsSettings *settings, gxMBusClient *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
    (void)settings;
#if DLMS_MBUS_CLIENT_VERSION >= 2
    if (object->base.version >= 2)
    {
        switch (index)
        {
        case 15:
            return cosem_getUInt8(value->byteArr, &object->configurationExtension);
        case 16:
            if (value->byteArr == NULL || value->byteArr->position >= value->byteArr->size ||
                value->byteArr->data[value->byteArr->position] != DLMS_DATA_TYPE_ARRAY)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return cosem_getVariant(value->byteArr, &object->invocationStatus);
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char ln[6];
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
        {
            if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP, ln, &object->mBusPort)) != 0)
            {
                return ret;
            }
        }
#else
        ret = cosem_getOctetString2(value->byteArr, object->mBusPortReference, 6, NULL);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        uint16_t count;
#ifdef DLMS_IGNORE_MALLOC
        gxCaptureDefinition *it;
#else
        gxByteBuffer *dib, *vib;
#endif
        if (value->byteArr == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_MALLOC
        obj_clearMBusCaptureDefinition(&object->captureDefinition);
#endif
        ret = cosem_verifyArray(value->byteArr, &object->captureDefinition, &count);
        for (pos = 0; ret == 0 && pos != count; ++pos)
        {
            if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
                (ret = cosem_getArrayItem(&object->captureDefinition, pos, (void **)&it, sizeof(gxCaptureDefinition))) != 0 ||
                (ret = cosem_getOctetString2(value->byteArr, it->data.value, sizeof(it->data.value), &it->data.size)) != 0 ||
                (ret = cosem_getOctetString2(value->byteArr, it->value.value, sizeof(it->value.value), &it->value.size)) != 0)
#else
                (ret = obj_addMBusCaptureDefinition(&object->captureDefinition, &dib, &vib)) != 0 ||
                (ret = cosem_getOctetString(value->byteArr, dib)) != 0 ||
                (ret = cosem_getOctetString(value->byteArr, vib)) != 0)
#endif
            {
                break;
            }
        }
        if (ret != 0)
        {
#ifdef DLMS_IGNORE_MALLOC
            object->captureDefinition.size = 0;
#else
            obj_clearMBusCaptureDefinition(&object->captureDefinition);
#endif
        }
    }
    else if (index == 4)
    {
        ret = cosem_getUInt32(value->byteArr, &object->capturePeriod);
    }
    else if (index == 5)
    {
        ret = cosem_getUInt8(value->byteArr, &object->primaryAddress);
    }
    else if (index == 6)
    {
        ret = cosem_getUInt32(value->byteArr, &object->identificationNumber);
    }
    else if (index == 7)
    {
        ret = cosem_getUInt16(value->byteArr, &object->manufacturerID);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt8(value->byteArr, &object->dataHeaderVersion);
    }
    else if (index == 9)
    {
        ret = cosem_getUInt8(value->byteArr, &object->deviceType);
    }
    else if (index == 10)
    {
        ret = cosem_getUInt8(value->byteArr, &object->accessNumber);
    }
    else if (index == 11)
    {
        ret = cosem_getUInt8(value->byteArr, &object->status);
    }
    else if (index == 12)
    {
        ret = cosem_getUInt8(value->byteArr, &object->alarm);
    }
    else if (index == 13 && object->base.version != 0)
    {
        ret = cosem_getUInt16(value->byteArr, &object->configuration);
    }
    else if (index == 14 && object->base.version != 0)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->encryptionKeyStatus = (DLMS_MBUS_ENCRYPTION_KEY_STATUS)ch;
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

#endif /*DLMS_IGNORE_MBUS_CLIENT */
#ifndef DLMS_IGNORE_MODEM_CONFIGURATION
int cosem_setModemConfiguration(gxModemConfiguration *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
    gxModemInitialisation *modemInit;
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_MALLOC)
    gxModemProfile *mp;
#endif /*!defined(DLMS_COSEM_EXACT_DATA_TYPES) */
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->communicationSpeed = (DLMS_BAUD_RATE)ch;
        }
    }
    else if (index == 3)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->initialisationStrings, &count)) == 0)
        {
            unsigned cnt = object->base.version != 0 ? 3 : 2;
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->initialisationStrings, pos, (void **)&modemInit, sizeof(gxModemInitialisation))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, cnt)) != 0 ||
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
                    (ret = cosem_getOctetString(value->byteArr, &modemInit->request)) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, &modemInit->response)) != 0)
#else
                    (ret = cosem_getOctetString2(value->byteArr, modemInit->request.value, sizeof(modemInit->request.value), &modemInit->request.size)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, modemInit->response.value, sizeof(modemInit->response.value), &modemInit->response.size)) != 0)
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
                {
                    break;
                }
                if (object->base.version != 0)
                {
                    if ((ret = cosem_getUInt16(value->byteArr, &modemInit->delay)) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    else if (index == 4)
    {
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->modemProfile, &count)) == 0)
        {
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
            gxByteBuffer *it;
            for (pos = 0; pos != count; ++pos)
            {
                it = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
                BYTE_BUFFER_INIT(it);
                if ((ret = cosem_getOctetString(value->byteArr, it)) != 0 ||
                    (ret = arr_push(&object->modemProfile, it)) != 0)
                {
                    break;
                }
            }
#else
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->modemProfile, pos, (void **)&mp, sizeof(gxModemProfile))) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, mp->value, sizeof(mp->value), &mp->size)) != 0)
                {
                    break;
                }
            }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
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
int cosem_setPppSetup(dlmsSettings *settings, gxPppSetup *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
    gxpppSetupLcpOption *lcpItem;
    gxpppSetupIPCPOption *ipcpItem;
    (void)settings;
    if (index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char ln[6];
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
        {
            if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_NONE, ln, &object->phy)) != 0)
            {
                return ret;
            }
        }
#else
        ret = cosem_getOctetString2(value->byteArr, object->PHYReference, 6, NULL);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        uint16_t count;

        arr_clear(&object->lcpOptions);
        if ((ret = cosem_verifyArray(value->byteArr, &object->lcpOptions, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->lcpOptions, pos, (void **)&lcpItem, sizeof(gxpppSetupLcpOption))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, (unsigned char *)&lcpItem->type)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &lcpItem->length)) != 0 ||
                    (ret = cosem_getVariant(value->byteArr, &lcpItem->data)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 4)
    {
        uint16_t count;

        arr_clear(&object->ipcpOptions);
        if ((ret = cosem_verifyArray(value->byteArr, &object->ipcpOptions, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->ipcpOptions, pos, (void **)&ipcpItem, sizeof(gxpppSetupIPCPOption))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, (unsigned char *)&ipcpItem->type)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &ipcpItem->length)) != 0 ||
                    (ret = cosem_getVariant(value->byteArr, &ipcpItem->data)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        if ((ret = bb_getUInt8(value->byteArr, &ch)) == 0)
        {
            bb_clear(&object->userName);
            bb_clear(&object->password);
            if (ch == 2)
            {
                --value->byteArr->position;
                if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, &object->userName)) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, &object->password)) != 0)
                {
                    /*Error code is returned at the end of the function. */
                }
            }
            else if (ch != 0)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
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
int cosem_setRegisterActivation(
    dlmsSettings *settings,
    gxValueEventArg *e)
{
    int ret, pos, pos2;
    gxRegisterActivation *object = (gxRegisterActivation *)e->target;
    unsigned char index = e->index;
    dlmsVARIANT *value = &e->value;
#ifdef DLMS_IGNORE_OBJECT_POINTERS
    gxObjectDefinition *objectDefinition;
#else
    gxObject *objectDefinition;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    (void)settings;
    if (index == 2)
    {
        uint16_t count, ot;
        unsigned char ln[6];
        obj_clearRegisterActivationAssignment(&object->registerAssignment);
        if ((ret = cosem_verifyArray(value->byteArr, &object->registerAssignment, &count)) == 0)
        {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            object->registerAssignment.size = 0;
#endif
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &ot)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0)
                {
                    break;
                }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = cosem_getArrayItem(&object->registerAssignment, pos,
                                              (void **)&objectDefinition, sizeof(gxObjectDefinition))) != 0)
                {
                    break;
                }
                objectDefinition->objectType = (DLMS_OBJECT_TYPE)ot;
                memcpy(objectDefinition->logicalName, ln, 6);
#else
                if ((ret = cosem_findObjectByLN(settings, (DLMS_OBJECT_TYPE)ot, ln, &objectDefinition)) != 0)
                {
                    break;
                }
                if (objectDefinition == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
#ifdef DLMS_IGNORE_MALLOC
                ret = arr_setByIndexRef(&object->registerAssignment, objectDefinition);
#else
                ret = arr_push(&object->registerAssignment, objectDefinition);
#endif
                if (ret != 0)
                {
                    return ret;
                }
#endif
            }
        }
    }
    else if (index == 3)
    {
        gxRegisterActivationMask *k;
        uint16_t size;
        uint16_t count;

        obj_clearRegisterActivationMaskList(&object->maskList);

        if ((ret = cosem_verifyArray(value->byteArr, &object->maskList, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getArrayItem(&object->maskList, pos, (void **)&k, sizeof(gxRegisterActivationMask))) != 0 ||
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_MALLOC)
                    (ret = cosem_getOctetString2(value->byteArr, k->name, sizeof(k->name), &size)) != 0)
#else
                    (ret = cosem_getOctetString(value->byteArr, &k->name)) != 0)
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
                {
                    break;
                }
#if !defined(DLMS_COSEM_EXACT_DATA_TYPES) || defined(DLMS_IGNORE_MALLOC)
                k->length = (unsigned char)size;
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
                size = sizeof(k->indexes);
                if ((ret = cosem_checkArray(value->byteArr, &size)) == 0)
                {
#if defined(DLMS_COSEM_EXACT_DATA_TYPES) && !defined(DLMS_IGNORE_MALLOC)
                    unsigned char ch;
                    for (pos2 = 0; pos2 != size; ++pos2)
                    {
                        if ((ret = cosem_getUInt8(value->byteArr, &ch)) != 0 ||
                            (ret = bb_setUInt8(&k->indexes, ch)) != 0)
                        {
                            break;
                        }
                    }
#else
                    k->count = (unsigned char)size;
                    for (pos2 = 0; pos2 != size; ++pos2)
                    {
                        if ((ret = cosem_getUInt8(value->byteArr, &k->indexes[pos2])) != 0)
                        {
                            break;
                        }
                    }
#endif /*DLMS_COSEM_EXACT_DATA_TYPES */
                }
            }
        }
    }
    else if (index == 4 && (value->vt & DLMS_DATA_TYPE_OCTET_STRING) != 0)
    {
        /*If data is coming in action it's plain value. */
        if (e->action && value->vt == (DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF))
        {
            bb_clear(&object->activeMask);
#ifdef DLMS_IGNORE_MALLOC
            ret = bb_set(&object->activeMask, value->pVal, value->size);
#else
            ret = bb_set(&object->activeMask, value->byteArr->data, value->byteArr->size);
#endif
        }
        else
        {
            ret = cosem_getOctetString(value->byteArr, &object->activeMask);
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
int cosem_setRegisterMonitor(dlmsSettings *settings, gxRegisterMonitor *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos;
    gxActionSet *actionSet;
    dlmsVARIANT *tmp;
    (void)settings;
    if (index == 2)
    {
        uint16_t count;

        va_clear(&object->thresholds);
        if ((ret = cosem_verifyVariantArray(value->byteArr, &object->thresholds, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getVariantArrayItem(&object->thresholds, pos, &tmp)) != 0 ||
                    (ret = cosem_getVariant(value->byteArr, tmp)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 3)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        uint16_t type;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char ln[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if ((ret = cosem_checkStructure(value->byteArr, 3)) == 0 &&
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            (ret = cosem_getUInt16(value->byteArr, &type)) == 0 &&
            (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0 &&
#else
            (ret = cosem_getUInt16(value->byteArr, (unsigned short *)&object->monitoredValue.objectType)) == 0 &&
            (ret = cosem_getOctetString2(value->byteArr, object->monitoredValue.logicalName, 6, NULL)) == 0 &&
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            (ret = cosem_getInt8(value->byteArr, &object->monitoredValue.attributeIndex)) == 0)
        {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ret = cosem_findObjectByLN(settings, type, ln, &object->monitoredValue.target);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            /*Error code is returned at the end of the function. */
        }
    }
    else if (index == 4)
    {
#if !defined(DLMS_IGNORE_OBJECT_POINTERS)
        unsigned char lnUp[6];
        unsigned char lnDown[6];
#endif
        uint16_t count;

        obj_clearRegisterMonitorActions(&object->actions);
#ifndef DLMS_IGNORE_OBJECT_POINTERS

#endif /*DLMS_IGNORE_OBJECT_POINTERS */

        if ((ret = cosem_verifyArray(value->byteArr, &object->actions, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->actions, pos, (void **)&actionSet, sizeof(gxActionSet))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    /*Update action up. */
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = cosem_getOctetString2(value->byteArr, lnUp, 6, NULL)) != 0 ||
#else
                    (ret = cosem_getOctetString2(value->byteArr, actionSet->actionUp.logicalName, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    (ret = cosem_getUInt16(value->byteArr, &actionSet->actionUp.scriptSelector)) != 0 ||
                    /*Update action down. */
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = cosem_getOctetString2(value->byteArr, lnDown, 6, NULL)) != 0 ||
#else
                    (ret = cosem_getOctetString2(value->byteArr, actionSet->actionDown.logicalName, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    (ret = cosem_getUInt16(value->byteArr, &actionSet->actionDown.scriptSelector)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SCRIPT_TABLE, lnUp, (gxObject **)&actionSet->actionUp.script)) != 0 ||
                    (ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SCRIPT_TABLE, lnDown, (gxObject **)&actionSet->actionDown.script)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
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
int cosem_setSapAssignment(gxSapAssignment *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos;
    gxSapItem *it = NULL;
    if (index == 2)
    {
        uint16_t count;

        obj_clearSapList(&object->sapAssignmentList);
        if ((ret = cosem_verifyArray(value->byteArr, &object->sapAssignmentList, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->sapAssignmentList, pos, (void **)&it, sizeof(gxSapItem))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->id)) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
                    (ret = cosem_getOctetString2(value->byteArr, it->name.value, sizeof(it->name.value), &it->name.size)) != 0)
#else
                    (ret = cosem_getOctetString(value->byteArr, &it->name)) != 0)
#endif /*DLMS_IGNORE_MALLOC */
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
#endif /*DLMS_IGNORE_SAP_ASSIGNMENT */
#ifndef DLMS_IGNORE_SCHEDULE
int cosem_setSchedule(dlmsSettings *settings, gxSchedule *object, unsigned char index, dlmsVARIANT *value)
{
    gxScheduleEntry *se;
    int ret, pos;
    (void)settings;
    if (index == 2)
    {
#if !defined(DLMS_IGNORE_OBJECT_POINTERS)
        unsigned char ln[6];
#endif
        uint16_t count;

        obj_clearScheduleEntries(&object->entries);
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if ((ret = cosem_verifyArray(value->byteArr, &object->entries, &count)) == 0)
        {
            uint32_t execWeekdays;
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->entries, pos, (void **)&se, sizeof(gxScheduleEntry))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 10)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &se->index)) != 0 ||
                    (ret = cosem_getBoolean(value->byteArr, &se->enable)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
#else
                    (ret = cosem_getOctetString2(value->byteArr, se->logicalName, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    (ret = cosem_getUInt16(value->byteArr, &se->scriptSelector)) != 0 ||
                    (ret = cosem_getTimeFromOctetString(value->byteArr, &se->switchTime)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &se->validityWindow)) != 0 ||
                    (ret = cosem_getIntegerFromBitString(value->byteArr, &execWeekdays)) != 0 ||
                    (ret = cosem_getBitString(value->byteArr, &se->execSpecDays)) != 0 ||
                    (ret = cosem_getDateFromOctetString(value->byteArr, &se->beginDate)) != 0 ||
                    (ret = cosem_getDateFromOctetString(value->byteArr, &se->endDate)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_SCRIPT_TABLE, ln, (gxObject **)&se->scriptTable)) != 0)
                {
                    break;
                }
#else
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                se->execWeekdays = execWeekdays;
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
int cosem_setScriptTable(dlmsSettings *settings, gxScriptTable *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos, pos2;
    gxScriptAction *scriptAction;
    gxScript *script;
    (void)settings;
    if (index == 2)
    {
#if !defined(DLMS_IGNORE_OBJECT_POINTERS)
        uint16_t type;
        unsigned char ln[6];
#endif
        uint16_t count, count2;

        obj_clearScriptTable(&object->scripts);
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if ((ret = cosem_verifyArray(value->byteArr, &object->scripts, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->scripts, pos, (void **)&script, sizeof(gxScript))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &script->id)) != 0)
                {
                    break;
                }
                if ((ret = cosem_verifyArray(value->byteArr, &script->actions, &count2)) != 0)
                {
                    break;
                }
                for (pos2 = 0; pos2 != count2; ++pos2)
                {
                    if ((ret = cosem_getArrayItem(&script->actions, pos2, (void **)&scriptAction, sizeof(gxScriptAction))) != 0 ||
                        (ret = cosem_checkStructure(value->byteArr, 5)) != 0 ||
                        (ret = cosem_getEnum(value->byteArr, (unsigned char *)&scriptAction->type)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                        (ret = cosem_getUInt16(value->byteArr, &type)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
#else
                        (ret = cosem_getUInt16(value->byteArr, (uint16_t *)&scriptAction->objectType)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, scriptAction->logicalName, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                        (ret = cosem_getInt8(value->byteArr, &scriptAction->index)) != 0 ||
                        (ret = cosem_getVariant(value->byteArr, &scriptAction->parameter)) != 0)
                    {
                        break;
                    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    if ((ret = cosem_findObjectByLN(settings, type, ln, &scriptAction->target)) != 0)
                    {
                        break;
                    }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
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
int cosem_setSpecialDaysTable(gxSpecialDaysTable *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos;
    gxSpecialDay *specialDay;
    if (index == 2)
    {
        uint16_t count;

        arr_clear(&object->entries);
        if ((ret = cosem_verifyArray(value->byteArr, &object->entries, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->entries, pos, (void **)&specialDay, sizeof(gxSpecialDay))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &specialDay->index)) != 0 ||
                    (ret = cosem_getDateFromOctetString(value->byteArr, &specialDay->date)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &specialDay->dayId)) != 0)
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
int cosem_setTcpUdpSetup(dlmsSettings *settings, gxTcpUdpSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    if (index == 2)
    {
        ret = cosem_getUInt16(value->byteArr, &object->port);
    }
    else if (index == 3)
    {
        if (value->vt == DLMS_DATA_TYPE_NONE)
        {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            object->ipSetup = NULL;
#else
            memset(object->ipReference, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            ret = 0;
        }
        else
        {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            unsigned char ln[6];
            if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
            {
                ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_IP4_SETUP, ln, &object->ipSetup);
            }
#else
            ret = bb_get(value->byteArr, object->ipReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        }
    }
    else if (index == 4)
    {
        ret = cosem_getUInt16(value->byteArr, &object->maximumSegmentSize);
    }
    else if (index == 5)
    {
        ret = cosem_getUInt8(value->byteArr, &object->maximumSimultaneousConnections);
    }
    else if (index == 6)
    {
        ret = cosem_getUInt16(value->byteArr, &object->inactivityTimeout);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_TCP_UDP_SETUP */

#ifndef DLMS_IGNORE_MBUS_DIAGNOSTIC
int cosem_setMbusDiagnostic(gxMbusDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxBroadcastFrameCounter *it;
    if (index == 2)
    {
        ret = cosem_getUInt8(value->byteArr, &object->receivedSignalStrength);
    }
    else if (index == 3)
    {
        ret = cosem_getUInt8(value->byteArr, &object->channelId);
    }
    else if (index == 4)
    {
        unsigned char ch;
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->linkStatus = (DLMS_MBUS_LINK_STATUS)ch;
        }
    }
    else if (index == 5)
    {
        uint16_t pos, count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->broadcastFrames, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->broadcastFrames, pos, (void **)&it, sizeof(gxBroadcastFrameCounter))) == 0)
                {
                    if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                        (ret = cosem_getUInt8(value->byteArr, &it->clientId)) != 0 ||
                        (ret = cosem_getUInt32(value->byteArr, &it->counter)) != 0 ||
                        (ret = cosem_getDateTime(value->byteArr, &it->timeStamp)) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    else if (index == 6)
    {
        ret = cosem_getUInt32(value->byteArr, &object->transmissions);
    }
    else if (index == 7)
    {
        ret = cosem_getUInt32(value->byteArr, &object->receivedFrames);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt32(value->byteArr, &object->failedReceivedFrames);
    }
    else if (index == 9)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->captureTime.attributeId)) != 0 ||
            (ret = cosem_getDateTime(value->byteArr, &object->captureTime.timeStamp)) != 0)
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
int cosem_setMbusPortSetup(gxMBusPortSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    if (index == 2)
    {
        ret = cosem_getOctetString2(value->byteArr, object->profileSelection, 6, NULL);
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->portCommunicationStatus = ch;
        }
    }
    else if (index == 4)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->dataHeaderType = ch;
        }
    }
    else if (index == 5)
    {
        ret = cosem_getUInt8(value->byteArr, &object->primaryAddress);
    }
    else if (index == 6)
    {
        ret = cosem_getUInt32(value->byteArr, &object->identificationNumber);
    }
    else if (index == 7)
    {
        ret = cosem_getUInt16(value->byteArr, &object->manufacturerId);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt8(value->byteArr, &object->mBusVersion);
    }
    else if (index == 9)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->deviceType = ch;
        }
    }
    else if (index == 10)
    {
        ret = cosem_getUInt16(value->byteArr, &object->maxPduSize);
    }
    else if (index == 11)
    {
        gxTimePair *it;
        uint16_t count;
        int pos;
        arr_clearKeyValuePair(&object->listeningWindow);
        if ((ret = cosem_verifyArray(value->byteArr, &object->listeningWindow, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->listeningWindow, pos, (void **)&it, sizeof(gxTimePair))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &it->first)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &it->second)) != 0)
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
#endif /*DLMS_IGNORE_MBUS_PORT_SETUP */

#ifndef DLMS_IGNORE_MBUS_MASTER_PORT_SETUP
int cosem_setMbusMasterPortSetup(gxMBusMasterPortSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    if (index == 2)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->commSpeed = (DLMS_BAUD_RATE)ch;
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */

#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
int cosem_setG3PlcMacLayerCounters(gxG3PlcMacLayerCounters *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    if (index == 2)
    {
        ret = cosem_getUInt32(value->byteArr, &object->txDataPacketCount);
    }
    else if (index == 3)
    {
        ret = cosem_getUInt32(value->byteArr, &object->rxDataPacketCount);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt32(value->byteArr, &object->txCmdPacketCount);
    }
    else if (index == 5)
    {
        ret = cosem_getUInt32(value->byteArr, &object->rxCmdPacketCount);
    }
    else if (index == 6)
    {
        ret = cosem_getUInt32(value->byteArr, &object->cSMAFailCount);
    }
    else if (index == 7)
    {
        ret = cosem_getUInt32(value->byteArr, &object->cSMANoAckCount);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt32(value->byteArr, &object->badCrcCount);
    }
    else if (index == 9)
    {
        ret = cosem_getUInt32(value->byteArr, &object->txDataBroadcastCount);
    }
    else if (index == 10)
    {
        ret = cosem_getUInt32(value->byteArr, &object->rxDataBroadcastCount);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP
int cosem_setG3PlcMacSetup(gxG3PlcMacSetup *object, unsigned char index, dlmsVARIANT *value)
{
    uint16_t count;
    int pos, ret = 0;
#if DLMS_G3_PLC_MAC_SETUP_VERSION >= 4
    if (object->base.version >= 4)
    {
        switch (index)
        {
        case 27:
            return cosem_getUInt8(value->byteArr, &object->macPosRecentEntryThreshold);
        case 28:
            return cosem_getUInt16(value->byteArr, &object->macPosRecentEntries);
        case 29:
            return cosem_getUInt8(value->byteArr, &object->macPreambleLength);
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
        ret = cosem_getUInt16(value->byteArr, &object->shortAddress);
    }
    else if (index == 3)
    {
        ret = cosem_getUInt16(value->byteArr, &object->rcCoord);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt16(value->byteArr, &object->panId);
    }
    else if (index == 5)
    {
        gxG3MacKeyTable *it;

        arr_clear(&object->keyTable);
        if (value->Arr != NULL)
        {
            if ((ret = cosem_verifyArray(value->byteArr, &object->keyTable, &count)) == 0)
            {
                for (pos = 0; pos != count; ++pos)
                {
                    if ((ret = cosem_getArrayItem(&object->keyTable, pos, (void **)&it, sizeof(gxG3MacKeyTable))) != 0 ||
                        (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                        (ret = cosem_getUInt8(value->byteArr, &it->id)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, it->key, MAX_G3_MAC_KEY_TABLE_KEY_SIZE, NULL)) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    else if (index == 6)
    {
        ret = cosem_getUInt32(value->byteArr, &object->frameCounter);
    }
    else if (index == 7)
    {
        ba_clear(&object->toneMask);
        ret = cosem_getBitString(value->byteArr, &object->toneMask);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt8(value->byteArr, &object->tmrTtl);
    }
    else if (index == 9)
    {
        ret = cosem_getUInt8(value->byteArr, &object->maxFrameRetries);
    }
    else if (index == 10)
    {
        ret = cosem_getUInt8(value->byteArr, &object->neighbourTableEntryTtl);
    }
    else if (index == 11)
    {
        gxNeighbourTable *it;
        unsigned char txRes, modulation;
        obj_clearNeighbourTable(&object->neighbourTable);
        if ((ret = cosem_verifyArray(value->byteArr, &object->neighbourTable, &count)) == 0)
        {
#ifdef DLMS_IGNORE_MALLOC
            uint16_t toneMapSize, txCoeffSize;
#endif
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->neighbourTable, pos, (void **)&it, sizeof(gxNeighbourTable))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 11)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->shortAddress)) != 0 ||
                    (ret = cosem_getBoolean(value->byteArr, &it->payloadModulationScheme)) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
                    (ret = cosem_getBitString2(value->byteArr, it->toneMap[0].value, 8 * MAX_G3_MAC_NEIGHBOUR_TABLE_TONE_MAP_ITEM_SIZE, &toneMapSize)) != 0 ||
#else
                    (ret = cosem_getBitString(value->byteArr, &it->toneMap)) != 0 ||
#endif
                    (ret = cosem_getEnum(value->byteArr, &modulation)) != 0 ||
                    (ret = cosem_getInt8(value->byteArr, &it->txGain)) != 0 ||
                    (ret = cosem_getEnum(value->byteArr, &txRes)) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
                    (ret = cosem_getBitString2(value->byteArr, it->txCoeff[0].value, 8 * MAX_G3_MAC_NEIGHBOUR_TABLE_GAIN_ITEM_SIZE, &txCoeffSize)) != 0 ||
#else
                    (ret = cosem_getBitString(value->byteArr, &it->txCoeff)) != 0 ||
#endif
                    (ret = cosem_getUInt8(value->byteArr, &it->lqi)) != 0 ||
                    (ret = cosem_getInt8(value->byteArr, &it->phaseDifferential)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->tmrValidTime)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->noData)) != 0)
                {
                    break;
                }
                it->modulation = modulation;
                it->txRes = txRes;
#ifdef DLMS_IGNORE_MALLOC
                it->toneMap[0].size = (unsigned char)toneMapSize;
                it->txCoeff[0].size = (unsigned char)txCoeffSize;
#endif
            }
        }
    }
    else if (index == 12)
    {
        ret = cosem_getUInt8(value->byteArr, &object->highPriorityWindowSize);
    }
    else if (index == 13)
    {
        ret = cosem_getUInt8(value->byteArr, &object->cscmFairnessLimit);
    }
    else if (index == 14)
    {
        ret = cosem_getUInt8(value->byteArr, &object->beaconRandomizationWindowLength);
    }
    else if (index == 15)
    {
        ret = cosem_getUInt8(value->byteArr, &object->macA);
    }
    else if (index == 16)
    {
        ret = cosem_getUInt8(value->byteArr, &object->macK);
    }
    else if (index == 17)
    {
        ret = cosem_getUInt8(value->byteArr, &object->minCwAttempts);
    }
    else if (index == 18)
    {
        ret = cosem_getUInt8(value->byteArr, &object->cenelecLegacyMode);
    }
    else if (index == 19)
    {
        ret = cosem_getUInt8(value->byteArr, &object->fccLegacyMode);
    }
    else if (index == 20)
    {
        ret = cosem_getUInt8(value->byteArr, &object->maxBe);
    }
    else if (index == 21)
    {
        ret = cosem_getUInt8(value->byteArr, &object->maxCsmaBackoffs);
    }
    else if (index == 22)
    {
        ret = cosem_getUInt8(value->byteArr, &object->minBe);
    }
    else if (index == 23)
    {
        ret = cosem_getBoolean(value->byteArr, &object->macBroadcastMaxCwEnabled);
    }
    else if (index == 24)
    {
        ret = cosem_getUInt8(value->byteArr, &object->macTransmitAtten);
    }
    else if (index == 25)
    {
        gxMacPosTable *it;
        arr_clear(&object->macPosTable);
        if ((ret = cosem_verifyArray(value->byteArr, &object->macPosTable, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->macPosTable, pos, (void **)&it, sizeof(gxMacPosTable))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->shortAddress)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->lqi)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->validTime)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (object->base.version > 2 && index == 26)
    {
        ret = cosem_getUInt8(value->byteArr, &object->macDuplicateDetectionTTL);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN

int cosem_getUint16Array(gxArray *arr, dlmsVARIANT *value)
{
    int pos, ret;
    uint16_t count;
    uint16_t *it;
    arr_clear(arr);
    if ((ret = cosem_verifyArray(value->byteArr, arr, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(arr, pos, (void **)&it, sizeof(uint16_t))) != 0 ||
                (ret = cosem_getUInt16(value->byteArr, it)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int cosem_setG3Plc6LoWPAN(gxG3Plc6LoWPAN *object, unsigned char index, dlmsVARIANT *value)
{
    uint16_t count;
    int pos, ret = 0;
#if DLMS_G3_PLC_6LO_WPAN_VERSION >= 4
    if (object->base.version >= 4)
    {
        switch (index)
        {
        case 24:
            return cosem_getUInt16(value->byteArr, &object->delayLowLqi);
        case 25:
            return cosem_getUInt16(value->byteArr, &object->delayHighLqi);
        case 26:
            return cosem_getUInt8(value->byteArr, &object->rreqJitterLowLqi);
        case 27:
            return cosem_getUInt8(value->byteArr, &object->rreqJitterHighLqi);
        case 28:
            return cosem_getBoolean(value->byteArr, &object->trickleDataEnabled);
        case 29:
            return cosem_getUInt8(value->byteArr, &object->trickleLqiThresholdLow);
        case 30:
            return cosem_getUInt8(value->byteArr, &object->trickleStep);
        case 31:
            return cosem_getUInt16(value->byteArr, &object->trickleImin);
        case 32:
            return cosem_getUInt8(value->byteArr, &object->trickleMaxKi);
        case 33:
            return cosem_getBoolean(value->byteArr, &object->trickleAdaptiveImin);
        case 34:
            return cosem_getBoolean(value->byteArr, &object->trickleAdaptiveKi);
        case 35:
            return cosem_getBoolean(value->byteArr, &object->clusterTrickleEnabled);
        case 36:
            return cosem_getUInt8(value->byteArr, &object->clusterMinLqi);
        case 37:
            return cosem_getUInt8(value->byteArr, &object->clusterTrickleK);
        case 38:
            return cosem_getUInt8(value->byteArr, &object->clusterRreqRouteCostDeviation);
        case 39:
            return cosem_getUInt16(value->byteArr, &object->clusterTrickleI);
        case 40:
            return cosem_getUInt8(value->byteArr, &object->trickleLqiThresholdHigh);
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
        ret = cosem_getUInt8(value->byteArr, &object->maxHops);
    }
    else if (index == 3)
    {
        ret = cosem_getUInt8(value->byteArr, &object->weakLqiValue);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt8(value->byteArr, &object->securityLevel);
    }
    else if (index == 5)
    {
        int ret;

        unsigned char ch;
        bb_clear(&object->prefixTable);
        ret = cosem_checkArray(value->byteArr, &count);
        if (ret == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getUInt8(value->byteArr, &ch)) != 0 ||
                    (ret = bb_setUInt8(&object->prefixTable, ch)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 6)
    {
        gxRoutingConfiguration *it;

        arr_clear(&object->routingConfiguration);
        if ((ret = cosem_verifyArray(value->byteArr, &object->routingConfiguration, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->routingConfiguration, pos, (void **)&it, sizeof(gxRoutingConfiguration))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 14)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->netTraversalTime)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->routingTableEntryTtl)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->kr)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->km)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->kc)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->kq)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->kh)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->krt)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->rReqRetries)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->rReqReqWait)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->blacklistTableEntryTtl)) != 0 ||
                    (ret = cosem_getBoolean(value->byteArr, &it->unicastRreqGenEnable)) != 0 ||
                    (ret = cosem_getBoolean(value->byteArr, &it->rlcEnabled)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->addRevLinkCost)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 7)
    {
        ret = cosem_getUInt16(value->byteArr, &object->broadcastLogTableEntryTtl);
    }
    else if (index == 8)
    {
        gxRoutingTable *it;

        arr_clear(&object->routingTable);
        if ((ret = cosem_verifyArray(value->byteArr, &object->routingTable, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->routingTable, pos, (void **)&it, sizeof(gxRoutingTable))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 6)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->destinationAddress)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->nextHopAddress)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->routeCost)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->hopCount)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->weakLinkCount)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->validTime)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 9)
    {
        gxContextInformationTable *it;
        unsigned char tmp[2];
        bitArray ba;
        uint32_t v;

        arr_clear(&object->contextInformationTable);

        ba_attach(&ba, tmp, 0, 8 * sizeof(tmp));
        if ((ret = cosem_verifyArray(value->byteArr, &object->contextInformationTable, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                ba_clear(&ba);
                if ((ret = cosem_getArrayItem(&object->contextInformationTable, pos, (void **)&it, sizeof(gxContextInformationTable))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 5)) != 0 ||
                    (ret = cosem_getBitString(value->byteArr, &ba)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->contextLength)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, it->context, 16, NULL)) != 0 ||
                    (ret = cosem_getBoolean(value->byteArr, &it->compression)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->validLifetime)) != 0)
                {
                    break;
                }
                ba_toInteger(&ba, &v);
                it->cid = (unsigned char)v;
            }
        }
    }
    else if (index == 10)
    {
        gxBlacklistTable *it;

        arr_clear(&object->blacklistTable);
        if ((ret = cosem_verifyArray(value->byteArr, &object->blacklistTable, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->blacklistTable, pos, (void **)&it, sizeof(gxBlacklistTable))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->neighbourAddress)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->validTime)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 11)
    {
        gxBroadcastLogTable *it;

        arr_clear(&object->broadcastLogTable);
        if ((ret = cosem_verifyArray(value->byteArr, &object->broadcastLogTable, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->broadcastLogTable, pos, (void **)&it, sizeof(gxBroadcastLogTable))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->sourceAddress)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &it->sequenceNumber)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->validTime)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 12)
    {
        ret = cosem_getUint16Array(&object->groupTable, value);
    }
    else if (index == 13)
    {
        ret = cosem_getUInt16(value->byteArr, &object->maxJoinWaitTime);
    }
    else if (index == 14)
    {
        ret = cosem_getUInt8(value->byteArr, &object->pathDiscoveryTime);
    }
    else if (index == 15)
    {
        ret = cosem_getUInt8(value->byteArr, &object->activeKeyIndex);
    }
    else if (index == 16)
    {
        ret = cosem_getUInt8(value->byteArr, &object->metricType);
    }
    else if (index == 17)
    {
        ret = cosem_getUInt16(value->byteArr, &object->coordShortAddress);
    }
    else if (index == 18)
    {
        ret = cosem_getBoolean(value->byteArr, &object->disableDefaultRouting);
    }
    else if (index == 19)
    {
        unsigned char ch;
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->deviceType = (DLMS_PAN_DEVICE_TYPE)ch;
        }
    }
    else if (index == 20)
    {
        ret = cosem_getBoolean(value->byteArr, &object->defaultCoordRouteEnabled);
    }
    else if (index == 21)
    {
        ret = cosem_getUint16Array(&object->destinationAddress, value);
    }
    else if (index == 22)
    {
        ret = cosem_getUInt8(value->byteArr, &object->lowLQI);
    }
    else if (index == 23)
    {
        ret = cosem_getUInt8(value->byteArr, &object->highLQI);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */

#ifndef DLMS_IGNORE_FUNCTION_CONTROL
#ifndef DLMS_IGNORE_MALLOC
static int cosem_getFunctionName(gxByteBuffer *encoded, gxByteBuffer *name)
{
    unsigned char tag;
    uint16_t size;
    int ret;
    if ((ret = bb_getUInt8(encoded, &tag)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_OCTET_STRING)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if ((ret = hlp_getObjectCount2(encoded, &size)) != 0)
    {
        return ret;
    }
    if (size > bb_available(encoded))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return bb_set2(name, encoded, encoded->position, size);
}
#endif
int cosem_setFunctionControl(
    dlmsSettings *settings,
    gxFunctionControl *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int pos, pos2, ret = 0;
    unsigned char ln[6];
    if (index == 2)
    {
        uint16_t count;

        functionStatus *it;
        obj_clearActivationStatus(&object->activationStatus);
        if ((ret = cosem_verifyArray(value->byteArr, &object->activationStatus, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->activationStatus, pos, (void **)&it, sizeof(functionStatus))) == 0)
                {
                    if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0)
                    {
                        break;
                    }
#ifdef DLMS_IGNORE_MALLOC
                    if ((ret = cosem_getOctetString2(value->byteArr, it->name, sizeof(it->name), &it->size)) != 0)
                    {
                        break;
                    }
#else
                    if ((ret = cosem_getFunctionName(value->byteArr, &it->name)) != 0)
                    {
                        break;
                    }
#endif /*DLMS_IGNORE_MALLOC */
                    if ((ret = cosem_getBoolean(value->byteArr, &it->status)) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }
    else if (index == 3)
    {
        uint16_t ot, count, targets;

        functionalBlock *it;
        gxObject *obj;
        obj_clearFunctionList(&object->functions);
        if ((ret = cosem_verifyArray(value->byteArr, &object->functions, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->functions, pos, (void **)&it, sizeof(functionalBlock))) == 0)
                {
                    if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0)
                    {
                        break;
                    }
#ifdef DLMS_IGNORE_MALLOC
                    if ((ret = cosem_getOctetString2(value->byteArr, it->name, sizeof(it->name), &it->nameSize)) != 0)
#else
                    BYTE_BUFFER_INIT(&it->name);
                    if ((ret = cosem_getFunctionName(value->byteArr, &it->name)) != 0)
#endif
                    {
                        break;
                    }
                    it->functionSpecificationsSize = 0;
                    targets = MAX_FUNCTION_TARGET_LENGTH;
                    if ((ret = cosem_checkArray(value->byteArr, &targets)) == 0)
                    {
                        if (MAX_FUNCTION_TARGET_LENGTH < targets)
                        {
                            return DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                        }
                        for (pos2 = 0; pos2 != targets; ++pos2)
                        {
                            if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                                (ret = cosem_getUInt16(value->byteArr, &ot)) != 0 ||
                                (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0)
                            {
                                break;
                            }
                            obj = NULL;
                            if ((ret = cosem_findObjectByLN(settings, ot, ln, &obj)) != 0)
                            {
                                break;
                            }
                            if (obj == NULL)
                            {
                                ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                                break;
                            }
                            it->functionSpecifications[it->functionSpecificationsSize++] = obj;
                        }
                    }
                }
                if (ret != 0)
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
#endif /*DLMS_IGNORE_FUNCTION_CONTROL */

#ifndef DLMS_IGNORE_ARRAY_MANAGER

int cosem_setArrayManager(dlmsSettings *settings, gxArrayManager *object, unsigned char index, dlmsVARIANT *value)
{
    int pos, ret = 0;
    gxArrayManagerItem *it;
    unsigned char ln[6];
    if (index == 2)
    {
        uint16_t ot, count;

        arr_clear(&object->elements);
        if ((ret = cosem_verifyArray(value->byteArr, &object->elements, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->elements, pos, (void **)&it, sizeof(gxArrayManagerItem))) == 0)
                {
                    if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                        (ret = cosem_getUInt8(value->byteArr, &it->id)) != 0 ||
                        (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                        (ret = cosem_getUInt16(value->byteArr, &ot)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
                        (ret = cosem_getInt8(value->byteArr, &it->element.attributeIndex)) != 0)
                    {
                        break;
                    }
                    it->element.target = NULL;
                    if ((ret = cosem_findObjectByLN(settings, ot, ln, &it->element.target)) != 0)
                    {
                        break;
                    }
                    if (it->element.target == NULL)
                    {
                        object->elements.size = pos;
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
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
#endif /*DLMS_IGNORE_ARRAY_MANAGER */

#ifndef DLMS_IGNORE_PUSH_SETUP
int cosem_setPushSetup(dlmsSettings *settings, gxPushSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0, pos;
#if DLMS_PUSH_SETUP_VERSION >= 1
    unsigned char e1, e2;
#endif
    gxTarget *it;

    (void)settings;
    if (object->base.version > DLMS_PUSH_SETUP_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (index < 1 || index > obj_attributeCount(&object->base))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }

    if (index == 2)
    {
#if !defined(DLMS_IGNORE_OBJECT_POINTERS)
        unsigned char ln[6];
#endif
        uint16_t count;
        unsigned char fields = 4;
#if !defined(DLMS_IGNORE_OBJECT_POINTERS)
        DLMS_OBJECT_TYPE type = DLMS_OBJECT_TYPE_NONE;
#endif

#if DLMS_PUSH_SETUP_VERSION >= 1
        if (object->base.version >= 1)
        {
            fields = 5;
        }
#endif
#if DLMS_PUSH_SETUP_VERSION >= 2
        if (object->base.version >= 2)
        {
            fields = 6;
        }
#endif

        obj_clearPushObjectList(&object->pushObjectList);
#if DLMS_PUSH_SETUP_VERSION >= 1
        bb_empty(&object->captureOptions);
#endif
        if ((ret = cosem_verifyArray(value->byteArr, &object->pushObjectList, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->pushObjectList, pos, (void **)&it, sizeof(gxTarget))) == 0)
                {
                    if ((ret = cosem_checkStructure(value->byteArr, fields)) != 0 ||
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                        (ret = cosem_getUInt16(value->byteArr, &it->objectType)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, it->logicalName, 6, NULL)) != 0 ||
#else
                        (ret = cosem_getUInt16(value->byteArr, (uint16_t *)&type)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                        (ret = cosem_getInt8(value->byteArr, &it->attributeIndex)) != 0 ||
                        (ret = cosem_getUInt16(value->byteArr, &it->dataIndex)) != 0)
                    {
                        break;
                    }
#if DLMS_PUSH_SETUP_VERSION >= 1
                    if (object->base.version >= 1 &&
                        (ret = cosem_readCaptureOptions(value->byteArr, &object->captureOptions,
                            (uint16_t)pos, object->base.version >= 3, object->base.version >= 2)) != 0)
                    {
                        break;
                    }
#endif
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    if ((ret = cosem_findObjectByLN(settings, type, ln, &it->target)) != 0)
                    {
                        break;
                    }
                    if (it->target == NULL)
                    {
#ifdef DLMS_DEBUG
                        svr_notifyTrace2(GET_STR_FROM_EEPROM("Invalid object"), type, ln, -1);
#endif /*DLMS_DEBUG */
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                        break;
                    }
#ifdef DLMS_DEBUG
                    svr_notifyTrace2(GET_STR_FROM_EEPROM("Adding object "), type, ln, 0);
#endif /*DLMS_DEBUG */
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                }
                else
                {
                    break;
                }
            }
        }
        if (ret != 0)
        {
            /* Never expose a descriptor whose target was not resolved. */
            obj_clearPushObjectList(&object->pushObjectList);
        }
    }
    else if (index == 3)
    {
        if ((ret = bb_clear(&object->destination)) != 0 ||
            (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
            (ret = cosem_getEnum(value->byteArr, (unsigned char *)&object->service)) != 0 ||
            (ret = cosem_getOctetString(value->byteArr, &object->destination)) != 0 ||
            (ret = cosem_getEnum(value->byteArr, (unsigned char *)&object->message)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (index == 4)
    {
        gxTimePair *it;
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->communicationWindow, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->communicationWindow, pos, (void **)&it, sizeof(gxTimePair))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &it->first)) != 0 ||
                    (ret = cosem_getDateTimeFromOctetString(value->byteArr, &it->second)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        ret = cosem_getUInt16(value->byteArr, &object->randomisationStartInterval);
    }
    else if (index == 6)
    {
        ret = cosem_getUInt8(value->byteArr, &object->numberOfRetries);
    }
    else if (index == 7)
    {
        if (object->base.version < 2)
        {
            ret = cosem_getUInt16(value->byteArr, &object->repetitionDelay);
        }
#if DLMS_PUSH_SETUP_VERSION >= 2
        else
        {
            if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                (ret = cosem_getUInt16(value->byteArr, &object->repetitionDelay2.min)) != 0 ||
                (ret = cosem_getUInt16(value->byteArr, &object->repetitionDelay2.exponent)) != 0 ||
                (ret = cosem_getUInt16(value->byteArr, &object->repetitionDelay2.max)) != 0)
            {
            }
        }
#endif
    }
#if DLMS_PUSH_SETUP_VERSION >= 1
    else if (index == 8)
    {
#ifndef DLMS_IGNORE_MALLOC
        unsigned char ln[6];
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0)
        {
            ret = cosem_findObjectByLN(settings, DLMS_OBJECT_TYPE_NONE, ln, &object->portReference);
        }
#else
        ret = cosem_getOctetString2(value->byteArr, object->portReference, 6, NULL);
#endif
    }
    else if (index == 9)
    {
        ret = cosem_getInt8(value->byteArr, &object->pushClientSAP);
    }
    else if (index == 10)
    {
        uint16_t count;

        gxPushProtectionParameters *it;
        obj_clearPushProtectionParameters(&object->pushProtectionParameters);
        if ((ret = cosem_verifyArray(value->byteArr, &object->pushProtectionParameters, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->pushProtectionParameters, pos,
                                              (void **)&it, sizeof(gxPushProtectionParameters))) == 0)
                {
                    if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                        (ret = cosem_getEnum(value->byteArr, &e1)) != 0 ||
                        (ret = cosem_checkStructure(value->byteArr, 5)) != 0 ||
                        (ret = cosem_getOctetString(value->byteArr, &it->transactionId)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, it->originatorSystemTitle, 8, NULL)) != 0 ||
                        (ret = cosem_getOctetString2(value->byteArr, it->recipientSystemTitle, 8, NULL)) != 0 ||
                        (ret = cosem_getOctetString(value->byteArr, &it->otherInformation)) != 0 ||
                        (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                        (ret = cosem_getEnum(value->byteArr, &e2)) != 0)
                    {
                        break;
                    }
                    it->protectionType = (DLMS_PROTECTION_TYPE)e1;
                    it->keyInfo.dataProtectionKeyType = (DLMS_DATA_PROTECTION_KEY_TYPE)e2;
                    if (it->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_IDENTIFIED)
                    {
                        if ((ret = cosem_checkStructure(value->byteArr, 1)) != 0 ||
                            (ret = cosem_getEnum(value->byteArr, &e1)) != 0)
                        {
                            break;
                        }
                        it->keyInfo.identifiedKey.keyType = (DLMS_DATA_PROTECTION_IDENTIFIED_KEY_TYPE)e1;
                    }
                    else if (it->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_WRAPPED)
                    {
                        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                            (ret = cosem_getEnum(value->byteArr, &e1)) != 0 ||
                            (ret = cosem_getOctetString(value->byteArr, &it->keyInfo.wrappedKey.key)) != 0)
                        {
                            break;
                        }
                        it->keyInfo.wrappedKey.keyType = (DLMS_DATA_PROTECTION_WRAPPED_KEY_TYPE)e1;
                    }
                    else if (it->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_AGREED)
                    {
                        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                            (ret = cosem_getOctetString(value->byteArr, &it->keyInfo.agreedKey.parameters)) != 0 ||
                            (ret = cosem_getOctetString(value->byteArr, &it->keyInfo.agreedKey.data)) != 0)
                        {
                            break;
                        }
                    }
                }
            }
        }
    }
#if DLMS_PUSH_SETUP_VERSION >= 2
    else if (index == 11)
    {
        ret = cosem_getEnum(value->byteArr, &e1);
        if (ret == 0)
        {
            object->pushOperationMethod = (DLMS_PUSH_OPERATION_METHOD)e1;
        }
    }
    else if (index == 12)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getDateTime(value->byteArr, &object->confirmationParameters.startDate)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->confirmationParameters.interval)) != 0)
        {
        }
    }
    else if (index == 13)
    {
        ret = cosem_getDateTime(value->byteArr, &object->lastConfirmationDateTime);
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

#ifndef DLMS_IGNORE_CHARGE
int setUnitCharge(dlmsSettings *settings, gxUnitCharge *target, dlmsVARIANT *value)
{
#if !defined(DLMS_IGNORE_OBJECT_POINTERS)
    uint16_t type;
    unsigned char ln[6];
#endif
    uint16_t count;

    gxChargeTable *ct;
    int ret, pos;
    (void)settings;
    ret = obj_clearChargeTables(&target->chargeTables);
    if (ret != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
        /*charge per unit scaling */
        (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
        (ret = cosem_getInt8(value->byteArr, &target->chargePerUnitScaling.commodityScale)) != 0 ||
        (ret = cosem_getInt8(value->byteArr, &target->chargePerUnitScaling.priceScale)) != 0 ||
        /*commodity */
        (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        (ret = cosem_getUInt16(value->byteArr, &type)) != 0 ||
        (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
#else
        (ret = cosem_getInt16(value->byteArr, (short *)&target->commodity.type)) != 0 ||
        (ret = cosem_getOctetString2(value->byteArr, target->commodity.logicalName, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        (ret = cosem_getInt8(value->byteArr, &target->commodity.attributeIndex)) != 0 ||
        (ret = cosem_verifyArray(value->byteArr, &target->chargeTables, &count)) != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
    if ((ret = cosem_findObjectByLN(settings, type, ln, &target->commodity.target)) != 0)
    {
        return ret;
    }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    for (pos = 0; pos != count; ++pos)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getArrayItem(&target->chargeTables, pos, (void **)&ct, sizeof(gxChargeTable))) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
            (ret = cosem_getOctetString2(value->byteArr, ct->index.data, sizeof(ct->index.data), &ct->index.size)) != 0 ||
#else
            (ret = cosem_getOctetString(value->byteArr, &ct->index)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
            (ret = cosem_getInt16(value->byteArr, &ct->chargePerUnit)) != 0)
        {
            break;
        }
    }
    return ret;
}

int cosem_setCharge(dlmsSettings *settings, gxCharge *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    if (index == 2)
    {
        ret = cosem_getInt32(value->byteArr, &object->totalAmountPaid);
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->chargeType = (DLMS_CHARGE_TYPE)ch;
        }
    }
    else if (index == 4)
    {
        ret = cosem_getUInt8(value->byteArr, &object->priority);
    }
    else if (index == 5)
    {
        ret = setUnitCharge(settings, &object->unitChargeActive, value);
    }
    else if (index == 6)
    {
        ret = setUnitCharge(settings, &object->unitChargePassive, value);
    }
    else if (index == 7)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->unitChargeActivationTime);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt32(value->byteArr, &object->period);
    }
    else if (index == 9)
    {
        uint32_t val;
        if ((ret = cosem_getIntegerFromBitString(value->byteArr, &val)) == 0)
        {
            object->chargeConfiguration = val;
        }
    }
    else if (index == 10)
    {
        ret = cosem_getDateTime(value->byteArr, &object->lastCollectionTime);
    }
    else if (index == 11)
    {
        ret = cosem_getInt32(value->byteArr, &object->lastCollectionAmount);
    }
    else if (index == 12)
    {
        ret = cosem_getInt32(value->byteArr, &object->totalAmountRemaining);
    }
    else if (index == 13)
    {
        ret = cosem_getUInt16(value->byteArr, &object->proportion);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_CHARGE */
#ifndef DLMS_IGNORE_CREDIT
int cosem_setCredit(gxCredit *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret;
    if (index == 2)
    {
        ret = cosem_getInt32(value->byteArr, &object->currentCreditAmount);
    }
    else if (index == 3)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->type = (DLMS_CREDIT_TYPE)ch;
        }
    }
    else if (index == 4)
    {
        ret = cosem_getUInt8(value->byteArr, &object->priority);
    }
    else if (index == 5)
    {
        ret = cosem_getInt32(value->byteArr, &object->warningThreshold);
    }
    else if (index == 6)
    {
        ret = cosem_getInt32(value->byteArr, &object->limit);
    }
    else if (index == 7)
    {
        uint32_t val;
        if ((ret = cosem_getIntegerFromBitString(value->byteArr, &val)) == 0)
        {
            object->creditConfiguration = (DLMS_CREDIT_CONFIGURATION)val;
        }
    }
    else if (index == 8)
    {
        ret = cosem_getEnum(value->byteArr, &object->status);
    }
    else if (index == 9)
    {
        ret = cosem_getInt32(value->byteArr, &object->presetCreditAmount);
    }
    else if (index == 10)
    {
        ret = cosem_getInt32(value->byteArr, &object->creditAvailableThreshold);
    }
    else if (index == 11)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->period);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_CREDIT */
#ifndef DLMS_IGNORE_ACCOUNT
int cosem_setAccount(gxAccount *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos;
    unsigned char m, s;
    unsigned char *ba;
    gxCreditChargeConfiguration *ccc;
    gxTokenGatewayConfiguration *gwc;
    if (index == 2)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) == 0 &&
            (ret = cosem_getEnum(value->byteArr, &m)) == 0 &&
            (ret = cosem_getEnum(value->byteArr, &s)) == 0)
        {
            object->paymentMode = (DLMS_ACCOUNT_PAYMENT_MODE)m;
            object->accountStatus = (DLMS_ACCOUNT_STATUS)s;
            /*Error is returned at the end of the function. */
        }
    }
    else if (index == 3)
    {
        ret = cosem_getUInt8(value->byteArr, &object->currentCreditInUse);
    }
    else if (index == 4)
    {
        uint32_t v;
        if ((ret = cosem_getIntegerFromBitString(value->byteArr, &v)) == 0)
        {
            object->currentCreditStatus = (DLMS_ACCOUNT_CREDIT_STATUS)v;
        }
    }
    else if (index == 5)
    {
        ret = cosem_getInt32(value->byteArr, &object->availableCredit);
    }
    else if (index == 6)
    {
        ret = cosem_getInt32(value->byteArr, &object->amountToClear);
    }
    else if (index == 7)
    {
        ret = cosem_getInt32(value->byteArr, &object->clearanceThreshold);
    }
    else if (index == 8)
    {
        ret = cosem_getInt32(value->byteArr, &object->aggregatedDebt);
    }
    else if (index == 9)
    {
        uint16_t count;

        arr_clear(&object->creditReferences);
        if ((ret = cosem_verifyArray(value->byteArr, &object->creditReferences, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->creditReferences, pos, (void **)&ba, 6)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, ba, 6, NULL)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 10)
    {
        uint16_t count;

        arr_clear(&object->chargeReferences);
        if ((ret = cosem_verifyArray(value->byteArr, &object->chargeReferences, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->chargeReferences, pos, (void **)&ba, 6)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, ba, 6, NULL)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 11)
    {
        uint32_t v;
        uint16_t count;

        obj_clearCreditChargeConfigurations(&object->creditChargeConfigurations);

        if ((ret = cosem_verifyArray(value->byteArr, &object->creditChargeConfigurations, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->creditChargeConfigurations, pos, (void **)&ccc, sizeof(gxCreditChargeConfiguration))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, ccc->creditReference, 6, NULL)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, ccc->chargeReference, 6, NULL)) != 0 ||
                    (ret = cosem_getIntegerFromBitString(value->byteArr, &v)) != 0)
                {
                    break;
                }
                ccc->collectionConfiguration = (DLMS_CREDIT_COLLECTION_CONFIGURATION)v;
            }
        }
    }
    else if (index == 12)
    {
        uint16_t count;

        obj_clearTokenGatewayConfigurations(&object->tokenGatewayConfigurations);
        gwc = NULL;
        if ((ret = cosem_verifyArray(value->byteArr, &object->tokenGatewayConfigurations, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->tokenGatewayConfigurations, pos, (void **)&gwc, sizeof(gxTokenGatewayConfiguration))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, gwc->creditReference, 6, NULL)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &gwc->tokenProportion)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 13)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->accountActivationTime);
    }
    else if (index == 14)
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->accountClosureTime);
    }
    else if (index == 15)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
            (ret = cosem_getUtf8String2(value->byteArr, object->currency.name.value, sizeof(object->currency.name.value), &object->currency.name.size)) != 0 ||
#else
            (ret = cosem_getUtf8String(value->byteArr, &object->currency.name)) != 0 ||
#endif /*DLMS_IGNORE_MALLOC */
            (ret = cosem_getInt8(value->byteArr, &object->currency.scale)) != 0 ||
            (ret = cosem_getEnum(value->byteArr, (unsigned char *)&object->currency.unit)) != 0)
        {
            /*Error code is returned at the end of the function. */
        }
    }
    else if (index == 16)
    {
        ret = cosem_getInt32(value->byteArr, &object->lowCreditThreshold);
    }
    else if (index == 17)
    {
        ret = cosem_getInt32(value->byteArr, &object->nextCreditAvailableThreshold);
    }
    else if (index == 18)
    {
        ret = cosem_getUInt16(value->byteArr, &object->maxProvision);
    }
    else if (index == 19)
    {
        ret = cosem_getInt32(value->byteArr, &object->maxProvisionPeriod);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ACCOUNT */
#ifndef DLMS_IGNORE_IMAGE_TRANSFER
int cosem_setImageTransfer(gxImageTransfer *object, unsigned char index, dlmsVARIANT *value)
{
    int pos, ret;
    unsigned char ch;
    gxImageActivateInfo *item;
    if (index == 2)
    {
        ret = cosem_getUInt32(value->byteArr, &object->imageBlockSize);
    }
    else if (index == 3)
    {
        ret = cosem_getBitString(value->byteArr, &object->imageTransferredBlocksStatus);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt32(value->byteArr, &object->imageFirstNotTransferredBlockNumber);
    }
    else if (index == 5)
    {
        ret = cosem_getBoolean(value->byteArr, &object->imageTransferEnabled);
    }
    else if (index == 6)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->imageTransferStatus = (DLMS_IMAGE_TRANSFER_STATUS)ch;
        }
    }
    else if (index == 7)
    {
        uint16_t count;

        arr_clear(&object->imageActivateInfo);
        if ((ret = cosem_verifyArray(value->byteArr, &object->imageActivateInfo, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->imageActivateInfo, pos, (void **)&item, sizeof(gxImageActivateInfo))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, &item->size)) != 0 ||
#ifdef DLMS_IGNORE_MALLOC
                    (ret = cosem_getOctetString2(value->byteArr, item->identification.data, sizeof(item->identification.data), &item->identification.size)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, item->signature.data, sizeof(item->signature.data), &item->signature.size)) != 0)
#else
                    (ret = cosem_getOctetString(value->byteArr, &item->identification)) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, &item->signature)) != 0)
#endif /*DLMS_IGNORE_MALLOC */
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
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */

#if !(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_COMPACT_DATA))
static int set_capture_descriptors(
    dlmsSettings *settings,
    gxArray *objects,
    dlmsVARIANT *value, unsigned char compact, gxByteBuffer *options)
{
    uint16_t type;
    uint16_t count;

    gxTarget *co;
    int pos, ret;
    (void)settings;
    if (options != NULL)
    {
        bb_empty(options);
    }
    if ((ret = obj_clearProfileGenericCaptureObjects(objects)) != DLMS_ERROR_CODE_OK)
    {
        return ret;
    }

    if ((ret = cosem_verifyArray(value->byteArr, objects, &count)) == 0)
    {
        unsigned char ln[6];
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(objects, pos, (void **)&co, sizeof(gxTarget))) != 0 ||
                (ret = cosem_checkStructure(value->byteArr, compact ? 5 : 4)) != 0 ||
                (ret = cosem_getUInt16(value->byteArr, &type)) != 0 ||
                (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &co->attributeIndex)) != 0 ||
                (ret = cosem_getUInt16(value->byteArr, &co->dataIndex)) != 0)
            {
                obj_clearProfileGenericCaptureObjects(objects);
                break;
            }
#if !defined(DLMS_IGNORE_COMPACT_DATA) && DLMS_COMPACT_DATA_VERSION >= 1
            if (compact && (ret = cosem_readCaptureOptions(value->byteArr, options, (uint16_t)pos, 1, 0)) != 0)
            {
                obj_clearProfileGenericCaptureObjects(objects);
                return ret;
            }
#endif
#ifdef DLMS_IGNORE_OBJECT_POINTERS
            co->objectType = (DLMS_OBJECT_TYPE)type;
            memcpy(co->logicalName, ln, 6);
            ret = 0;
#else
            ret = cosem_findObjectByLN(settings, type, ln, &co->target);
#endif
            if (ret != DLMS_ERROR_CODE_OK)
            {
                obj_clearProfileGenericCaptureObjects(objects);
                break;
            }
        }
    }
    return ret;
}

/** Decode four-field profile descriptors. The caller retains the source variant.
 * @param settings Object lookup context.
 * @param objects Destination list, owned by the profile.
 * @param value Source descriptor array.
 * @return Zero on success, otherwise a DLMS error code.
 */
int setCaptureObjects(dlmsSettings *settings, gxArray *objects, dlmsVARIANT *value)
{
    return set_capture_descriptors(settings, objects, value, 0, NULL);
}
#endif /*!(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_CONPACT_DATA)) */

#ifndef DLMS_IGNORE_PROFILE_GENERIC
int cosem_setProfileGeneric(
    dlmsSettings *settings,
    gxProfileGeneric *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    DLMS_OBJECT_TYPE type;
    if (index == 2)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    else if (index == 3)
    {
        object->entriesInUse = 0;
        ret = setCaptureObjects(settings, &object->captureObjects, value);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt32(value->byteArr, &object->capturePeriod);
    }
    else if (index == 5)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->sortMethod = (DLMS_SORT_METHOD)ch;
        }
    }
    else if (index == 6)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 4)) != 0)
        {
            unsigned char ln[6];
            type = 0;
            object->sortObject = NULL;
            if ((ret = cosem_getInt16(value->byteArr, (int16_t *)&type)) == 0 &&
                (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0 &&
                (ret = cosem_findObjectByLN(settings, type, ln, &object->sortObject)) == 0 &&
                (ret = cosem_getInt8(value->byteArr, &object->sortObjectAttributeIndex)) == 0 &&
                (ret = cosem_getUInt16(value->byteArr, &object->sortObjectDataIndex)) == 0)
            {
            }
        }
    }
    else if (index == 7)
    {
        ret = cosem_getUInt32(value->byteArr, &object->entriesInUse);
    }
    else if (index == 8)
    {
        ret = cosem_getUInt32(value->byteArr, &object->profileEntries);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PROFILE_GENERIC */
#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
int cosem_setGsmDiagnostic(gxGsmDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
    gxAdjacentCell *ac;
    switch (index)
    {
        uint16_t count;

    case 2:
        ret = cosem_getString(value->byteArr, &object->operatorName);
        break;
    case 3:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->status = (DLMS_GSM_STATUS)ch;
        }
        break;
    case 4:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->circuitSwitchStatus = (DLMS_GSM_CIRCUIT_SWITCH_STATUS)ch;
        }
        break;
    case 5:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->packetSwitchStatus = (DLMS_GSM_PACKET_SWITCH_STATUS)ch;
        }
        break;
    case 6:
    {
        unsigned char count;
        if (object->base.version != 0)
        {
            count = 7;
        }
        else
        {
            count = 4;
        }
        if ((ret = cosem_checkStructure(value->byteArr, count)) == 0)
        {
            if ((ret = cosem_getUInt32(value->byteArr, &object->cellInfo.cellId)) != 0 ||
                (ret = cosem_getUInt16(value->byteArr, &object->cellInfo.locationId)) != 0 ||
                (ret = cosem_getUInt8(value->byteArr, &object->cellInfo.signalQuality)) != 0 ||
                (ret = cosem_getUInt8(value->byteArr, &object->cellInfo.ber)) != 0)
            {
                break;
            }
            if (object->base.version != 0)
            {
                if ((ret = cosem_getUInt16(value->byteArr, &object->cellInfo.mobileCountryCode)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &object->cellInfo.mobileNetworkCode)) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, &object->cellInfo.channelNumber)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 7:
        arr_clear(&object->adjacentCells);
        if ((ret = cosem_verifyArray(value->byteArr, &object->adjacentCells, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->adjacentCells, pos, (void **)&ac, sizeof(gxAdjacentCell))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, &ac->cellId)) != 0 ||
                    (ret = cosem_getUInt8(value->byteArr, &ac->signalQuality)) != 0)
                {
                    break;
                }
            }
        }
        break;
    case 8:
        ret = cosem_getDateTime(value->byteArr, &object->captureTime);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */
#ifndef DLMS_IGNORE_TOKEN_GATEWAY
int cosem_setTokenGateway(gxTokenGateway *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos;
    unsigned char ch;
    uint16_t count;
#ifdef DLMS_IGNORE_MALLOC
    gxTokenGatewayDescription *it;
#else
    gxByteBuffer *it;
#endif /*DLMS_IGNORE_MALLOC */
    switch (index)
    {
    case 2:
        ret = cosem_getOctetString(value->byteArr, &object->token);
        break;
    case 3:
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->time);
        break;
    case 4:
        obj_clearByteBufferList(&object->descriptions);
        if ((ret = cosem_verifyArray(value->byteArr, &object->descriptions, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = cosem_getArrayItem(&object->descriptions, pos, (void **)&it, sizeof(gxTokenGatewayDescription))) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, it->value, sizeof(it->value), &it->size)) != 0)
#else
                if ((ret = cosem_getArrayItem(&object->descriptions, pos, (void **)&it, sizeof(gxByteBuffer))) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, it)) != 0)
#endif
                {
                    break;
                }
            }
        }
        break;
    case 5:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->deliveryMethod = (DLMS_TOKEN_DELIVERY)ch;
        }
        break;
    case 6:
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getEnum(value->byteArr, (unsigned char *)&object->status)) != 0 ||
            (ret = cosem_getBitString(value->byteArr, &object->dataValue)) != 0)
        {
            /*Result code is returned at the end of the method. */
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */

#ifndef DLMS_IGNORE_COMPACT_DATA

int compactData_updateTemplateArrayOrStructDescription(
    gxCompactData *object,
    unsigned char ch,
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    gxTarget *kv,
#else
    gxKey *kv,
#endif /*DLMS_IGNORE_MALLOC */
    gxByteBuffer *byteArr,
    unsigned char isTemplate)
{
    int ret;
    gxDataInfo info;
    dlmsVARIANT value;
    uint16_t count, count2, pos;
    di_init(&info);
    var_init(&value);
    if ((ret = hlp_getObjectCount2(byteArr, &count)) != 0 ||
        kv->dataIndex > count)
    {
        return DLMS_ERROR_CODE_FALSE;
    }
    /*If all data is captured. */
    if (kv->dataIndex == 0)
    {

        if (isTemplate)
        {
            if ((ret = bb_setUInt8(&object->templateDescription, ch)) != 0)
            {
                return ret;
            }
            if (ch == DLMS_DATA_TYPE_ARRAY)
            {
                if ((ret = bb_setUInt16(&object->templateDescription, count)) != 0)
                {
                    return ret;
                }
            }
            else
            {
                if ((ret = bb_setUInt8(&object->templateDescription, (unsigned char)count)) != 0)
                {
                    return ret;
                }
            }
        }
        for (pos = 0; pos < count; ++pos)
        {
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
            uint32_t position;
#else
            uint16_t position;
#endif

            di_init(&info);
            var_clear(&value);
            position = 1 + byteArr->position;
            if ((ret = dlms_getData(byteArr, &info, &value)) != 0)
            {
                break;
            }
            if (info.type == DLMS_DATA_TYPE_STRUCTURE || info.type == DLMS_DATA_TYPE_ARRAY)
            {
                if ((ret = bb_getUInt8(byteArr, &ch)) != 0 ||
                    (ret = compactData_updateTemplateArrayOrStructDescription(
                         object, ch, kv, byteArr, isTemplate)) != 0)
                {
                    break;
                }
            }
            else
            {
                if (isTemplate)
                {
                    if ((ret = bb_setUInt8(&object->templateDescription, info.type)) != 0)
                    {
                        break;
                    }
                }
                if (info.type == DLMS_DATA_TYPE_OCTET_STRING ||
                    info.type == DLMS_DATA_TYPE_STRING ||
                    info.type == DLMS_DATA_TYPE_BIT_STRING)
                {
                    ++byteArr->position;
                    if ((ret = hlp_getObjectCount2(byteArr, &count2)) != 0)
                    {
                        break;
                    }
                    if (!isTemplate)
                    {
                        /*Add length. */
                        ret = hlp_setObjectCount(count2, &object->buffer);
                    }
                    if (info.type == DLMS_DATA_TYPE_BIT_STRING)
                    {
                        count2 = ba_getByteCount(count2);
                    }
                    if (!isTemplate)
                    {
                        ret = bb_set(&object->buffer, byteArr->data + position, count2);
                    }
                    byteArr->position += count2;
                }
                else if (info.type == DLMS_DATA_TYPE_DATETIME ||
                         info.type == DLMS_DATA_TYPE_TIME ||
                         info.type == DLMS_DATA_TYPE_DATE)
                {
                    ++byteArr->position;
                    if (!isTemplate)
                    {
                        ret = bb_set(&object->buffer, byteArr->data + byteArr->position, var_getSize(value.vt));
                    }
                    byteArr->position += var_getSize(value.vt);
                }
                else if (!isTemplate)
                {
                    ret = bb_set(&object->buffer, byteArr->data + position, var_getSize(value.vt));
                }
                if (ret != 0)
                {
                    break;
                }
            }
        }
    }
    else
    {
        unsigned char pos;
        for (pos = 0; pos < kv->dataIndex; ++pos)
        {
            var_clear(&value);
            di_init(&info);
            if ((ret = dlms_getData(byteArr, &info, &value)) != 0)
            {
                var_clear(&value);
                bb_clear(&object->buffer);
                return ret;
            }
            if (!info.complete)
            {
                return DLMS_ERROR_CODE_READ_WRITE_DENIED;
            }
        }
        if (info.type == DLMS_DATA_TYPE_STRUCTURE)
        {
            dlmsVARIANT *value2;
            bb_setUInt8(&object->templateDescription, DLMS_DATA_TYPE_STRUCTURE);
            bb_setUInt8(&object->templateDescription, (unsigned char)value.Arr->size);
            {
                uint16_t pos;
                for (pos = 0; pos < value.Arr->size; ++pos)
                {
                    if ((ret = va_getByIndex(value.Arr, pos, &value2)) != 0 ||
                        (ret = bb_setUInt8(&object->templateDescription, value2->vt)) != 0)
                    {
                        var_clear(&value);
                        bb_clear(&object->buffer);
                        return ret;
                    }
                }
            }
        }
        else
        {
            bb_setUInt8(&object->templateDescription, info.type);
        }
    }
    var_clear(&value);
    return ret;
}

int compactData_update(
    dlmsSettings *settings,
    gxCompactData *object,
    unsigned char isTemplate)
{
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
    gxTarget *kv;
#else
    gxKey *kv;
#endif
#ifndef GX_DLMS_MICROCONTROLLER
    static unsigned char tmp3[100];
    static unsigned char tmp2[200];
#else
    unsigned char tmp3[100];
    unsigned char tmp2[200];
#endif
    gxByteBuffer bb;
    int ret = 0, pos;
    gxByteBuffer tmp;
    gxValueEventCollection args;
    gxValueEventArg e;
    ve_init(&e);
    bb_attach(&bb, tmp2, 0, sizeof(tmp2));
    if (isTemplate)
    {
        bb_clear(&object->templateDescription);
    }
    bb_clear(&object->buffer);
    e.action = 1;
    e.target = &object->base;
    e.index = 2;
    vec_init(&args);
    bb_attach(&tmp, tmp3, 0, sizeof(tmp3));
    if (!e.handled)
    {
        if (isTemplate)
        {
            if ((ret = bb_setUInt8(&object->templateDescription, DLMS_DATA_TYPE_STRUCTURE)) != DLMS_ERROR_CODE_OK)
            {
                bb_clear(&object->buffer);
                goto cleanup;
            }
            if ((ret = hlp_setObjectCount(object->captureObjects.size, &object->templateDescription)) != 0)
            {
                bb_clear(&object->buffer);
                goto cleanup;
            }
        }
        for (pos = 0; ret == 0 && pos != object->captureObjects.size; ++pos)
        {
#ifdef DLMS_IGNORE_MALLOC
            if ((ret = arr_getByIndex2(&object->captureObjects, pos, (void **)&kv, sizeof(gxTarget))) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
#else
            if ((ret = arr_getByIndex(&object->captureObjects, pos, (void **)&kv)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
#endif /*DLMS_IGNORE_MALLOC */
            ve_init(&e);
            e.internal = 1;
            e.byteArray = 1;
            e.dataIndex = kv->dataIndex;
            bb_clear(&bb);
            e.value.byteArr = &bb;
            e.value.vt = DLMS_DATA_TYPE_OCTET_STRING | DLMS_DATA_TYPE_BYREF;
#ifdef DLMS_IGNORE_OBJECT_POINTERS
            if ((ret = oa_findByLN(&settings->objects, kv->objectType, kv->logicalName, &e.target)) != 0)
            {
                break;
            }
            if (e.target == NULL)
            {
                ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
                break;
            }
#else
            e.target = kv->target;
#endif
            e.index = kv->attributeIndex;
#ifndef DLMS_IGNORE_SERVER
            if (!isTemplate && settings->server)
            {
                ret = svr_read(settings, &e);
            }
            else
#endif
            {
                ret = cosem_getValue(settings, &e);
            }
            if (ret != 0)
            {
                break;
            }
            if (e.byteArray)
            {
                if (bb_size(e.value.byteArr) == 0)
                {
                    ret = bb_setUInt8(&object->templateDescription, 0);
                }
                else
                {
                    unsigned char ch;
                    if ((ret = bb_getUInt8(e.value.byteArr, &ch)) != 0)
                    {
                        break;
                    }
                    if (ch == DLMS_DATA_TYPE_ARRAY ||
                        ch == DLMS_DATA_TYPE_STRUCTURE)
                    {
                        if ((ret = compactData_updateTemplateArrayOrStructDescription(object,
                                                                                      ch, kv, e.value.byteArr, isTemplate)) != 0)
                        {
                            var_clear(&e.value);
                            goto cleanup;
                        }
                    }
                    else
                    {
                        if (isTemplate)
                        {
                            ret = bb_setUInt8(&object->templateDescription, ch);
                        }
                        else if (e.value.byteArr->size != 1)
                        {
                            /*Add data. */
                            ret = bb_set(&object->buffer, e.value.byteArr->data + 1, e.value.byteArr->size - 1);
                        }
                    }
                }
            }
            else
            {
                if ((ret = dlms_setData(&tmp, e.value.vt, &e.value)) != 0)
                {
                    var_clear(&e.value);
                    bb_clear(&tmp);
                    bb_clear(&object->buffer);
                    goto cleanup;
                }
                if (isTemplate)
                {
                    ret = bb_setUInt8(&object->templateDescription, tmp.data[0]);
                }
                else if (tmp.size != 1)
                {
                    /*Add data. */
                    ret = bb_set(&object->buffer, tmp.data + 1, tmp.size - 1);
                }
                bb_clear(&tmp);
            }
            var_clear(&e.value);
            ve_clear(&e);
        }
    }
cleanup:
    var_clear(&e.value);
    bb_clear(&tmp);
    if (ret != 0)
    {
        bb_clear(&object->buffer);
        if (isTemplate)
        {
            bb_clear(&object->templateDescription);
        }
    }
    vec_empty(&args);
    return ret;
}

int compactData_updateTemplateDescription(
    dlmsSettings *settings,
    gxCompactData *object)
{
    return compactData_update(settings, object, 1);
}

int cosem_setCompactData(
    dlmsSettings *settings,
    gxCompactData *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    unsigned char ch;
    int ret;
    if (object->base.version > DLMS_COMPACT_DATA_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getOctetString(value->byteArr, &object->buffer);
        break;
    case 3:
        ret = set_capture_descriptors(settings, &object->captureObjects, value, object->base.version != 0,
#if DLMS_COMPACT_DATA_VERSION >= 1
            &object->captureOptions);
#else
            NULL);
#endif
        if (ret == 0 && settings->server)
        {
            ret = compactData_updateTemplateDescription(settings, object);
        }
        break;
    case 4:
        ret = cosem_getUInt8(value->byteArr, &object->templateId);
        break;
    case 5:
        ret = cosem_getOctetString(value->byteArr, &object->templateDescription);
        break;
    case 6:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->captureMethod = (DLMS_CAPTURE_METHOD)ch;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
int cosem_setParameterMonitor(
    dlmsSettings *settings,
    gxParameterMonitor *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret, pos;
    (void)settings;
#if DLMS_PARAMETER_MONITOR_VERSION >= 1
    if (object->base.version >= 1)
    {
        switch (index)
        {
        case 5:
            if (value->byteArr == NULL || value->byteArr->position >= value->byteArr->size ||
                value->byteArr->data[value->byteArr->position] != DLMS_DATA_TYPE_OCTET_STRING)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return cosem_getVariant(value->byteArr, &object->parameterListName);
        case 6:
            return cosem_getEnum(value->byteArr, &object->hashAlgorithmId);
        case 7:
            if (value->byteArr == NULL || value->byteArr->position >= value->byteArr->size ||
                value->byteArr->data[value->byteArr->position] != DLMS_DATA_TYPE_OCTET_STRING)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return cosem_getVariant(value->byteArr, &object->parameterValueDigest);
        case 8:
            if (value->byteArr == NULL || value->byteArr->position >= value->byteArr->size ||
                value->byteArr->data[value->byteArr->position] != DLMS_DATA_TYPE_STRUCTURE)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return cosem_getVariant(value->byteArr, &object->parameterValues);
        default:
            break;
        }
    }
#endif
    switch (index)
    {
    case 2:
    {
        unsigned char ln[6];
        uint16_t type;

#ifndef DLMS_IGNORE_OBJECT_POINTERS
        object->changedParameter.target = NULL;
#else
        object->changedParameter.type = DLMS_OBJECT_TYPE_NONE;
        memset(object->changedParameter.logicalName, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

        if ((ret = cosem_checkStructure(value->byteArr, 4)) == 0 &&
            (ret = cosem_getUInt16(value->byteArr, &type)) == 0 &&
            (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->changedParameter.attributeIndex)) == 0 &&
            (ret = cosem_getVariant(value->byteArr, &object->changedParameter.value)) == 0)
        {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ret = cosem_findObjectByLN(settings, type, ln, &object->changedParameter.target);
#else
            object->changedParameter.type = type;
            memcpy(object->changedParameter.logicalName, ln, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        }
        break;
    }
    case 3:
    {
        ret = cosem_getDateTimeFromOctetString(value->byteArr, &object->captureTime);
    }
    break;
    case 4:
    {
        uint16_t type;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        unsigned char ln[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        gxTarget *it;
        uint16_t count;
        if ((ret = cosem_verifyArray(value->byteArr, &object->parameters, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->parameters, pos, (void **)&it, sizeof(gxTarget))) != 0)
                {
                    break;
                }
                if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, (uint16_t *)&type)) != 0 ||
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                    (ret = cosem_getOctetString2(value->byteArr, it->logicalName, 6, NULL)) != 0 ||
#else
                    (ret = cosem_getOctetString2(value->byteArr, ln, 6, NULL)) != 0 ||
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                    (ret = cosem_getInt8(value->byteArr, &it->attributeIndex)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = cosem_findObjectByLN(settings, type, ln, &it->target)) != 0)
                {
                    break;
                }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            }
        }
        break;
    }
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PARAMETER_MONITOR */

#ifndef DLMS_IGNORE_LLC_SSCS_SETUP
int cosem_setLlcSscsSetup(
    dlmsSettings *settings,
    gxLlcSscsSetup *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt16(value->byteArr, &object->serviceNodeAddress);
        break;
    case 3:
        ret = cosem_getUInt16(value->byteArr, &object->baseNodeAddress);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
int cosem_setPrimeNbOfdmPlcPhysicalLayerCounters(
    dlmsSettings *settings,
    gxPrimeNbOfdmPlcPhysicalLayerCounters *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt16(value->byteArr, &object->crcIncorrectCount);
        break;
    case 3:
        ret = cosem_getUInt16(value->byteArr, &object->crcFailedCount);
        break;
    case 4:
        ret = cosem_getUInt16(value->byteArr, &object->txDropCount);
        break;
    case 5:
        ret = cosem_getUInt16(value->byteArr, &object->rxDropCount);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
int cosem_setPrimeNbOfdmPlcMacSetup(
    dlmsSettings *settings,
    gxPrimeNbOfdmPlcMacSetup *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt8(value->byteArr, &object->macMinSwitchSearchTime);
        break;
    case 3:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxPromotionPdu);
        break;
    case 4:
        ret = cosem_getUInt8(value->byteArr, &object->macPromotionPduTxPeriod);
        break;
    case 5:
        ret = cosem_getUInt8(value->byteArr, &object->macBeaconsPerFrame);
        break;
    case 6:
        ret = cosem_getUInt8(value->byteArr, &object->macScpMaxTxAttempts);
        break;
    case 7:
        ret = cosem_getUInt8(value->byteArr, &object->macCtlReTxTimer);
        break;
    case 8:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxCtlReTx);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
int cosem_setPrimeNbOfdmPlcMacFunctionalParameters(
    dlmsSettings *settings,
    gxPrimeNbOfdmPlcMacFunctionalParameters *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    unsigned char ch;
    uint16_t v;
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getInt16(value->byteArr, &object->lnId);
        break;
    case 3:
        ret = cosem_getUInt8(value->byteArr, &object->lsId);
        break;
    case 4:
        ret = cosem_getUInt8(value->byteArr, &object->sId);
        break;
    case 5:
        ret = cosem_getOctetString(value->byteArr, &object->sna);
        break;
    case 6:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->state = (DLMS_MAC_STATE)ch;
        }
        break;
    case 7:
        ret = cosem_getInt16(value->byteArr, &object->scpLength);
        break;
    case 8:
        ret = cosem_getUInt8(value->byteArr, &object->nodeHierarchyLevel);
        break;
    case 9:
        ret = cosem_getUInt8(value->byteArr, &object->beaconSlotCount);
        break;
    case 10:
        ret = cosem_getUInt8(value->byteArr, &object->beaconRxSlot);
        break;
    case 11:
        ret = cosem_getUInt8(value->byteArr, &object->beaconTxSlot);
        break;
    case 12:
        ret = cosem_getUInt8(value->byteArr, &object->beaconRxFrequency);
        break;
    case 13:
        ret = cosem_getUInt8(value->byteArr, &object->beaconTxFrequency);
        break;
    case 14:
        if ((ret = cosem_getUInt16(value->byteArr, &v)) == 0)
        {
            object->capabilities = (DLMS_MAC_CAPABILITIES)v;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
int cosem_setPrimeNbOfdmPlcMacCounters(
    dlmsSettings *settings,
    gxPrimeNbOfdmPlcMacCounters *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt32(value->byteArr, &object->txDataPktCount);
        break;
    case 3:
        ret = cosem_getUInt32(value->byteArr, &object->rxDataPktCount);
        break;
    case 4:
        ret = cosem_getUInt32(value->byteArr, &object->txCtrlPktCount);
        break;
    case 5:
        ret = cosem_getUInt32(value->byteArr, &object->rxCtrlPktCount);
        break;
    case 6:
        ret = cosem_getUInt32(value->byteArr, &object->csmaFailCount);
        break;
    case 7:
        ret = cosem_getUInt32(value->byteArr, &object->csmaChBusyCount);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA

int cosem_setMulticastEntries(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    uint16_t count;

    int ret;
    int pos;
    gxMacMulticastEntry *it;
    arr_clear(&object->multicastEntries);
    if ((ret = cosem_verifyArray(value->byteArr, &object->multicastEntries, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(&object->multicastEntries, pos, (void **)&it, sizeof(gxMacMulticastEntry))) != 0 ||
                (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->id)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->members)) != 0)
            {
                break;
            }
        }
    }
    return 0;
}

int cosem_setSwitchTable(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    short *it;
    uint16_t count;

    int ret;
    int pos;
    arr_empty(&object->switchTable);

    if ((ret = cosem_verifyArray(value->byteArr, &object->switchTable, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(&object->switchTable, pos, (void **)&it, sizeof(short))) != 0 ||
                (ret = cosem_getInt16(value->byteArr, it)) != 0)
            {
                break;
            }
        }
    }
    return 0;
}

int cosem_setDirectTable(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    uint16_t count;

    int ret;
    int pos;
    gxMacDirectTable *it;
    arr_clear(&object->directTable);
    if ((ret = cosem_verifyArray(value->byteArr, &object->directTable, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(&object->directTable, pos, (void **)&it, sizeof(gxMacDirectTable))) != 0 ||
                (ret = cosem_checkStructure(value->byteArr, 7)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->sourceSId)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->sourceLnId)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->sourceLcId)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->destinationSId)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->destinationLnId)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->destinationLcId)) != 0 ||
                (ret = cosem_getOctetString2(value->byteArr, it->did, sizeof(it->did), NULL)) != 0)
            {
                break;
            }
        }
    }
    return 0;
}

int cosem_setAvailableSwitches(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    uint16_t count;

    int ret;
    int pos;
    gxMacAvailableSwitch *it;
    obj_clearAvailableSwitches(&object->availableSwitches);
    if ((ret = cosem_verifyArray(value->byteArr, &object->availableSwitches, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(&object->availableSwitches, pos, (void **)&it, sizeof(gxMacAvailableSwitch))) != 0 ||
                (ret = cosem_checkStructure(value->byteArr, 5)) != 0 ||
                (ret = cosem_getOctetString(value->byteArr, &it->sna)) != 0 ||
                (ret = cosem_getInt16(value->byteArr, &it->lsId)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->level)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->rxLevel)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->rxSnr)) != 0)
            {
                break;
            }
        }
    }
    return 0;
}

int cosem_setCommunications(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    uint16_t count;

    int ret;
    int pos;
    gxMacPhyCommunication *it;
    arr_clear(&object->communications);
    if ((ret = cosem_verifyArray(value->byteArr, &object->communications, &count)) == 0)
    {
        for (pos = 0; pos != count; ++pos)
        {
            if ((ret = cosem_getArrayItem(&object->communications, pos, (void **)&it, sizeof(gxMacPhyCommunication))) != 0 ||
                (ret = cosem_checkStructure(value->byteArr, 9)) != 0 ||
                (ret = cosem_getOctetString2(value->byteArr, it->eui, sizeof(it->eui), NULL)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->txPower)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->txCoding)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->rxCoding)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->rxLvl)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->snr)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->txPowerModified)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->txCodingModified)) != 0 ||
                (ret = cosem_getInt8(value->byteArr, &it->rxCodingModified)) != 0)
            {
                break;
            }
        }
    }
    return 0;
}

int cosem_setPrimeNbOfdmPlcMacNetworkAdministrationData(
    dlmsSettings *settings,
    gxPrimeNbOfdmPlcMacNetworkAdministrationData *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_setMulticastEntries(object, value);
        break;
    case 3:
        ret = cosem_setSwitchTable(object, value);
        break;
    case 4:
        ret = cosem_setDirectTable(object, value);
        break;
    case 5:
        ret = cosem_setAvailableSwitches(object, value);
        break;
    case 6:
        ret = cosem_setCommunications(object, value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_NETWORK_ADMINISTRATION_DATA */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION
int cosem_setPrimeNbOfdmPlcApplicationsIdentification(
    dlmsSettings *settings,
    gxPrimeNbOfdmPlcApplicationsIdentification *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getOctetString(value->byteArr, &object->firmwareVersion);
        break;
    case 3:
        ret = cosem_getUInt16(value->byteArr, &object->vendorId);
        break;
    case 4:
        ret = cosem_getUInt16(value->byteArr, &object->productId);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */

#ifndef DLMS_IGNORE_ARBITRATOR
/* AXDR setters use caller-provisioned records in static/exact configurations.
 * First validate the complete input and every destination, then publish in a
 * second pass. This avoids destructive arr_clear/ba_clear and needs no heap. */
static int cosem_arbitrator_slot(gxArray *table, uint16_t index, void **item, uint16_t itemSize)
{
    int ret;
    if (table->size > arr_getCapacity(table) || table->data == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(table))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    if (index >= arr_getCapacity(table))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ret = arr_getByIndex4(table, index, item, itemSize, 0);
    if (ret == 0 && *item == NULL)
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

static int cosem_arbitrator_weight_cell(dlmsVARIANT *row, uint16_t index, dlmsVARIANT **cell)
{
    variantArray view;
    int ret;
    if (row == NULL || (row->vt & ~DLMS_DATA_TYPE_BYREF) != DLMS_DATA_TYPE_ARRAY || row->Arr == NULL ||
        row->Arr->size > va_getCapacity(row->Arr) || row->Arr->data == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    view = *row->Arr;
#ifndef DLMS_IGNORE_MALLOC
    if (!va_isAttached(&view))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    view.size = va_getCapacity(&view);
    ret = va_getByIndex(&view, index, cell);
    if (ret != 0)
    {
        return ret;
    }
    if (*cell == NULL || (((*cell)->vt & ~DLMS_DATA_TYPE_BYREF) != DLMS_DATA_TYPE_UINT16 &&
                         (*cell)->vt != DLMS_DATA_TYPE_NONE) ||
        (((*cell)->vt & DLMS_DATA_TYPE_BYREF) != 0 && (*cell)->pVal == NULL))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}

static int cosem_arbitrator_table(dlmsSettings *settings, gxArbitrator *object, unsigned char index,
                                 gxByteBuffer *data, unsigned char publish)
{
    gxArray *table;
    gxActionItem *action;
    bitArray *bits;
    dlmsVARIANT *row, *cell;
    uint16_t count, pos, columns, column, number, length, width = 0;
    unsigned char type, outcome, ln[6];
    int ret;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
    gxObject *target;
#endif
    if (index == 6)
    {
        ret = cosem_getUInt8(data, &outcome);
        if (ret == 0 && publish)
        {
            object->lastOutcome = outcome;
        }
        return ret;
    }
    if (index < 2 || index > 5)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    table = index == 2 ? &object->actions : (index == 3 ? &object->permissionsTable :
            (index == 4 ? &object->weightingsTable : &object->mostRecentRequestsTable));
    if (table->size > arr_getCapacity(table) || (arr_getCapacity(table) != 0 && table->data == NULL))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifndef DLMS_IGNORE_MALLOC
    if (!arr_isAttached(table))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    count = arr_getCapacity(table);
    ret = cosem_checkArray(data, &count);
    if (ret != 0)
    {
        return ret;
    }
    if (count > 255 || count > arr_getCapacity(table))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    for (pos = 0; pos < count; ++pos)
    {
        if (index == 2)
        {
            ret = cosem_arbitrator_slot(table, pos, (void **)&action, sizeof(gxActionItem));
            if (ret != 0 || (ret = cosem_checkStructure(data, 2)) != 0 ||
                (ret = cosem_getOctetString2(data, ln, 6, &length)) != 0 ||
                (ret = cosem_getUInt16(data, &number)) != 0)
            {
                return ret;
            }
            if (length != 6)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            target = NULL;
            if (memcmp(ln, EMPTY_LN, 6) != 0)
            {
                ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, ln, &target);
                if (ret != 0 || target == NULL)
                {
                    return ret != 0 ? ret : DLMS_ERROR_CODE_UNDEFINED_OBJECT;
                }
            }
            if (publish)
            {
                action->script = (gxScriptTable *)target;
            }
#else
            (void)settings;
            if (publish)
            {
                memcpy(action->logicalName, ln, 6);
            }
#endif
            if (publish)
            {
                action->scriptSelector = number;
            }
        }
        else if (index == 4)
        {
            ret = cosem_arbitrator_slot(table, pos, (void **)&row, sizeof(dlmsVARIANT));
            if (ret != 0)
            {
                return ret;
            }
            if ((row->vt & ~DLMS_DATA_TYPE_BYREF) != DLMS_DATA_TYPE_ARRAY || row->Arr == NULL ||
                row->Arr->size > va_getCapacity(row->Arr))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            columns = va_getCapacity(row->Arr);
            ret = cosem_checkArray(data, &columns);
            if (ret != 0)
            {
                return ret;
            }
            if (columns > 255 || columns > va_getCapacity(row->Arr))
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            if (pos != 0 && columns != width)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            width = columns;
            for (column = 0; column < columns; ++column)
            {
                if ((ret = cosem_arbitrator_weight_cell(row, column, &cell)) != 0 ||
                    (ret = cosem_getUInt16(data, &number)) != 0)
                {
                    return ret;
                }
                if (publish)
                {
                    if ((cell->vt & DLMS_DATA_TYPE_BYREF) != 0)
                    {
                        *cell->puiVal = number;
                    }
                    else
                    {
                        cell->vt = DLMS_DATA_TYPE_UINT16;
                        cell->uiVal = number;
                    }
                }
            }
            if (publish)
            {
                row->Arr->size = columns;
            }
        }
        else
        {
            ret = cosem_arbitrator_slot(table, pos, (void **)&bits, sizeof(bitArray));
            if (ret != 0 || (ret = bb_getUInt8(data, &type)) != 0)
            {
                return ret;
            }
            if (type != DLMS_DATA_TYPE_BIT_STRING)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            if ((ret = hlp_getObjectCount2(data, &length)) != 0)
            {
                return ret;
            }
            if (length > 255 || length > ba_getCapacity(bits) || bits->size > ba_getCapacity(bits) ||
                (length != 0 && bits->data == NULL))
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            if (pos != 0 && length != width)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            width = length;
            number = ba_getByteCount(length);
            if (number > data->size - data->position)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if (publish)
            {
                if (number != 0)
                {
                    memcpy(bits->data, data->data + data->position, number);
                    if ((length & 7) != 0)
                    {
                        bits->data[number - 1] &= (unsigned char)(0xFF << (8 - (length & 7)));
                    }
                }
                bits->size = length;
#ifndef GX_DLMS_MICROCONTROLLER
                bits->position = 0;
#endif
            }
            data->position += number;
        }
    }
    if (publish)
    {
        table->size = count;
    }
    return 0;
}

#ifndef DLMS_IGNORE_MALLOC
static void cosem_arbitrator_owned_clear(gxArray *table, unsigned char index)
{
    if (index == 3 || index == 5)
    {
        (void)obj_clearBitArrayList(table);
    }
    else if (index == 4)
    {
        (void)obj_clearVariantList(table);
    }
    else
    {
        arr_clear(table);
    }
}

/* Exact builds with owned tables retain their dynamic setter contract. Build
 * the replacement separately so input/allocation failure cannot erase live data. */
static int cosem_arbitrator_owned(dlmsSettings *settings, gxArray *table, unsigned char index, gxByteBuffer *data)
{
    gxArray replacement;
    gxActionItem *action;
    bitArray *bits;
    dlmsVARIANT *row, *cell;
    uint16_t count = 255, pos, columns, column, number, length, width = 0;
    unsigned char type, ln[6];
    int ret;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
    gxObject *target;
#endif
    arr_init(&replacement);
    ret = cosem_checkArray(data, &count);
    if (ret != 0)
    {
        return ret;
    }
    if (count > 255)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    ret = arr_capacity(&replacement, count);
    for (pos = 0; ret == 0 && pos < count; ++pos)
    {
        if (index == 2)
        {
            action = (gxActionItem *)gxcalloc(1, sizeof(gxActionItem));
            if (action == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            ret = arr_push(&replacement, action);
            if (ret != 0)
            {
                gxfree(action);
                break;
            }
            if ((ret = cosem_checkStructure(data, 2)) != 0 ||
                (ret = cosem_getOctetString2(data, ln, 6, &length)) != 0 ||
                (ret = cosem_getUInt16(data, &action->scriptSelector)) != 0)
            {
                break;
            }
            if (length != 6)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            target = NULL;
            if (memcmp(ln, EMPTY_LN, 6) != 0)
            {
                ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, ln, &target);
                if (ret == 0 && target == NULL)
                {
                    ret = DLMS_ERROR_CODE_UNDEFINED_OBJECT;
                }
            }
            action->script = (gxScriptTable *)target;
#else
            (void)settings;
            memcpy(action->logicalName, ln, 6);
#endif
        }
        else if (index == 4)
        {
            row = (dlmsVARIANT *)gxcalloc(1, sizeof(dlmsVARIANT));
            if (row == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            ret = arr_push(&replacement, row);
            if (ret != 0)
            {
                gxfree(row);
                break;
            }
            var_init(row);
            row->vt = DLMS_DATA_TYPE_ARRAY;
            row->Arr = (variantArray *)gxcalloc(1, sizeof(variantArray));
            if (row->Arr == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            columns = 255;
            if ((ret = cosem_checkArray(data, &columns)) != 0)
            {
                break;
            }
            if (columns > 255)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            if (pos != 0 && columns != width)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            width = columns;
            ret = va_capacity(row->Arr, columns);
            for (column = 0; ret == 0 && column < columns; ++column)
            {
                if ((ret = cosem_getUInt16(data, &number)) != 0)
                {
                    break;
                }
                cell = (dlmsVARIANT *)gxcalloc(1, sizeof(dlmsVARIANT));
                if (cell == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                var_init(cell);
                cell->vt = DLMS_DATA_TYPE_UINT16;
                cell->uiVal = number;
                ret = va_push(row->Arr, cell);
                if (ret != 0)
                {
                    gxfree(cell);
                }
            }
        }
        else
        {
            bits = (bitArray *)gxcalloc(1, sizeof(bitArray));
            if (bits == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            ret = arr_push(&replacement, bits);
            if (ret != 0)
            {
                gxfree(bits);
                break;
            }
            ba_init(bits);
            if ((ret = bb_getUInt8(data, &type)) != 0)
            {
                break;
            }
            if (type != DLMS_DATA_TYPE_BIT_STRING)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            if ((ret = hlp_getObjectCount2(data, &length)) != 0)
            {
                break;
            }
            number = ba_getByteCount(length);
            if (length > 255 || number > data->size - data->position)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            if (pos != 0 && length != width)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            width = length;
            ret = ba_capacity(bits, length);
            if (ret != 0)
            {
                break;
            }
            if (number != 0)
            {
                memcpy(bits->data, data->data + data->position, number);
                if ((length & 7) != 0)
                {
                    bits->data[number - 1] &= (unsigned char)(0xFF << (8 - (length & 7)));
                }
            }
            bits->size = length;
            data->position += number;
        }
    }
    if (ret == 0 && data->position != data->size)
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (ret == 0)
    {
        cosem_arbitrator_owned_clear(table, index);
        *table = replacement;
    }
    else
    {
        cosem_arbitrator_owned_clear(&replacement, index);
    }
    return ret;
}
#endif

/**
 * @brief Decodes one AXDR Arbitrator attribute into provisioned storage.
 * @param settings Object lookup context; client authorization is external.
 * @param object Caller-owned Arbitrator and initialized table/row/cell storage.
 * @param index Attribute 2/actions, 3/permissions, 4/weights, 5/requests or 6/outcome.
 * @param value OCTET_STRING variant whose byteArr contains exactly one AXDR value.
 * @return Zero on success, otherwise a DLMS error. Invalid/truncated input or
 * insufficient capacity leaves the live configuration and input position unchanged.
 * @note No callbacks or I/O. Static and attached-table decoding uses no allocation
 * and requires provisioned gxArray/variantArray/bitArray records, including capacity
 * for new rows and cells. At most 255 rows/actions and 255 columns/bits per row
 * are accepted, matching the native actor/outcome identifiers.
 * Attached exact tables require attached variant rows; owned exact tables are
 * replaced transactionally using checked allocations and matching cleanup.
 * Pointer builds resolve existing scripts only; no placeholder objects are created.
 * Caller synchronizes access and keeps input storage separate from destination storage.
 */
int cosem_setArbitrator(dlmsSettings *settings, gxArbitrator *object, unsigned char index, dlmsVARIANT *value)
{
    gxByteBuffer data;
    int ret;
#ifndef DLMS_IGNORE_MALLOC
    gxArray *table;
#endif
    if (settings == NULL || object == NULL || value == NULL || value->vt != DLMS_DATA_TYPE_OCTET_STRING ||
        value->byteArr == NULL || value->byteArr->data == NULL ||
        value->byteArr->size > bb_getCapacity(value->byteArr) || value->byteArr->position > value->byteArr->size)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    data = *value->byteArr;
#ifndef DLMS_IGNORE_MALLOC
    if (index >= 2 && index <= 5)
    {
        table = index == 2 ? &object->actions : (index == 3 ? &object->permissionsTable :
                (index == 4 ? &object->weightingsTable : &object->mostRecentRequestsTable));
        if (!arr_isAttached(table))
        {
            if (table->size > arr_getCapacity(table) || (table->size != 0 && table->data == NULL))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            ret = cosem_arbitrator_owned(settings, table, index, &data);
            if (ret == 0)
            {
                value->byteArr->position = data.position;
            }
            return ret;
        }
    }
#endif
    ret = cosem_arbitrator_table(settings, object, index, &data, 0);
    if (ret != 0 || data.position != data.size)
    {
        return ret != 0 ? ret : DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    data = *value->byteArr;
    ret = cosem_arbitrator_table(settings, object, index, &data, 1);
    if (ret == 0)
    {
        value->byteArr->position = data.position;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
int cosem_setIec8802LlcType1Setup(
    dlmsSettings *settings,
    gxIec8802LlcType1Setup *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt16(value->byteArr, &object->maximumOctetsUiPdu);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
int cosem_setIec8802LlcType2Setup(
    dlmsSettings *settings,
    gxIec8802LlcType2Setup *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt8(value->byteArr, &object->transmitWindowSizeK);
        break;
    case 3:
        ret = cosem_getUInt8(value->byteArr, &object->transmitWindowSizeRW);
        break;
    case 4:
        ret = cosem_getUInt16(value->byteArr, &object->maximumOctetsPdu);
        break;
    case 5:
        ret = cosem_getUInt8(value->byteArr, &object->maximumNumberTransmissions);
        break;
    case 6:
        ret = cosem_getUInt16(value->byteArr, &object->acknowledgementTimer);
        break;
    case 7:
        ret = cosem_getUInt16(value->byteArr, &object->bitTimer);
        break;
    case 8:
        ret = cosem_getUInt16(value->byteArr, &object->rejectTimer);
        break;
    case 9:
        ret = cosem_getUInt16(value->byteArr, &object->busyStateTimer);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
int cosem_setIec8802LlcType3Setup(
    dlmsSettings *settings,
    gxIec8802LlcType3Setup *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt16(value->byteArr, &object->maximumOctetsACnPdu);
        break;
    case 3:
        ret = cosem_getUInt8(value->byteArr, &object->maximumTransmissions);
        break;
    case 4:
        ret = cosem_getUInt16(value->byteArr, &object->acknowledgementTime);
        break;
    case 5:
        ret = cosem_getUInt16(value->byteArr, &object->receiveLifetime);
        break;
    case 6:
        ret = cosem_getUInt16(value->byteArr, &object->transmitLifetime);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
int cosem_setSFSKActiveInitiator(
    dlmsSettings *settings,
    gxSFSKActiveInitiator *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0 ||
            (ret = cosem_getOctetString(value->byteArr, &object->systemTitle)) != 0 ||
            (ret = cosem_getUInt16(value->byteArr, &object->macAddress)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->lSapSelector)) != 0)
        {
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
int cosem_setFSKMacCounters(
    dlmsSettings *settings,
    gxFSKMacCounters *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int pos, ret;
    gxUint16PairUint32 *it;
    (void)settings;
    switch (index)
    {
    case 2:
    {
        uint16_t count;

        arr_clear(&object->synchronizationRegister);
        if ((ret = cosem_verifyArray(value->byteArr, &object->synchronizationRegister, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->synchronizationRegister, pos, (void **)&it, sizeof(gxUint16PairUint32))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->first)) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, &it->second)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 3:
    {
        if ((ret = cosem_checkStructure(value->byteArr, 5)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->physicalLayerDesynchronization)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->timeOutNotAddressedDesynchronization)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->timeOutFrameNotOkDesynchronization)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->writeRequestDesynchronization)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->wrongInitiatorDesynchronization)) != 0)
        {
            object->physicalLayerDesynchronization = 0;
            object->timeOutNotAddressedDesynchronization = 0;
            object->timeOutFrameNotOkDesynchronization = 0;
            object->writeRequestDesynchronization = 0;
            object->wrongInitiatorDesynchronization = 0;
            break;
        }
    }
    break;
    case 4:
    {
        uint16_t count;

        arr_clear(&object->broadcastFramesCounter);
        if ((ret = cosem_verifyArray(value->byteArr, &object->broadcastFramesCounter, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->broadcastFramesCounter, pos, (void **)&it, sizeof(gxUint16PairUint32))) != 0 ||
                    (ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, &it->first)) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, &it->second)) != 0)
                {
                    break;
                }
            }
        }
    }
    break;
    case 5:
        ret = cosem_getUInt32(value->byteArr, &object->repetitionsCounter);
        break;
    case 6:
        ret = cosem_getUInt32(value->byteArr, &object->transmissionsCounter);
        break;
    case 7:
        ret = cosem_getUInt32(value->byteArr, &object->crcOkFramesCounter);
        break;
    case 8:
        ret = cosem_getUInt32(value->byteArr, &object->crcNOkFramesCounter);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
int cosem_setSFSKMacSynchronizationTimeouts(
    dlmsSettings *settings,
    gxSFSKMacSynchronizationTimeouts *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    (void)settings;
    switch (index)
    {
    case 2:
        ret = cosem_getUInt16(value->byteArr, &object->searchInitiatorTimeout);
        break;
    case 3:
        ret = cosem_getUInt16(value->byteArr, &object->synchronizationConfirmationTimeout);
        break;
    case 4:
        ret = cosem_getUInt16(value->byteArr, &object->timeOutNotAddressed);
        break;
    case 5:
        ret = cosem_getUInt16(value->byteArr, &object->timeOutFrameNotOK);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
int cosem_setSFSKPhyMacSetUp(
    dlmsSettings *settings,
    gxSFSKPhyMacSetUp *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    unsigned char ch;
    int pos, ret;
    (void)settings;
    switch (index)
    {
    case 2:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->initiatorElectricalPhase = (DLMS_INITIATOR_ELECTRICAL_PHASE)ch;
        }
        break;
    case 3:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->deltaElectricalPhase = (DLMS_DELTA_ELECTRICAL_PHASE)ch;
        }
        break;
    case 4:
        ret = cosem_getUInt8(value->byteArr, &object->maxReceivingGain);
        break;
    case 5:
        ret = cosem_getUInt8(value->byteArr, &object->maxTransmittingGain);
        break;
    case 6:
        ret = cosem_getUInt8(value->byteArr, &object->searchInitiatorThreshold);
        break;
    case 7:
    {
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->markFrequency)) != 0 ||
            (ret = cosem_getUInt32(value->byteArr, &object->spaceFrequency)) != 0)
        {
            object->markFrequency = 0;
            object->spaceFrequency = 0;
        }
        break;
    }
    case 8:
        ret = cosem_getUInt16(value->byteArr, &object->macAddress);
        break;
    case 9:
    {
        uint16_t *v;
        uint16_t count;

        arr_clear(&object->macGroupAddresses);

        if ((ret = cosem_verifyArray(value->byteArr, &object->macGroupAddresses, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
                if ((ret = cosem_getArrayItem(&object->macGroupAddresses, pos, (void **)&v, sizeof(uint16_t))) != 0 ||
                    (ret = cosem_getUInt16(value->byteArr, v)) != 0)
                {
                    break;
                }
            }
        }
        break;
    }
    case 10:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->repeater = (DLMS_REPEATER)ch;
        }
        break;
    case 11:
        ret = cosem_getBoolean(value->byteArr, &object->repeaterStatus);
        break;
    case 12:
        ret = cosem_getUInt8(value->byteArr, &object->minDeltaCredit);
        break;
    case 13:
        ret = cosem_getUInt16(value->byteArr, &object->initiatorMacAddress);
        break;
    case 14:
        ret = cosem_getBoolean(value->byteArr, &object->synchronizationLocked);
        break;
    case 15:
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->transmissionSpeed = (DLMS_BAUD_RATE)ch;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */

#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
int cosem_setSFSKReportingSystemList(
    dlmsSettings *settings,
    gxSFSKReportingSystemList *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int pos, ret;
    (void)settings;
    if (index == 2)
    {
        uint16_t count;

        obj_clearByteBufferList(&object->reportingSystemList);
        if ((ret = cosem_verifyArray(value->byteArr, &object->reportingSystemList, &count)) == 0)
        {
#ifdef DLMS_IGNORE_MALLOC
            gxReportingSystemItem *v;
#else
            gxByteBuffer *v;
#endif
            for (pos = 0; pos != count; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = cosem_getArrayItem(&object->reportingSystemList, pos, (void **)&v, sizeof(gxReportingSystemItem))) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, v->name, sizeof(v->name), &v->size)) != 0)
#else
                if ((ret = cosem_getArrayItem(&object->reportingSystemList, pos, (void **)&v, sizeof(gxByteBuffer))) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, v)) != 0)
#endif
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
int cosem_setLteMonitoring(
    dlmsSettings *settings,
    gxLteMonitoring *object,
    unsigned char index,
    dlmsVARIANT *value)
{
    int ret;
    unsigned char ch;
    (void)settings;
    if (index == 2)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 9)) == 0 &&
            (ret = cosem_getUInt16(value->byteArr, &object->networkParameters.t3402)) == 0 &&
            (ret = cosem_getUInt16(value->byteArr, &object->networkParameters.t3412)) == 0 &&
            (ret = cosem_getUInt32(value->byteArr, &object->networkParameters.t3412ext2)) == 0 &&
            (ret = cosem_getUInt16(value->byteArr, &object->networkParameters.t3324)) == 0 &&
            (ret = cosem_getUInt32(value->byteArr, &object->networkParameters.teDRX)) == 0 &&
            (ret = cosem_getUInt16(value->byteArr, &object->networkParameters.tPTW)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->networkParameters.qRxlevMin)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->networkParameters.qRxlevMinCE)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->networkParameters.qRxLevMinCE1)) == 0)
        {
        }
    }
    else if (index == 3)
    {
        if ((ret = cosem_checkStructure(value->byteArr, 4)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->qualityOfService.signalQuality)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->qualityOfService.signalLevel)) == 0 &&
            (ret = cosem_getInt8(value->byteArr, &object->qualityOfService.signalToNoiseRatio)) == 0 &&
            (ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->qualityOfService.coverageEnhancement = (DLMS_LTE_COVERAGE_ENHANCEMENT)ch;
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
int cosem_setNtpSetup(gxNtpSetup *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char ch;
    int ret, pos;
#ifdef DLMS_IGNORE_MALLOC
    gxNtpKey *v;
#else
    gxKey3 *v;
#endif
    if (index == 2)
    {
        ret = cosem_getBoolean(value->byteArr, &object->activated);
    }
    else if (index == 3)
    {
        ret = cosem_getOctetString(value->byteArr, &object->serverAddress);
    }
    else if (index == 4)
    {
        ret = cosem_getUInt16(value->byteArr, &object->port);
    }
    else if (index == 5)
    {
        if ((ret = cosem_getEnum(value->byteArr, &ch)) == 0)
        {
            object->authentication = (DLMS_NTP_AUTHENTICATION_METHOD)ch;
        }
    }
    else if (index == 6)
    {
        uint16_t count;
        obj_clearNtpSetupKeys(&object->keys);
        if ((ret = cosem_verifyArray(value->byteArr, &object->keys, &count)) == 0)
        {
            for (pos = 0; pos != count; ++pos)
            {
#ifdef DLMS_IGNORE_MALLOC
                if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 || (ret = cosem_getArrayItem(&object->keys, pos, (void **)&v, sizeof(gxNtpKey))) != 0 ||
                    (ret = cosem_getUInt32(value->byteArr, &v->id)) != 0 ||
                    (ret = cosem_getOctetString2(value->byteArr, v->key, MAX_AUTHENTICATION_KEY_LENGTH, &v->size)) != 0)
#else
                if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
                    (ret = cosem_getArrayItem(&object->keys, pos, (void **)&v, sizeof(gxKey3))) != 0)
                {
                    break;
                }
                v->value = gxcalloc(1, sizeof(gxByteBuffer));
                if (v->value == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = cosem_getUInt32(value->byteArr, &v->key)) != 0 ||
                    (ret = cosem_getOctetString(value->byteArr, (gxByteBuffer *)v->value)) != 0)
#endif
                {
                    break;
                }
            }
        }
    }
    else if (index == 7)
    {
        ret = cosem_getOctetString(value->byteArr, &object->clientKey);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_NTP_SETUP */

#ifdef DLMS_ITALIAN_STANDARD

int updateInterval(gxInterval *interval, unsigned char value)
{
    interval->startHour = (unsigned char)(value & 0x1F);
    interval->intervalTariff = (DLMS_DEFAULT_TARIFF_BAND)((value >> 5) & 0x3);
    interval->useInterval = (value & 0x80) != 0;
    return 0;
}

int updateIntervals(gxInterval *interval, gxByteBuffer *value)
{
    int ret;
    unsigned char b;
    if ((ret = bb_getUInt8(value, &b)) != 0 ||
        (ret = updateInterval(&interval[0], b)) != 0 ||
        (ret = bb_getUInt8(value, &b)) != 0 ||
        (ret = updateInterval(&interval[1], b)) != 0 ||
        (ret = bb_getUInt8(value, &b)) != 0 ||
        (ret = updateInterval(&interval[2], b)) != 0 ||
        (ret = bb_getUInt8(value, &b)) != 0 ||
        (ret = updateInterval(&interval[3], b)) != 0 ||
        (ret = bb_getUInt8(value, &b)) != 0 ||
        (ret = updateInterval(&interval[4], b)) != 0)
    {
    }
    return ret;
}

int updateSeason(gxBandDescriptor *season, variantArray *value)
{
    int ret;
    dlmsVARIANT *tmp;
    if (value->size == 5)
    {
        if ((ret = va_getByIndex(value, 0, &tmp)) != 0)
        {
            return ret;
        }
        season->dayOfMonth = tmp->bVal;
        if ((ret = va_getByIndex(value, 1, &tmp)) != 0)
        {
            return ret;
        }
        season->month = tmp->bVal;
        if ((ret = va_getByIndex(value, 2, &tmp)) != 0 ||
            (ret = updateIntervals(season->workingDayIntervals, tmp->byteArr)) != 0 ||
            (ret = va_getByIndex(value, 3, &tmp)) != 0 ||
            (ret = updateIntervals(season->saturdayIntervals, tmp->byteArr)) != 0 ||
            (ret = va_getByIndex(value, 4, &tmp)) != 0 ||
            (ret = updateIntervals(season->holidayIntervals, tmp->byteArr)) != 0)
        {
            return ret;
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return ret;
}

/** Decode all five tariff intervals before updating the day. */
int cosem_setIntervals(gxByteBuffer *byteArr, gxInterval *interval)
{
    int ret;
    uint16_t pos, count = 5;
    unsigned char ch;
    gxInterval decoded[5];
    if ((ret = cosem_checkArray(byteArr, &count)) != 0)
    {
        return ret;
    }
    if (count != 5)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    for (pos = 0; pos != 5; ++pos)
    {
        if ((ret = cosem_getUInt8(byteArr, &ch)) != 0)
        {
            return ret;
        }
        if ((ch & 0x1F) > 23)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        decoded[pos].startHour = ch & 0x1F;
        decoded[pos].intervalTariff = (DLMS_DEFAULT_TARIFF_BAND)((ch >> 5) & 3);
        decoded[pos].useInterval = (ch & 0x80) != 0;
    }
    memcpy(interval, decoded, sizeof(decoded));
    return 0;
}

/** Commit the season only after all three days have been decoded. */
int cosem_setSeason(gxByteBuffer *byteArr, gxBandDescriptor *season)
{
    int ret;
    gxBandDescriptor decoded;
    memset(&decoded, 0, sizeof(decoded));
    if ((ret = cosem_checkStructure(byteArr, 5)) != 0 || (ret = cosem_getUInt8(byteArr, &decoded.dayOfMonth)) != 0 ||
        (ret = cosem_getUInt8(byteArr, &decoded.month)) != 0)
    {
        return ret;
    }
    if (decoded.dayOfMonth < 1 || decoded.dayOfMonth > 31 || decoded.month < 1 || decoded.month > 12)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = cosem_setIntervals(byteArr, decoded.workingDayIntervals)) != 0 ||
        (ret = cosem_setIntervals(byteArr, decoded.saturdayIntervals)) != 0 ||
        (ret = cosem_setIntervals(byteArr, decoded.holidayIntervals)) != 0)
    {
        return ret;
    }
    memcpy(season, &decoded, sizeof(decoded));
    return 0;
}

/** Read the special-day array that follows the weekly holiday mask. */
static int read_special_days(gxByteBuffer *data, gxPlan *plan)
{
    uint16_t count, pos;
    int ret;
#ifdef DLMS_IGNORE_MALLOC
    uint16_t *day;
    ret = cosem_verifyArray(data, &plan->specialDays, &count);
    for (pos = 0; ret == 0 && pos < count; ++pos)
    {
        if ((ret = cosem_getArrayItem(&plan->specialDays, pos, (void **)&day, sizeof(uint16_t))) == 0)
        {
            ret = cosem_getUInt16(data, day);
        }
    }
#else
    /* gxPlan retains variantArray storage in all malloc builds. */
    count = 0x7FFF;
    va_clear(&plan->specialDays);
    ret = cosem_checkArray(data, &count);
    for (pos = 0; ret == 0 && pos < count; ++pos)
    {
        uint16_t code;
        dlmsVARIANT *day;
        if ((ret = cosem_getUInt16(data, &code)) != 0)
        {
            break;
        }
        day = (dlmsVARIANT *)gxmalloc(sizeof(dlmsVARIANT));
        if (day == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        var_init(day);
        if ((ret = var_setUInt16(day, code)) != 0 ||
            (ret = va_push(&plan->specialDays, day)) != 0)
        {
            gxfree(day);
        }
    }
#endif
    return ret;
}

int cosem_setTariffPlan(gxTariffPlan *object, unsigned char index, dlmsVARIANT *value)
{
    unsigned char h, m, s;
    int ret;
    switch (index)
    {
    case 2:
        ret = cosem_getOctetString(value->byteArr, &object->calendarName);
        break;
    case 3:
        ret = cosem_getBoolean(value->byteArr, &object->enabled);
        break;
    case 4:
    {
        uint16_t count = 2;
        if ((ret = cosem_checkStructure(value->byteArr, 4)) != 0 ||
            (ret = cosem_getUInt8(value->byteArr, &object->plan.defaultTariffBand)) != 0 ||
            (ret = cosem_checkArray(value->byteArr, &count)) != 0)
        {
            return ret;
        }
        if (count != 2)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = cosem_setSeason(value->byteArr, &object->plan.winterSeason)) == 0 &&
            (ret = cosem_setSeason(value->byteArr, &object->plan.summerSeason)) == 0 &&
            (ret = cosem_getBitString(value->byteArr, &object->plan.weeklyActivation)) == 0)
        {
            ret = read_special_days(value->byteArr, &object->plan);
        }
        break;
    }
    case 5:
    {
        gxtime tmp;
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 ||
            (ret = cosem_getTimeFromOctetString(value->byteArr, &tmp)) != 0 ||
            (ret = cosem_getDateFromOctetString(value->byteArr, &object->activationTime)) != 0)
        {
            break;
        }
        if ((tmp.skip & DATETIME_SKIPS_HOUR) == 0)
        {
            h = time_getHours(&tmp);
        }
        else
        {
            h = 0;
        }
        if ((tmp.skip & DATETIME_SKIPS_MINUTE) == 0)
        {
            m = time_getMinutes(&tmp);
        }
        else
        {
            m = 0;
        }
        if ((tmp.skip & DATETIME_SKIPS_SECOND) == 0)
        {
            s = time_getSeconds(&tmp);
        }
        else
        {
            s = 0;
        }
        object->activationTime.skip &= ~(DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MS);
        time_addHours(&object->activationTime, h);
        time_addMinutes(&object->activationTime, m);
        time_addSeconds(&object->activationTime, s);
    }
    break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return ret;
}
#endif /*DLMS_ITALIAN_STANDARD */

#ifndef DLMS_IGNORE_COAP_SETUP
int cosem_setCoAPSetup(gxCoAPSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    switch (index)
    {
    case 2:
    {
        unsigned char ln[6];
        uint16_t size;
        if ((ret = cosem_getOctetString2(value->byteArr, ln, 6, &size)) != 0)
        {
            return ret;
        }
        if (size != 6)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        memcpy(object->udpReference, ln, 6);
        return 0;
    }
    case 3:
        return cosem_getUInt16(value->byteArr, &object->ackTimeout);
    case 4:
        return cosem_getUInt16(value->byteArr, &object->ackRandomFactor);
    case 5:
        return cosem_getUInt16(value->byteArr, &object->maxRetransmit);
    case 6:
        return cosem_getUInt16(value->byteArr, &object->nStart);
    case 7:
        return cosem_getUInt16(value->byteArr, &object->delayAckTimeout);
    case 8:
        return cosem_getUInt16(value->byteArr, &object->exponentialBackOff);
    case 9:
        return cosem_getUInt16(value->byteArr, &object->probingRate);
    case 10:
        return cosem_getOctetString(value->byteArr, &object->coAPUriPath);
    case 11:
        return cosem_getEnum(value->byteArr, &object->transportMode);
    case 12:
        return cosem_getVariantStrict(value->byteArr, &object->wrapperVersion);
    case 13:
        return cosem_getUInt8(value->byteArr, &object->tokenLength);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
int cosem_setCoAPDiagnostic(gxCoAPDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    switch (index)
    {
    case 2:
        if ((ret = cosem_checkStructure(value->byteArr, 10)) != 0)
        {
            return ret;
        }
        {
            uint32_t v[10];
            unsigned char pos;
            for (pos = 0; pos != 10; ++pos)
            {
                if ((ret = cosem_getUInt32(value->byteArr, &v[pos])) != 0)
                {
                    return ret;
                }
            }
            object->messagesCounter.tx = v[0];
            object->messagesCounter.rx = v[1];
            object->messagesCounter.txResend = v[2];
            object->messagesCounter.txReset = v[3];
            object->messagesCounter.rxReset = v[4];
            object->messagesCounter.txAck = v[5];
            object->messagesCounter.rxAck = v[6];
            object->messagesCounter.rxDrop = v[7];
            object->messagesCounter.txNonPiggybacked = v[8];
            object->messagesCounter.maxRtxExceeded = v[9];
        }
        return 0;
    case 3:
        if ((ret = cosem_checkStructure(value->byteArr, 8)) != 0)
        {
            return ret;
        }
        {
            uint32_t v[8];
            unsigned char pos;
            for (pos = 0; pos != 8; ++pos)
            {
                if ((ret = cosem_getUInt32(value->byteArr, &v[pos])) != 0)
                {
                    return ret;
                }
            }
            object->requestResponseCounter.rxRequests = v[0];
            object->requestResponseCounter.txRequests = v[1];
            object->requestResponseCounter.rxResponse = v[2];
            object->requestResponseCounter.txResponse = v[3];
            object->requestResponseCounter.txClientError = v[4];
            object->requestResponseCounter.rxClientError = v[5];
            object->requestResponseCounter.txServerError = v[6];
            object->requestResponseCounter.rxServerError = v[7];
        }
        return 0;
    case 4:
        if ((ret = cosem_checkStructure(value->byteArr, 3)) != 0)
        {
            return ret;
        }
        {
            uint32_t v[3];
            unsigned char pos;
            for (pos = 0; pos != 3; ++pos)
            {
                if ((ret = cosem_getUInt32(value->byteArr, &v[pos])) != 0)
                {
                    return ret;
                }
            }
            object->btCounter.blockWiseTransferStarted = v[0];
            object->btCounter.blockWiseTransferCompleted = v[1];
            object->btCounter.blockWiseTransferTimeout = v[2];
        }
        return 0;
    case 5:
    {
        unsigned char id;
        gxtime ts;
        if ((ret = cosem_checkStructure(value->byteArr, 2)) != 0 || (ret = cosem_getUInt8(value->byteArr, &id)) != 0 || (ret = cosem_getDateTime(value->byteArr, &ts)) != 0)
        {
            return ret;
        }
        object->captureTime.attributeId = id;
        object->captureTime.timeStamp = ts;
        return 0;
    }
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif
#ifndef DLMS_IGNORE_SMTP_SETUP
int cosem_setSmtpSetup(gxSmtpSetup *object, unsigned char index, dlmsVARIANT *value)
{
    switch (index)
    {
    case 2:
        return cosem_getUInt16(value->byteArr, &object->serverPort);
    case 3:
        return cosem_getOctetString(value->byteArr, &object->userName);
    case 4:
        return cosem_getOctetString(value->byteArr, &object->loginPassword);
    case 5:
        return cosem_getOctetString(value->byteArr, &object->serverAddress);
    case 6:
        return cosem_getOctetString(value->byteArr, &object->senderAddress);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif

#if !defined(DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION) || !defined(DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP) || !defined(DLMS_IGNORE_ISO_IEC_14908_STATUS) || !defined(DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC) || !defined(DLMS_IGNORE_HS_PLC_MAC_SETUP) || !defined(DLMS_IGNORE_HS_PLC_CPAS_SETUP) || !defined(DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP) || !defined(DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP) || !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS) || !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP) || !defined(DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP)
static int plc_readUInt64(gxByteBuffer *value, uint64_t *result)
{
    unsigned char tag;
    int ret;
    if ((ret = bb_getUInt8(value, &tag)) != 0)
    {
        return ret;
    }
    if (tag != DLMS_DATA_TYPE_UINT64)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return bb_getUInt64(value, result);
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
int cosem_setIsoIec14908Identification(gxIsoIec14908Identification *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (6))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getUInt8(value->byteArr, &object->nodeId);
        break;
    case 3:
        ret = cosem_getUInt8(value->byteArr, &object->subnetId);
        break;
    case 4:
        ret = cosem_getOctetString(value->byteArr, &object->domainId);
        break;
    case 5:
        ret = cosem_getOctetString(value->byteArr, &object->programId);
        break;
    case 6:
        ret = cosem_getOctetString(value->byteArr, &object->uniqueNodeId);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
int cosem_setIsoIec14908ProtocolSetup(gxIsoIec14908ProtocolSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (2))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getUInt16(value->byteArr, &object->inactivityTimeout);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
int cosem_setIsoIec14908Status(gxIsoIec14908Status *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (11))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getUInt16(value->byteArr, &object->transmissionErrors);
        break;
    case 3:
        ret = cosem_getUInt16(value->byteArr, &object->transmitTxFailure);
        break;
    case 4:
        ret = cosem_getUInt16(value->byteArr, &object->transmitTxRetries);
        break;
    case 5:
        ret = cosem_getUInt16(value->byteArr, &object->receiveTxFull);
        break;
    case 6:
        ret = cosem_getUInt16(value->byteArr, &object->lostMessages);
        break;
    case 7:
        ret = cosem_getUInt16(value->byteArr, &object->missedMessages);
        break;
    case 8:
        ret = cosem_getUInt16(value->byteArr, &object->layer2Received);
        break;
    case 9:
        ret = cosem_getUInt16(value->byteArr, &object->layer3Received);
        break;
    case 10:
        ret = cosem_getUInt32(value->byteArr, &object->messagesReceived);
        break;
    case 11:
        ret = cosem_getUInt32(value->byteArr, &object->messagesValidated);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
int cosem_setIsoIec14908Diagnostic(gxIsoIec14908Diagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getEnum(value->byteArr, &object->plcSignalQualityStatus);
        break;
    case 3:
        ret = cosem_getEnum(value->byteArr, &object->comModuleState);
        break;
    case 4:
        ret = cosem_getUInt8(value->byteArr, &object->receivedMessageStatus);
        break;
    case 5:
        ret = cosem_getUInt16(value->byteArr, &object->noReceiveBuffer);
        break;
    case 6:
        ret = cosem_getUInt16(value->byteArr, &object->transmitNoData);
        break;
    case 7:
        ret = cosem_getUInt16(value->byteArr, &object->backlogOverflows);
        break;
    case 8:
        ret = cosem_getUInt16(value->byteArr, &object->lateAck);
        break;
    case 9:
        ret = cosem_getUInt16(value->byteArr, &object->frequencyInvalid);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
int cosem_setHsplcMacSetup(gxHsplcMacSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = plc_readUInt64(value->byteArr, &object->groupId);
        break;
    case 3:
        ret = plc_readUInt64(value->byteArr, &object->secondaryGroupId);
        break;
    case 4:
        ret = plc_readUInt64(value->byteArr, &object->stationId);
        break;
    case 5:
        ret = plc_readUInt64(value->byteArr, &object->parentStationId);
        break;
    case 6:
        ret = cosem_getBoolean(value->byteArr, &object->repeaterStatus);
        break;
    case 7:
        ret = cosem_getEnum(value->byteArr, &object->encryptionMode);
        break;
    case 8:
        ret = cosem_getOctetString(value->byteArr, &object->initialEncryptionKey);
        break;
    case 9:
        ret = cosem_getBoolean(value->byteArr, &object->rtsCts);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
int cosem_setHsplcCpasSetup(gxHsplcCpasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (4))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = plc_readUInt64(value->byteArr, &object->cpasAddress);
        break;
    case 3:
        ret = cosem_getUInt16(value->byteArr, &object->cpasEtherType);
        break;
    case 4:
        ret = plc_readUInt64(value->byteArr, &object->masterStationCpasAddress);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
int cosem_setHsplcIpSsasSetup(gxHsplcIpSsasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (3))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getEnum(value->byteArr, &object->ipHeaderCompType);
        break;
    case 3:
        ret = cosem_getUInt16(value->byteArr, &object->ipAliveTime);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
int cosem_setHsplcHdlcSsasSetup(gxHsplcHdlcSsasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (2))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = plc_readUInt64(value->byteArr, &object->masterStationId);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
int cosem_setG3PlcHybridRfMacLayerCounters(gxG3PlcHybridRfMacLayerCounters *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getUInt32(value->byteArr, &object->macRetryCountRf);
        break;
    case 3:
        ret = cosem_getUInt32(value->byteArr, &object->macMultipleRetryCountRf);
        break;
    case 4:
        ret = cosem_getUInt32(value->byteArr, &object->macTxFailCountRf);
        break;
    case 5:
        ret = cosem_getUInt32(value->byteArr, &object->macTxSuccessCountRf);
        break;
    case 6:
        ret = cosem_getUInt32(value->byteArr, &object->macFcsErrorCountRf);
        break;
    case 7:
        ret = cosem_getUInt32(value->byteArr, &object->macSecurityFailureCountRf);
        break;
    case 8:
        ret = cosem_getUInt32(value->byteArr, &object->macDuplicateFrameCountRf);
        break;
    case 9:
        ret = cosem_getUInt32(value->byteArr, &object->macRxSuccessCountRf);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
int cosem_setG3PlcHybridRfMacSetup(gxG3PlcHybridRfMacSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (object->base.version == 0 ? 15 : 38))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxBeRf);
        break;
    case 3:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxCsmaBackoffsRf);
        break;
    case 4:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxFrameRetriesRf);
        break;
    case 5:
        ret = cosem_getUInt8(value->byteArr, &object->macMinBeRf);
        break;
    case 6:
        ret = cosem_getUInt32(value->byteArr, &object->macFrameCounterRf);
        break;
    case 7:
        if (object->base.version == 0)
        {
            unsigned char bits;
            bitArray array;
            uint32_t bitsValue;
            ba_attach(&array, &bits, 0, 8);
            ret = cosem_getBitString(value->byteArr, &array);
            if (!ret && array.size != 8)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            if (!ret)
            {
                ret = ba_toInteger(&array, &bitsValue);
            }
            if (!ret)
            {
                object->macDuplicateDetectionTtlRf = (unsigned char)bitsValue;
            }
        }
        else
        {
            ret = cosem_getUInt8(value->byteArr, &object->macDuplicateDetectionTtlRf);
        }
        break;
    case 8:
    {
        uint16_t count = 0xFFFF, pos, fields;
        gxHybridRfPosEntry *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
        {
            break;
        }
        if (arr_isAttached(&object->macPosTableRf) && count > arr_getCapacity(&object->macPosTableRf))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        {
            gxByteBuffer scan = *value->byteArr;
            gxHybridRfPosEntry checked;
            for (pos = 0; !ret && pos != count; ++pos)
            {
                if ((ret = cosem_getStructure(&scan, &fields)) != 0)
                {
                    break;
                }
                if (fields != (object->base.version == 0 ? 7 : 12))
                {
                    ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                    break;
                }
                if (!ret)
                {
                    ret = cosem_getUInt16(&scan, &checked.shortAddress);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.forwardLqi);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.reverseLqi);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.dutyCycle);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.forwardTxPowerOffset);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.reverseTxPowerOffset);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.posValidTime);
                }
                if (object->base.version != 0)
                {
                    if (!ret)
                    {
                        ret = cosem_getUInt16(&scan, &checked.slotNumber);
                    }
                }
                if (object->base.version != 0)
                {
                    if (!ret)
                    {
                        ret = cosem_getUInt8(&scan, &checked.offset);
                    }
                }
                if (object->base.version != 0)
                {
                    if (!ret)
                    {
                        ret = cosem_getUInt8(&scan, &checked.clockDrift);
                    }
                }
                if (object->base.version != 0)
                {
                    if (!ret)
                    {
                        ret = cosem_getUInt8(&scan, &checked.timingAccuracy);
                    }
                }
                if (object->base.version != 0)
                {
                    if (!ret)
                    {
                        ret = cosem_getUInt8(&scan, &checked.reverseLqiValidTime);
                    }
                }
            }
        }
        if (ret)
        {
            break;
        }
#ifndef DLMS_IGNORE_MALLOC
        if (arr_isAttached(&object->macPosTableRf))
        {
            object->macPosTableRf.size = 0;
        }
        else
        {
            arr_clear(&object->macPosTableRf);
        }
        if ((ret = arr_capacity(&object->macPosTableRf, count)) != 0)
        {
            break;
        }
#else
        if (count > arr_getCapacity(&object->macPosTableRf))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        object->macPosTableRf.size = 0;
#endif
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = cosem_getStructure(value->byteArr, &fields)) != 0)
            {
                break;
            }
            if (fields != (object->base.version == 0 ? 7 : 12))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->macPosTableRf))
            {
                if ((ret = arr_getByIndex4(&object->macPosTableRf, pos, (void **)&row, sizeof(gxHybridRfPosEntry), 0)) != 0)
                {
                    break;
                }
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                memset(row, 0, sizeof(gxHybridRfPosEntry));
                ++object->macPosTableRf.size;
            }
            else
            {
                row = (gxHybridRfPosEntry *)gxmalloc(sizeof(gxHybridRfPosEntry));
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                memset(row, 0, sizeof(gxHybridRfPosEntry));
                if ((ret = arr_push(&object->macPosTableRf, row)) != 0)
                {
                    gxfree(row);
                    break;
                }
            }
#else
            if ((ret = arr_getByIndex4(&object->macPosTableRf, pos, (void **)&row, sizeof(gxHybridRfPosEntry), 0)) != 0)
            {
                break;
            }
            memset(row, 0, sizeof(gxHybridRfPosEntry));
            ++object->macPosTableRf.size;
#endif
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->shortAddress);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->forwardLqi);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->reverseLqi);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->dutyCycle);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->forwardTxPowerOffset);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->reverseTxPowerOffset);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->posValidTime);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->slotNumber);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->offset);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->clockDrift);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->timingAccuracy);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->reverseLqiValidTime);
                }
            }
        }
        break;
    }
    case 9:
        ret = cosem_getUInt8(value->byteArr, &object->macOperatingModeRf);
        break;
    case 10:
        ret = cosem_getUInt16(value->byteArr, &object->macChannelNumberRf);
        break;
    case 11:
        ret = cosem_getUInt8(value->byteArr, &object->macDutyCycleUsageRf);
        break;
    case 12:
        ret = cosem_getUInt16(value->byteArr, &object->macDutyCyclePeriodRf);
        break;
    case 13:
        ret = cosem_getUInt16(value->byteArr, &object->macDutyCycleLimitRf);
        break;
    case 14:
        ret = cosem_getUInt8(value->byteArr, &object->macDutyCycleThresholdRf);
        break;
    case 15:
        ret = cosem_getBoolean(value->byteArr, &object->macDisablePhyRf);
        break;
    case 16:
        ret = cosem_getEnum(value->byteArr, &object->macFrequencyBandRf);
        break;
    case 17:
        ret = cosem_getUInt8(value->byteArr, &object->macTransmitAttenRf);
        break;
    case 18:
        ret = cosem_getUInt8(value->byteArr, &object->macAdaptivePowerStepRf);
        break;
    case 19:
        ret = cosem_getUInt8(value->byteArr, &object->macAdaptivePowerHighBoundRf);
        break;
    case 20:
        ret = cosem_getUInt8(value->byteArr, &object->macAdaptivePowerLowBoundRf);
        break;
    case 21:
        ret = cosem_getUInt16(value->byteArr, &object->macPosRecentEntriesRf);
        break;
    case 22:
        ret = cosem_getBoolean(value->byteArr, &object->macHoppingEnabledRf);
        break;
    case 23:
        ret = cosem_getUInt16(value->byteArr, &object->macBroadcastIntervalDurationRf);
        break;
    case 24:
        ret = cosem_getUInt8(value->byteArr, &object->macBroadcastSlotDurationRf);
        break;
    case 25:
        ret = cosem_getUInt8(value->byteArr, &object->macUnicastSlotDurationRf);
        break;
    case 26:
        ret = cosem_getBitString(value->byteArr, &object->macExtendedBitmapRf);
        break;
    case 27:
        ret = cosem_getUInt16(value->byteArr, &object->macBeaconRandomizationWindowLengthRf);
        break;
    case 28:
        ret = cosem_getUInt8(value->byteArr, &object->macAdditionalChannelScanTimeRf);
        break;
    case 29:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxCcaAttemptsRetriesRf);
        break;
    case 30:
        ret = cosem_getUInt16(value->byteArr, &object->macMinInterTxIntervalRf);
        break;
    case 31:
        ret = cosem_getUInt16(value->byteArr, &object->macInitialRetryTimeRf);
        break;
    case 32:
        ret = cosem_getUInt16(value->byteArr, &object->macMaximumRetryTimeRf);
        break;
    case 33:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxClockDriftRf);
        break;
    case 34:
        ret = cosem_getUInt16(value->byteArr, &object->macFhUnicastScheduleAddressRf);
        break;
    case 35:
        ret = cosem_getUInt16(value->byteArr, &object->macFhUnicastSlotNumberRf);
        break;
    case 36:
        ret = cosem_getUInt8(value->byteArr, &object->macFhUnicastOffsetRf);
        break;
    case 37:
        ret = cosem_getUInt8(value->byteArr, &object->macMinGuardTimeRf);
        break;
    case 38:
        ret = cosem_getUInt8(value->byteArr, &object->macMaxBcastResyncWaitUnitRf);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
int cosem_setG3PlcHybrid6LoWPANAdaptationLayerSetup(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;

    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = 0;
    if (index < 2 || index > (object->base.version == 0 ? 7 : 19))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
    {
        uint16_t count = 0xFFFF, pos, fields;
        gxHybridRoutingTable *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
        {
            break;
        }
        if (arr_isAttached(&object->adpRoutingTable) && count > arr_getCapacity(&object->adpRoutingTable))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        {
            gxByteBuffer scan = *value->byteArr;
            gxHybridRoutingTable checked;
            for (pos = 0; !ret && pos != count; ++pos)
            {
                if ((ret = cosem_getStructure(&scan, &fields)) != 0)
                {
                    break;
                }
                if (fields != (object->base.version == 0 ? 7 : 8))
                {
                    ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                    break;
                }
                if (!ret)
                {
                    ret = cosem_getUInt16(&scan, &checked.destinationAddress);
                }
                if (!ret)
                {
                    ret = cosem_getUInt16(&scan, &checked.nextHopAddress);
                }
                if (!ret)
                {
                    ret = cosem_getUInt16(&scan, &checked.routeCost);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.hopCount);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.weakLinkCount);
                }
                if (!ret)
                {
                    ret = cosem_getUInt16(&scan, &checked.validTime);
                }
                if (!ret)
                {
                    ret = cosem_getEnum(&scan, &checked.mediaType);
                }
                if (object->base.version != 0)
                {
                    if (!ret)
                    {
                        ret = cosem_getBoolean(&scan, &checked.isRouter);
                    }
                }
            }
        }
        if (ret)
        {
            break;
        }
#ifndef DLMS_IGNORE_MALLOC
        if (arr_isAttached(&object->adpRoutingTable))
        {
            object->adpRoutingTable.size = 0;
        }
        else
        {
            arr_clear(&object->adpRoutingTable);
        }
        if ((ret = arr_capacity(&object->adpRoutingTable, count)) != 0)
        {
            break;
        }
#else
        if (count > arr_getCapacity(&object->adpRoutingTable))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        object->adpRoutingTable.size = 0;
#endif
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = cosem_getStructure(value->byteArr, &fields)) != 0)
            {
                break;
            }
            if (fields != (object->base.version == 0 ? 7 : 8))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->adpRoutingTable))
            {
                if ((ret = arr_getByIndex4(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable), 0)) != 0)
                {
                    break;
                }
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                memset(row, 0, sizeof(gxHybridRoutingTable));
                ++object->adpRoutingTable.size;
            }
            else
            {
                row = (gxHybridRoutingTable *)gxmalloc(sizeof(gxHybridRoutingTable));
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                memset(row, 0, sizeof(gxHybridRoutingTable));
                if ((ret = arr_push(&object->adpRoutingTable, row)) != 0)
                {
                    gxfree(row);
                    break;
                }
            }
#else
            if ((ret = arr_getByIndex4(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable), 0)) != 0)
            {
                break;
            }
            memset(row, 0, sizeof(gxHybridRoutingTable));
            ++object->adpRoutingTable.size;
#endif
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->destinationAddress);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->nextHopAddress);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->routeCost);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->hopCount);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->weakLinkCount);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->validTime);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getEnum(value->byteArr, &row->mediaType);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = cosem_getBoolean(value->byteArr, &row->isRouter);
                }
            }
        }
        break;
    }
    case 3:
    {
        uint16_t count = 0xFFFF, pos, fields;
        gxHybridBlacklistEntry *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
        {
            break;
        }
        if (arr_isAttached(&object->adpBlacklistTable) && count > arr_getCapacity(&object->adpBlacklistTable))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        {
            gxByteBuffer scan = *value->byteArr;
            gxHybridBlacklistEntry checked;
            for (pos = 0; !ret && pos != count; ++pos)
            {
                if ((ret = cosem_getStructure(&scan, &fields)) != 0)
                {
                    break;
                }
                if (fields != (3))
                {
                    ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                    break;
                }
                if (!ret)
                {
                    ret = cosem_getUInt16(&scan, &checked.blacklistedNeighbourAddress);
                }
                if (!ret)
                {
                    ret = cosem_getUInt16(&scan, &checked.validTime);
                }
                if (!ret)
                {
                    ret = cosem_getEnum(&scan, &checked.mediaType);
                }
            }
        }
        if (ret)
        {
            break;
        }
#ifndef DLMS_IGNORE_MALLOC
        if (arr_isAttached(&object->adpBlacklistTable))
        {
            object->adpBlacklistTable.size = 0;
        }
        else
        {
            arr_clear(&object->adpBlacklistTable);
        }
        if ((ret = arr_capacity(&object->adpBlacklistTable, count)) != 0)
        {
            break;
        }
#else
        if (count > arr_getCapacity(&object->adpBlacklistTable))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        object->adpBlacklistTable.size = 0;
#endif
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = cosem_getStructure(value->byteArr, &fields)) != 0)
            {
                break;
            }
            if (fields != (3))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->adpBlacklistTable))
            {
                if ((ret = arr_getByIndex4(&object->adpBlacklistTable, pos, (void **)&row, sizeof(gxHybridBlacklistEntry), 0)) != 0)
                {
                    break;
                }
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                memset(row, 0, sizeof(gxHybridBlacklistEntry));
                ++object->adpBlacklistTable.size;
            }
            else
            {
                row = (gxHybridBlacklistEntry *)gxmalloc(sizeof(gxHybridBlacklistEntry));
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                memset(row, 0, sizeof(gxHybridBlacklistEntry));
                if ((ret = arr_push(&object->adpBlacklistTable, row)) != 0)
                {
                    gxfree(row);
                    break;
                }
            }
#else
            if ((ret = arr_getByIndex4(&object->adpBlacklistTable, pos, (void **)&row, sizeof(gxHybridBlacklistEntry), 0)) != 0)
            {
                break;
            }
            memset(row, 0, sizeof(gxHybridBlacklistEntry));
            ++object->adpBlacklistTable.size;
#endif
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->blacklistedNeighbourAddress);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt16(value->byteArr, &row->validTime);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getEnum(value->byteArr, &row->mediaType);
                }
            }
        }
        break;
    }
    case 4:
        ret = cosem_getUInt8(value->byteArr, &object->adpLowLqiValueRf);
        break;
    case 5:
        ret = cosem_getUInt8(value->byteArr, &object->adpHighLqiValueRf);
        break;
    case 6:
    {
        uint16_t count = 0xFFFF, pos, fields;
        gxHybridRoutingConfiguration *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
        {
            break;
        }
        if (arr_isAttached(&object->adpRoutingConfigurationRf) && count > arr_getCapacity(&object->adpRoutingConfigurationRf))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        {
            gxByteBuffer scan = *value->byteArr;
            gxHybridRoutingConfiguration checked;
            for (pos = 0; !ret && pos != count; ++pos)
            {
                if ((ret = cosem_getStructure(&scan, &fields)) != 0)
                {
                    break;
                }
                if (fields != (4))
                {
                    ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                    break;
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.kq);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.kh);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.krt);
                }
                if (!ret)
                {
                    ret = cosem_getUInt8(&scan, &checked.kdc);
                }
            }
        }
        if (ret)
        {
            break;
        }
#ifndef DLMS_IGNORE_MALLOC
        if (arr_isAttached(&object->adpRoutingConfigurationRf))
        {
            object->adpRoutingConfigurationRf.size = 0;
        }
        else
        {
            arr_clear(&object->adpRoutingConfigurationRf);
        }
        if ((ret = arr_capacity(&object->adpRoutingConfigurationRf, count)) != 0)
        {
            break;
        }
#else
        if (count > arr_getCapacity(&object->adpRoutingConfigurationRf))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        object->adpRoutingConfigurationRf.size = 0;
#endif
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = cosem_getStructure(value->byteArr, &fields)) != 0)
            {
                break;
            }
            if (fields != (4))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->adpRoutingConfigurationRf))
            {
                if ((ret = arr_getByIndex4(&object->adpRoutingConfigurationRf, pos, (void **)&row, sizeof(gxHybridRoutingConfiguration), 0)) != 0)
                {
                    break;
                }
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                memset(row, 0, sizeof(gxHybridRoutingConfiguration));
                ++object->adpRoutingConfigurationRf.size;
            }
            else
            {
                row = (gxHybridRoutingConfiguration *)gxmalloc(sizeof(gxHybridRoutingConfiguration));
                if (row == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                memset(row, 0, sizeof(gxHybridRoutingConfiguration));
                if ((ret = arr_push(&object->adpRoutingConfigurationRf, row)) != 0)
                {
                    gxfree(row);
                    break;
                }
            }
#else
            if ((ret = arr_getByIndex4(&object->adpRoutingConfigurationRf, pos, (void **)&row, sizeof(gxHybridRoutingConfiguration), 0)) != 0)
            {
                break;
            }
            memset(row, 0, sizeof(gxHybridRoutingConfiguration));
            ++object->adpRoutingConfigurationRf.size;
#endif
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->kq);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->kh);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->krt);
                }
            }
            {
                if (!ret)
                {
                    ret = cosem_getUInt8(value->byteArr, &row->kdc);
                }
            }
        }
        break;
    }
    case 7:
        ret = cosem_getBoolean(value->byteArr, &object->adpUseBackupMedia);
        break;
    case 8:
        ret = cosem_getUInt8(value->byteArr, &object->adpWeakLqiValueRf);
        break;
    case 9:
        ret = cosem_getUInt8(value->byteArr, &object->adpTrickleLqiThresholdLowRf);
        break;
    case 10:
        ret = cosem_getUInt16(value->byteArr, &object->adpDelayLowLqiRf);
        break;
    case 11:
        ret = cosem_getUInt16(value->byteArr, &object->adpDelayHighLqiRf);
        break;
    case 12:
        ret = cosem_getUInt8(value->byteArr, &object->adpRreqJitterLowLqiRf);
        break;
    case 13:
        ret = cosem_getUInt8(value->byteArr, &object->adpRreqJitterHighLqiRf);
        break;
    case 14:
        ret = cosem_getUInt16(value->byteArr, &object->adpClusterTrickleIRf);
        break;
    case 15:
        ret = cosem_getUInt8(value->byteArr, &object->adpClusterTrickleKRf);
        break;
    case 16:
        ret = cosem_getUInt8(value->byteArr, &object->adpClusterMinLqiRf);
        break;
    case 17:
        ret = cosem_getBoolean(value->byteArr, &object->adpLastGasp);
        break;
    case 18:
        ret = cosem_getUInt8(value->byteArr, &object->adpProbingInterval);
        break;
    case 19:
        ret = cosem_getUInt8(value->byteArr, &object->adpTrickleLqiThresholdHighRf);
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif

#ifndef DLMS_IGNORE_WI_SUN_SETUP
int cosem_setWiSunSetup(gxWiSunSetup *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setWiSunSetup(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
int cosem_setWiSunDiagnostic(gxWiSunDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setWiSunDiagnostic(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
int cosem_setRplDiagnostic(gxRplDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setRplDiagnostic(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
int cosem_setMplDiagnostic(gxMplDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setMplDiagnostic(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
int cosem_setZigBeeTunnelSetup(gxZigBeeTunnelSetup *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setZigBeeTunnelSetup(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
int cosem_setSchcLpwanSetup(gxSchcLpwanSetup *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setSchcLpwanSetup(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
int cosem_setSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setSchcLpwanDiagnostic(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
int cosem_setLoRaWanSetup(gxLoRaWanSetup *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setLoRaWanSetup(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
int cosem_setLoRaWanDiagnostic(gxLoRaWanDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    if (value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    return gxnet_setLoRaWanDiagnostic(object, index, value->byteArr);
}
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
int cosem_setZigBeeSasStartup(gxZigBeeSasStartup *object, unsigned char index, dlmsVARIANT *value)
{
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (index)
    {
    case 2:
        return cosem_getUInt16(value->byteArr, &object->shortAddress);
    case 3:
        return cosem_getOctetString(value->byteArr, &object->extendedPanId);
    case 4:
        return cosem_getUInt16(value->byteArr, &object->panId);
    case 5:
        return cosem_getUInt32(value->byteArr, &object->channelMask);
    case 6:
        return cosem_getUInt8(value->byteArr, &object->protocolVersion);
    case 7:
        return cosem_getEnum(value->byteArr, &object->stackProfile);
    case 8:
        return cosem_getUInt8(value->byteArr, &object->startUpControl);
    case 9:
        return cosem_getOctetString(value->byteArr, &object->trustCenterAddress);
    case 10:
        return cosem_getOctetString(value->byteArr, &object->linkKey);
    case 11:
        return cosem_getOctetString(value->byteArr, &object->networkKey);
    case 12:
        return cosem_getBoolean(value->byteArr, &object->useInsecureJoin);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
int cosem_setZigBeeSasJoin(gxZigBeeSasJoin *object, unsigned char index, dlmsVARIANT *value)
{
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (index)
    {
    case 2:
        return cosem_getUInt8(value->byteArr, &object->scanAttempts);
    case 3:
        return cosem_getUInt16(value->byteArr, &object->timeBetweenScans);
    case 4:
        return cosem_getUInt16(value->byteArr, &object->rejoinInterval);
    case 5:
        return cosem_getUInt16(value->byteArr, &object->rejoinRetryInterval);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
int cosem_setZigBeeSasApsFragmentation(gxZigBeeSasApsFragmentation *object, unsigned char index, dlmsVARIANT *value)
{
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (index)
    {
    case 2:
        return cosem_getUInt16(value->byteArr, &object->apsInterframeDelay);
    case 3:
        return cosem_getUInt16(value->byteArr, &object->apsMaxWindowSize);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
int cosem_setWirelessModeQChannel(gxWirelessModeQChannel *object, unsigned char index, dlmsVARIANT *value)
{
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (index)
    {
    case 2:
        return cosem_getEnum(value->byteArr, &object->addressState);
    case 3:
        return cosem_getOctetString(value->byteArr, &object->deviceAddress);
    case 4:
        return cosem_getOctetString(value->byteArr, &object->addressMask);
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_NETWORK_CONTROL
static int legacy_setZigbeeNetworkWire(gxZigBeeNetworkControl *object, unsigned char index, gxByteBuffer *value)
{
    uint16_t count = 0xFFFF, pos, fields;
    gxActiveDevice *row;
    int ret = 0;
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (index == 2)
    {
        return cosem_getBoolean(value, &object->enableDisableJoining);
    }
    if (index == 3)
    {
        return cosem_getUInt16(value, &object->joinTimeout);
    }
    if (index != 4)
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    if ((ret = cosem_checkArray(value, &count)) != 0)
    {
        return ret;
    }
    {
        gxByteBuffer scan = *value;
        gxActiveDevice checked;
        unsigned char mac[8], statusStorage;
        bitArray status;
        bb_attach(&checked.macAddress, mac, 0, sizeof(mac));
        for (pos = 0; !ret && pos != count; ++pos)
        {
            gxByteBuffer date;
            unsigned char tag;
            uint16_t length;
            ba_attach(&status, &statusStorage, 0, 8);
            if ((ret = cosem_getStructure(&scan, &fields)) != 0)
            {
                break;
            }
            if (fields != 14)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            if ((ret = cosem_getOctetString(&scan, &checked.macAddress)) != 0 ||
                (ret = cosem_getBitString(&scan, &status)) != 0)
            {
                break;
            }
            if (checked.macAddress.size != 8 || status.size != 8)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            if ((ret = cosem_getInt8(&scan, (signed char *)&checked.maxRSSI)) != 0 ||
                (ret = cosem_getInt8(&scan, (signed char *)&checked.averageRSSI)) != 0 ||
                (ret = cosem_getInt8(&scan, (signed char *)&checked.minRSSI)) != 0 ||
                (ret = cosem_getUInt8(&scan, &checked.maxLQI)) != 0 ||
                (ret = cosem_getUInt8(&scan, &checked.averageLQI)) != 0 ||
                (ret = cosem_getUInt8(&scan, &checked.minLQI)) != 0)
            {
                break;
            }
            date = scan;
            if ((ret = bb_getUInt8(&scan, &tag)) != 0 || (ret = hlp_getObjectCount2(&scan, &length)) != 0)
            {
                break;
            }
            if (tag != DLMS_DATA_TYPE_OCTET_STRING || length != 12 || bb_available(&scan) < length)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            if ((ret = cosem_getDateTimeFromOctetString(&date, &checked.lastCommunicationDateTime)) != 0)
            {
                break;
            }
            scan = date;
            if ((ret = cosem_getUInt8(&scan, &checked.numberOfHops)) != 0 ||
                (ret = cosem_getUInt8(&scan, &checked.transmissionFailures)) != 0 ||
                (ret = cosem_getUInt8(&scan, &checked.transmissionSuccesses)) != 0 ||
                (ret = cosem_getUInt8(&scan, &checked.applicationVersion)) != 0 ||
                (ret = cosem_getUInt8(&scan, &checked.stackVersion)) != 0)
            {
                break;
            }
        }
        if (ret)
        {
            return ret;
        }
    }
    if (arr_isAttached(&object->activeDevices))
    {
        if (count > arr_getCapacity(&object->activeDevices))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        object->activeDevices.size = 0;
    }
    else
    {
        if ((ret = obj_clearActiveDevices(&object->activeDevices)) != 0 ||
            (ret = arr_capacity(&object->activeDevices, count)) != 0)
        {
            return ret;
        }
    }
    for (pos = 0; !ret && pos != count; ++pos)
    {
        unsigned char statusStorage;
        bitArray status;
        uint32_t statusValue;
        if ((ret = cosem_getStructure(value, &fields)) != 0)
        {
            break;
        }
        if (fields != 14)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
#ifndef DLMS_IGNORE_MALLOC
        if (!arr_isAttached(&object->activeDevices))
        {
            row = (gxActiveDevice *)gxcalloc(1, sizeof(gxActiveDevice));
            if (row == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            if ((ret = arr_push(&object->activeDevices, row)) != 0)
            {
                gxfree(row);
                break;
            }
        }
        else
#endif
        {
            if ((ret = arr_getByIndex4(&object->activeDevices, pos, (void **)&row, sizeof(gxActiveDevice), 0)) != 0)
            {
                break;
            }
            if (row == NULL)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            ++object->activeDevices.size;
        }
        if (row->macAddress.data == NULL)
        {
            bb_attach(&row->macAddress, row->macAddressStorage, 0, 8);
        }
        ba_attach(&status, &statusStorage, 0, 8);
        if ((ret = cosem_getOctetString(value, &row->macAddress)) != 0 ||
            (ret = cosem_getBitString(value, &status)) != 0)
        {
            break;
        }
        if (row->macAddress.size != 8 || status.size != 8)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        if ((ret = ba_toInteger(&status, &statusValue)) != 0)
        {
            break;
        }
        row->status = (DLMS_ZIG_BEE_STATUS)statusValue;
        if (!ret)
        {
            ret = cosem_getInt8(value, (signed char *)&row->maxRSSI);
        }
        if (!ret)
        {
            ret = cosem_getInt8(value, (signed char *)&row->averageRSSI);
        }
        if (!ret)
        {
            ret = cosem_getInt8(value, (signed char *)&row->minRSSI);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->maxLQI);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->averageLQI);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->minLQI);
        }
        if (!ret)
        {
            ret = cosem_getDateTimeFromOctetString(value, &row->lastCommunicationDateTime);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->numberOfHops);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->transmissionFailures);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->transmissionSuccesses);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->applicationVersion);
        }
        if (!ret)
        {
            ret = cosem_getUInt8(value, &row->stackVersion);
        }
    }
    return ret;
}
int cosem_setZigBeeNetworkControl(gxZigBeeNetworkControl *object, unsigned char index, dlmsVARIANT *value)
{
    if (value == NULL || value->byteArr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return legacy_setZigbeeNetworkWire(object, index, value->byteArr);
}
#endif

#endif /*defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES) */

/* Keep disabled feature builds valid translation units. */
typedef int gx_gxsetignoremalloc_translation_unit;
