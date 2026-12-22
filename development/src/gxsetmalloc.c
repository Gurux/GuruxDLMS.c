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
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)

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

static int associationArrayValid(variantArray *arr)
{
    return arr != NULL && arr->size <= va_getCapacity(arr) &&
           (arr->size == 0 || arr->data != NULL);
}

/* Check the tag before reading a decoded union member. Empty strings can
 * have no backing buffer. Fixed-size fields are checked by their caller. */
static int setter_type(dlmsVARIANT *v, DLMS_DATA_TYPE type)
{
    gxByteBuffer *bytes;
    if (v == NULL || v->vt != type)
    {
        return 0;
    }
    switch (type)
    {
    case DLMS_DATA_TYPE_STRUCTURE:
    case DLMS_DATA_TYPE_ARRAY:
    case DLMS_DATA_TYPE_COMPACT_ARRAY:
        return associationArrayValid(v->Arr);
    case DLMS_DATA_TYPE_OCTET_STRING:
    case DLMS_DATA_TYPE_STRING:
    case DLMS_DATA_TYPE_STRING_UTF8:
        if (type == DLMS_DATA_TYPE_STRING_UTF8)
        {
            bytes = v->strUtfVal;
        }
        else
        {
            bytes = type == DLMS_DATA_TYPE_STRING ? v->strVal : v->byteArr;
        }
        return bytes == NULL || (bytes->position <= bytes->size &&
               bytes->size <= bb_getCapacity(bytes) && (bytes->size == 0 || bytes->data != NULL));
    case DLMS_DATA_TYPE_DATETIME:
    case DLMS_DATA_TYPE_DATE:
    case DLMS_DATA_TYPE_TIME:
        return v->dateTime != NULL;
    case DLMS_DATA_TYPE_BIT_STRING:
        return v->bitArr != NULL && v->bitArr->size <= ba_getCapacity(v->bitArr) &&
               (v->bitArr->size == 0 || v->bitArr->data != NULL);
    default:
        return 1;
    }
}

static dlmsVARIANT *setter_item(dlmsVARIANT *v, uint16_t index)
{
    dlmsVARIANT *item;
    if ((!setter_type(v, DLMS_DATA_TYPE_STRUCTURE) && !setter_type(v, DLMS_DATA_TYPE_ARRAY)) ||
        va_getByIndex(v->Arr, index, &item) != 0)
    {
        return NULL;
    }
    return item;
}

/* Validate all fields before replacing any existing object state. */
static int setter_structure(dlmsVARIANT *v, const unsigned char *types, uint16_t count)
{
    uint16_t pos;
    if (!setter_type(v, DLMS_DATA_TYPE_STRUCTURE) || v->Arr->size != count)
    {
        return 0;
    }
    for (pos = 0; pos != count; ++pos)
    {
        if (!setter_type(setter_item(v, pos), (DLMS_DATA_TYPE)types[pos]))
        {
            return 0;
        }
    }
    return 1;
}

static int setter_rows(dlmsVARIANT *v, const unsigned char *types, uint16_t count)
{
    uint16_t pos;
    if (!setter_type(v, DLMS_DATA_TYPE_ARRAY))
    {
        return 0;
    }
    for (pos = 0; pos != v->Arr->size; ++pos)
    {
        if (!setter_structure(setter_item(v, pos), types, count))
        {
            return 0;
        }
    }
    return 1;
}

#ifndef DLMS_IGNORE_DATA
int cosem_setData(gxValueEventArg *e)
{
    int ret;
    if (e->index == 2)
    {
        /* Data accepts any DLMS type, including null-data. */
        if (!setter_type(&e->value, e->value.vt))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        ret = var_copy(&((gxData *)e->target)->value, &e->value);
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
    int ret = 0;
    if (index == 2)
    {
        ret = var_copy(&object->value, value);
    }
    else if (index == 3)
    {
        dlmsVARIANT *tmp;
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->scaler = (char)var_toInteger(tmp);
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->unit = (unsigned char)var_toInteger(tmp);
        object->unitRead = 1;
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
    int ret = DLMS_ERROR_CODE_OK;
    dlmsVARIANT tmp;
    if (index == 2)
    {
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            var_init(&tmp);
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp);
            if (ret != 0)
            {
                return ret;
            }
            time_copy(&object->time, tmp.dateTime);
            /*If user set's new time transform it to the same time zone as the server is. */
#ifndef DLMS_IGNORE_SERVER
            if (settings->server)
            {
                /*Convert time to UCT if time zone is given. */
                time_toUTC(&object->time);
                clock_updateDST(object, &object->time);
            }
#endif /* DLMS_IGNORE_SERVER */
            var_clear(&tmp);
        }
        else
        {
            time_clear(&object->time);
        }
    }
    else if (index == 3)
    {
        object->timeZone = (short)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->status = (DLMS_CLOCK_STATUS)var_toInteger(value);
    }
    else if (index == 5)
    {
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            var_init(&tmp);
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp);
            if (ret != 0)
            {
                return ret;
            }
            time_copy(&object->begin, tmp.dateTime);
            var_clear(&tmp);
        }
        else
        {
            time_clear(&object->begin);
        }
    }
    else if (index == 6)
    {
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            var_init(&tmp);
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp);
            if (ret != 0)
            {
                return ret;
            }
            time_copy(&object->end, tmp.dateTime);
            var_clear(&tmp);
        }
        else
        {
            time_clear(&object->end);
        }
    }
    else if (index == 7)
    {
        object->deviation = (char)var_toInteger(value);
#ifndef DLMS_IGNORE_SERVER
        if (settings->server)
        {
            clock_updateDST(object, &object->time);
        }
#endif /* DLMS_IGNORE_SERVER */
    }
    else if (index == 8)
    {
        object->enabled = (unsigned char)var_toInteger(value);
#ifndef DLMS_IGNORE_SERVER
        if (settings->server)
        {
            clock_updateDST(object, &object->time);
        }
#endif /*DLMS_IGNORE_SERVER */
    }
    else if (index == 9)
    {
        object->clockBase = (DLMS_CLOCK_BASE)var_toInteger(value);
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}

#endif /*DLMS_IGNORE_CLOCK */

#ifndef DLMS_IGNORE_ACTIVITY_CALENDAR

/* The season profiles list is sorted according to season_start (in increasing order). */
int cosem_orderSeasonProfile(gxArray *profile)
{
    int ret = 0;
    uint16_t pos, pos2, minPos = 0;
    gxSeasonProfile *sp, *sp2;
    uint32_t tmp, next1, next2;
    for (pos = 0; pos < profile->size - 1; ++pos)
    {
        if ((ret = arr_getByIndex(profile, pos, (void **)&sp)) != 0)
        {
            break;
        }
        next1 = time_toUnixTime2(&sp->start);
        next2 = 0xFFFFFFFF;
        for (pos2 = pos + 1; pos2 < profile->size; ++pos2)
        {
            if ((ret = arr_getByIndex(profile, pos2, (void **)&sp2)) != 0)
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
            if ((ret = arr_swap(profile, pos, minPos)) != 0)
            {
                break;
            }
        }
    }
    return ret;
}

int updateSeasonProfile(gxArray *profile, dlmsVARIANT *data)
{
    dlmsVARIANT tm;
    dlmsVARIANT *tmp, *it;

    int ret = DLMS_ERROR_CODE_OK, pos;
    gxSeasonProfile *sp = NULL;
    obj_clearSeasonProfile(profile);

    var_init(&tm);
    for (pos = 0; pos != data->Arr->size; ++pos)
    {
        sp = (gxSeasonProfile *)gxmalloc(sizeof(gxSeasonProfile));
        if (sp == NULL)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        ret = va_getByIndex(data->Arr, pos, &it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        ret = va_getByIndex(it->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        BYTE_BUFFER_INIT(&sp->name);
        bb_set2(&sp->name, tmp->byteArr, 0, bb_size(tmp->byteArr));

        ret = va_getByIndex(it->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        ret = dlms_changeType2(tmp, DLMS_DATA_TYPE_DATETIME, &tm);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        time_copy(&sp->start, tm.dateTime);
        var_clear(&tm);
        ret = va_getByIndex(it->Arr, 2, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        BYTE_BUFFER_INIT(&sp->weekName);
        bb_set2(&sp->weekName, tmp->byteArr, 0, bb_size(tmp->byteArr));
        arr_push(profile, sp);
    }
    if (ret != 0 && sp != NULL)
    {
        gxfree(sp);
    }
    return ret;
}

int updateWeekProfileTable(gxArray *profile, dlmsVARIANT *data)
{
    dlmsVARIANT *tmp, *it;

    int ret = DLMS_ERROR_CODE_OK, pos;
    gxWeekProfile *wp = NULL;
    obj_clearWeekProfileTable(profile);
    for (pos = 0; pos != data->Arr->size; ++pos)
    {
        wp = (gxWeekProfile *)gxmalloc(sizeof(gxWeekProfile));
        if (wp == NULL)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        ret = va_getByIndex(data->Arr, pos, &it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        ret = va_getByIndex(it->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        BYTE_BUFFER_INIT(&wp->name);
        bb_set2(&wp->name, tmp->byteArr, 0, bb_size(tmp->byteArr));
        ret = va_getByIndex(it->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        wp->monday = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(it->Arr, 2, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        wp->tuesday = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(it->Arr, 3, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        wp->wednesday = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(it->Arr, 4, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        wp->thursday = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(it->Arr, 5, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        wp->friday = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(it->Arr, 6, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        wp->saturday = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(it->Arr, 7, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        wp->sunday = (unsigned char)var_toInteger(tmp);
        arr_push(profile, wp);
    }
    if (ret != 0 && wp != NULL)
    {
        gxfree(wp);
    }
    return ret;
}

int updateDayProfileTable(dlmsSettings *settings, gxArray *profile, dlmsVARIANT *data)
{
    dlmsVARIANT *tmp, *tmp2, *it, *it2;
    dlmsVARIANT tm;

    int ret = DLMS_ERROR_CODE_OK, pos, pos2;
    gxDayProfile *dp = NULL;
    gxDayProfileAction *ac = NULL;
    obj_clearDayProfileTable(profile);

    for (pos = 0; pos != data->Arr->size; ++pos)
    {
        dp = (gxDayProfile *)gxmalloc(sizeof(gxDayProfile));
        if (dp == NULL)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        arr_init(&dp->daySchedules);
        ret = va_getByIndex(data->Arr, pos, &it);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        ret = va_getByIndex(it->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        dp->dayId = (unsigned char)var_toInteger(tmp);
        ret = va_getByIndex(it->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            break;
        }
        for (pos2 = 0; pos2 != tmp->Arr->size; ++pos2)
        {
            ac = (gxDayProfileAction *)gxmalloc(sizeof(gxDayProfileAction));
            if (ac == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            ret = va_getByIndex(tmp->Arr, pos2, &it2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            /*Get start time. */
            ret = va_getByIndex(it2->Arr, 0, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            var_init(&tm);
            ret = dlms_changeType2(tmp2, DLMS_DATA_TYPE_TIME, &tm);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            time_copy(&ac->startTime, tm.dateTime);
            var_clear(&tm);
            /*Get script logical name. */
            ret = va_getByIndex(it2->Arr, 1, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if (!validateLogicalName(tmp2))
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, tmp2->byteArr->data,
                                   &ac->script)) != 0)
            {
                break;
            }
            if (ac->script == NULL)
            {
                if ((ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE, &ac->script)) != 0 ||
                    (ret = cosem_setLogicalName(ac->script, tmp2->byteArr->data)) != 0 ||
                    /*Add object to released objects list. */
                    (ret = oa_push(&settings->releasedObjects, ac->script) != 0))
                {
                    break;
                }
            }
#else
            memcpy(ac->scriptLogicalName, tmp2->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            ret = va_getByIndex(it2->Arr, 2, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            ac->scriptSelector = (uint16_t)var_toInteger(tmp2);
            arr_push(&dp->daySchedules, ac);
        }
        if (ret != 0)
        {
            break;
        }
        arr_push(profile, dp);
    }
    if (ret != 0)
    {
        if (dp)
        {
            gxfree(dp);
        }
        if (ac)
        {
            gxfree(ac);
        }
    }
    return ret;
}

int cosem_setActivityCalendar(dlmsSettings *settings, gxActivityCalendar *object, unsigned char index,
                              dlmsVARIANT *value)
{
    int ret = DLMS_ERROR_CODE_OK;
    dlmsVARIANT tm;
    if (index == 2)
    {
        bb_clear(&object->calendarNameActive);
        ret = bb_set2(&object->calendarNameActive, value->byteArr, 0, bb_size(value->byteArr));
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
        bb_clear(&object->calendarNamePassive);
        ret = bb_set2(&object->calendarNamePassive, value->byteArr, 0, bb_size(value->byteArr));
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
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            var_init(&tm);
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tm);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            time_copy(&object->time, tm.dateTime);
            var_clear(&tm);
        }
        else
        {
            time_clear(&object->time);
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /* DLMS_IGNORE_ACTIVITY_CALENDAR */

#ifndef DLMS_IGNORE_ACTION_SCHEDULE
int cosem_setActionSchedule(dlmsSettings *settings, gxActionSchedule *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0, pos;
    dlmsVARIANT *tmp;
    gxtime *tm;
    static const unsigned char script[] = {DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_UINT16};
    static const unsigned char times[] = {DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_OCTET_STRING};
    if ((index == 2 && (!setter_structure(value, script, 2) ||
                        !validateLogicalName(setter_item(value, 0)))) ||
        (index == 3 && !setter_type(value, DLMS_DATA_TYPE_ENUM)))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (index == 4)
    {
        if (!setter_rows(value, times, 2))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            tmp = setter_item(value, pos);
            if (bb_size(setter_item(tmp, 0)->byteArr) != 4 ||
                bb_size(setter_item(tmp, 1)->byteArr) != 5)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
        }
    }
    if (index == 2)
    {
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (!validateLogicalName(tmp))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (ret == 0)
        {
            if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, tmp->byteArr->data,
                                   (gxObject **)&object->executedScript)) != 0)
            {
                /*Error code is returned at the end of the function. */
            }
            if (object->executedScript == NULL)
            {
                /*create object. */
                ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE, (gxObject **)&object->executedScript);
                if (ret == DLMS_ERROR_CODE_OK)
                {
                    ret = cosem_setLogicalName((gxObject *)object->executedScript, tmp->byteArr->data);
                    if (ret == DLMS_ERROR_CODE_OK)
                    {
                        /*Add object to released objects list. */
                        ret = oa_push(&settings->releasedObjects, (gxObject *)object->executedScript);
                    }
                }
            }
        }
#else
        memcpy(object->executedScriptLogicalName, tmp->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->executedScriptSelector = (uint16_t)var_toInteger(tmp);
    }
    else if (index == 3)
    {
        object->type = (DLMS_SINGLE_ACTION_SCHEDULE_TYPE)var_toInteger(value);
    }
    else if (index == 4)
    {
        dlmsVARIANT time, date;
        dlmsVARIANT *tmp2;

        arr_clear(&object->executionTime);

        var_init(&time);
        var_init(&date);
        if (value->Arr != NULL)
        {
            arr_capacity(&object->executionTime, value->Arr->size);
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }

                ret = dlms_changeType2(tmp2, DLMS_DATA_TYPE_TIME, &time);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = va_getByIndex(tmp->Arr, 1, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = dlms_changeType2(tmp2, DLMS_DATA_TYPE_DATE, &date);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
#ifdef DLMS_USE_EPOCH_TIME
                time_addHours(date.dateTime, time_getHours(time.dateTime));
                time_addMinutes(date.dateTime, time_getMinutes(time.dateTime));
                time_addSeconds(date.dateTime, time_getSeconds(time.dateTime));
                date.dateTime->skip = (DATETIME_SKIPS)(date.dateTime->skip & time.dateTime->skip);
#else
                date.dateTime->value.tm_hour = time.dateTime->value.tm_hour;
                date.dateTime->value.tm_min = time.dateTime->value.tm_min;
                date.dateTime->value.tm_sec = time.dateTime->value.tm_sec;
                date.dateTime->skip &=
                    ~(DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MS);
                date.dateTime->skip |= time.dateTime->skip & (DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE |
                                                              DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MS);
#endif /* DLMS_USE_EPOCH_TIME */
                date.dateTime->deviation = (short)0x8000;
                date.dateTime->skip |= DATETIME_SKIPS_DEVITATION;
                tm = (gxtime *)gxmalloc(sizeof(gxtime));
                if (tm == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                time_copy(tm, date.dateTime);
                arr_push(&object->executionTime, tm);
                var_clear(&time);
                var_clear(&date);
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

int cosem_updateAttributeAccessModes(gxObject *object, variantArray *arr)
{
    unsigned char id;
    int ret;
    uint16_t pos, cnt;
    dlmsVARIANT *tmp, *it, *value;
    /*If accessmodes are not returned. Some meters do not return them. */
    if (!associationArrayValid(arr) || (arr->size != 0 && arr->size != 2))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (arr->size == 0)
    {
        return 0;
    }
    ret = va_getByIndex(arr, 0, &tmp);
    if (ret != 0)
    {
        return ret;
    }
    /*If access modes are not retrieved yet. */
    if (object->access == NULL || object->access->attributeAccessModes.size == 0)
    {
        if (object->access == NULL)
        {
            object->access = (gxAccess *)gxcalloc(1, sizeof(gxAccess));
            if (object->access == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
        }
        cnt = obj_attributeCount(object);
        if ((ret = bb_capacity(&object->access->attributeAccessModes, cnt)) != 0)
        {
            return ret;
        }
        object->access->attributeAccessModes.size = cnt;
        if (cnt != 0)
        {
            memset(object->access->attributeAccessModes.data, 0, cnt);
        }

        cnt = obj_methodCount(object);
        if ((ret = bb_capacity(&object->access->methodAccessModes, cnt)) != 0)
        {
            return ret;
        }
        object->access->methodAccessModes.size = cnt;
        if (cnt != 0)
        {
            memset(object->access->methodAccessModes.data, 0, cnt);
        }
    }
    if (tmp == NULL || tmp->vt != DLMS_DATA_TYPE_ARRAY || !associationArrayValid(tmp->Arr))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    for (pos = 0; pos != tmp->Arr->size; ++pos)
    {
        ret = va_getByIndex(tmp->Arr, pos, &it);
        if (ret != 0)
        {
            return ret;
        }
        if (it == NULL || it->vt != DLMS_DATA_TYPE_STRUCTURE || !associationArrayValid(it->Arr) ||
            it->Arr->size != 3)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }

        /*Get ID. */
        ret = va_getByIndex(it->Arr, 0, &value);
        if (ret != 0)
        {
            return ret;
        }

        if (value == NULL || value->vt != DLMS_DATA_TYPE_INT8 || value->cVal <= 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        id = (unsigned char)value->cVal;
        if (!(id > object->access->attributeAccessModes.size))
        {
            ret = va_getByIndex(it->Arr, 1, &value);
            if (ret != 0)
            {
                return ret;
            }
            if (value == NULL || value->vt != DLMS_DATA_TYPE_ENUM)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            object->access->attributeAccessModes.data[id - 1] = (unsigned char)var_toInteger(value);
        }
    }

    /*Get method access modes. */
    ret = va_getByIndex(arr, 1, &tmp);
    if (ret != 0)
    {
        return ret;
    }
    if (tmp == NULL || tmp->vt != DLMS_DATA_TYPE_ARRAY || !associationArrayValid(tmp->Arr))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    for (pos = 0; pos != tmp->Arr->size; ++pos)
    {
        ret = va_getByIndex(tmp->Arr, pos, &it);
        if (ret != 0)
        {
            return ret;
        }
        if (it == NULL || it->vt != DLMS_DATA_TYPE_STRUCTURE || !associationArrayValid(it->Arr) ||
            it->Arr->size != 2)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }

        /*Get ID. */
        ret = va_getByIndex(it->Arr, 0, &value);
        if (ret != 0)
        {
            return ret;
        }

        if (value == NULL || value->vt != DLMS_DATA_TYPE_INT8 || value->cVal <= 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        id = (unsigned char)value->cVal;
        if (!(id > object->access->methodAccessModes.size))
        {
            ret = va_getByIndex(it->Arr, 1, &value);
            if (ret != 0)
            {
                return ret;
            }
            if (value == NULL || (value->vt != DLMS_DATA_TYPE_ENUM && value->vt != DLMS_DATA_TYPE_BOOLEAN))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            object->access->methodAccessModes.data[id - 1] = (unsigned char)var_toInteger(value);
        }
    }
    return ret;
}

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME

int cosem_parseLNObjects(dlmsSettings *settings, gxByteBuffer *data, objectArray *objects)
{
    unsigned char version;
    gxDataInfo info;
    DLMS_OBJECT_TYPE class_id;
    dlmsVARIANT value;
    dlmsVARIANT *it1, *it2, *it3, *ln;

    gxObject *object;
    int ret;
    uint16_t pos, count;
    unsigned char size;
    oa_clear(&settings->objects, 1);

    class_id = 0;
    it1 = NULL;
    it2 = NULL;
    it3 = NULL;
    ln = NULL;
    var_init(&value);
    /*Get array tag. */
    ret = bb_getUInt8(data, &size);
    if (ret != DLMS_ERROR_CODE_OK)
    {
        return ret;
    }
    /*Check that data is in the array */
    if (size != DLMS_DATA_TYPE_ARRAY)
    {
        return DLMS_ERROR_CODE_INVALID_RESPONSE;
    }
    /*get object count */
    if (hlp_getObjectCount2(data, &count) != 0)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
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
            !associationArrayValid(value.Arr) || value.Arr->size != 4)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        if ((ret = va_getByIndex(value.Arr, 0, &it1)) != 0 || (ret = va_getByIndex(value.Arr, 1, &it2)) != 0 ||
            (ret = va_getByIndex(value.Arr, 2, &ln)) != 0 || (ret = va_getByIndex(value.Arr, 3, &it3)) != 0)
        {
            break;
        }
        if (it1 == NULL || it2 == NULL || it3 == NULL ||
            it1->vt != DLMS_DATA_TYPE_UINT16 || it2->vt != DLMS_DATA_TYPE_UINT8 ||
            !validateLogicalName(ln) || it3->vt != DLMS_DATA_TYPE_STRUCTURE || !associationArrayValid(it3->Arr) ||
            it3->Arr->size != 2)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        class_id = (DLMS_OBJECT_TYPE)var_toInteger(it1);
        version = (unsigned char)var_toInteger(it2);
        ret = cosem_createObject(class_id, &object);
        /*If known object. */
        if (ret == 0)
        {
            object->version = version;
            if ((ret = cosem_updateAttributeAccessModes(object, it3->Arr)) != 0 ||
                (ret = cosem_setLogicalName(object, ln->byteArr->data)) != 0 ||
                (ret = oa_push(&settings->releasedObjects, object)) != 0)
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
}

#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
/* Attributes 10 and 11 share a structure containing a user ID and a visible
 * string. The decoder represents an empty string with a null buffer. */
static int copyAssociationUser(dlmsVARIANT *row, gxKey2 *user)
{
    dlmsVARIANT *id, *name;
    size_t length;
    char *text;
    if (row == NULL || row->vt != DLMS_DATA_TYPE_STRUCTURE || row->Arr == NULL ||
        row->Arr->size != 2 || row->Arr->data == NULL ||
        va_getByIndex(row->Arr, 0, &id) != 0 || id == NULL || id->vt != DLMS_DATA_TYPE_UINT8 ||
        va_getByIndex(row->Arr, 1, &name) != 0 || name == NULL || name->vt != DLMS_DATA_TYPE_STRING)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    length = (size_t)bb_size(name->strVal);
    if (length != bb_size(name->strVal) || length == (size_t)-1 ||
        (length != 0 && (name->strVal->data == NULL || length > bb_getCapacity(name->strVal))))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    text = (char *)gxmalloc(length + 1);
    if (text == NULL)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    if (length != 0)
    {
        memcpy(text, name->strVal->data, length);
    }
    text[length] = 0;
    user->key = id->bVal;
    user->value = text;
    return 0;
}
#endif

int cosem_setAssociationLogicalName(dlmsSettings *settings, gxAssociationLogicalName *object, unsigned char index,
                                    dlmsVARIANT *value)
{
    int ret, pos;
    dlmsVARIANT *tmp, *tmp2;
    unsigned char ch;

    if (object->base.version > DLMS_ASSOCIATION_LOGICAL_NAME_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (index < 1 || index > obj_attributeCount(&object->base))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (index == 3)
    {
        static const unsigned char sap[] = {DLMS_DATA_TYPE_INT8, DLMS_DATA_TYPE_UINT16};
        if (!setter_structure(value, sap, 2))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    else if (index == 4 || index == 6)
    {
        static const unsigned char oid[] = {
            DLMS_DATA_TYPE_UINT8, DLMS_DATA_TYPE_UINT8, DLMS_DATA_TYPE_UINT16,
            DLMS_DATA_TYPE_UINT8, DLMS_DATA_TYPE_UINT8, DLMS_DATA_TYPE_UINT8, DLMS_DATA_TYPE_UINT8};
        if (!setter_structure(value, oid, 7) &&
            (!setter_type(value, DLMS_DATA_TYPE_OCTET_STRING) || bb_size(value->byteArr) < 7))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    else if (index == 5)
    {
        static const unsigned char context[] = {
            DLMS_DATA_TYPE_BIT_STRING, DLMS_DATA_TYPE_UINT16, DLMS_DATA_TYPE_UINT16,
            DLMS_DATA_TYPE_UINT8, DLMS_DATA_TYPE_INT8, DLMS_DATA_TYPE_OCTET_STRING};
        if (!setter_structure(value, context, 6) || setter_item(value, 0)->bitArr->size != 24)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    else if (index == 8 && value->vt != DLMS_DATA_TYPE_ENUM)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    ret = 0;
    pos = 0;

    if (index == 2)
    {
        gxObject *obj = NULL;
        unsigned char version;
        DLMS_OBJECT_TYPE type;
        if (value == NULL || value->vt != DLMS_DATA_TYPE_ARRAY || !associationArrayValid(value->Arr))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        bb_clear(&object->clientView);
        oa_empty(&object->objectList);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }

                if (tmp == NULL || tmp->vt != DLMS_DATA_TYPE_STRUCTURE || !associationArrayValid(tmp->Arr) ||
                    tmp->Arr->size != 4)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                if (tmp2 == NULL || tmp2->vt != DLMS_DATA_TYPE_UINT16)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                type = (DLMS_OBJECT_TYPE)var_toInteger(tmp2);
                ret = va_getByIndex(tmp->Arr, 1, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                if (tmp2 == NULL || tmp2->vt != DLMS_DATA_TYPE_UINT8)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                version = (unsigned char)var_toInteger(tmp2);

                /*Get Logical name. */
                ret = va_getByIndex(tmp->Arr, 2, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                if (!validateLogicalName(tmp2))
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = oa_findByLN(&settings->objects, type, tmp2->byteArr->data, &obj);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                if (obj == NULL)
                {
                    ret = cosem_createObject(type, &obj);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        /*If unknown object. */
                        if (ret == DLMS_ERROR_CODE_UNAVAILABLE_OBJECT || ret == DLMS_ERROR_CODE_INVALID_PARAMETER)
                        {
                            continue;
                        }
                        return ret;
                    }
                    ret = cosem_setLogicalName(obj, tmp2->byteArr->data);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    obj->version = (unsigned char)version;
                    /*Add object to released objects list. */
                    ret = oa_push(&settings->releasedObjects, obj);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                }
                ret = va_getByIndex(tmp->Arr, 3, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }

                obj->version = version;
                if (tmp2 == NULL || tmp2->vt != DLMS_DATA_TYPE_STRUCTURE)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = cosem_updateAttributeAccessModes(obj, tmp2->Arr);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                if ((ret = oa_push(&object->objectList, obj)) != 0)
                {
                    return ret;
                }
            }
        }
        if (!settings->server && ret == 0)
        {
            ret = dlms_setData(&object->clientView, DLMS_DATA_TYPE_ARRAY, value);
            if (ret != 0)
            {
                bb_clear(&object->clientView);
            }
        }
    }
    else if (index == 3)
    {
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->clientSAP = (unsigned char)var_toInteger(tmp);
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->serverSAP = (uint16_t)var_toInteger(tmp);
    }
    else if (index == 4)
    {
        object->contextStructure = value->vt == DLMS_DATA_TYPE_STRUCTURE;
        /*Value of the object identifier encoded in BER */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            if (value->byteArr->data[0] == 0x60)
            {
                object->applicationContextName.jointIsoCtt = 0;
                object->applicationContextName.country = 0;
                object->applicationContextName.countryName = 0;
                ret = bb_getUInt8ByIndex(value->byteArr, 3, &object->applicationContextName.identifiedOrganization);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = bb_getUInt8ByIndex(value->byteArr, 4, &object->applicationContextName.dlmsUA);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = bb_getUInt8ByIndex(value->byteArr, 5, &object->applicationContextName.applicationContext);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = bb_getUInt8ByIndex(value->byteArr, 6, &object->applicationContextName.contextId);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
            }
            else
            {
                /*Get Tag. */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 2)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                /*Get Len. */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 7)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }

                /*Get tag */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x11)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }

                ret = bb_getUInt8(value->byteArr, &object->applicationContextName.jointIsoCtt);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                /*Get tag */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x11)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = bb_getUInt8(value->byteArr, &object->applicationContextName.country);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }

                /*Get tag */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x12)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = bb_getUInt16(value->byteArr, &object->applicationContextName.countryName);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x12)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }

                /*Get tag */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x11)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = bb_getUInt8(value->byteArr, &object->applicationContextName.identifiedOrganization);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }

                /*Get tag */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x11)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = bb_getUInt8(value->byteArr, &object->applicationContextName.dlmsUA);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                /*Get tag */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x11)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = bb_getUInt8(value->byteArr, &object->applicationContextName.applicationContext);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                /*Get tag */
                ret = bb_getUInt8(value->byteArr, &ch);
                if (ret != DLMS_ERROR_CODE_OK || ch != 0x11)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                ret = bb_getUInt8(value->byteArr, &object->applicationContextName.contextId);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
            }
        }
        else if (value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            ret = va_getByIndex(value->Arr, 0, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->applicationContextName.jointIsoCtt = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 1, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->applicationContextName.country = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 2, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->applicationContextName.countryName = (uint16_t)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 3, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->applicationContextName.identifiedOrganization = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 4, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->applicationContextName.dlmsUA = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 5, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->applicationContextName.applicationContext = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 6, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->applicationContextName.contextId = (unsigned char)var_toInteger(tmp);
        }
    }
    else if (index == 5)
    {
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->xDLMSContextInfo.conformance = (DLMS_CONFORMANCE)var_toInteger(tmp);
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->xDLMSContextInfo.maxReceivePduSize = (uint16_t)var_toInteger(tmp);

        ret = va_getByIndex(value->Arr, 2, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->xDLMSContextInfo.maxSendPduSize = (uint16_t)var_toInteger(tmp);

        ret = va_getByIndex(value->Arr, 3, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->xDLMSContextInfo.dlmsVersionNumber = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(value->Arr, 4, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->xDLMSContextInfo.qualityOfService = (unsigned char)var_toInteger(tmp);

        ret = va_getByIndex(value->Arr, 5, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        bb_clear(&object->xDLMSContextInfo.cypheringInfo);
        if (tmp->byteArr != NULL)
        {
            ret = bb_set2(&object->xDLMSContextInfo.cypheringInfo, tmp->byteArr, 0, tmp->byteArr->size);
        }
    }
    else if (index == 6)
    {
        object->mechanismStructure = value->vt == DLMS_DATA_TYPE_STRUCTURE;
        /*Value of the object identifier encoded in BER */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            if (value->byteArr->data[0] == 0x60)
            {
                object->authenticationMechanismName.jointIsoCtt = 0;
                object->authenticationMechanismName.country = 0;
                object->authenticationMechanismName.countryName = 0;
                pos += 2;
                object->authenticationMechanismName.identifiedOrganization = value->byteArr->data[++pos];
                object->authenticationMechanismName.dlmsUA = value->byteArr->data[++pos];
                object->authenticationMechanismName.authenticationMechanismName = value->byteArr->data[++pos];
                object->authenticationMechanismName.mechanismId = (DLMS_AUTHENTICATION)value->byteArr->data[++pos];
            }
            else
            {
                if ((ret = cosem_checkStructure(value->byteArr, 7)) == 0 &&
                    (ret = cosem_getUInt8(value->byteArr, &object->authenticationMechanismName.jointIsoCtt)) == 0 &&
                    (ret = cosem_getUInt8(value->byteArr, &object->authenticationMechanismName.country)) == 0 &&
                    (ret = cosem_getUInt16(value->byteArr, &object->authenticationMechanismName.countryName)) == 0 &&
                    (ret = cosem_getUInt8(value->byteArr,
                                          &object->authenticationMechanismName.identifiedOrganization)) == 0 &&
                    (ret = cosem_getUInt8(value->byteArr, &object->authenticationMechanismName.dlmsUA)) == 0 &&
                    (ret = cosem_getUInt8(value->byteArr,
                                          &object->authenticationMechanismName.authenticationMechanismName)) == 0 &&
                    (ret = cosem_getUInt8(value->byteArr, &ch)) == 0)
                {
                    object->authenticationMechanismName.mechanismId = (DLMS_AUTHENTICATION)ch;
                }
            }
        }
        else if (value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            ret = va_getByIndex(value->Arr, 0, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->authenticationMechanismName.jointIsoCtt = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 1, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->authenticationMechanismName.country = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 2, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->authenticationMechanismName.countryName = (uint16_t)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 3, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->authenticationMechanismName.identifiedOrganization = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 4, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->authenticationMechanismName.dlmsUA = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 5, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->authenticationMechanismName.authenticationMechanismName = (unsigned char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 6, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->authenticationMechanismName.mechanismId = (DLMS_AUTHENTICATION)var_toInteger(tmp);
        }
    }
    else if (index == 7)
    {
        gxByteBuffer *secret;
        if (value == NULL || value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        secret = value->byteArr;
        /* The decoder represents an empty octet string with a NULL buffer. */
        if (secret == NULL || secret->size == 0)
        {
            return bb_clear(&object->secret);
        }
        if (secret->data == NULL || secret->size > bb_getCapacity(secret))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if (secret == &object->secret)
        {
            return 0;
        }
        /* Reserve space before replacing the current secret. */
        if ((ret = bb_allocate(&object->secret, 0, secret->size)) != 0)
        {
            return ret;
        }
        bb_empty(&object->secret);
        ret = bb_set2(&object->secret, secret, 0, secret->size);
    }
    else if (index == 8)
    {
        object->associationStatus = (DLMS_ASSOCIATION_STATUS)var_toInteger(value);
    }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 1
    else if (index == 9)
    {
        if (!validateLogicalName(value))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SECURITY_SETUP, value->byteArr->data,
                          (gxObject **)&object->securitySetup);
#else
        memcpy(object->securitySetupReference, value->byteArr->data, 6);
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP)) */
    }
#if DLMS_ASSOCIATION_LOGICAL_NAME_VERSION >= 2
    else if (index == 10)
    {
        gxKey2 user, *it;
        if (value == NULL || (value->vt != DLMS_DATA_TYPE_ARRAY && value->vt != DLMS_DATA_TYPE_NONE) ||
            (value->vt == DLMS_DATA_TYPE_ARRAY && value->Arr != NULL &&
             value->Arr->size != 0 && value->Arr->data == NULL))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->vt == DLMS_DATA_TYPE_ARRAY && value->Arr != NULL)
        {
            static const unsigned char userFields[] = {DLMS_DATA_TYPE_UINT8, DLMS_DATA_TYPE_STRING};
            if (!setter_rows(value, userFields, 2))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        ret = obj_clearUserList(&object->userList);
        if (ret != 0 || value->vt == DLMS_DATA_TYPE_NONE || value->Arr == NULL)
        {
            return ret;
        }
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != 0 ||
                (ret = copyAssociationUser(tmp, &user)) != 0)
            {
                return ret;
            }
            it = key_init2(user.key, user.value);
            if (it == NULL)
            {
                gxfree(user.value);
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            if ((ret = arr_push(&object->userList, it)) != 0)
            {
                gxfree(it->value);
                gxfree(it);
                return ret;
            }
        }
    }
    else if (index == 11)
    {
        gxKey2 user;
        if ((ret = copyAssociationUser(value, &user)) != 0)
        {
            return ret;
        }
        gxfree(object->currentUser.value);
        object->currentUser = user;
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
            !associationArrayValid(value.Arr) || value.Arr->size != 4)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        if ((ret = va_getByIndex(value.Arr, 0, &it1)) != 0 || (ret = va_getByIndex(value.Arr, 1, &it2)) != 0 ||
            (ret = va_getByIndex(value.Arr, 2, &it3)) != 0 || (ret = va_getByIndex(value.Arr, 3, &ln)) != 0)
        {
            break;
        }
        if (it1 == NULL || it2 == NULL || it3 == NULL ||
            it1->vt != DLMS_DATA_TYPE_INT16 || it2->vt != DLMS_DATA_TYPE_UINT16 || it3->vt != DLMS_DATA_TYPE_UINT8 ||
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
}

int cosem_setAssociationShortName(dlmsSettings *settings, gxAssociationShortName *object, unsigned char index,
                                  dlmsVARIANT *value)
{
    int ret;
    int pos;
    if (index == 2)
    {
        dlmsVARIANT *it, *it1 = NULL, *it2 = NULL, *it3 = NULL, *ln = NULL;
        unsigned char version;
        short sn;
        DLMS_OBJECT_TYPE class_id;
        gxObject *obj;
        if (value == NULL || value->vt != DLMS_DATA_TYPE_ARRAY || !associationArrayValid(value->Arr))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        oa_empty(&object->objectList);
        if ((ret = oa_capacity(&object->objectList, value->Arr->size)) == 0)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                obj = NULL;
                if ((ret = va_getByIndex(value->Arr, pos, &it)) != 0)
                {
                    break;
                }
                if (it == NULL || it->vt != DLMS_DATA_TYPE_STRUCTURE || !associationArrayValid(it->Arr) ||
                    it->Arr->size != 4)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                if ((ret = va_getByIndex(it->Arr, 0, &it1)) != 0 ||
                    (ret = va_getByIndex(it->Arr, 1, &it2)) != 0 || (ret = va_getByIndex(it->Arr, 2, &it3)) != 0 ||
                    (ret = va_getByIndex(it->Arr, 3, &ln)) != 0)
                {
                    break;
                }
                if (it1 == NULL || it2 == NULL || it3 == NULL ||
                    it1->vt != DLMS_DATA_TYPE_INT16 || it2->vt != DLMS_DATA_TYPE_UINT16 ||
                    it3->vt != DLMS_DATA_TYPE_UINT8 || !validateLogicalName(ln))
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                sn = (short)var_toInteger(it1);
                class_id = (DLMS_OBJECT_TYPE)var_toInteger(it2);
                version = (unsigned char)var_toInteger(it3);
                ret = cosem_createObject(class_id, &obj);
                /*If known object. */
                if (ret == 0)
                {
                    obj->shortName = sn;
                    obj->version = version;
                    cosem_setLogicalName(obj, ln->byteArr->data);
                    oa_push(&object->objectList, obj);
                    oa_push(&settings->releasedObjects, obj);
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
        }
    }
    else if (index == 3)
    {
        if (settings == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = cosem_updateSNAccessRights(object, value);
        if (ret != 0)
        {
            return ret;
        }
        bb_clear(&object->clientRights);
        if (!settings->server && value->vt == DLMS_DATA_TYPE_ARRAY)
        {
            ret = dlms_setData(&object->clientRights, DLMS_DATA_TYPE_ARRAY, value);
            if (ret != 0)
            {
                bb_clear(&object->clientRights);
            }
        }
    }
    else if (index == 4)
    {
        if (!validateLogicalName(value))
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        else
        {
#ifndef DLMS_IGNORE_SECURITY_SETUP
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SECURITY_SETUP, value->byteArr->data,
                              (gxObject **)&object->securitySetup);
#else
            memcpy(object->securitySetupReference, value->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
#endif /* DLMS_IGNORE_SECURITY_SETUP */
        }
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#ifndef DLMS_IGNORE_AUTO_ANSWER
int cosem_setAutoAnswer(gxAutoAnswer *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0, pos;
    dlmsVARIANT *tmp;
#if DLMS_AUTO_ANSWER_VERSION >= 2
    if (object->base.version >= 2)
    {
        switch (index)
        {
        case 7:
            if (value->vt != DLMS_DATA_TYPE_ARRAY)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return var_copy(&object->allowedCallers, value);
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
        object->mode = (DLMS_AUTO_ANSWER_MODE)var_toInteger(value);
    }
    else if (index == 3)
    {
        dlmsVARIANT *tmp3;
        dlmsVARIANT start, end;
        gxtime *s, *e;

        arr_clearKeyValuePair(&object->listeningWindow);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                var_init(&start);
                var_init(&end);
                ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &start);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &end);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                s = (gxtime *)gxmalloc(sizeof(gxtime));
                e = (gxtime *)gxmalloc(sizeof(gxtime));
                time_copy(s, start.dateTime);
                time_copy(e, end.dateTime);
                arr_push(&object->listeningWindow, key_init(s, e));
                var_clear(&start);
                var_clear(&end);
            }
        }
    }
    else if (index == 4)
    {
        object->status = (DLMS_AUTO_ANSWER_STATUS)var_toInteger(value);
    }
    else if (index == 5)
    {
        object->numberOfCalls = (unsigned char)var_toInteger(value);
    }
    else if (index == 6)
    {
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->numberOfRingsInListeningWindow = (unsigned char)var_toInteger(tmp);
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->numberOfRingsOutListeningWindow = (unsigned char)var_toInteger(tmp);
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
    int ret = 0, pos;
    if (index == 2)
    {
        object->mode = (DLMS_AUTO_CONNECT_MODE)var_toInteger(value);
    }
    else if (index == 3)
    {
        object->repetitions = (unsigned char)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->repetitionDelay = (uint16_t)var_toInteger(value);
    }
    else if (index == 5)
    {
        dlmsVARIANT *tmp, *tmp3;
        dlmsVARIANT start, end;
        arr_clearKeyValuePair(&object->callingWindow);
        if (value->Arr != NULL)
        {
            if ((ret = arr_capacity(&object->callingWindow, value->Arr->size)) == 0)
            {
                for (pos = 0; pos != value->Arr->size; ++pos)
                {
                    gxtime *s, *e;

                    ret = va_getByIndex(value->Arr, pos, &tmp);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    var_init(&start);
                    var_init(&end);
                    ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &start);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &end);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    s = (gxtime *)gxmalloc(sizeof(gxtime));
                    e = (gxtime *)gxmalloc(sizeof(gxtime));
                    arr_push(&object->callingWindow, key_init(s, e));
                    time_copy(s, start.dateTime);
                    time_copy(e, end.dateTime);
                    var_clear(&start);
                    var_clear(&end);
                }
            }
        }
    }
    else if (index == 6)
    {
        dlmsVARIANT *tmp;
        gxByteBuffer *str;
        arr_clearStrings(&object->destinations);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                str = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
                BYTE_BUFFER_INIT(str);
                bb_set2(str, tmp->byteArr, 0, bb_size(tmp->byteArr));
                arr_push(&object->destinations, str);
            }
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
    int ret = DLMS_ERROR_CODE_OK;
    dlmsVARIANT *tmp;
    dlmsVARIANT tmp2;
    if (index == 2)
    {
        ret = var_copy(&object->currentAverageValue, value);
    }
    else if (index == 3)
    {
        ret = var_copy(&object->lastAverageValue, value);
    }
    else if (index == 4)
    {
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->scaler = (char)var_toInteger(tmp);
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->unit = (unsigned char)var_toInteger(tmp);
        object->unitRead = 1;
    }
    else if (index == 5)
    {
        ret = var_copy(&object->status, value);
    }
    else if (index == 6)
    {
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            ret = var_init(&tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            time_copy(&object->captureTime, tmp2.dateTime);
            var_clear(&tmp2);
        }
        else
        {
            time_clear(&object->captureTime);
        }
    }
    else if (index == 7)
    {
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            ret = var_init(&tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            time_copy(&object->startTimeCurrent, tmp2.dateTime);
            var_clear(&tmp2);
        }
        else
        {
            time_clear(&object->startTimeCurrent);
        }
    }
    else if (index == 8)
    {
        object->period = var_toInteger(value);
    }
    else if (index == 9)
    {
        object->numberOfPeriods = (uint16_t)var_toInteger(value);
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
    int ret = DLMS_ERROR_CODE_OK;
    if (index == 2)
    {
        bb_clear(&object->macAddress);
        ret = bb_set2(&object->macAddress, value->byteArr, 0, bb_size(value->byteArr));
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
    int ret = DLMS_ERROR_CODE_OK;
    dlmsVARIANT *tmp;
    dlmsVARIANT tmp2;
    if (index == 2)
    {
        ret = var_copy(&object->value, value);
    }
    else if (index == 3)
    {
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->scaler = (char)var_toInteger(tmp);
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->unit = (unsigned char)var_toInteger(tmp);
    }
    else if (index == 4)
    {
        ret = var_copy(&object->status, value);
    }
    else if (index == 5)
    {
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = var_init(&tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp2);
            if (ret == 0)
            {
                time_copy(&object->captureTime, tmp2.dateTime);
                var_clear(&tmp2);
            }
        }
        else
        {
            time_copy(&object->captureTime, value->dateTime);
        }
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
        bb_clear(&object->apn);
        if (value->vt == DLMS_DATA_TYPE_STRING)
        {
            bb_set(&object->apn, (unsigned char *)value->strVal->data, value->strVal->size);
        }
        else
        {
            bb_set2(&object->apn, value->byteArr, 0, bb_size(value->byteArr));
        }
    }
    else if (index == 3)
    {
        object->pinCode = value->uiVal;
    }
    else if (index == 4)
    {
        dlmsVARIANT *tmp;
        dlmsVARIANT *tmp3;
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        ret = va_getByIndex(tmp->Arr, 0, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->defaultQualityOfService.precedence = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 1, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->defaultQualityOfService.delay = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 2, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->defaultQualityOfService.reliability = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 3, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->defaultQualityOfService.peakThroughput = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 4, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->defaultQualityOfService.meanThroughput = (unsigned char)var_toInteger(tmp3);

        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        ret = va_getByIndex(tmp->Arr, 0, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->requestedQualityOfService.precedence = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 1, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->requestedQualityOfService.delay = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 2, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->requestedQualityOfService.reliability = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 3, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->requestedQualityOfService.peakThroughput = (unsigned char)var_toInteger(tmp3);
        ret = va_getByIndex(tmp->Arr, 4, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->requestedQualityOfService.meanThroughput = (unsigned char)var_toInteger(tmp3);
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
    int ret = 0;
#ifndef DLMS_IGNORE_CLIENT
    dlmsVARIANT *tmp, *tmp3;
    gxCertificateInfo *it = NULL;
    int pos;
#endif /*DLMS_IGNORE_CLIENT */
#ifndef DLMS_IGNORE_CLIENT
    static const unsigned char certificate[] = {
        DLMS_DATA_TYPE_ENUM, DLMS_DATA_TYPE_ENUM, DLMS_DATA_TYPE_OCTET_STRING,
        DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_OCTET_STRING};
    if (index == 6 && !setter_rows(value, certificate, 6))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
#endif
    if (((index == 2 || index == 3) && !setter_type(value, DLMS_DATA_TYPE_ENUM)) ||
        ((index == 4 || index == 5) && (!setter_type(value, DLMS_DATA_TYPE_OCTET_STRING) ||
         (bb_size(value->byteArr) != 0 && bb_available(value->byteArr) != 8))))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    (void)settings;
    switch (index)
    {
    case 2:
        object->securityPolicy = (DLMS_SECURITY_POLICY)var_toInteger(value);
        break;
    case 3:
        object->securitySuite = (DLMS_SECURITY_SUITE)var_toInteger(value);
        break;
    case 4:
        if ((ret = bb_clear(&object->clientSystemTitle)) == 0)
        {
            if (!(value->byteArr == NULL || bb_available(value->byteArr) != 8))
            {
                ret = bb_set2(&object->clientSystemTitle, value->byteArr, value->byteArr->position, 8);
            }
        }
        break;
    case 5:
        if ((ret = bb_clear(&object->serverSystemTitle)) == 0)
        {
            if (!(value->byteArr == NULL || bb_available(value->byteArr) != 8))
            {
                ret = bb_set2(&object->serverSystemTitle, value->byteArr, value->byteArr->position, 8);
            }
        }
        break;
    case 6:
#ifdef DLMS_IGNORE_CLIENT
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
#else
        obj_clearCertificateInfo(&object->certificates);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxCertificateInfo *)gxcalloc(1, sizeof(gxCertificateInfo));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                /*entity */
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->entity = (DLMS_CERTIFICATE_ENTITY)var_toInteger(tmp3);
                /*type */
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->type = (DLMS_CERTIFICATE_TYPE)var_toInteger(tmp3);
                /*serialNumber */
                if ((ret = va_getByIndex(tmp->Arr, 2, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp3->byteArr != NULL && tmp3->byteArr->size != 0)
                {
                    it->serialNumber = gxmalloc(tmp3->byteArr->size + 1);
                    if (it->serialNumber == NULL)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    memcpy(it->serialNumber, tmp3->byteArr->data, tmp3->byteArr->size);
                    it->serialNumber[tmp3->byteArr->size] = 0;
                }
                else
                {
                    it->serialNumber = NULL;
                }
                /*issuer */
                if ((ret = va_getByIndex(tmp->Arr, 3, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp3->byteArr != NULL && tmp3->byteArr->size != 0)
                {
                    it->issuer = gxmalloc(tmp3->byteArr->size + 1);
                    if (it->issuer == NULL)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                    memcpy(it->issuer, tmp3->byteArr->data, tmp3->byteArr->size);
                    it->issuer[tmp3->byteArr->size] = 0;
                }
                else
                {
                    it->issuer = NULL;
                }
                /*subject */
                if ((ret = va_getByIndex(tmp->Arr, 4, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp3->byteArr != NULL && tmp3->byteArr->size != 0)
                {
                    it->subject = gxmalloc(tmp3->byteArr->size + 1);
                    if (it->subject == NULL)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                    memcpy(it->subject, tmp3->byteArr->data, tmp3->byteArr->size);
                    it->subject[tmp3->byteArr->size] = 0;
                }
                else
                {
                    it->subject = NULL;
                }
                /*subjectAltName. */
                if ((ret = va_getByIndex(tmp->Arr, 5, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp3->byteArr != NULL && tmp3->byteArr->size != 0)
                {
                    it->subjectAltName = gxmalloc(tmp3->byteArr->size + 1);
                    if (it->subjectAltName == NULL)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                    memcpy(it->subjectAltName, tmp3->byteArr->data, tmp3->byteArr->size);
                    it->subjectAltName[tmp3->byteArr->size] = 0;
                }
                else
                {
                    it->subjectAltName = NULL;
                }
                if ((ret = arr_push(&object->certificates, it)) != 0)
                {
                    break;
                }
                it = NULL;
            }
            if (ret != 0 && it != NULL)
            {
                if (it->serialNumber != NULL)
                {
                    gxfree(it->serialNumber);
                }
                if (it->subject != NULL)
                {
                    gxfree(it->subject);
                }
                if (it->issuer != NULL)
                {
                    gxfree(it->issuer);
                }
                if (it->subjectAltName != NULL)
                {
                    gxfree(it->subjectAltName);
                }
                gxfree(it);
            }
        }
#endif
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
    if (index == 2)
    {
        object->communicationSpeed = (DLMS_BAUD_RATE)var_toInteger(value);
    }
    else if (index == 3)
    {
        object->windowSizeTransmit = (unsigned char)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->windowSizeReceive = (unsigned char)var_toInteger(value);
    }
    else if (index == 5)
    {
        object->maximumInfoLengthTransmit = (uint16_t)var_toInteger(value);
    }
    else if (index == 6)
    {
        object->maximumInfoLengthReceive = (uint16_t)var_toInteger(value);
    }
    else if (index == 7)
    {
        object->interCharachterTimeout = (uint16_t)var_toInteger(value);
    }
    else if (index == 8)
    {
        object->inactivityTimeout = (uint16_t)var_toInteger(value);
    }
    else if (index == 9)
    {
        object->deviceAddress = (uint16_t)var_toInteger(value);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return DLMS_ERROR_CODE_OK;
}
#endif /*DLMS_IGNORE_IEC_HDLC_SETUP */
#ifndef DLMS_IGNORE_IEC_LOCAL_PORT_SETUP
int cosem_setIecLocalPortSetup(gxLocalPortSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    if (index == 2)
    {
        object->defaultMode = (DLMS_OPTICAL_PROTOCOL_MODE)var_toInteger(value);
    }
    else if (index == 3)
    {
        object->defaultBaudrate = (DLMS_BAUD_RATE)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->proposedBaudrate = (DLMS_BAUD_RATE)var_toInteger(value);
    }
    else if (index == 5)
    {
        object->responseTime = (DLMS_LOCAL_PORT_RESPONSE_TIME)var_toInteger(value);
    }
    else if (index == 6)
    {
        bb_clear(&object->deviceAddress);
        ret = bb_set2(&object->deviceAddress, value->byteArr, 0, bb_size(value->byteArr));
    }
    else if (index == 7)
    {
        bb_clear(&object->password1);
        ret = bb_set2(&object->password1, value->byteArr, 0, bb_size(value->byteArr));
    }
    else if (index == 8)
    {
        bb_clear(&object->password2);
        ret = bb_set2(&object->password2, value->byteArr, 0, bb_size(value->byteArr));
    }
    else if (index == 9)
    {
        bb_clear(&object->password5);
        ret = bb_set2(&object->password5, value->byteArr, 0, bb_size(value->byteArr));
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
    int pos, ret = 0;
    dlmsVARIANT *tmp;
    if (index == 2)
    {
        object->mode = var_toInteger(value);
    }
    else if (index == 3)
    {
        object->speed = var_toInteger(value);
    }
    else if (index == 4)
    {
        bb_clear(&object->primaryAddresses);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK ||
                    (ret = bb_setUInt8(&object->primaryAddresses, tmp->bVal)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        bb_clear(&object->tabis);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK ||
                    (ret = bb_setUInt8(&object->tabis, tmp->bVal)) != DLMS_ERROR_CODE_OK)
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
    int ret = 0, pos;
    dlmsVARIANT *tmp, *tmp3;
    gxip4SetupIpOption *ipItem = NULL;
    if (index == 2)
    {
        if (!validateLogicalName(value))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_NONE, value->byteArr->data,
                               &object->dataLinkLayer)) != 0)
        {
            return ret;
        }
#else
        ret = bb_get(value->byteArr, object->dataLinkLayerReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        object->ipAddress = var_toInteger(value);
    }
    else if (index == 4)
    {
        va_clear(&object->multicastIPAddress);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                tmp3 = (dlmsVARIANT *)gxmalloc(sizeof(dlmsVARIANT));

                if ((ret = var_init(tmp3)) != 0 || (ret = var_copy(tmp3, tmp)) != 0 ||
                    (ret = va_push(&object->multicastIPAddress, tmp3)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        arr_clear(&object->ipOptions);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ipItem = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ipItem = (gxip4SetupIpOption *)gxmalloc(sizeof(gxip4SetupIpOption));
                if (ipItem == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                BYTE_BUFFER_INIT(&ipItem->data);
                ipItem->type = (DLMS_IP_OPTION_TYPE)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ipItem->length = (unsigned char)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 2, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                bb_set(&ipItem->data, tmp3->byteArr->data, tmp3->byteArr->size);
                arr_push(&object->ipOptions, ipItem);
            }
            if (ret != DLMS_ERROR_CODE_OK && ipItem != NULL)
            {
                gxfree(ipItem);
            }
        }
    }
    else if (index == 6)
    {
        object->subnetMask = var_toInteger(value);
    }
    else if (index == 7)
    {
        object->gatewayIPAddress = var_toInteger(value);
    }
    else if (index == 8)
    {
        object->useDHCP = value->boolVal;
    }
    else if (index == 9)
    {
        object->primaryDNSAddress = var_toInteger(value);
    }
    else if (index == 10)
    {
        object->secondaryDNSAddress = var_toInteger(value);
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
    int ret = 0, pos;
    dlmsVARIANT *tmp, *tmp3;
    IN6_ADDR *ip;
    gxNeighborDiscoverySetup *it;
    if (index == 2)
    {
        if (!validateLogicalName(value))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_NONE, value->byteArr->data,
                               &object->dataLinkLayer)) != 0)
        {
            return ret;
        }
#else
        ret = bb_get(value->byteArr, object->dataLinkLayerReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        object->addressConfigMode = var_toInteger(value);
    }
    else if (index == 4)
    {
        arr_clear(&object->unicastIPAddress);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ip = (IN6_ADDR *)gxmalloc(sizeof(IN6_ADDR));
                if ((ret = cosem_copyIP6Address(ip, tmp->byteArr)) != 0 ||
                    (ret = arr_push(&object->unicastIPAddress, ip)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 5)
    {
        arr_clear(&object->multicastIPAddress);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ip = (IN6_ADDR *)gxmalloc(sizeof(IN6_ADDR));
                if ((ret = cosem_copyIP6Address(ip, tmp->byteArr)) != 0 ||
                    (ret = arr_push(&object->multicastIPAddress, ip)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 6)
    {
        arr_clear(&object->gatewayIPAddress);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ip = (IN6_ADDR *)gxmalloc(sizeof(IN6_ADDR));
                if ((ret = cosem_copyIP6Address(ip, tmp->byteArr)) != 0 ||
                    (ret = arr_push(&object->gatewayIPAddress, ip)) != 0)
                {
                    gxfree(ip);
                    break;
                }
            }
        }
    }
    else if (index == 7)
    {
        ret = cosem_copyIP6Address(&object->primaryDNSAddress, value->byteArr);
    }
    else if (index == 8)
    {
        ret = cosem_copyIP6Address(&object->secondaryDNSAddress, value->byteArr);
    }
    else if (index == 9)
    {
        object->trafficClass = (DLMS_IP6_ADDRESS_CONFIG_MODE)var_toInteger(value);
    }
    else if (index == 10)
    {
        arr_clear(&object->neighborDiscoverySetup);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxNeighborDiscoverySetup *)gxmalloc(sizeof(gxNeighborDiscoverySetup));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->maxRetry = (unsigned char)var_toInteger(tmp3);
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->retryWaitTime = (uint16_t)var_toInteger(tmp3);
                if ((ret = va_getByIndex(tmp->Arr, 2, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->sendPeriod = var_toInteger(tmp3);
                if ((ret = arr_push(&object->neighborDiscoverySetup, it)) != 0)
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
    if (index == 2)
    {
        object->tableId = (uint16_t)var_toInteger(value);
    }
    else if (index == 3)
    {
        /*Skip length. */
    }
    else if (index == 4)
    {
        bb_clear(&object->buffer);
        bb_set2(&object->buffer, value->byteArr, 0, bb_size(value->byteArr));
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return DLMS_ERROR_CODE_OK;
}
#endif /*DLMS_IGNORE_UTILITY_TABLES */

#ifndef DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP
int cosem_setMbusSlavePortSetup(gxMbusSlavePortSetup *object, unsigned char index, dlmsVARIANT *value)
{
    if (index == 2)
    {
        object->defaultBaud = (DLMS_BAUD_RATE)var_toInteger(value);
    }
    else if (index == 3)
    {
        object->availableBaud = (DLMS_BAUD_RATE)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->addressState = (DLMS_ADDRESS_STATE)var_toInteger(value);
    }
    else if (index == 5)
    {
        object->busAddress = (unsigned char)var_toInteger(value);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return DLMS_ERROR_CODE_OK;
}
#endif /*DLMS_IGNORE_MBUS_SLAVE_PORT_SETUP */
#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
int cosem_setDisconnectControl(gxDisconnectControl *object, unsigned char index, dlmsVARIANT *value)
{
    if (index == 2)
    {
        object->outputState = value->boolVal;
    }
    else if (index == 3)
    {
        object->controlState = (DLMS_CONTROL_STATE)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->controlMode = (DLMS_CONTROL_MODE)var_toInteger(value);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return DLMS_ERROR_CODE_OK;
}
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */
#if !defined(DLMS_IGNORE_LIMITER) || !defined(DLMS_IGNORE_ACCOUNT) || !defined(DLMS_IGNORE_CREDIT)
static int setOptionalDateTime(gxtime *dest, dlmsVARIANT *value)
{
    int ret;
    dlmsVARIANT parsed;
    if (value->vt == DLMS_DATA_TYPE_NONE ||
        (value->vt == DLMS_DATA_TYPE_OCTET_STRING && (!value->byteArr || !value->byteArr->size)))
    {
        time_clear(dest);
        return 0;
    }
    if (value->vt == DLMS_DATA_TYPE_DATETIME && value->dateTime)
    {
        time_copy(dest, value->dateTime);
        return 0;
    }
    if (value->vt != DLMS_DATA_TYPE_OCTET_STRING) return DLMS_ERROR_CODE_INVALID_PARAMETER;
    var_init(&parsed);
    ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &parsed);
    if (!ret && parsed.dateTime) time_copy(dest, parsed.dateTime);
    else if (!ret) ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    var_clear(&parsed);
    return ret;
}
#endif
#if !defined(DLMS_IGNORE_REGISTER_MONITOR) || !defined(DLMS_IGNORE_PARAMETER_MONITOR)
/* Validate the entire list before replacing the current monitor configuration. */
static int valid_monitor_list(dlmsVARIANT *value, int actions)
{
    int pos, index;
    dlmsVARIANT *entry, *item, *name;
    if (value == NULL || (value->vt != DLMS_DATA_TYPE_ARRAY && value->vt != DLMS_DATA_TYPE_NONE))
    {
        return 0;
    }
    if (value->vt == DLMS_DATA_TYPE_NONE || value->Arr == NULL)
    {
        return 1;
    }
    for (pos = 0; pos != value->Arr->size; ++pos)
    {
        if (value->Arr->data == NULL || va_getByIndex(value->Arr, pos, &entry) != 0 ||
            entry == NULL || entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL ||
            entry->Arr->data == NULL || entry->Arr->size < (actions ? 2 : 3))
        {
            return 0;
        }
        if (actions)
        {
            /* Both the up and down actions reference a script table. */
            for (index = 0; index != 2; ++index)
            {
                if (va_getByIndex(entry->Arr, index, &item) != 0 || item == NULL ||
                    item->vt != DLMS_DATA_TYPE_STRUCTURE || item->Arr == NULL ||
                    item->Arr->data == NULL || item->Arr->size < 2 ||
                    va_getByIndex(item->Arr, 0, &name) != 0 || !validateLogicalName(name))
                {
                    return 0;
                }
            }
        }
        else if (va_getByIndex(entry->Arr, 1, &name) != 0 || !validateLogicalName(name))
        {
            return 0;
        }
    }
    return 1;
}
#endif

#ifndef DLMS_IGNORE_LIMITER
int cosem_setLimiter(dlmsSettings *settings, gxLimiter *object, unsigned char index, dlmsVARIANT *value)
{
    DLMS_OBJECT_TYPE ot;
    int ret = DLMS_ERROR_CODE_OK, pos;
    dlmsVARIANT *tmp, *tmp3;
    if (index == 2)
    {
        if (value == NULL || value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL ||
            value->Arr->data == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        ot = (DLMS_OBJECT_TYPE)var_toInteger(tmp);
        /*Get LN. */
        ret = va_getByIndex(value->Arr, 1, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (!validateLogicalName(tmp3))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        /*Get attribute index. */
        ret = va_getByIndex(value->Arr, 2, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->selectedAttributeIndex = (unsigned char)var_toInteger(tmp);
        if (ot != 0)
        {
            if ((ret = oa_findByLN(&settings->objects, ot, tmp3->byteArr->data, &object->monitoredValue)) == 0 &&
                object->monitoredValue == NULL)
            {
                if ((ret = cosem_createObject(ot, &object->monitoredValue)) != 0)
                {
                    return ret;
                }
                memcpy(object->monitoredValue->logicalName, tmp3->byteArr->data, sizeof(object->monitoredValue->logicalName));
                /*Add object to released objects list. */
                ret = oa_push(&settings->releasedObjects, object->monitoredValue);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
            }
        }
        else
        {
            object->monitoredValue = NULL;
        }
    }
    else if (index == 3)
    {
        ret = var_copy(&object->thresholdActive, value);
    }
    else if (index == 4)
    {
        ret = var_copy(&object->thresholdNormal, value);
    }
    else if (index == 5)
    {
        ret = var_copy(&object->thresholdEmergency, value);
    }
    else if (index == 6)
    {
        object->minOverThresholdDuration = var_toInteger(value);
    }
    else if (index == 7)
    {
        object->minUnderThresholdDuration = var_toInteger(value);
    }
    else if (index == 8)
    {
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->emergencyProfile.id = (uint16_t)var_toInteger(tmp);
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        ret = setOptionalDateTime(&object->emergencyProfile.activationTime, tmp);
        if (ret != 0) return ret;
        ret = va_getByIndex(value->Arr, 2, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->emergencyProfile.duration = var_toInteger(tmp);
    }
    else if (index == 9)
    {
        va_clear(&object->emergencyProfileGroupIDs);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                tmp3 = (dlmsVARIANT *)gxmalloc(sizeof(dlmsVARIANT));
                var_init(tmp3);
                ret = var_copy(tmp3, tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                va_push(&object->emergencyProfileGroupIDs, tmp3);
            }
        }
    }
    else if (index == 10)
    {
        object->emergencyProfileActive = value->boolVal;
    }
    else if (index == 11)
    {
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        ret = va_getByIndex(tmp->Arr, 0, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (!validateLogicalName(tmp3))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, tmp3->byteArr->data,
                               (gxObject **)&object->actionOverThreshold.script)) != 0)
        {
            return ret;
        }
        if (object->actionOverThreshold.script == NULL)
        {
            if ((ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE,
                                          (gxObject **)&object->actionOverThreshold.script)) != 0)
            {
                return ret;
            }
            memcpy(object->actionOverThreshold.script->base.logicalName, tmp3->byteArr->data, 6);
            /*Add object to released objects list. */
            ret = oa_push(&settings->releasedObjects, (gxObject *)object->actionOverThreshold.script);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
        }
#else
        memcpy(object->actionOverThreshold.logicalName, tmp3->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        ret = va_getByIndex(tmp->Arr, 1, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->actionOverThreshold.scriptSelector = (uint16_t)var_toInteger(tmp3);

        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        ret = va_getByIndex(tmp->Arr, 0, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (!validateLogicalName(tmp3))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, tmp3->byteArr->data,
                               (gxObject **)&object->actionUnderThreshold.script)) != 0)
        {
            return ret;
        }
        if (object->actionUnderThreshold.script == NULL)
        {
            if ((ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE,
                                          (gxObject **)&object->actionUnderThreshold.script)) != 0)
            {
                return ret;
            }
            memcpy(object->actionUnderThreshold.script->base.logicalName, tmp3->byteArr->data, 6);
            /*Add object to released objects list. */
            ret = oa_push(&settings->releasedObjects, (gxObject *)object->actionUnderThreshold.script);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
        }
#else
        memcpy(object->actionUnderThreshold.logicalName, tmp3->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        ret = va_getByIndex(tmp->Arr, 1, &tmp3);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->actionUnderThreshold.scriptSelector = (uint16_t)var_toInteger(tmp3);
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
    int ret = DLMS_ERROR_CODE_OK, pos;
#if DLMS_MBUS_CLIENT_VERSION >= 2
    if (object->base.version >= 2)
    {
        switch (index)
        {
        case 15:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->configurationExtension = value->bVal;
            return 0;
        case 16:
            if (value->vt != DLMS_DATA_TYPE_ARRAY)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return var_copy(&object->invocationStatus, value);
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
        if (!validateLogicalName(value))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP, value->byteArr->data,
                               &object->mBusPort)) != 0)
        {
            return ret;
        }
        if (object->mBusPort == NULL)
        {
            if ((ret = cosem_createObject(DLMS_OBJECT_TYPE_MBUS_MASTER_PORT_SETUP, &object->mBusPort)) != 0)
            {
                return ret;
            }
            memcpy(object->mBusPort->logicalName, value->byteArr->data, 6);
            /*Add object to released objects list. */
            ret = oa_push(&settings->releasedObjects, object->mBusPort);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
        }
#else
        ret = bb_get(value->byteArr, object->mBusPortReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        dlmsVARIANT *row, *block;
        gxByteBuffer *dib, *vib, *src;
        unsigned char field;
        if (value->vt != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        obj_clearMBusCaptureDefinition(&object->captureDefinition);
        for (pos = 0; value->Arr != NULL && pos != value->Arr->size; ++pos)
        {
            if (va_getByIndex(value->Arr, pos, &row) != 0 || row == NULL ||
                row->vt != DLMS_DATA_TYPE_STRUCTURE || row->Arr == NULL || row->Arr->size != 2)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            ret = obj_addMBusCaptureDefinition(&object->captureDefinition, &dib, &vib);
            for (field = 0; ret == 0 && field != 2; ++field)
            {
                if (va_getByIndex(row->Arr, field, &block) != 0 || block == NULL ||
                    block->vt != DLMS_DATA_TYPE_OCTET_STRING)
                {
                    ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                    break;
                }
                src = block->byteArr;
                if (src != NULL && src->size != 0)
                {
                    if (src->data == NULL || src->size > bb_getCapacity(src))
                    {
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                        break;
                    }
                    ret = bb_set(field == 0 ? dib : vib, src->data, src->size);
                }
            }
            if (ret != 0)
            {
                break;
            }
        }
        if (ret != 0)
        {
            obj_clearMBusCaptureDefinition(&object->captureDefinition);
        }
    }
    else if (index == 4)
    {
        object->capturePeriod = var_toInteger(value);
    }
    else if (index == 5)
    {
        object->primaryAddress = (unsigned char)var_toInteger(value);
    }
    else if (index == 6)
    {
        object->identificationNumber = var_toInteger(value);
    }
    else if (index == 7)
    {
        object->manufacturerID = (uint16_t)var_toInteger(value);
    }
    else if (index == 8)
    {
        object->dataHeaderVersion = (unsigned char)var_toInteger(value);
    }
    else if (index == 9)
    {
        object->deviceType = (unsigned char)var_toInteger(value);
    }
    else if (index == 10)
    {
        object->accessNumber = (unsigned char)var_toInteger(value);
    }
    else if (index == 11)
    {
        object->status = (unsigned char)var_toInteger(value);
    }
    else if (index == 12)
    {
        object->alarm = (unsigned char)var_toInteger(value);
    }
    else if (index == 13 && object->base.version != 0)
    {
        object->configuration = (uint16_t)var_toInteger(value);
    }
    else if (index == 14 && object->base.version != 0)
    {
        object->encryptionKeyStatus = (DLMS_MBUS_ENCRYPTION_KEY_STATUS)var_toInteger(value);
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
    int ret = 0, pos;
    gxModemInitialisation *modemInit;
    dlmsVARIANT *tmp, *tmp3;
    gxByteBuffer *str;
    if (index == 2)
    {
        object->communicationSpeed = (DLMS_BAUD_RATE)var_toInteger(value);
    }
    else if (index == 3)
    {
        obj_clearModemConfigurationInitialisationStrings(&object->initialisationStrings);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                modemInit = (gxModemInitialisation *)gxmalloc(sizeof(gxModemInitialisation));
                if (modemInit == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                BYTE_BUFFER_INIT(&modemInit->request);
                BYTE_BUFFER_INIT(&modemInit->response);
                bb_set(&modemInit->request, tmp3->byteArr->data, tmp3->byteArr->size);
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                bb_set(&modemInit->response, tmp3->byteArr->data, tmp3->byteArr->size);
                if (tmp->Arr->size > 2)
                {
                    ret = va_getByIndex(tmp->Arr, 2, &tmp3);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    modemInit->delay = tmp3->uiVal;
                }
                arr_push(&object->initialisationStrings, modemInit);
            }
        }
    }
    else if (index == 4)
    {
        arr_clearStrings(&object->modemProfile);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                str = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
                BYTE_BUFFER_INIT(str);
                bb_set2(str, tmp->byteArr, 0, bb_size(tmp->byteArr));
                arr_push(&object->modemProfile, str);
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
int cosem_setPppSetup(dlmsSettings *settings, gxPppSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = DLMS_ERROR_CODE_OK, pos;
    gxpppSetupLcpOption *lcpItem = NULL;
    gxpppSetupIPCPOption *ipcpItem = NULL;
    dlmsVARIANT *tmp;
    dlmsVARIANT *tmp3;
    if (index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (value == NULL || value->vt != DLMS_DATA_TYPE_OCTET_STRING || value->byteArr == NULL ||
            (value->byteArr->size != 0 && !validateLogicalName(value)))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->byteArr->size == 0 || !memcmp(value->byteArr->data, "\0\0\0\0\0\0", 6))
        {
            object->phy = NULL;
            return 0;
        }
        if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_NONE, value->byteArr->data, &object->phy)) != 0)
        {
            return ret;
        }
        if (object->phy == NULL)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
        }
#else
        if (!validateLogicalName(value))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = bb_get(value->byteArr, object->PHYReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    }
    else if (index == 3)
    {
        arr_clear(&object->lcpOptions);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                lcpItem = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                lcpItem = (gxpppSetupLcpOption *)gxmalloc(sizeof(gxpppSetupLcpOption));
                if (lcpItem == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                var_init(&lcpItem->data);
                lcpItem->type = (DLMS_PPP_SETUP_LCP_OPTION_TYPE)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                lcpItem->length = (unsigned char)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 2, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = var_copy(&lcpItem->data, tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                arr_push(&object->lcpOptions, lcpItem);
            }
            if (ret != 0 && lcpItem != NULL)
            {
                gxfree(lcpItem);
            }
        }
    }
    else if (index == 4)
    {
        arr_clear(&object->ipcpOptions);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ipcpItem = (gxpppSetupIPCPOption *)gxmalloc(sizeof(gxpppSetupIPCPOption));
                if (ipcpItem == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                var_init(&ipcpItem->data);
                ipcpItem->type = (DLMS_PPP_SETUP_IPCP_OPTION_TYPE)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ipcpItem->length = (unsigned char)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 2, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = var_copy(&ipcpItem->data, tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                arr_push(&object->ipcpOptions, ipcpItem);
            }
            if (ret != 0 && ipcpItem != NULL)
            {
                gxfree(ipcpItem);
            }
        }
    }
    else if (index == 5)
    {
        if (value->Arr == NULL || value->Arr->size == 0)
        {
            bb_clear(&object->userName);
            bb_clear(&object->password);
        }
        else if (value->Arr->size == 2)
        {
            /*Get user name. */
            ret = va_getByIndex(value->Arr, 0, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            bb_clear(&object->userName);
            bb_set2(&object->userName, tmp->byteArr, 0, bb_size(tmp->byteArr));
            /*Get password. */
            ret = va_getByIndex(value->Arr, 1, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            bb_clear(&object->password);
            bb_set2(&object->password, tmp->byteArr, 0, bb_size(tmp->byteArr));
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
#endif /*DLMS_IGNORE_PPP_SETUP */
#ifndef DLMS_IGNORE_REGISTER_ACTIVATION
int cosem_setRegisterActivation(dlmsSettings *settings, gxValueEventArg *e)
{
    int ret = 0, pos;
    gxRegisterActivation *object = (gxRegisterActivation *)e->target;
    unsigned char index = e->index;
    dlmsVARIANT *value = &e->value;
#ifdef DLMS_IGNORE_OBJECT_POINTERS
    gxObjectDefinition *objectDefinition;
#else
    gxObject *objectDefinition;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    if (index == 2)
    {
        dlmsVARIANT *tmp, *tmp3;

        obj_clearRegisterActivationAssignment(&object->registerAssignment);
        if (value->Arr != NULL)
        {
            short type;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                unsigned char *ln;

                objectDefinition = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                type = (short)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (!validateLogicalName(tmp3))
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                ln = tmp3->byteArr->data;
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                objectDefinition = (gxObjectDefinition *)gxmalloc(sizeof(gxObjectDefinition));
                objectDefinition->objectType = (DLMS_OBJECT_TYPE)type;
                memcpy(objectDefinition->logicalName, ln, 6);
                arr_push(&object->registerAssignment, objectDefinition);
#else
                if (type != 0)
                {
                    if ((ret = cosem_findObjectByLN(settings, type, ln, &objectDefinition)) != 0)
                    {
                        break;
                    }
                    oa_push(&object->registerAssignment, objectDefinition);
                }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
            }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
            if (ret != 0 && objectDefinition != NULL)
            {
                gxfree(objectDefinition);
            }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        }
    }
    else if (index == 3)
    {
        int pos2;
        gxByteBuffer *start, *end;
        gxKey* entry;
        dlmsVARIANT *row, *name, *indexes, *item;

        if (value->vt != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        obj_clearRegisterActivationMaskList(&object->maskList);
        for (pos = 0; value->Arr != NULL && pos < value->Arr->size; ++pos)
        {
            if (va_getByIndex(value->Arr, pos, &row) != 0 || row == NULL || row->vt != DLMS_DATA_TYPE_STRUCTURE ||
                row->Arr == NULL || row->Arr->size != 2 || va_getByIndex(row->Arr, 0, &name) != 0 || name == NULL ||
                name->vt != DLMS_DATA_TYPE_OCTET_STRING ||
                (bb_size(name->byteArr) != 0 && name->byteArr->data == NULL) ||
                va_getByIndex(row->Arr, 1, &indexes) != 0 || indexes == NULL || indexes->vt != DLMS_DATA_TYPE_ARRAY)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            start = (gxByteBuffer*)gxmalloc(sizeof(gxByteBuffer));
            end = (gxByteBuffer*)gxmalloc(sizeof(gxByteBuffer));
            if (start == NULL || end == NULL)
            {
                gxfree(start);
                gxfree(end);
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            BYTE_BUFFER_INIT(start);
            BYTE_BUFFER_INIT(end);
            if (bb_size(name->byteArr) != 0)
            {
                ret = bb_set(start, name->byteArr->data, name->byteArr->size);
            }
            for (pos2 = 0; ret == 0 && indexes->Arr != NULL && pos2 < indexes->Arr->size; ++pos2)
            {
                if (va_getByIndex(indexes->Arr, pos2, &item) != 0 || item == NULL || item->vt != DLMS_DATA_TYPE_UINT8)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                ret = bb_setUInt8(end, item->bVal);
            }
            if (ret == 0)
            {
                entry = key_init(start, end);
                ret = entry == NULL ? DLMS_ERROR_CODE_OUTOFMEMORY : arr_push(&object->maskList, entry);
                if (ret != 0)
                {
                    gxfree(entry);
                }
            }
            /* Only successfully appended rows belong to the mask list. */
            if (ret != 0)
            {
                bb_clear(start);
                bb_clear(end);
                gxfree(start);
                gxfree(end);
                break;
            }
        }
    }
    else if (index == 4)
    {
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING || (bb_size(value->byteArr) != 0 && value->byteArr->data == NULL))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        bb_clear(&object->activeMask);
        ret = bb_set2(&object->activeMask, value->byteArr, 0, bb_size(value->byteArr));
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
    int ret = 0, pos;
    gxActionSet *actionSet = NULL;
    dlmsVARIANT *tmp;
    dlmsVARIANT *tmp3, *tmp4;
    if (index == 2)
    {
        va_clear(&object->thresholds);
        if (value->Arr != NULL)
        {
            va_capacity(&object->thresholds, value->Arr->size);
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                tmp3 = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                tmp3 = (dlmsVARIANT *)gxmalloc(sizeof(dlmsVARIANT));
                if (tmp3 == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                var_init(tmp3);
                ret = var_copy(tmp3, tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                va_push(&object->thresholds, tmp3);
            }
        }
    }
    else if (index == 3)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        signed short type;
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if (value == NULL || value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL ||
            value->Arr->data == NULL || va_getByIndex(value->Arr, 1, &tmp3) != 0 ||
            !validateLogicalName(tmp3))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        type = (short)var_toInteger(tmp);
#else
        object->monitoredValue.objectType = (DLMS_OBJECT_TYPE)var_toInteger(tmp);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */

        tmp = tmp3;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        if (type == DLMS_OBJECT_TYPE_NONE)
        {
            object->monitoredValue.target = NULL;
            object->monitoredValue.attributeIndex = 0;
            return 0;
        }
        if ((ret = oa_findByLN(&settings->objects, type, tmp->byteArr->data, &object->monitoredValue.target)) != 0)
        {
            return ret;
        }
        if (object->monitoredValue.target == NULL)
        {
            ret = cosem_createObject(type, &object->monitoredValue.target);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            ret = cosem_setLogicalName(object->monitoredValue.target, tmp->byteArr->data);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            /*Add object to released objects list. */
            ret = oa_push(&settings->releasedObjects, object->monitoredValue.target);
        }
#else
        memcpy(object->monitoredValue.logicalName, tmp->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        ret = va_getByIndex(value->Arr, 2, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->monitoredValue.attributeIndex = (unsigned char)var_toInteger(tmp);
    }
    else if (index == 4)
    {
        if (!valid_monitor_list(value, 1))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        obj_clearRegisterMonitorActions(&object->actions);
        if (value->vt == DLMS_DATA_TYPE_ARRAY && value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                actionSet = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp4);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                actionSet = (gxActionSet *)gxmalloc(sizeof(gxActionSet));
                /*Update action up. */
                ret = va_getByIndex(tmp4->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp3->Arr, 0, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                actionSet->actionUp.script = NULL;
                if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, tmp->byteArr->data,
                                       (gxObject **)&actionSet->actionUp.script)) != 0)
                {
                    return ret;
                }
                if (actionSet->actionUp.script == NULL)
                {
                    ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE, (gxObject **)&actionSet->actionUp.script);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    ret = cosem_setLogicalName((gxObject *)actionSet->actionUp.script, tmp->byteArr->data);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    /*Add object to released objects list. */
                    ret = oa_push(&settings->releasedObjects, (gxObject *)actionSet->actionUp.script);
                }
#else
                memcpy(actionSet->actionUp.logicalName, tmp->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                ret = va_getByIndex(tmp3->Arr, 1, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                actionSet->actionUp.scriptSelector = (uint16_t)var_toInteger(tmp);
                /*Update action down. */
                ret = va_getByIndex(tmp4->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp3->Arr, 0, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                actionSet->actionDown.script = NULL;
                if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, tmp->byteArr->data,
                                       (gxObject **)&actionSet->actionDown.script)) != 0)
                {
                    return ret;
                }
                if (actionSet->actionDown.script == NULL)
                {
                    ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE, (gxObject **)&actionSet->actionDown.script);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    ret = cosem_setLogicalName((gxObject *)actionSet->actionDown.script, tmp->byteArr->data);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    /*Add object to released objects list. */
                    ret = oa_push(&settings->releasedObjects, (gxObject *)actionSet->actionDown.script);
                }
#else
                memcpy(actionSet->actionDown.logicalName, tmp->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                ret = va_getByIndex(tmp3->Arr, 1, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                actionSet->actionDown.scriptSelector = (uint16_t)var_toInteger(tmp);
                arr_push(&object->actions, actionSet);
            }
            if (ret != 0 && actionSet != NULL)
            {
                gxfree(actionSet);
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
    int ret = DLMS_ERROR_CODE_OK, pos;
    gxSapItem *it = NULL;
    if (index == 2)
    {
        dlmsVARIANT *tmp, *tmp2;

        static const unsigned char sap[] = {DLMS_DATA_TYPE_UINT16, DLMS_DATA_TYPE_OCTET_STRING};
        if (!setter_rows(value, sap, 2))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        obj_clearSapList(&object->sapAssignmentList);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                it = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxSapItem *)gxmalloc(sizeof(gxSapItem));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                BYTE_BUFFER_INIT(&it->name);
                it->id = (uint16_t)var_toInteger(tmp2);
                ret = va_getByIndex(tmp->Arr, 1, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if ((tmp2->byteArr != NULL &&
                     (ret = bb_set(&it->name, tmp2->byteArr->data, tmp2->byteArr->size)) != 0) ||
                    (ret = arr_push(&object->sapAssignmentList, it)) != 0)
                {
                    bb_clear(&it->name);
                    break;
                }
                it = NULL;
            }
            if (ret != 0 && it != NULL)
            {
                gxfree(it);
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
#if !defined(DLMS_IGNORE_SCHEDULE) || !defined(DLMS_IGNORE_ACCOUNT) || !defined(DLMS_IGNORE_CREDIT) || !defined(DLMS_IGNORE_CHARGE)
static int readMask(dlmsVARIANT *value, unsigned char *width, uint32_t *mask)
{
    bitArray bits;
    uint16_t pos;
    if (value->vt != DLMS_DATA_TYPE_BIT_STRING || value->bitArr == NULL ||
        value->bitArr->size == 0 || value->bitArr->size > 56)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    bits = *value->bitArr;
    for (pos = 1; pos < ba_getByteCount(bits.size); ++pos)
    {
        if (bits.data[pos] != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    *width = (unsigned char)bits.size;
    if (bits.size > 8)
    {
        bits.size = 8;
    }
    return ba_toInteger(&bits, mask);
}
#endif
#ifndef DLMS_IGNORE_SCHEDULE
int cosem_setSchedule(dlmsSettings *settings, gxSchedule *object, unsigned char index, dlmsVARIANT *value)
{
    gxScheduleEntry *se;
    int ret = 0, pos;
    if (index == 2)
    {
        dlmsVARIANT *tmp, *it;
        dlmsVARIANT tmp3;

        obj_clearScheduleEntries(&object->entries);

        var_init(&tmp3);
        if (value->Arr != NULL)
        {
            se = NULL;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                se = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                se = (gxScheduleEntry *)gxmalloc(sizeof(gxScheduleEntry));
                if (se == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                se->execWeekdays = 0;
                se->weekdayBits = 0;
                ba_init(&se->execSpecDays);
                ret = va_getByIndex(tmp->Arr, 0, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                se->index = (uint16_t)var_toInteger(it);
                ret = va_getByIndex(tmp->Arr, 1, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                se->enable = (unsigned char)var_toInteger(it);

                ret = va_getByIndex(tmp->Arr, 2, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (!validateLogicalName(it))
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, it->byteArr->data,
                                       (gxObject **)&se->scriptTable)) != 0)
                {
                    break;
                }
                if (se->scriptTable == NULL)
                {
                    ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE, (gxObject **)&se->scriptTable);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    ret = cosem_setLogicalName((gxObject *)se->scriptTable, it->byteArr->data);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    /*Add object to released objects list. */
                    ret = oa_push(&settings->releasedObjects, (gxObject *)se->scriptTable);
                }
#else
                memcpy(se->logicalName, it->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                ret = va_getByIndex(tmp->Arr, 3, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                se->scriptSelector = (uint16_t)var_toInteger(it);
                ret = va_getByIndex(tmp->Arr, 4, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = dlms_changeType2(it, DLMS_DATA_TYPE_TIME, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                time_copy(&se->switchTime, tmp3.dateTime);
                ret = va_getByIndex(tmp->Arr, 5, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                se->validityWindow = (uint16_t)var_toInteger(it);

                ret = va_getByIndex(tmp->Arr, 6, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (it->bitArr != NULL)
                {
                    uint32_t val;
                    if ((ret = readMask(it, &se->weekdayBits, &val)) != 0 || val > 127)
                    {
                        gxfree(se);
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                    se->execWeekdays = val;
                }
                ret = va_getByIndex(tmp->Arr, 7, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (it->bitArr != NULL)
                {
                    ba_copy(&se->execSpecDays, it->bitArr->data, (uint16_t)it->bitArr->size);
                }
                ret = va_getByIndex(tmp->Arr, 8, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = dlms_changeType2(it, DLMS_DATA_TYPE_DATE, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                time_copy(&se->beginDate, tmp3.dateTime);
                var_clear(&tmp3);
                ret = va_getByIndex(tmp->Arr, 9, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = dlms_changeType2(it, DLMS_DATA_TYPE_DATE, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                time_copy(&se->endDate, tmp3.dateTime);
                arr_push(&object->entries, se);
                var_clear(&tmp3);
            }
            if (ret != 0 && se != NULL)
            {
                gxfree(se);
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
static int valid_script_table(dlmsVARIANT *value)
{
    static const unsigned char script[] = {DLMS_DATA_TYPE_UINT16, DLMS_DATA_TYPE_ARRAY};
    dlmsVARIANT *actions, *action, *parameter;
    uint16_t pos, index;
    if (setter_type(value, DLMS_DATA_TYPE_STRUCTURE))
    {
        /* Legacy Xemex layout uses a nested record in place of an array. */
        action = setter_item(value, 0);
        actions = setter_item(action, 1);
        return setter_type(action, DLMS_DATA_TYPE_STRUCTURE) &&
               setter_type(actions, DLMS_DATA_TYPE_STRUCTURE) &&
               setter_type(setter_item(actions, 2), DLMS_DATA_TYPE_UINT16) &&
               setter_type(setter_item(action, 3), DLMS_DATA_TYPE_ENUM) &&
               setter_type(setter_item(actions, 4), DLMS_DATA_TYPE_UINT16) &&
               validateLogicalName(setter_item(actions, 5)) &&
               setter_type(setter_item(actions, 6), DLMS_DATA_TYPE_INT8) &&
               setter_item(actions, 7) != NULL;
    }
    if (!setter_rows(value, script, 2))
    {
        return 0;
    }
    for (pos = 0; pos != value->Arr->size; ++pos)
    {
        actions = setter_item(setter_item(value, pos), 1);
        for (index = 0; index != actions->Arr->size; ++index)
        {
            action = setter_item(actions, index);
            parameter = setter_item(action, 4);
            if (!setter_type(action, DLMS_DATA_TYPE_STRUCTURE) || action->Arr->size != 5 ||
                !setter_type(setter_item(action, 0), DLMS_DATA_TYPE_ENUM) ||
                !setter_type(setter_item(action, 1), DLMS_DATA_TYPE_UINT16) ||
                !validateLogicalName(setter_item(action, 2)) ||
                !setter_type(setter_item(action, 3), DLMS_DATA_TYPE_INT8) ||
                parameter == NULL || !setter_type(parameter, parameter->vt))
            {
                return 0;
            }
        }
    }
    return 1;
}

int cosem_setScriptTable(dlmsSettings *settings, gxScriptTable *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0, pos, pos2;
    gxScriptAction *scriptAction;
    gxScript *script;
    if (index == 2)
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        uint16_t type;
#endif
        dlmsVARIANT *tmp, *tmp2, *tmp3;

        if (!valid_script_table(value))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        obj_clearScriptTable(&object->scripts);
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if (value->Arr->size != 0)
        {
            script = NULL;
            ret = va_getByIndex(value->Arr, 0, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            /*Fix Xemex bug here. */
            /*Xemex meters do not return array as they should be according standard. */
            if (value->vt == DLMS_DATA_TYPE_ARRAY)
            {
                for (pos = 0; pos != value->Arr->size; ++pos)
                {
                    script = NULL;
                    ret = va_getByIndex(value->Arr, pos, &tmp);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    script = (gxScript *)gxmalloc(sizeof(gxScript));
                    if (script == NULL)
                    {
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                    arr_init(&script->actions);
                    script->id = (uint16_t)var_toInteger(tmp3);
                    arr_push(&object->scripts, script);
                    ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    scriptAction = NULL;
                    for (pos2 = 0; pos2 != tmp3->Arr->size; ++pos2)
                    {
                        scriptAction = NULL;
                        ret = va_getByIndex(tmp3->Arr, pos2, &tmp2);
                        if (ret != DLMS_ERROR_CODE_OK)
                        {
                            break;
                        }
                        ret = va_getByIndex(tmp2->Arr, 0, &tmp);
                        if (ret != DLMS_ERROR_CODE_OK)
                        {
                            break;
                        }
                        scriptAction = (gxScriptAction *)gxmalloc(sizeof(gxScriptAction));
                        if (scriptAction == NULL)
                        {
                            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                            break;
                        }
                        var_init(&scriptAction->parameter);
                        scriptAction->type = (DLMS_SCRIPT_ACTION_TYPE)var_toInteger(tmp);
                        ret = va_getByIndex(tmp2->Arr, 1, &tmp);
                        if (ret != DLMS_ERROR_CODE_OK)
                        {
                            break;
                        }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                        scriptAction->objectType = (DLMS_OBJECT_TYPE)var_toInteger(tmp);
#else
                        type = (DLMS_OBJECT_TYPE)var_toInteger(tmp);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                        ret = va_getByIndex(tmp2->Arr, 2, &tmp);
                        if (ret != DLMS_ERROR_CODE_OK)
                        {
                            break;
                        }
                        if (!validateLogicalName(tmp))
                        {
                            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                            break;
                        }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                        memcpy(scriptAction->logicalName, tmp->byteArr->data, 6);
#else
                        if ((ret = oa_findByLN(&settings->objects, type, tmp->byteArr->data, &scriptAction->target)) !=
                            0)
                        {
                            break;
                        }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                        ret = va_getByIndex(tmp2->Arr, 3, &tmp);
                        if (ret != DLMS_ERROR_CODE_OK)
                        {
                            break;
                        }
                        scriptAction->index = (char)var_toInteger(tmp);
                        ret = va_getByIndex(tmp2->Arr, 4, &tmp);
                        if (ret != DLMS_ERROR_CODE_OK)
                        {
                            break;
                        }
                        var_copy(&scriptAction->parameter, tmp);
                        arr_push(&script->actions, scriptAction);
                    }
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        if (scriptAction != NULL)
                        {
                            gxfree(scriptAction);
                        }
                        break;
                    }
                }
                if (ret != 0 && script != NULL)
                {
                    obj_clearScriptTable(&object->scripts);
                }
            }
            else /*Read Xemex meter here. */
            {
                ret = va_getByIndex(value->Arr, 0, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = va_getByIndex(tmp->Arr, 1, &tmp2);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = va_getByIndex(tmp2->Arr, 2, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                script = (gxScript *)gxmalloc(sizeof(gxScript));
                if (script == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                arr_init(&script->actions);
                script->id = (uint16_t)var_toInteger(tmp3);
                arr_push(&object->scripts, script);
                ret = va_getByIndex(tmp->Arr, 3, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                scriptAction = (gxScriptAction *)gxmalloc(sizeof(gxScriptAction));
                if (scriptAction == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                var_init(&scriptAction->parameter);
                scriptAction->type = (DLMS_SCRIPT_ACTION_TYPE)var_toInteger(tmp3);
                ret = va_getByIndex(tmp2->Arr, 4, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }

#ifdef DLMS_IGNORE_OBJECT_POINTERS
                scriptAction->objectType = (DLMS_OBJECT_TYPE)var_toInteger(tmp3);
#else
                type = (uint16_t)var_toInteger(tmp3);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                ret = va_getByIndex(tmp2->Arr, 5, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                if (!validateLogicalName(tmp3))
                {
                    gxfree(scriptAction);
                    obj_clearScriptTable(&object->scripts);
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                memcpy(scriptAction->logicalName, tmp3->byteArr->data, 6);
#else
                if ((ret = oa_findByLN(&settings->objects, type, tmp3->byteArr->data, &scriptAction->target)) != 0)
                {
                    return ret;
                }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                ret = va_getByIndex(tmp2->Arr, 6, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                scriptAction->index = (char)var_toInteger(tmp3);
                ret = va_getByIndex(tmp2->Arr, 7, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                var_copy(&scriptAction->parameter, tmp);
                arr_push(&script->actions, scriptAction);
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
    int ret = 0, pos;
    gxSpecialDay *specialDay;
    if (index == 2)
    {
        dlmsVARIANT *tmp, *tmp3;
        dlmsVARIANT tmp2;

        arr_clear(&object->entries);

        if (value->Arr != NULL)
        {
            specialDay = NULL;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                specialDay = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                specialDay = (gxSpecialDay *)gxmalloc(sizeof(gxSpecialDay));
                if (specialDay == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                specialDay->index = (uint16_t)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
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
                ret = va_getByIndex(tmp->Arr, 2, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                specialDay->dayId = (unsigned char)var_toInteger(tmp3);
                arr_push(&object->entries, specialDay);
            }
            if (ret != 0 && specialDay != NULL)
            {
                gxfree(specialDay);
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
    int ret = 0;
    if (index == 2)
    {
        object->port = (uint16_t)var_toInteger(value);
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
        }
        else
        {
            if (!validateLogicalName(value))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
            {
                unsigned char ln[6];
                ret = bb_get(value->byteArr, ln, 6);
                if (ret == 0)
                {
                    ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_IP4_SETUP, ln, &object->ipSetup);
                }
            }
#else
            ret = bb_get(value->byteArr, object->ipReference, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        }
    }
    else if (index == 4)
    {
        object->maximumSegmentSize = (uint16_t)var_toInteger(value);
    }
    else if (index == 5)
    {
        object->maximumSimultaneousConnections = (unsigned char)var_toInteger(value);
    }
    else if (index == 6)
    {
        object->inactivityTimeout = (uint16_t)var_toInteger(value);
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
    int pos, ret = 0;
    dlmsVARIANT *tmp, *tmp3;
    gxBroadcastFrameCounter *item;
    if (index == 2)
    {
        object->receivedSignalStrength = (unsigned char)var_toInteger(value);
    }
    else if (index == 3)
    {
        object->channelId = (unsigned char)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->linkStatus = (DLMS_MBUS_LINK_STATUS)var_toInteger(value);
    }
    else if (index == 5)
    {
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            item = NULL;
            ret = va_getByIndex(value->Arr, pos, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            item = (gxBroadcastFrameCounter *)gxmalloc(sizeof(gxBroadcastFrameCounter));
            if (item == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            ret = va_getByIndex(tmp->Arr, 0, &tmp3);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                gxfree(item);
                break;
            }
            item->clientId = (unsigned char)var_toInteger(tmp3);
            ret = va_getByIndex(tmp->Arr, 1, &tmp3);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                gxfree(item);
                break;
            }
            item->counter = tmp3->ulVal;
            ret = va_getByIndex(tmp->Arr, 2, &tmp3);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                gxfree(item);
                break;
            }
            item->timeStamp = *tmp3->dateTime;
            arr_push(&object->broadcastFrames, item);
        }
    }
    else if (index == 6)
    {
        object->transmissions = value->ulVal;
    }
    else if (index == 7)
    {
        object->receivedFrames = value->ulVal;
    }
    else if (index == 8)
    {
        object->failedReceivedFrames = value->ulVal;
    }
    else if (index == 9)
    {
        if ((ret = va_getByIndex(value->Arr, 0, &tmp)) == DLMS_ERROR_CODE_OK)
        {
            object->captureTime.attributeId = tmp->bVal;
            if ((ret = va_getByIndex(value->Arr, 1, &tmp)) == DLMS_ERROR_CODE_OK)
            {
                object->captureTime.timeStamp = *tmp->dateTime;
            }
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
    int pos, ret = 0;
    dlmsVARIANT *tmp, *tmp3;
    if (index == 2)
    {
        memcpy(object->profileSelection, value->byteArr->data, value->byteArr->size);
    }
    else if (index == 3)
    {
        object->portCommunicationStatus = (DLMS_MBUS_PORT_COMMUNICATION_STATE)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->dataHeaderType = (DLMS_MBUS_DATA_HEADER_TYPE)var_toInteger(value);
    }
    else if (index == 5)
    {
        object->primaryAddress = (unsigned char)var_toInteger(value);
    }
    else if (index == 6)
    {
        object->identificationNumber = (uint32_t)var_toInteger(value);
    }
    else if (index == 7)
    {
        object->manufacturerId = (uint16_t)var_toInteger(value);
    }
    else if (index == 8)
    {
        object->mBusVersion = (unsigned char)var_toInteger(value);
    }
    else if (index == 9)
    {
        object->deviceType = (DLMS_MBUS_METER_TYPE)var_toInteger(value);
    }
    else if (index == 10)
    {
        object->maxPduSize = (uint16_t)var_toInteger(value);
    }
    else if (index == 11)
    {
        dlmsVARIANT start, end;
        gxtime *s, *e;

        arr_clearKeyValuePair(&object->listeningWindow);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                var_init(&start);
                var_init(&end);
                ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &start);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &end);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                s = (gxtime *)gxmalloc(sizeof(gxtime));
                e = (gxtime *)gxmalloc(sizeof(gxtime));
                time_copy(s, start.dateTime);
                time_copy(e, end.dateTime);
                arr_push(&object->listeningWindow, key_init(s, e));
                var_clear(&start);
                var_clear(&end);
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
    if (index == 2)
    {
        object->commSpeed = (DLMS_BAUD_RATE)var_toInteger(value);
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return DLMS_ERROR_CODE_OK;
}
#endif /*DLMS_IGNORE_MBUS_MASTER_PORT_SETUP */

#ifndef DLMS_IGNORE_G3_PLC_MAC_LAYER_COUNTERS
int cosem_setG3PlcMacLayerCounters(gxG3PlcMacLayerCounters *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    if (index == 2)
    {
        object->txDataPacketCount = value->ulVal;
    }
    else if (index == 3)
    {
        object->rxDataPacketCount = value->ulVal;
    }
    else if (index == 4)
    {
        object->txCmdPacketCount = value->ulVal;
    }
    else if (index == 5)
    {
        object->rxCmdPacketCount = value->ulVal;
    }
    else if (index == 6)
    {
        object->cSMAFailCount = value->ulVal;
    }
    else if (index == 7)
    {
        object->cSMANoAckCount = value->ulVal;
    }
    else if (index == 8)
    {
        object->badCrcCount = value->ulVal;
    }
    else if (index == 9)
    {
        object->txDataBroadcastCount = value->ulVal;
    }
    else if (index == 10)
    {
        object->rxDataBroadcastCount = value->ulVal;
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
    int pos, ret = 0;
#if DLMS_G3_PLC_MAC_SETUP_VERSION >= 4
    if (object->base.version >= 4)
    {
        switch (index)
        {
        case 27:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->macPosRecentEntryThreshold = value->bVal;
            return 0;
        case 28:
            if (value->vt != DLMS_DATA_TYPE_UINT16)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->macPosRecentEntries = value->uiVal;
            return 0;
        case 29:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->macPreambleLength = value->bVal;
            return 0;
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
        object->shortAddress = value->uiVal;
    }
    else if (index == 3)
    {
        object->rcCoord = value->uiVal;
    }
    else if (index == 4)
    {
        object->panId = value->uiVal;
    }
    else if (index == 5)
    {
        gxG3MacKeyTable *it;
        dlmsVARIANT *tmp, *tmp2;

        arr_clear(&object->keyTable);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxG3MacKeyTable *)gxmalloc(sizeof(gxG3MacKeyTable));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                it->id = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                /* The size of the key is fixed. */
                if (bb_size(tmp2->byteArr) > sizeof(it->key))
                {
                    gxfree(it);
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                memcpy(it->key, tmp2->byteArr->data, bb_size(tmp2->byteArr));
                arr_push(&object->keyTable, it);
            }
        }
    }
    else if (index == 6)
    {
        object->frameCounter = value->ulVal;
    }
    else if (index == 7)
    {
        ba_clear(&object->toneMask);
        if (value->bitArr != NULL)
        {
            ba_copy(&object->toneMask, value->bitArr->data, ba_size(value->bitArr));
        }
    }
    else if (index == 8)
    {
        object->tmrTtl = value->bVal;
    }
    else if (index == 9)
    {
        object->maxFrameRetries = value->bVal;
    }
    else if (index == 10)
    {
        object->neighbourTableEntryTtl = value->bVal;
    }
    else if (index == 11)
    {
        dlmsVARIANT *tmp, *tmp2;

        gxNeighbourTable *it;
        obj_clearNeighbourTable(&object->neighbourTable);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxNeighbourTable *)gxmalloc(sizeof(gxNeighbourTable));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                ba_init(&it->txCoeff);
                ba_init(&it->toneMap);
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->shortAddress = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->payloadModulationScheme = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp2->bitArr != NULL)
                {
                    ret = ba_copy(&it->toneMap, tmp2->bitArr->data, ba_size(tmp2->bitArr));
                }
                if (ret != 0 || (ret = va_getByIndex(tmp->Arr, 3, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->modulation = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 4, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->txGain = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 5, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->txRes = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 6, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp2->bitArr != NULL)
                {
                    ba_copy(&it->txCoeff, tmp2->bitArr->data, ba_size(tmp2->bitArr));
                }
                if ((ret = va_getByIndex(tmp->Arr, 7, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->lqi = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 8, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->phaseDifferential = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 9, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->tmrValidTime = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 10, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->noData = tmp2->bVal;
                arr_push(&object->neighbourTable, it);
            }
        }
    }
    else if (index == 12)
    {
        object->highPriorityWindowSize = value->bVal;
    }
    else if (index == 13)
    {
        object->cscmFairnessLimit = value->bVal;
    }
    else if (index == 14)
    {
        object->beaconRandomizationWindowLength = value->bVal;
    }
    else if (index == 15)
    {
        object->macA = value->bVal;
    }
    else if (index == 16)
    {
        object->macK = value->bVal;
    }
    else if (index == 17)
    {
        object->minCwAttempts = value->bVal;
    }
    else if (index == 18)
    {
        object->cenelecLegacyMode = value->bVal;
    }
    else if (index == 19)
    {
        object->fccLegacyMode = value->bVal;
    }
    else if (index == 20)
    {
        object->maxBe = value->bVal;
    }
    else if (index == 21)
    {
        object->maxCsmaBackoffs = value->bVal;
    }
    else if (index == 22)
    {
        object->minBe = value->bVal;
    }
    else if (index == 23)
    {
        object->macBroadcastMaxCwEnabled = value->bVal;
    }
    else if (index == 24)
    {
        object->macTransmitAtten = value->bVal;
    }
    else if (index == 25)
    {
        gxMacPosTable *it;
        dlmsVARIANT *row, *address, *lqi, *validTime;

        if (value->vt != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        arr_clear(&object->macPosTable);
        for (pos = 0; value->Arr != NULL && pos < value->Arr->size; ++pos)
        {
            if (va_getByIndex(value->Arr, pos, &row) != 0 || row == NULL || row->vt != DLMS_DATA_TYPE_STRUCTURE ||
                row->Arr == NULL || row->Arr->size != 3 || va_getByIndex(row->Arr, 0, &address) != 0 ||
                address == NULL || address->vt != DLMS_DATA_TYPE_UINT16 || va_getByIndex(row->Arr, 1, &lqi) != 0 ||
                lqi == NULL || lqi->vt != DLMS_DATA_TYPE_UINT8 || va_getByIndex(row->Arr, 2, &validTime) != 0 ||
                validTime == NULL || validTime->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            it = (gxMacPosTable*)gxmalloc(sizeof(gxMacPosTable));
            if (it == NULL)
            {
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            it->shortAddress = address->uiVal;
            it->lqi = lqi->bVal;
            it->validTime = validTime->bVal;
            ret = arr_push(&object->macPosTable, it);
            if (ret != 0)
            {
                gxfree(it);
                break;
            }
        }
    }
    else if (object->base.version > 2 && index == 26)
    {
        object->macDuplicateDetectionTTL = value->bVal;
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#ifndef DLMS_IGNORE_G3_PLC_6LO_WPAN

int cosem_getUint16Array(variantArray *arr, dlmsVARIANT *value)
{
    dlmsVARIANT *tmp;

    int pos, ret = 0;
    dlmsVARIANT *it;
    va_clear(arr);
    if (value->Arr != NULL)
    {
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it = (dlmsVARIANT *)gxmalloc(sizeof(dlmsVARIANT));
            if (it == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            var_init(it);
            ret = var_copy(it, tmp);
            if (ret != 0)
            {
                break;
            }
            va_push(arr, it);
        }
    }
    return ret;
}

int cosem_setG3Plc6LoWPAN(gxG3Plc6LoWPAN *object, unsigned char index, dlmsVARIANT *value)
{
    int pos, ret = 0;
#if DLMS_G3_PLC_6LO_WPAN_VERSION >= 4
    if (object->base.version >= 4)
    {
        switch (index)
        {
        case 24:
            if (value->vt != DLMS_DATA_TYPE_UINT16)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->delayLowLqi = value->uiVal;
            return 0;
        case 25:
            if (value->vt != DLMS_DATA_TYPE_UINT16)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->delayHighLqi = value->uiVal;
            return 0;
        case 26:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->rreqJitterLowLqi = value->bVal;
            return 0;
        case 27:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->rreqJitterHighLqi = value->bVal;
            return 0;
        case 28:
            if (value->vt != DLMS_DATA_TYPE_BOOLEAN)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleDataEnabled = value->boolVal;
            return 0;
        case 29:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleLqiThresholdLow = value->bVal;
            return 0;
        case 30:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleStep = value->bVal;
            return 0;
        case 31:
            if (value->vt != DLMS_DATA_TYPE_UINT16)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleImin = value->uiVal;
            return 0;
        case 32:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleMaxKi = value->bVal;
            return 0;
        case 33:
            if (value->vt != DLMS_DATA_TYPE_BOOLEAN)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleAdaptiveImin = value->boolVal;
            return 0;
        case 34:
            if (value->vt != DLMS_DATA_TYPE_BOOLEAN)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleAdaptiveKi = value->boolVal;
            return 0;
        case 35:
            if (value->vt != DLMS_DATA_TYPE_BOOLEAN)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->clusterTrickleEnabled = value->boolVal;
            return 0;
        case 36:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->clusterMinLqi = value->bVal;
            return 0;
        case 37:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->clusterTrickleK = value->bVal;
            return 0;
        case 38:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->clusterRreqRouteCostDeviation = value->bVal;
            return 0;
        case 39:
            if (value->vt != DLMS_DATA_TYPE_UINT16)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->clusterTrickleI = value->uiVal;
            return 0;
        case 40:
            if (value->vt != DLMS_DATA_TYPE_UINT8)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->trickleLqiThresholdHigh = value->bVal;
            return 0;
        default:
            break;
        }
    }
#endif
    if (index == 2)
    {
        object->maxHops = value->bVal;
    }
    else if (index == 3)
    {
        object->weakLqiValue = value->bVal;
    }
    else if (index == 4)
    {
        object->securityLevel = value->bVal;
    }
    else if (index == 5)
    {
        dlmsVARIANT *tmp;

        if (value->vt != DLMS_DATA_TYPE_ARRAY)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        bb_clear(&object->prefixTable);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp == NULL || tmp->vt != DLMS_DATA_TYPE_UINT8)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                if ((ret = bb_setUInt8(&object->prefixTable, tmp->bVal)) != 0)
                {
                    break;
                }
            }
        }
    }
    else if (index == 6)
    {
        gxRoutingConfiguration *it;
        dlmsVARIANT *tmp, *tmp2;

        arr_clear(&object->routingConfiguration);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxRoutingConfiguration *)gxmalloc(sizeof(gxRoutingConfiguration));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->netTraversalTime = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->routingTableEntryTtl = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->kr = tmp2->cVal;

                if ((ret = va_getByIndex(tmp->Arr, 3, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->km = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 4, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->kc = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 5, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->kq = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 6, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->kh = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 7, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->krt = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 8, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->rReqRetries = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 9, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->rReqReqWait = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 10, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->blacklistTableEntryTtl = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 11, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->unicastRreqGenEnable = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 12, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->rlcEnabled = tmp2->cVal;
                if ((ret = va_getByIndex(tmp->Arr, 13, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->addRevLinkCost = tmp2->cVal;
                arr_push(&object->routingConfiguration, it);
            }
        }
    }
    else if (index == 7)
    {
        object->broadcastLogTableEntryTtl = value->uiVal;
    }
    else if (index == 8)
    {
        gxRoutingTable *it;
        dlmsVARIANT *tmp, *tmp2;

        arr_clear(&object->routingTable);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxRoutingTable *)gxmalloc(sizeof(gxRoutingTable));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->destinationAddress = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->nextHopAddress = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->routeCost = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 3, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->hopCount = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 4, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->weakLinkCount = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 5, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->validTime = tmp2->uiVal;
                arr_push(&object->routingTable, it);
            }
        }
    }
    else if (index == 9)
    {
        gxContextInformationTable *it;
        uint32_t v;
        dlmsVARIANT *tmp, *tmp2;

        arr_clear(&object->contextInformationTable);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxContextInformationTable *)gxmalloc(sizeof(gxContextInformationTable));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                if (tmp2->vt != DLMS_DATA_TYPE_BIT_STRING || tmp2->bitArr == NULL || tmp2->bitArr->size != 4)
                {
                    gxfree(it);
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                if ((ret = ba_toInteger(tmp2->bitArr, &v)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                it->cid = (unsigned char)v;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                it->contextLength = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                if (tmp2->vt != DLMS_DATA_TYPE_OCTET_STRING || it->contextLength > sizeof(it->context) ||
                    (tmp2->byteArr == NULL ? 0 : tmp2->byteArr->size) != it->contextLength)
                {
                    gxfree(it);
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                memset(it->context, 0, sizeof(it->context));
                if (it->contextLength != 0)
                {
                    memcpy(it->context, tmp2->byteArr->data, it->contextLength);
                }
                if ((ret = va_getByIndex(tmp->Arr, 3, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                it->compression = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 4, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                it->validLifetime = tmp2->uiVal;
                if ((ret = arr_push(&object->contextInformationTable, it)) != 0)
                {
                    gxfree(it);
                    break;
                }
            }
        }
    }
    else if (index == 10)
    {
        gxBlacklistTable *it;
        dlmsVARIANT *tmp, *tmp2;

        arr_clear(&object->blacklistTable);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxBlacklistTable *)gxmalloc(sizeof(gxBlacklistTable));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->neighbourAddress = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->validTime = tmp2->uiVal;
                arr_push(&object->blacklistTable, it);
            }
        }
    }
    else if (index == 11)
    {
        dlmsVARIANT *tmp, *tmp2;

        gxBroadcastLogTable *it;
        arr_clear(&object->broadcastLogTable);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxBroadcastLogTable *)gxmalloc(sizeof(gxBroadcastLogTable));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->sourceAddress = tmp2->uiVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->sequenceNumber = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->validTime = tmp2->uiVal;
                ret = arr_push(&object->broadcastLogTable, it);
                if (ret != 0)
                {
                    gxfree(it);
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
        object->maxJoinWaitTime = value->uiVal;
    }
    else if (index == 14)
    {
        object->pathDiscoveryTime = value->bVal;
    }
    else if (index == 15)
    {
        object->activeKeyIndex = value->bVal;
    }
    else if (index == 16)
    {
        object->metricType = value->bVal;
    }
    else if (index == 17)
    {
        object->coordShortAddress = value->uiVal;
    }
    else if (index == 18)
    {
        object->disableDefaultRouting = value->bVal;
    }
    else if (index == 19)
    {
        object->deviceType = (DLMS_PAN_DEVICE_TYPE)value->bVal;
    }
    else if (index == 20)
    {
        object->defaultCoordRouteEnabled = value->bVal;
    }
    else if (index == 21)
    {
        ret = cosem_getUint16Array(&object->destinationAddress, value);
    }
    else if (index == 22)
    {
        object->lowLQI = value->bVal;
    }
    else if (index == 23)
    {
        object->highLQI = value->bVal;
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_G3_PLC_6LO_WPAN */

#ifndef DLMS_IGNORE_FUNCTION_CONTROL
int cosem_setFunctionControl(dlmsSettings *settings, gxFunctionControl *object, unsigned char index, dlmsVARIANT *value)
{
    int pos, pos2, ret = 0;
    if (index == 2)
    {
        dlmsVARIANT *tmp, *tmp2;

        functionStatus *it;
        obj_clearActivationStatus(&object->activationStatus);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (functionStatus *)gxmalloc(sizeof(functionStatus));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                BYTE_BUFFER_INIT(&it->name);
                bb_set2(&it->name, tmp2->byteArr, 0, bb_size(tmp2->byteArr));
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->status = tmp2->bVal;
                arr_push(&object->activationStatus, it);
            }
        }
    }
    else if (index == 3)
    {
        dlmsVARIANT *tmp, *tmp2, *tmp3, *tmp4;
        uint16_t ot;
        functionalBlock *it;
        gxObject *target;
        obj_clearFunctionList(&object->functions);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (functionalBlock *)gxmalloc(sizeof(functionalBlock));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                it->functionSpecificationsSize = 0;
#else
                oa_init(&it->functionSpecifications);
#endif
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                BYTE_BUFFER_INIT(&it->name);
                bb_set2(&it->name, tmp2->byteArr, 0, bb_size(tmp2->byteArr));
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(it);
                    break;
                }
                for (pos2 = 0; pos2 != tmp2->Arr->size; ++pos2)
                {
                    if ((ret = va_getByIndex(tmp2->Arr, pos2, &tmp3)) != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    if ((ret = va_getByIndex(tmp3->Arr, 0, &tmp4)) != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    ot = tmp4->uiVal;
                    /*Get LN. */
                    if ((ret = va_getByIndex(tmp3->Arr, 1, &tmp4)) != DLMS_ERROR_CODE_OK)
                    {
                        break;
                    }
                    if (!validateLogicalName(tmp4))
                    {
                        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                        break;
                    }
                    if ((ret = oa_findByLN(&settings->objects, ot, tmp4->byteArr->data, &target)) != 0)
                    {
                        break;
                    }
                    if (target == NULL)
                    {
                        if ((ret = cosem_createObject(ot, &target)) != 0)
                        {
                            break;
                        }
                        oa_push(&settings->releasedObjects, target);
                        memcpy(target->logicalName, tmp4->byteArr->data, 6);
                    }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
                    if (it->functionSpecificationsSize >= MAX_FUNCTION_TARGET_LENGTH)
                    {
                        ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    }
                    it->functionSpecifications[it->functionSpecificationsSize++] = target;
#else
                    oa_push(&it->functionSpecifications, target);
#endif
                }
                if (ret != 0)
                {
                    break;
                }
                arr_push(&object->functions, it);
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
    if (index == 2)
    {
        gxArrayManagerItem *it;
        dlmsVARIANT *tmp, *tmp2, *tmp3;
        uint16_t ot;

        arr_clear(&object->elements);

        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                it = NULL;
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxArrayManagerItem *)gxmalloc(sizeof(gxArrayManagerItem));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->id = tmp2->bVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if ((ret = va_getByIndex(tmp2->Arr, 0, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ot = tmp3->uiVal;
                if ((ret = va_getByIndex(tmp2->Arr, 2, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->element.attributeIndex = tmp3->bVal;
                /*Get LN. */
                if ((ret = va_getByIndex(tmp2->Arr, 1, &tmp3)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (!validateLogicalName(tmp3))
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                it->element.target = NULL;
                if ((ret = oa_findByLN(&settings->objects, ot, tmp3->byteArr->data, &it->element.target)) != 0)
                {
                    break;
                }
                if (it->element.target == NULL)
                {
                    if ((ret = cosem_createObject(ot, &it->element.target)) != 0)
                    {
                        break;
                    }
                    oa_push(&settings->releasedObjects, it->element.target);
                    memcpy(it->element.target->logicalName, tmp3->byteArr->data, 6);
                }
                if ((ret = arr_push(&object->elements, it)) != 0)
                {
                    break;
                }
            }
            if (ret != 0)
            {
                gxfree(it);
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

#if (!defined(DLMS_IGNORE_COMPACT_DATA) && DLMS_COMPACT_DATA_VERSION >= 1) || (!defined(DLMS_IGNORE_PUSH_SETUP) && DLMS_PUSH_SETUP_VERSION >= 1)
/* Use the same AXDR validation for decoded and static descriptors. */
static int store_capture_options(gxByteBuffer *storage, dlmsVARIANT *value,
    unsigned char wide, unsigned char columns)
{
    gxByteBuffer encoded, pending;
    dlmsVARIANT *row, *part;
    uint16_t pos;
    int ret = 0;
    if (value == NULL || value->vt != DLMS_DATA_TYPE_ARRAY || value->Arr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&pending);
    BYTE_BUFFER_INIT(&encoded);
    for (pos = 0; pos < value->Arr->size; ++pos)
    {
        bb_empty(&encoded);
        if (va_getByIndex(value->Arr, pos, &row) != 0 || row->vt != DLMS_DATA_TYPE_STRUCTURE ||
            row->Arr == NULL || row->Arr->size != (columns ? 6 : 5) ||
            va_getByIndex(row->Arr, 4, &part) != 0)
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            break;
        }
        if ((ret = var_getBytes(part, &encoded)) != 0 ||
            (columns && ((ret = va_getByIndex(row->Arr, 5, &part)) != 0 ||
                         (ret = var_getBytes(part, &encoded)) != 0)) ||
            (ret = cosem_readCaptureOptions(&encoded, &pending, pos, wide, columns)) != 0)
        {
            break;
        }
    }
    bb_clear(&encoded);
    if (ret == 0)
    {
        if (bb_isAttached(storage))
        {
            if (pending.size > bb_getCapacity(storage))
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            else
            {
                bb_empty(storage);
                if (pending.size != 0)
                {
                    ret = bb_set(storage, pending.data, pending.size);
                }
            }
        }
        else
        {
            bb_clear(storage);
            *storage = pending;
            return 0;
        }
    }
    bb_clear(&pending);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_PUSH_SETUP
#if DLMS_PUSH_SETUP_VERSION >= 1
static int valid_push_protection(dlmsVARIANT *value)
{
    static const unsigned char entry[] = {DLMS_DATA_TYPE_ENUM, DLMS_DATA_TYPE_STRUCTURE};
    static const unsigned char options[] = {
        DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_OCTET_STRING,
        DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_STRUCTURE};
    static const unsigned char identified[] = {DLMS_DATA_TYPE_ENUM};
    static const unsigned char wrapped[] = {DLMS_DATA_TYPE_ENUM, DLMS_DATA_TYPE_OCTET_STRING};
    static const unsigned char agreed[] = {DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_OCTET_STRING};
    uint16_t pos;
    dlmsVARIANT *fields, *key, *data;
    if (!setter_rows(value, entry, 2))
    {
        return 0;
    }
    for (pos = 0; pos != value->Arr->size; ++pos)
    {
        fields = setter_item(setter_item(value, pos), 1);
        key = setter_item(fields, 4);
        if (!setter_structure(fields, options, 5) ||
            bb_size(setter_item(fields, 1)->byteArr) != 8 ||
            bb_size(setter_item(fields, 2)->byteArr) != 8 ||
            !setter_structure(key, entry, 2))
        {
            return 0;
        }
        data = setter_item(key, 1);
        switch (setter_item(key, 0)->bVal)
        {
        case DLMS_DATA_PROTECTION_KEY_TYPE_IDENTIFIED:
            if (!setter_structure(data, identified, 1))
            {
                return 0;
            }
            break;
        case DLMS_DATA_PROTECTION_KEY_TYPE_WRAPPED:
            if (!setter_structure(data, wrapped, 2))
            {
                return 0;
            }
            break;
        case DLMS_DATA_PROTECTION_KEY_TYPE_AGREED:
            if (!setter_structure(data, agreed, 2))
            {
                return 0;
            }
            break;
        default:
            return 0;
        }
    }
    return 1;
}

static int copy_push_octets(gxByteBuffer *target, dlmsVARIANT *field)
{
    return field->byteArr == NULL ? 0 : bb_set(target, field->byteArr->data, field->byteArr->size);
}
#endif

int cosem_setPushSetup(dlmsSettings *settings, gxPushSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret, pos;
    gxTarget *it;
    gxObject *obj;
    dlmsVARIANT *tmp, *tmp3;
#if DLMS_PUSH_SETUP_VERSION >= 1
    dlmsVARIANT *options, *keyInfo, *data;
#endif
    gxtime *s, *e;
    static const unsigned char destination[] = {
        DLMS_DATA_TYPE_ENUM, DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_ENUM};
    static const unsigned char window[] = {DLMS_DATA_TYPE_OCTET_STRING, DLMS_DATA_TYPE_OCTET_STRING};
#if DLMS_PUSH_SETUP_VERSION >= 2
    static const unsigned char delay[] = {DLMS_DATA_TYPE_UINT16, DLMS_DATA_TYPE_UINT16, DLMS_DATA_TYPE_UINT16};
    static const unsigned char confirmation[] = {DLMS_DATA_TYPE_DATETIME, DLMS_DATA_TYPE_UINT32};
#endif

    if (object->base.version > DLMS_PUSH_SETUP_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (index < 1 || index > obj_attributeCount(&object->base))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (value == NULL || (index == 2 && !setter_type(value, DLMS_DATA_TYPE_ARRAY)) ||
        (index == 3 && !setter_structure(value, destination, 3)) ||
        (index == 5 && value->vt != DLMS_DATA_TYPE_UINT16) ||
        (index == 6 && value->vt != DLMS_DATA_TYPE_UINT8))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (index == 4)
    {
        if (!setter_rows(value, window, 2))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            tmp = setter_item(value, pos);
            if (bb_size(setter_item(tmp, 0)->byteArr) != 12 ||
                bb_size(setter_item(tmp, 1)->byteArr) != 12)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
        }
    }
#if DLMS_PUSH_SETUP_VERSION >= 1
    if ((index == 9 && value->vt != DLMS_DATA_TYPE_INT8) ||
        (index == 10 && !valid_push_protection(value)))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
#endif
#if DLMS_PUSH_SETUP_VERSION >= 2
    if ((index == 7 && object->base.version >= 2 && !setter_structure(value, delay, 3)) ||
        (index == 11 && value->vt != DLMS_DATA_TYPE_ENUM) ||
        (index == 12 && !setter_structure(value, confirmation, 2)) ||
        (index == 13 && !setter_type(value, DLMS_DATA_TYPE_DATETIME)))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
#endif
    ret = DLMS_ERROR_CODE_OK;

    if (index == 2)
    {
        DLMS_OBJECT_TYPE type = DLMS_OBJECT_TYPE_NONE;
        /* Validate descriptors before replacing the current capture list. */
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            unsigned char fields = 4;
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
            tmp = setter_item(value, pos);
            if (!setter_type(tmp, DLMS_DATA_TYPE_STRUCTURE) || tmp->Arr->size != fields ||
                !setter_type(setter_item(tmp, 0), DLMS_DATA_TYPE_UINT16) ||
                !validateLogicalName(setter_item(tmp, 1)) ||
                !setter_type(setter_item(tmp, 2), DLMS_DATA_TYPE_INT8) ||
                !setter_type(setter_item(tmp, 3), DLMS_DATA_TYPE_UINT16))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
#if DLMS_PUSH_SETUP_VERSION >= 1
        if (object->base.version == 0)
        {
            bb_empty(&object->captureOptions);
        }
        else if ((ret = store_capture_options(&object->captureOptions, value,
            object->base.version >= 3, object->base.version >= 2)) != 0)
        {
            return ret;
        }
#endif
        obj_clearPushObjectList(&object->pushObjectList);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                type = (DLMS_OBJECT_TYPE)var_toInteger(tmp3);
                /*Get LN. */

                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                obj = NULL;
                if ((ret = oa_findByLN(&settings->objects, type, tmp3->byteArr->data, &obj)) != 0)
                {
                    break;
                }
                if (obj == NULL)
                {
                    if ((ret = cosem_createObject(type, &obj)) != 0)
                    {
                        break;
                    }
                    if ((ret = oa_push(&settings->releasedObjects, obj)) != 0)
                    {
                        obj_clear(obj);
                        gxfree(obj);
                        break;
                    }
                    memcpy(obj->logicalName, tmp3->byteArr->data, 6);
                }
                it = (gxTarget *)gxmalloc(sizeof(gxTarget));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 2, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->attributeIndex = (signed char)var_toInteger(tmp3);
                ret = va_getByIndex(tmp->Arr, 3, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->dataIndex = (uint16_t)var_toInteger(tmp3);
                {
                    gxKey *entry = key_init(obj, it);
                    if (entry == NULL)
                    {
                        gxfree(it);
                        ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                        break;
                    }
                    ret = arr_push(&object->pushObjectList, entry);
                    if (ret != 0)
                    {
                        gxfree(entry);
                        gxfree(it);
                        break;
                    }
                }
            }
        }
    }
    else if (index == 3)
    {
        bb_clear(&object->destination);
        /*Get service. */
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->service = (DLMS_SERVICE_TYPE)var_toInteger(tmp);
        /*Destination. */
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        if (tmp->byteArr != NULL && tmp->byteArr->size != 0)
        {
            bb_clear(&object->destination);
            bb_set(&object->destination, tmp->byteArr->data, tmp->byteArr->size);
        }
        /*Message. */
        ret = va_getByIndex(value->Arr, 2, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->message = (DLMS_MESSAGE_TYPE)var_toInteger(tmp);
    }
    else if (index == 4)
    {
        arr_clearKeyValuePair(&object->communicationWindow);
        if (value->Arr != NULL)
        {
            dlmsVARIANT start, end;
            var_init(&start);
            var_init(&end);
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != 0 ||
                    (ret = va_getByIndex(tmp->Arr, 0, &tmp3)) != 0 ||
                    (ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &start)) != 0 ||
                    (ret = va_getByIndex(tmp->Arr, 1, &tmp3)) != 0 ||
                    (ret = dlms_changeType2(tmp3, DLMS_DATA_TYPE_DATETIME, &end)) != 0)
                {
                    break;
                }
                s = (gxtime *)gxmalloc(sizeof(gxtime));
                e = (gxtime *)gxmalloc(sizeof(gxtime));
                time_copy(s, start.dateTime);
                time_copy(e, end.dateTime);
                arr_push(&object->communicationWindow, key_init(s, e));
            }
            var_clear(&start);
            var_clear(&end);
        }
    }
    else if (index == 5)
    {
        object->randomisationStartInterval = (uint16_t)var_toInteger(value);
    }
    else if (index == 6)
    {
        object->numberOfRetries = (unsigned char)var_toInteger(value);
    }
    else if (index == 7)
    {
        if (object->base.version < 2 && value->vt == DLMS_DATA_TYPE_UINT16)
        {
            object->repetitionDelay = (uint16_t)var_toInteger(value);
        }
#if DLMS_PUSH_SETUP_VERSION >= 2
        else if (object->base.version >= 2 && value->vt == DLMS_DATA_TYPE_STRUCTURE && value->Arr->size == 3)
        {
            ret = va_getByIndex(value->Arr, 0, &tmp);
            if (ret == DLMS_ERROR_CODE_OK)
            {
                object->repetitionDelay2.min = (uint16_t)var_toInteger(tmp);
                ret = va_getByIndex(value->Arr, 1, &tmp);
                if (ret == DLMS_ERROR_CODE_OK)
                {
                    object->repetitionDelay2.exponent = (uint16_t)var_toInteger(tmp);
                    ret = va_getByIndex(value->Arr, 2, &tmp);
                    if (ret == DLMS_ERROR_CODE_OK)
                    {
                        object->repetitionDelay2.max = (uint16_t)var_toInteger(tmp);
                    }
                }
            }
        }
#endif
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
#if DLMS_PUSH_SETUP_VERSION >= 1
    else if (index == 8)
    {
        if (value == NULL || (value->vt != DLMS_DATA_TYPE_NONE &&
            value->vt != DLMS_DATA_TYPE_OCTET_STRING))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->vt == DLMS_DATA_TYPE_NONE || bb_size(value->byteArr) == 0)
        {
            object->portReference = NULL;
            object->emptyPortReference = 1;
        }
        else
        {
            if (!validateLogicalName(value))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            object->portReference = NULL;
            object->emptyPortReference = 0;
            ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_NONE, value->byteArr->data, &object->portReference);
        }
    }
    else if (index == 9)
    {
        object->pushClientSAP = (signed char)var_toInteger(value);
    }
    else if (index == 10)
    {
        obj_clearPushProtectionParameters(&object->pushProtectionParameters);
        if (value->Arr != NULL)
        {
            gxPushProtectionParameters *p;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                p = gxcalloc(1, sizeof(gxPushProtectionParameters));
                if (p == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != 0 ||
                    (ret = va_getByIndex(tmp->Arr, 0, &tmp3)) != 0 ||
                    (ret = va_getByIndex(tmp->Arr, 1, &options)) != 0 ||
                    (ret = va_getByIndex(options->Arr, 4, &keyInfo)) != 0 ||
                    (ret = va_getByIndex(keyInfo->Arr, 1, &data)) != 0)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    break;
                }
                BYTE_BUFFER_INIT(&p->transactionId);
                BYTE_BUFFER_INIT(&p->otherInformation);
                BYTE_BUFFER_INIT(&p->keyInfo.agreedKey.parameters);
                BYTE_BUFFER_INIT(&p->keyInfo.agreedKey.data);

                p->protectionType = (DLMS_PROTECTION_TYPE)var_toInteger(tmp3);

                if ((ret = va_getByIndex(options->Arr, 0, &tmp)) != 0 ||
                    (ret = copy_push_octets(&p->transactionId, tmp)) != 0)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    break;
                }
                if ((ret = va_getByIndex(options->Arr, 1, &tmp)) != 0)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    break;
                }
                if (bb_size(tmp->byteArr) != 8)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                memcpy(p->originatorSystemTitle, tmp->byteArr->data, bb_size(tmp->byteArr));
                if ((ret = va_getByIndex(options->Arr, 2, &tmp)) != 0)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    break;
                }
                if (bb_size(tmp->byteArr) != 8)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
                memcpy(p->recipientSystemTitle, tmp->byteArr->data, bb_size(tmp->byteArr));
                if ((ret = va_getByIndex(options->Arr, 3, &tmp)) != 0 ||
                    (ret = copy_push_octets(&p->otherInformation, tmp)) != 0)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    break;
                }
                if ((ret = va_getByIndex(keyInfo->Arr, 0, &tmp)) != 0)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    break;
                }
                p->keyInfo.dataProtectionKeyType = (DLMS_DATA_PROTECTION_KEY_TYPE)var_toInteger(tmp);
                if (p->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_IDENTIFIED)
                {
                    if ((ret = va_getByIndex(data->Arr, 0, &tmp)) != 0)
                    {
                        obj_clearPushProtectionParameter(p);
                        gxfree(p);
                        break;
                    }
                    p->keyInfo.identifiedKey.keyType = (DLMS_DATA_PROTECTION_IDENTIFIED_KEY_TYPE)var_toInteger(tmp);
                }
                else if (p->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_WRAPPED)
                {
                    if ((ret = va_getByIndex(data->Arr, 0, &tmp)) != 0)
                    {
                        obj_clearPushProtectionParameter(p);
                        gxfree(p);
                        break;
                    }
                    p->keyInfo.wrappedKey.keyType = (DLMS_DATA_PROTECTION_WRAPPED_KEY_TYPE)var_toInteger(tmp);
                    if ((ret = va_getByIndex(data->Arr, 1, &tmp)) != 0 ||
                        (ret = copy_push_octets(&p->keyInfo.wrappedKey.key, tmp)) != 0)
                    {
                        obj_clearPushProtectionParameter(p);
                        gxfree(p);
                        break;
                    }
                }
                else if (p->keyInfo.dataProtectionKeyType == DLMS_DATA_PROTECTION_KEY_TYPE_AGREED)
                {
                    if ((ret = va_getByIndex(data->Arr, 0, &tmp)) != 0 ||
                        (ret = copy_push_octets(&p->keyInfo.agreedKey.parameters, tmp)) !=
                            0)
                    {
                        obj_clearPushProtectionParameter(p);
                        gxfree(p);
                        break;
                    }
                    if ((ret = va_getByIndex(data->Arr, 1, &tmp)) != 0 ||
                        (ret = copy_push_octets(&p->keyInfo.agreedKey.data, tmp)) != 0)
                    {
                        obj_clearPushProtectionParameter(p);
                        gxfree(p);
                        break;
                    }
                }
                if ((ret = arr_push(&object->pushProtectionParameters, p)) != 0)
                {
                    obj_clearPushProtectionParameter(p);
                    gxfree(p);
                    break;
                }
            }
        }
    }
#if DLMS_PUSH_SETUP_VERSION >= 2
    else if (index == 11)
    {
        object->pushOperationMethod = (DLMS_PUSH_OPERATION_METHOD)var_toInteger(value);
    }
    else if (index == 12)
    {
        ret = va_getByIndex(value->Arr, 0, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->confirmationParameters.startDate = *tmp->dateTime;
        ret = va_getByIndex(value->Arr, 1, &tmp);
        if (ret != DLMS_ERROR_CODE_OK)
        {
            return ret;
        }
        object->confirmationParameters.interval = (uint32_t)var_toInteger(tmp);
    }
    else if (index == 13)
    {
        object->lastConfirmationDateTime = *value->dateTime;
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
#ifndef DLMS_IGNORE_OBJECT_POINTERS
    signed short type;
#endif
    dlmsVARIANT *it, *it2, *tmp;

    gxChargeTable *ct;
    int ret, pos;
    ret = obj_clearChargeTables(&target->chargeTables);
    if (ret != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    /*charge per unit scaling */
    ret = va_getByIndex(value->Arr, 0, &it);
    if (ret != 0)
    {
        return ret;
    }
    /*commodity scale */
    ret = va_getByIndex(it->Arr, 0, &it2);
    if (ret != 0)
    {
        return ret;
    }
    target->chargePerUnitScaling.commodityScale = (char)var_toInteger(it2);
    /*price scale */
    ret = va_getByIndex(it->Arr, 1, &it2);
    if (ret != 0)
    {
        return ret;
    }
    target->chargePerUnitScaling.priceScale = (char)var_toInteger(it2);
    /*commodity */
    ret = va_getByIndex(value->Arr, 1, &it);
    if (ret != 0)
    {
        return ret;
    }
    /*type */
    ret = va_getByIndex(it->Arr, 0, &it2);
    if (ret != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
    type = (DLMS_OBJECT_TYPE)var_toInteger(it2);
#else
    target->commodity.type = (DLMS_OBJECT_TYPE)var_toInteger(it2);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    /*LN */
    ret = va_getByIndex(it->Arr, 1, &it2);
    if (ret != 0)
    {
        return ret;
    }
    if (!validateLogicalName(it2) && (it2 == NULL || it2->vt != DLMS_DATA_TYPE_OCTET_STRING ||
        bb_size(it2->byteArr) != 0))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
    if (type != DLMS_OBJECT_TYPE_NONE && bb_size(it2->byteArr) != 0)
    {
        if ((ret = oa_findByLN(&settings->objects, type, it2->byteArr->data, &target->commodity.target)) != 0)
        {
            return ret;
        }
    }
    else
    {
        target->commodity.target = NULL;
    }
#else
    memset(target->commodity.logicalName, 0, 6);
    if (bb_size(it2->byteArr) != 0)
    {
        memcpy(target->commodity.logicalName, it2->byteArr->data, 6);
    }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
    /*attribute index */
    ret = va_getByIndex(it->Arr, 2, &it2);
    if (ret != 0)
    {
        return ret;
    }
    target->commodity.attributeIndex = (unsigned char)var_toInteger(it2);
    /*chargeTables */
    obj_clearChargeTables(&target->chargeTables);
    ret = va_getByIndex(value->Arr, 2, &it);
    if (ret != 0)
    {
        return ret;
    }
    for (pos = 0; pos != it->Arr->size; ++pos)
    {
        ret = va_getByIndex(it->Arr, pos, &it2);
        if (ret != 0)
        {
            break;
        }
        ct = (gxChargeTable *)gxmalloc(sizeof(gxChargeTable));
        if (ct == NULL)
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        arr_push(&target->chargeTables, ct);
        BYTE_BUFFER_INIT(&ct->index);
        /*index */
        ret = va_getByIndex(it2->Arr, 0, &tmp);
        if (ret != 0)
        {
            break;
        }
        bb_set2(&ct->index, tmp->byteArr, 0, bb_size(tmp->byteArr));
        /*chargePerUnit */
        ret = va_getByIndex(it2->Arr, 1, &tmp);
        if (ret != 0)
        {
            break;
        }
        ct->chargePerUnit = (short)var_toInteger(tmp);
    }
    return ret;
}

int cosem_setCharge(dlmsSettings *settings, gxCharge *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    dlmsVARIANT tmp;
    if (index == 2)
    {
        object->totalAmountPaid = (short)var_toInteger(value);
    }
    else if (index == 3)
    {
        object->chargeType = (unsigned char)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->priority = (unsigned char)var_toInteger(value);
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
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            var_init(&tmp);
            if ((ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp)) != 0)
            {
                var_clear(&tmp);
                return ret;
            }
            time_copy(&object->unitChargeActivationTime, tmp.dateTime);
            var_clear(&tmp);
        }
        else
        {
            time_clear(&object->unitChargeActivationTime);
        }
    }
    else if (index == 8)
    {
        object->period = var_toInteger(value);
    }
    else if (index == 9)
    {
        uint32_t mask;
        if (value->vt != DLMS_DATA_TYPE_BIT_STRING)
        {
            object->chargeBits = 0;
            mask = (uint32_t)var_toInteger(value);
        }
        else if (readMask(value, &object->chargeBits, &mask) != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->chargeConfiguration = mask;
    }
    else if (index == 10)
    {
        if (value->vt == DLMS_DATA_TYPE_DATETIME)
        {
            object->lastCollectionTime = *value->dateTime;
        }
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    else if (index == 11)
    {
        object->lastCollectionAmount = var_toInteger(value);
    }
    else if (index == 12)
    {
        object->totalAmountRemaining = var_toInteger(value);
    }
    else if (index == 13)
    {
        object->proportion = (uint16_t)var_toInteger(value);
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
    int ret = 0;
    if (index == 2)
    {
        object->currentCreditAmount = var_toInteger(value);
    }
    else if (index == 3)
    {
        object->type = (unsigned char)var_toInteger(value);
    }
    else if (index == 4)
    {
        object->priority = (unsigned char)var_toInteger(value);
    }
    else if (index == 5)
    {
        object->warningThreshold = var_toInteger(value);
    }
    else if (index == 6)
    {
        object->limit = var_toInteger(value);
    }
    else if (index == 7)
    {
        uint32_t mask;
        if (value->vt != DLMS_DATA_TYPE_BIT_STRING)
        {
            object->creditBits = 0;
            mask = (uint32_t)var_toInteger(value);
        }
        else if (readMask(value, &object->creditBits, &mask) != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->creditConfiguration = mask;
    }
    else if (index == 8)
    {
        object->status = (unsigned char)var_toInteger(value);
    }
    else if (index == 9)
    {
        object->presetCreditAmount = var_toInteger(value);
    }
    else if (index == 10)
    {
        object->creditAvailableThreshold = var_toInteger(value);
    }
    else if (index == 11)
    {
        ret = setOptionalDateTime(&object->period, value);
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
    int ret = 0, pos;
    unsigned char *ba;
    dlmsVARIANT *it;
    dlmsVARIANT *tmp2;
    gxCreditChargeConfiguration *ccc;
    gxTokenGatewayConfiguration *gwc;
    if (index == 2)
    {
        /*payment mode */
        ret = va_getByIndex(value->Arr, 0, &it);
        if (ret != 0)
        {
            return ret;
        }
        object->paymentMode = (DLMS_ACCOUNT_PAYMENT_MODE)var_toInteger(it);
        /*account status */
        ret = va_getByIndex(value->Arr, 1, &it);
        if (ret != 0)
        {
            return ret;
        }
        object->accountStatus = (DLMS_ACCOUNT_STATUS)var_toInteger(it);
    }
    else if (index == 3)
    {
        object->currentCreditInUse = (unsigned char)var_toInteger(value);
    }
    else if (index == 4)
    {
        if (value->vt != DLMS_DATA_TYPE_BIT_STRING || value->bitArr == NULL || value->bitArr->size == 0)
        {
            return DLMS_ERROR_CODE_READ_WRITE_DENIED;
        }
        else
        {
            uint32_t mask;
            if (readMask(value, &object->statusBits, &mask) != 0)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            object->currentCreditStatus = (DLMS_ACCOUNT_CREDIT_STATUS)mask;
        }
    }
    else if (index == 5)
    {
        object->availableCredit = var_toInteger(value);
    }
    else if (index == 6)
    {
        object->amountToClear = var_toInteger(value);
    }
    else if (index == 7)
    {
        object->clearanceThreshold = var_toInteger(value);
    }
    else if (index == 8)
    {
        object->aggregatedDebt = var_toInteger(value);
    }
    else if (index == 9)
    {
        arr_clear(&object->creditReferences);
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &it);
            if (ret != 0)
            {
                return ret;
            }
            if (!validateLogicalName(it))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            ba = (unsigned char *)gxmalloc(6);
            memcpy(ba, it->byteArr->data, 6);
            arr_push(&object->creditReferences, ba);
        }
    }
    else if (index == 10)
    {
        arr_clear(&object->chargeReferences);
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &it);
            if (ret != 0)
            {
                return ret;
            }
            if (!validateLogicalName(it))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            ba = (unsigned char *)gxmalloc(6);
            memcpy(ba, it->byteArr->data, 6);
            arr_push(&object->chargeReferences, ba);
        }
    }
    else if (index == 11)
    {
        ccc = NULL;
        obj_clearCreditChargeConfigurations(&object->creditChargeConfigurations);
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &it);
            if (ret != 0)
            {
                break;
            }
            ccc = (gxCreditChargeConfiguration *)gxmalloc(sizeof(gxCreditChargeConfiguration));
            if (ccc == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            /*credit reference */
            ret = va_getByIndex(it->Arr, 0, &tmp2);
            if (ret != 0)
            {
                break;
            }
            if (!validateLogicalName(tmp2))
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            memcpy(ccc->creditReference, tmp2->byteArr->data, 6);
            /*charge reference */
            ret = va_getByIndex(it->Arr, 1, &tmp2);
            if (ret != 0)
            {
                break;
            }
            if (!validateLogicalName(tmp2))
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            memcpy(ccc->chargeReference, tmp2->byteArr->data, 6);
            /*collection configuration */
            ret = va_getByIndex(it->Arr, 2, &tmp2);
            if (ret != 0)
            {
                break;
            }
            {
                uint32_t mask;
                if ((ret = readMask(tmp2, &ccc->collectionBits, &mask)) != 0)
                {
                    break;
                }
                ccc->collectionConfiguration = (DLMS_CREDIT_COLLECTION_CONFIGURATION)mask;
            }
            arr_push(&object->creditChargeConfigurations, ccc);
        }
        if (ret != 0 && ccc != NULL)
        {
            gxfree(ccc);
        }
    }
    else if (index == 12)
    {
        obj_clearTokenGatewayConfigurations(&object->tokenGatewayConfigurations);
        gwc = NULL;
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            gwc = NULL;
            if ((ret = va_getByIndex(value->Arr, pos, &it)) != 0)
            {
                break;
            }
            gwc = (gxTokenGatewayConfiguration *)gxmalloc(sizeof(gxTokenGatewayConfiguration));
            if (gwc == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            /*credit reference */
            if ((ret = va_getByIndex(it->Arr, 0, &tmp2)) != 0)
            {
                break;
            }
            if (!validateLogicalName(tmp2))
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            memcpy(gwc->creditReference, tmp2->byteArr->data, 6);
            /*token proportion */
            if ((ret = va_getByIndex(it->Arr, 1, &tmp2)) != 0)
            {
                break;
            }
            gwc->tokenProportion = (unsigned char)var_toInteger(tmp2);
            arr_push(&object->tokenGatewayConfigurations, gwc);
        }
        if (ret != 0 && gwc != NULL)
        {
            gxfree(gwc);
        }
    }
    else if (index == 13 || index == 14)
    {
        ret = setOptionalDateTime(index == 13 ? &object->accountActivationTime : &object->accountClosureTime, value);
    }
    else if (index == 15)
    {
        bb_clear(&object->currency.name);
        /*Name */
        ret = va_getByIndex(value->Arr, 0, &it);
        if (ret != 0)
        {
            return ret;
        }
        if (it->strVal != NULL && it->strVal->size != 0)
        {
            bb_set2(&object->currency.name, it->strVal, 0, bb_size(it->strVal));
        }
        /*scale */
        ret = va_getByIndex(value->Arr, 1, &it);
        if (ret != 0)
        {
            return ret;
        }
        object->currency.scale = (char)var_toInteger(it);
        /*unit */
        ret = va_getByIndex(value->Arr, 2, &it);
        if (ret != 0)
        {
            return ret;
        }
        object->currency.unit = (DLMS_CURRENCY)var_toInteger(it);
    }
    else if (index == 16)
    {
        object->lowCreditThreshold = var_toInteger(value);
    }
    else if (index == 17)
    {
        object->nextCreditAvailableThreshold = var_toInteger(value);
    }
    else if (index == 18)
    {
        object->maxProvision = (uint16_t)var_toInteger(value);
    }
    else if (index == 19)
    {
        object->maxProvisionPeriod = var_toInteger(value);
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
    int pos, ret = 0;
    gxImageActivateInfo *item;
    dlmsVARIANT *it, *tmp;
    if (index == 2)
    {
        object->imageBlockSize = var_toInteger(value);
    }
    else if (index == 3)
    {
        ba_clear(&object->imageTransferredBlocksStatus);
        if (value->bitArr != NULL)
        {
            ba_copy(&object->imageTransferredBlocksStatus, value->bitArr->data, (uint16_t)value->bitArr->size);
        }
    }
    else if (index == 4)
    {
        object->imageFirstNotTransferredBlockNumber = var_toInteger(value);
    }
    else if (index == 5)
    {
        object->imageTransferEnabled = var_toInteger(value) == 0 ? 0 : 1;
    }
    else if (index == 6)
    {
        object->imageTransferStatus = (DLMS_IMAGE_TRANSFER_STATUS)var_toInteger(value);
    }
    else if (index == 7)
    {
        arr_clear(&object->imageActivateInfo);
        item = NULL;
        if (value->Arr != NULL)
        {
            item = NULL;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &it);
                if (ret != 0)
                {
                    break;
                }
                item = (gxImageActivateInfo *)gxmalloc(sizeof(gxImageActivateInfo));
                if (item == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                BYTE_BUFFER_INIT(&item->identification);
                BYTE_BUFFER_INIT(&item->signature);
                ret = va_getByIndex(it->Arr, 0, &tmp);
                if (ret != 0)
                {
                    break;
                }
                item->size = var_toInteger(tmp);
                ret = va_getByIndex(it->Arr, 1, &tmp);
                if (ret != 0)
                {
                    break;
                }
                bb_set2(&item->identification, tmp->byteArr, 0, bb_size(tmp->byteArr));
                ret = va_getByIndex(it->Arr, 2, &tmp);
                if (ret != 0)
                {
                    break;
                }
                bb_set2(&item->signature, tmp->byteArr, 0, bb_size(tmp->byteArr));
                arr_push(&object->imageActivateInfo, item);
            }
            if (ret != 0 && item != NULL)
            {
                gxfree(item);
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
static int set_capture_descriptors(dlmsSettings *settings, gxArray *objects, dlmsVARIANT *value, unsigned char compact)
{
    gxObject *obj;
    DLMS_OBJECT_TYPE type;
    dlmsVARIANT *tmp, *tmp2;
    gxTarget *co;
    int pos, ret;
    static const unsigned char fields[] = {DLMS_DATA_TYPE_UINT16, DLMS_DATA_TYPE_OCTET_STRING,
                                           DLMS_DATA_TYPE_INT8, DLMS_DATA_TYPE_UINT16};
    if (!setter_type(value, DLMS_DATA_TYPE_ARRAY))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    for (pos = 0; pos != value->Arr->size; ++pos)
    {
        uint16_t field;
        tmp = setter_item(value, pos);
        if (!setter_type(tmp, DLMS_DATA_TYPE_STRUCTURE) || tmp->Arr->size != (compact ? 5 : 4))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        for (field = 0; field != 4; ++field)
        {
            if (!setter_type(setter_item(tmp, field), (DLMS_DATA_TYPE)fields[field]))
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
        }
        if (!validateLogicalName(setter_item(tmp, 1)))
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
    }
    if ((ret = obj_clearProfileGenericCaptureObjects(objects)) != DLMS_ERROR_CODE_OK)
    {
        return ret;
    }
    if (value->Arr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    arr_capacity(objects, value->Arr->size);
    if (value->Arr != NULL)
    {
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if (tmp->vt != DLMS_DATA_TYPE_STRUCTURE || tmp->Arr == NULL || tmp->Arr->size != (compact ? 5 : 4))
            {
                /*Invalid structure format. */
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            ret = va_getByIndex(tmp->Arr, 0, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            type = (DLMS_OBJECT_TYPE)var_toInteger(tmp2);
            /*Get LN. */
            ret = va_getByIndex(tmp->Arr, 1, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if (!validateLogicalName(tmp2))
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                break;
            }
            ret = oa_findByLN(&settings->objects, type, tmp2->byteArr->data, &obj);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if (obj == NULL)
            {
                ret = cosem_createObject(type, &obj);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = cosem_setLogicalName(obj, tmp2->byteArr->data);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                /*Add object to released objects list. */
                ret = oa_push(&settings->releasedObjects, obj);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
            }
            co = (gxTarget *)gxmalloc(sizeof(gxTarget));
            if (co == NULL)
            {
                ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                break;
            }
            ret = va_getByIndex(tmp->Arr, 2, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
#ifdef DLMS_IGNORE_OBJECT_POINTERS
            co->objectType = type;
            memcpy(co->logicalName, obj->logicalName, 6);
#endif
            co->attributeIndex = (unsigned char)var_toInteger(tmp2);
            ret = va_getByIndex(tmp->Arr, 3, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            co->dataIndex = (uint16_t)var_toInteger(tmp2);
            arr_push(objects, key_init(obj, co));
        }
    }
    /*Trim array. */
    arr_capacity(objects, objects->size);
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
    return set_capture_descriptors(settings, objects, value, 0);
}
#endif /*!(defined(DLMS_IGNORE_PROFILE_GENERIC) && defined(DLMS_IGNORE_CONPACT_DATA)) */

#ifndef DLMS_IGNORE_PROFILE_GENERIC
/** Set profile attributes. Reducing the FIFO capacity releases oldest owned
 * rows immediately and keeps entriesInUse synchronized with the buffer.
 */
int cosem_setProfileGeneric(dlmsSettings *settings, gxProfileGeneric *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint16_t pos, pos2;
    DLMS_OBJECT_TYPE type;
    dlmsVARIANT *tmp, *row, *data;
    variantArray *va;
    static const unsigned char sort[] = {DLMS_DATA_TYPE_UINT16, DLMS_DATA_TYPE_OCTET_STRING,
                                         DLMS_DATA_TYPE_INT8, DLMS_DATA_TYPE_UINT16};
    if (value == NULL ||
        ((index == 4 || index == 7 || index == 8) && value->vt != DLMS_DATA_TYPE_UINT32) ||
        (index == 5 && value->vt != DLMS_DATA_TYPE_ENUM) ||
        (index == 6 && value->vt != DLMS_DATA_TYPE_NONE &&
         (!setter_structure(value, sort, 4) || !validateLogicalName(setter_item(value, 1)))))
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (index == 2)
    {
        static unsigned char UNIX_TIME[6] = {0, 0, 1, 1, 0, 255};
        if (setter_type(value, DLMS_DATA_TYPE_ARRAY))
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                row = setter_item(value, pos);
                if (!setter_type(row, DLMS_DATA_TYPE_STRUCTURE) ||
                    row->Arr->size != object->captureObjects.size)
                {
                    return DLMS_ERROR_CODE_UNMATCH_TYPE;
                }
                for (pos2 = 0; pos2 != row->Arr->size; ++pos2)
                {
                    data = setter_item(row, pos2);
                    if (data == NULL || !setter_type(data, data->vt))
                    {
                        return DLMS_ERROR_CODE_UNMATCH_TYPE;
                    }
                }
            }
        }
        else if (!setter_type(value, DLMS_DATA_TYPE_OCTET_STRING) || value->byteArr == NULL)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if (object->captureObjects.size == 0)
        {
            /*Read capture objects first. */
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = obj_clearProfileGenericBuffer(&object->buffer)) == 0)
        {
            if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
            {
                uint16_t rIndex, rCount = arr_getCapacity(&object->buffer);
                dlmsVARIANT *row;
                if ((ret = cosem_checkArray(value->byteArr, &rCount)) == 0)
                {
                    object->buffer.size = rCount;
                    if (rCount != 0 && (ret = arr_getByIndex(&object->buffer, 0, (void **)&row)) == 0)
                    {
                        uint16_t cCount = row->Arr->size;
                        if (cCount > object->captureObjects.size)
                        {
                            /*Number of columns do not match. */
                            return DLMS_ERROR_CODE_INVALID_PARAMETER;
                        }
                        for (rIndex = 0; rIndex != rCount; ++rIndex)
                        {
                            if ((ret = arr_getByIndex(&object->buffer, rIndex, (void **)&row)) != 0 ||
                                (ret = cosem_checkStructure(value->byteArr, (unsigned char)cCount)) != 0)
                            {
                                break;
                            }
                        }
                    }
                }
            }
        }
        if (value->vt == DLMS_DATA_TYPE_ARRAY)
        {
            gxtime lastDate;
            time_initUnix(&lastDate, 0);
            /*Allocate array. */
            arr_capacity(&object->buffer, value->Arr->size);
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &row);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }

                if (row->Arr->size != object->captureObjects.size)
                {
                    /*Number of columns do not match. */
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                for (pos2 = 0; pos2 < row->Arr->size; ++pos2)
                {
                    ret = va_getByIndex(row->Arr, pos2, &data);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                    if (data->vt == DLMS_DATA_TYPE_NONE || data->vt == DLMS_DATA_TYPE_OCTET_STRING ||
                        data->vt == DLMS_DATA_TYPE_UINT32)
                    {
                        gxObject *obj;
                        gxTarget *t;
                        gxKey *k;
                        if ((ret = arr_getByIndex(&object->captureObjects, pos2, (void **)&k)) != 0)
                        {
                            return ret;
                        }
                        obj = (gxObject *)k->key;
                        t = (gxTarget *)k->value;
                        if (obj->objectType == DLMS_OBJECT_TYPE_CLOCK && t->attributeIndex == 2)
                        {
                            if (data->vt == DLMS_DATA_TYPE_OCTET_STRING)
                            {
                                dlmsVARIANT converted;
                                if (bb_size(data->byteArr) != 12 || data->byteArr->position != 0)
                                {
                                    return DLMS_ERROR_CODE_UNMATCH_TYPE;
                                }
                                var_init(&converted);
                                ret = dlms_changeType(data->byteArr, DLMS_DATA_TYPE_DATETIME, &converted);
                                if (ret != 0 || !setter_type(&converted, DLMS_DATA_TYPE_DATETIME))
                                {
                                    var_clear(&converted);
                                    return ret != 0 ? ret : DLMS_ERROR_CODE_UNMATCH_TYPE;
                                }
                                /* Transfer ownership only after the conversion succeeds. */
                                var_clear(data);
                                *data = converted;
                                lastDate = *data->dateTime;
                            }
                            /*Some meters returns NULL date time to save bytes. */
                            else if (data->vt == DLMS_DATA_TYPE_NONE)
                            {
                                if (object->sortMethod == DLMS_SORT_METHOD_FIFO ||
                                    object->sortMethod == DLMS_SORT_METHOD_SMALLEST)
                                {
                                    time_addSeconds(&lastDate, object->capturePeriod);
                                }
                                else
                                {
                                    int tm = object->capturePeriod;
                                    time_addSeconds(&lastDate, -tm);
                                }
                                var_setDateTime(data, &lastDate);
                            }
                        }
                        else if (data->vt == DLMS_DATA_TYPE_UINT32 && obj->objectType == DLMS_OBJECT_TYPE_DATA &&
                                 t->attributeIndex == 2 && memcmp(obj->logicalName, UNIX_TIME, 6) == 0)
                        {
                            gxtime tmp4;
                            time_initUnix(&tmp4, data->ulVal);
                            var_setDateTime(data, &tmp4);
                            lastDate = *data->dateTime;
                        }
                    }
                }
                /*Attach rows from parser. */
                va = (variantArray *)gxmalloc(sizeof(variantArray));
                va_init(va);
                va_attach2(va, row->Arr);
                arr_push(&object->buffer, va);
            }
        }
        if (settings->server)
        {
            object->entriesInUse = object->buffer.size;
        }
        /*Trim array. */
        arr_capacity(&object->buffer, object->buffer.size);
    }
    else if (index == 3)
    {
        ret = setCaptureObjects(settings, &object->captureObjects, value);
        if (ret == 0)
        {
            object->entriesInUse = 0;
            ret = obj_clearProfileGenericBuffer(&object->buffer);
        }
    }
    else if (index == 4)
    {
        object->capturePeriod = var_toInteger(value);
    }
    else if (index == 5)
    {
        object->sortMethod = (DLMS_SORT_METHOD)var_toInteger(value);
    }
    else if (index == 6)
    {
        if (value->vt == DLMS_DATA_TYPE_NONE)
        {
            object->sortObject = NULL;
        }
        else
        {
            if (value->Arr == NULL || value->Arr->size != 4)
            {
                /*Invalid structure format. */
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            ret = va_getByIndex(value->Arr, 0, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            type = (DLMS_OBJECT_TYPE)var_toInteger(tmp);

            ret = va_getByIndex(value->Arr, 1, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }

            if (!validateLogicalName(tmp))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            object->sortObject = NULL;
            if (type == DLMS_OBJECT_TYPE_NONE &&
                memcmp(tmp->byteArr->data, "\0\0\0\0\0\0", 6) == 0)
            {
                object->sortObjectAttributeIndex = 0;
                object->sortObjectDataIndex = 0;
                return 0;
            }
            ret = oa_findByLN(&settings->objects, type, tmp->byteArr->data, &object->sortObject);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            if (object->sortObject == NULL)
            {
                ret = cosem_createObject(type, &object->sortObject);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = cosem_setLogicalName(object->sortObject, tmp->byteArr->data);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                /*Add object to released objects list. */
                ret = oa_push(&settings->releasedObjects, object->sortObject);
            }
            ret = va_getByIndex(value->Arr, 2, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->sortObjectAttributeIndex = (char)var_toInteger(tmp);
            ret = va_getByIndex(value->Arr, 3, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            object->sortObjectDataIndex = (uint16_t)var_toInteger(tmp);
        }
    }
    else if (index == 7)
    {
        object->entriesInUse = var_toInteger(value);
    }
    else if (index == 8)
    {
        object->profileEntries = var_toInteger(value);
        while (object->buffer.size > object->profileEntries)
        {
            if ((ret = arr_removeByIndex(&object->buffer, 0, (void **)&va)) != 0)
            {
                return ret;
            }
            va_clear(va);
            gxfree(va);
        }
        if (settings != NULL && settings->server)
        {
            object->entriesInUse = object->buffer.size;
        }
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
    int ret = 0, pos;
    dlmsVARIANT tmp2;
    dlmsVARIANT *tmp, *it;
    gxAdjacentCell *ac;
    switch (index)
    {
    case 2:
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            if (object->operatorName != NULL)
            {
                gxfree(object->operatorName);
                object->operatorName = NULL;
            }

            if (value->byteArr != NULL && bb_size(value->byteArr) != 0)
            {
                object->operatorName = (char *)gxmalloc(value->byteArr->size + 1);
                if (object->operatorName == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                memcpy(object->operatorName, value->strVal->data, value->byteArr->size);
                object->operatorName[value->byteArr->size] = '\0';
            }
        }
        else if (value->vt == DLMS_DATA_TYPE_STRING)
        {
            if (object->operatorName != NULL)
            {
                gxfree(object->operatorName);
                object->operatorName = NULL;
            }
            object->operatorName = NULL;
            if (value->strVal != NULL && bb_size(value->strVal) != 0)
            {
                object->operatorName = (char *)gxmalloc(value->strVal->size + 1);
                if (object->operatorName == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                memcpy(object->operatorName, value->strVal->data, value->strVal->size);
                object->operatorName[value->strVal->size] = '\0';
            }
        }
        else
        {
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        break;
    case 3:
        object->status = (DLMS_GSM_STATUS)var_toInteger(value);
        break;
    case 4:
        object->circuitSwitchStatus = (DLMS_GSM_CIRCUIT_SWITCH_STATUS)var_toInteger(value);
        break;
    case 5:
        object->packetSwitchStatus = (DLMS_GSM_PACKET_SWITCH_STATUS)var_toInteger(value);
        break;
    case 6:
        if (value != NULL && value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != 0)
            {
                return ret;
            }
            object->cellInfo.cellId = (uint32_t)var_toInteger(tmp);
            if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != 0)
            {
                return ret;
            }
            object->cellInfo.locationId = (uint16_t)var_toInteger(tmp);
            if ((ret = va_getByIndex(value->Arr, 2, &tmp)) != 0)
            {
                return ret;
            }
            object->cellInfo.signalQuality = (unsigned char)var_toInteger(tmp);
            if ((ret = va_getByIndex(value->Arr, 3, &tmp)) != 0)
            {
                return ret;
            }
            object->cellInfo.ber = (unsigned char)var_toInteger(tmp);
            if (object->base.version != 0)
            {
                if ((ret = va_getByIndex(value->Arr, 4, &tmp)) != 0)
                {
                    return ret;
                }
                object->cellInfo.mobileCountryCode = (uint16_t)var_toInteger(tmp);

                if ((ret = va_getByIndex(value->Arr, 5, &tmp)) != 0)
                {
                    return ret;
                }
                object->cellInfo.mobileNetworkCode = (uint16_t)var_toInteger(tmp);

                if ((ret = va_getByIndex(value->Arr, 6, &tmp)) != 0)
                {
                    return ret;
                }
                object->cellInfo.channelNumber = tmp->ulVal;
            }
        }
        break;
    case 7:
        arr_clear(&object->adjacentCells);
        if (value != NULL && value->vt == DLMS_DATA_TYPE_ARRAY)
        {
            ac = NULL;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ac = NULL;
                ret = va_getByIndex(value->Arr, pos, &it);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ret = va_getByIndex(it->Arr, 0, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ac = (gxAdjacentCell *)gxmalloc(sizeof(gxAdjacentCell));
                if (ac == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                ac->cellId = var_toInteger(tmp);
                ret = va_getByIndex(it->Arr, 1, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ac->signalQuality = (unsigned char)var_toInteger(tmp);
                arr_push(&object->adjacentCells, ac);
            }
            if (ret != 0 && ac != NULL)
            {
                gxfree(ac);
            }
        }
        break;
    case 8:
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            var_init(&tmp2);
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp2);
            if (ret != 0)
            {
                return ret;
            }
            time_copy(&object->captureTime, tmp2.dateTime);
            var_clear(&tmp2);
        }
        else if (value->vt == DLMS_DATA_TYPE_DATETIME)
        {
            time_copy(&object->captureTime, value->dateTime);
        }
        else
        {
            time_clear(&object->captureTime);
        }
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
    int ret = DLMS_ERROR_CODE_OK, pos;
    dlmsVARIANT *tmp;
    dlmsVARIANT tmp2;
    dlmsVARIANT *it;
    switch (index)
    {
    case 2:
        bb_clear(&object->token);
        ret = bb_set2(&object->token, value->byteArr, 0, bb_size(value->byteArr));
        break;
    case 3:
        time_clear(&object->time);
        if (value->byteArr == NULL)
        {
            time_clear(&object->time);
        }
        else
        {
            var_init(&tmp2);
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp2);
            if (ret != 0)
            {
                return ret;
            }
            time_copy(&object->time, tmp2.dateTime);
            var_clear(&tmp2);
        }
        break;
    case 4:
        obj_clearByteBufferList(&object->descriptions);
        if (value != NULL)
        {
            gxByteBuffer *d;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &it)) != 0)
                {
                    return ret;
                }
                d = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
                if (d == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                BYTE_BUFFER_INIT(d);
                bb_set2(d, it->strVal, 0, it->strVal->size);
                arr_push(&object->descriptions, d);
            }
        }
        break;
    case 5:
        object->deliveryMethod = (DLMS_TOKEN_DELIVERY)var_toInteger(value);
        break;
    case 6:
        if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != 0)
        {
            return ret;
        }
        object->status = (DLMS_TOKEN_STATUS_CODE)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != 0)
        {
            return ret;
        }
        ba_clear(&object->dataValue);
        if (tmp->vt != DLMS_DATA_TYPE_BIT_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (tmp->bitArr != NULL && tmp->bitArr->size != 0)
        {
            ret = ba_copy(&object->dataValue, tmp->bitArr->data, tmp->bitArr->size);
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

int compactData_updateTemplateArrayOrStructDescription(gxCompactData *object, dlmsVARIANT *var, gxKey *kv)
{
    int ret = 0;
    dlmsVARIANT *value2;
    /*If all data is captured. */
    if (((gxTarget *)kv->value)->dataIndex == 0)
    {
        bb_setUInt8(&object->templateDescription, var->vt);
        if (var->vt == DLMS_DATA_TYPE_ARRAY)
        {
            bb_setUInt16(&object->templateDescription, var->Arr->size);
        }
        else
        {
            bb_setUInt8(&object->templateDescription, (unsigned char)var->Arr->size);
        }
        if (var->vt == DLMS_DATA_TYPE_STRUCTURE || var->vt == DLMS_DATA_TYPE_ARRAY)
        {
            uint16_t pos;
            for (pos = 0; pos != var->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(var->Arr, pos, &value2)) != 0)
                {
                    return ret;
                }
                if (value2->vt == DLMS_DATA_TYPE_STRUCTURE || value2->vt == DLMS_DATA_TYPE_ARRAY)
                {
                    if ((ret = compactData_updateTemplateArrayOrStructDescription(object, value2, kv)) != 0)
                    {
                        return ret;
                    }
                    if (var->vt == DLMS_DATA_TYPE_ARRAY ||
                        (var->vt != DLMS_DATA_TYPE_STRUCTURE && value2->vt == DLMS_DATA_TYPE_ARRAY))
                    {
                        /*Array data types are added only once. */
                        break;
                    }
                }
                else
                {
                    ret = bb_setUInt8(&object->templateDescription, value2->vt);
                }
                if (var->vt == DLMS_DATA_TYPE_ARRAY ||
                    (var->vt != DLMS_DATA_TYPE_STRUCTURE && value2->vt == DLMS_DATA_TYPE_ARRAY))
                {
                    /*Array data types are added only once. */
                    break;
                }
            }
        }
        else
        {
            ret = bb_setUInt8(&object->templateDescription, var->vt);
        }
    }
    else
    {
        if (var->vt == DLMS_DATA_TYPE_STRUCTURE || var->vt == DLMS_DATA_TYPE_ARRAY)
        {
            bb_setUInt8(&object->templateDescription, var->vt);
            if (var->vt == DLMS_DATA_TYPE_STRUCTURE)
            {
                bb_setUInt8(&object->templateDescription, (unsigned char)var->Arr->size);
            }
            else
            {
                bb_setUInt16(&object->templateDescription, var->Arr->size);
            }
            {
                uint16_t pos;
                for (pos = 0; pos < var->Arr->size; ++pos)
                {
                    if ((ret = va_getByIndex(var->Arr, pos, &value2)) != 0)
                    {
                        return ret;
                    }
                    if (value2->vt == DLMS_DATA_TYPE_STRUCTURE || value2->vt == DLMS_DATA_TYPE_ARRAY)
                    {
                        if ((ret = compactData_updateTemplateArrayOrStructDescription(object, value2, kv)) != 0)
                        {
                            return ret;
                        }
                        if (var->vt == DLMS_DATA_TYPE_ARRAY)
                        {
                            /*Array column data types are added only once. */
                            break;
                        }
                    }
                    else
                    {
                        ret = bb_setUInt8(&object->templateDescription, value2->vt);
                    }
                }
            }
        }
        else
        {
            ret = bb_setUInt8(&object->templateDescription, var->vt);
        }
    }
    return ret;
}

int compactData_updateTemplateDescription(dlmsSettings *settings, gxCompactData *object)
{
    gxKey *kv;

    int ret = 0;
    uint16_t pos;
    gxByteBuffer tmp;
    gxValueEventCollection args;
    gxValueEventArg e;
    ve_init(&e);
    bb_clear(&object->buffer);
    bb_clear(&object->templateDescription);
    e.action = 1;
    e.target = &object->base;
    e.index = 2;
    vec_init(&args);
    BYTE_BUFFER_INIT(&tmp);
    vec_push(&args, &e);
    if (!e.handled)
    {
        if ((ret = bb_setUInt8(&object->templateDescription, DLMS_DATA_TYPE_STRUCTURE)) != DLMS_ERROR_CODE_OK)
        {
            bb_clear(&object->buffer);
            return ret;
        }
        hlp_setObjectCount(object->captureObjects.size, &object->templateDescription);
        for (pos = 0; pos != object->captureObjects.size; ++pos)
        {
            ret = arr_getByIndex(&object->captureObjects, pos, (void **)&kv);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                bb_clear(&object->buffer);
                return ret;
            }
            e.target = (gxObject *)kv->key;
            e.index = ((gxTarget *)kv->value)->attributeIndex;
            e.dataIndex = ((gxTarget *)kv->value)->dataIndex;
            if ((ret = cosem_getValue(settings, &e)) != 0)
            {
                var_clear(&e.value);
                bb_clear(&object->buffer);
                return ret;
            }
            if (e.byteArray)
            {
                if (bb_size(e.value.byteArr) == 0)
                {
                    bb_setUInt8(&object->templateDescription, 0);
                }
                else
                {
                    if (e.value.byteArr->data[e.value.byteArr->position] == DLMS_DATA_TYPE_ARRAY ||
                        e.value.byteArr->data[e.value.byteArr->position] == DLMS_DATA_TYPE_STRUCTURE)
                    {
                        gxDataInfo info;
                        dlmsVARIANT value;
                        di_init(&info);
                        var_init(&value);
                        if ((ret = dlms_getData(e.value.byteArr, &info, &value)) != 0)
                        {
                            break;
                        }
                        if ((ret = compactData_updateTemplateArrayOrStructDescription(object, &value, kv)) != 0)
                        {
                            var_clear(&e.value);
                            bb_clear(&object->buffer);
                            return ret;
                        }
                    }
                    else
                    {
                        bb_setUInt8(&object->templateDescription, e.value.byteArr->data[e.value.byteArr->position]);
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
                    return ret;
                }
                ret = bb_setUInt8(&object->templateDescription, tmp.data[0]);
                bb_clear(&tmp);
            }
            var_clear(&e.value);
            ve_clear(&e);
        }
    }
    bb_clear(&tmp);
    vec_empty(&args);
    return ret;
}

int cosem_setCompactData(dlmsSettings *settings, gxCompactData *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = DLMS_ERROR_CODE_OK;
    if (object->base.version > DLMS_COMPACT_DATA_VERSION)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    switch (index)
    {
    case 2:
        bb_clear(&object->buffer);
        if (value->byteArr != NULL)
        {
            ret = bb_set(&object->buffer, value->byteArr->data, value->byteArr->size);
        }
        break;
    case 3:
#if DLMS_COMPACT_DATA_VERSION >= 1
        if (object->base.version == 0)
        {
            bb_empty(&object->captureOptions);
        }
        else if ((ret = store_capture_options(&object->captureOptions, value, 1, 0)) != 0)
        {
            return ret;
        }
#endif
        ret = set_capture_descriptors(settings, &object->captureObjects, value, object->base.version != 0);
        if (ret == 0 && settings->server)
        {
            ret = compactData_updateTemplateDescription(settings, object);
        }
        break;
    case 4:
        object->templateId = (unsigned char)var_toInteger(value);
        break;
    case 5:
        bb_clear(&object->templateDescription);
        if (value->byteArr != NULL)
        {
            ret = bb_set(&object->templateDescription, value->byteArr->data, value->byteArr->size);
        }
        break;
    case 6:
        object->captureMethod = (DLMS_CAPTURE_METHOD)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_PARAMETER_MONITOR
int cosem_setParameterMonitor(dlmsSettings *settings, gxParameterMonitor *object, unsigned char index,
                              dlmsVARIANT *value)
{
    int ret = 0, pos;
    dlmsVARIANT *tmp, *tmp3;
    dlmsVARIANT tmp2;
    DLMS_OBJECT_TYPE type;
#if DLMS_PARAMETER_MONITOR_VERSION >= 1
    if (object->base.version >= 1)
    {
        switch (index)
        {
        case 5:
            if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return var_copy(&object->parameterListName, value);
        case 6:
            if (value->vt != DLMS_DATA_TYPE_ENUM)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            object->hashAlgorithmId = value->bVal;
            return 0;
        case 7:
            if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return var_copy(&object->parameterValueDigest, value);
        case 8:
            if (value->vt != DLMS_DATA_TYPE_STRUCTURE)
            {
                return DLMS_ERROR_CODE_UNMATCH_TYPE;
            }
            return var_copy(&object->parameterValues, value);
        default:
            break;
        }
    }
#endif
    switch (index)
    {
    case 2:
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        object->changedParameter.target = NULL;
#else
        object->changedParameter.type = DLMS_OBJECT_TYPE_NONE;
        memset(object->changedParameter.logicalName, 0, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        if (value->Arr != NULL)
        {
            if ((ret = va_getByIndex(value->Arr, 0, &tmp3)) == DLMS_ERROR_CODE_OK)
            {
                type = (DLMS_OBJECT_TYPE)var_toInteger(tmp3);
                /*Get LN. */
                if ((ret = va_getByIndex(value->Arr, 1, &tmp3)) == DLMS_ERROR_CODE_OK)
                {
                    if (!validateLogicalName(tmp3))
                    {
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                    if (type == DLMS_OBJECT_TYPE_NONE)
                    {
                        object->changedParameter.attributeIndex = 0;
                        var_clear(&object->changedParameter.value);
                        return 0;
                    }
                    if ((ret = oa_findByLN(&settings->objects, type, tmp3->byteArr->data,
                                           &object->changedParameter.target)) != 0)
                    {
                        return ret;
                    }
                    if (object->changedParameter.target == NULL)
                    {
                        if ((ret = cosem_createObject(type, &object->changedParameter.target)) != 0)
                        {
                            return ret;
                        }
                        oa_push(&settings->releasedObjects, object->changedParameter.target);
                        memcpy(object->changedParameter.target->logicalName, tmp3->byteArr->data, 6);
                    }
                    if ((ret = va_getByIndex(value->Arr, 2, &tmp3)) == DLMS_ERROR_CODE_OK)
                    {
                        object->changedParameter.attributeIndex = (unsigned char)var_toInteger(tmp3);
                        if ((ret = va_getByIndex(value->Arr, 3, &tmp3)) == DLMS_ERROR_CODE_OK)
                        {
                            ret = var_copy(&object->changedParameter.value, tmp3);
                        }
                    }
#else
                    object->changedParameter.type = type;
                    memcpy(object->changedParameter.logicalName, tmp3->byteArr->data, 6);
                    if ((ret = va_getByIndex(value->Arr, 2, &tmp3)) == DLMS_ERROR_CODE_OK)
                    {
                        object->changedParameter.attributeIndex = (unsigned char)var_toInteger(tmp3);
                        if ((ret = va_getByIndex(value->Arr, 3, &tmp3)) == DLMS_ERROR_CODE_OK)
                        {
                            ret = var_copy(&object->changedParameter.value, tmp3);
                        }
                    }
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                }
            }
        }
        break;
    }
    case 3:
    {
        /*Some meters are returning empty octet string here. */
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING && value->byteArr != NULL)
        {
            ret = var_init(&tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            ret = dlms_changeType2(value, DLMS_DATA_TYPE_DATETIME, &tmp2);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                return ret;
            }
            time_copy(&object->captureTime, tmp2.dateTime);
            var_clear(&tmp2);
        }
        else
        {
            time_clear(&object->captureTime);
        }
    }
    break;
    case 4:
    {
        if (!valid_monitor_list(value, 0))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        obj_clearParametersList(&object->parameters);
        if (value->vt == DLMS_DATA_TYPE_ARRAY && value->Arr != NULL)
        {
            gxTarget *it;
            gxObject *obj;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                ret = va_getByIndex(tmp->Arr, 0, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                type = (DLMS_OBJECT_TYPE)var_toInteger(tmp3);
                /*Get LN. */

                ret = va_getByIndex(tmp->Arr, 1, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    return ret;
                }
                obj = NULL;
                if ((ret = oa_findByLN(&settings->objects, type, tmp3->byteArr->data, &obj)) != 0)
                {
                    return ret;
                }
                if (obj == NULL)
                {
                    if ((ret = cosem_createObject(type, &obj)) != 0)
                    {
                        return ret;
                    }
                    oa_push(&settings->releasedObjects, obj);
                    memcpy(obj->logicalName, tmp3->byteArr->data, sizeof(obj->logicalName));
                }
                it = (gxTarget *)gxmalloc(sizeof(gxTarget));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                ret = va_getByIndex(tmp->Arr, 2, &tmp3);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->attributeIndex = (unsigned char)var_toInteger(tmp3);
                arr_push(&object->parameters, key_init(obj, it));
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
int cosem_setLlcSscsSetup(dlmsSettings *settings, gxLlcSscsSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    (void)settings;
    switch (index)
    {
    case 2:
        object->serviceNodeAddress = (uint16_t)var_toInteger(value);
        break;
    case 3:
        object->baseNodeAddress = (uint16_t)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_LLC_SSCS_SETUP */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS
int cosem_setPrimeNbOfdmPlcPhysicalLayerCounters(dlmsSettings *settings, gxPrimeNbOfdmPlcPhysicalLayerCounters *object,
                                                 unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    (void)settings;
    switch (index)
    {
    case 2:
        object->crcIncorrectCount = (uint16_t)var_toInteger(value);
        break;
    case 3:
        object->crcFailedCount = (uint16_t)var_toInteger(value);
        break;
    case 4:
        object->txDropCount = (uint16_t)var_toInteger(value);
        break;
    case 5:
        object->rxDropCount = (uint16_t)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_PHYSICAL_LAYER_COUNTERS */

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP
int cosem_setPrimeNbOfdmPlcMacSetup(dlmsSettings *settings, gxPrimeNbOfdmPlcMacSetup *object, unsigned char index,
                                    dlmsVARIANT *value)
{
    int ret = 0;
    (void)settings;
    switch (index)
    {
    case 2:
        object->macMinSwitchSearchTime = (unsigned char)var_toInteger(value);
        break;
    case 3:
        object->macMaxPromotionPdu = (unsigned char)var_toInteger(value);
        break;
    case 4:
        object->macPromotionPduTxPeriod = (unsigned char)var_toInteger(value);
        break;
    case 5:
        object->macBeaconsPerFrame = (unsigned char)var_toInteger(value);
        break;
    case 6:
        object->macScpMaxTxAttempts = (unsigned char)var_toInteger(value);
        break;
    case 7:
        object->macCtlReTxTimer = (unsigned char)var_toInteger(value);
        break;
    case 8:
        object->macMaxCtlReTx = (unsigned char)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}

#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS
int cosem_setPrimeNbOfdmPlcMacFunctionalParameters(dlmsSettings *settings,
                                                   gxPrimeNbOfdmPlcMacFunctionalParameters *object, unsigned char index,
                                                   dlmsVARIANT *value)
{
    int ret = 0;
    (void)settings;
    switch (index)
    {
    case 2:
        object->lnId = (short)var_toInteger(value);
        break;
    case 3:
        object->lsId = (unsigned char)var_toInteger(value);
        break;
    case 4:
        object->sId = (unsigned char)var_toInteger(value);
        break;
    case 5:
        object->sna.size = 0;
        ret = bb_set2(&object->sna, value->byteArr, 0, bb_size(value->byteArr));
        break;
    case 6:
        object->state = (DLMS_MAC_STATE)var_toInteger(value);
        break;
    case 7:
        object->scpLength = (short)var_toInteger(value);
        break;
    case 8:
        object->nodeHierarchyLevel = (unsigned char)var_toInteger(value);
        break;
    case 9:
        object->beaconSlotCount = (unsigned char)var_toInteger(value);
        break;
    case 10:
        object->beaconRxSlot = (unsigned char)var_toInteger(value);
        break;
    case 11:
        object->beaconTxSlot = (unsigned char)var_toInteger(value);
        break;
    case 12:
        object->beaconRxFrequency = (unsigned char)var_toInteger(value);
        break;
    case 13:
        object->beaconTxFrequency = (unsigned char)var_toInteger(value);
        break;
    case 14:
        object->capabilities = (DLMS_MAC_CAPABILITIES)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_FUNCTIONAL_PARAMETERS */
#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_COUNTERS
int cosem_setPrimeNbOfdmPlcMacCounters(dlmsSettings *settings, gxPrimeNbOfdmPlcMacCounters *object, unsigned char index,
                                       dlmsVARIANT *value)
{
    int ret = 0;
    (void)settings;
    switch (index)
    {
    case 2:
        object->txDataPktCount = var_toInteger(value);
        break;
    case 3:
        object->rxDataPktCount = var_toInteger(value);
        break;
    case 4:
        object->txCtrlPktCount = var_toInteger(value);
        break;
    case 5:
        object->rxCtrlPktCount = var_toInteger(value);
        break;
    case 6:
        object->csmaFailCount = var_toInteger(value);
        break;
    case 7:
        object->csmaChBusyCount = var_toInteger(value);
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
    int ret = 0;
    int pos;
    gxMacMulticastEntry *it;
    arr_clear(&object->multicastEntries);
    if (value->Arr != NULL)
    {
        dlmsVARIANT *tmp;
        dlmsVARIANT *tmp2;
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it = (gxMacMulticastEntry *)gxmalloc(sizeof(gxMacMulticastEntry));
            if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->id = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->members = (short)var_toInteger(tmp2);
            arr_push(&object->multicastEntries, it);
        }
    }
    return 0;
}

int cosem_setSwitchTable(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    int ret = 0;
    int pos;
    arr_empty(&object->switchTable);
    if (value->Arr != NULL)
    {
        dlmsVARIANT *it;
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            uint16_t *tmp;

            if ((ret = va_getByIndex(value->Arr, pos, &it)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            tmp = (uint16_t *)gxmalloc(sizeof(uint16_t));
            *tmp = (uint16_t)var_toInteger(it);
            arr_push(&object->switchTable, tmp);
        }
    }
    return 0;
}

int cosem_setDirectTable(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    int ret = 0;
    int pos;
    gxMacDirectTable *it;
    arr_clear(&object->directTable);
    if (value->Arr != NULL)
    {
        dlmsVARIANT *tmp;
        dlmsVARIANT *tmp2;
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it = (gxMacDirectTable *)gxmalloc(sizeof(gxMacDirectTable));
            if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->sourceSId = (short)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->sourceLnId = (short)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->sourceLcId = (short)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 3, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->destinationSId = (short)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 4, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->destinationLnId = (short)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 5, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->destinationLcId = (short)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 6, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if ((ret = bb_get(tmp2->byteArr, it->did, sizeof(it->did))) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            arr_push(&object->directTable, it);
        }
    }
    return 0;
}

int cosem_setAvailableSwitches(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    int ret = 0;
    int pos;
    gxMacAvailableSwitch *it;
    obj_clearAvailableSwitches(&object->availableSwitches);
    if (value->Arr != NULL)
    {
        dlmsVARIANT *tmp;
        dlmsVARIANT *tmp2;
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it = (gxMacAvailableSwitch *)gxmalloc(sizeof(gxMacAvailableSwitch));
            BYTE_BUFFER_INIT(&it->sna);
            if ((ret = bb_capacity(&it->sna, tmp2->byteArr->size)) != DLMS_ERROR_CODE_OK ||
                (ret = bb_set(&it->sna, tmp2->byteArr->data, tmp2->byteArr->size)) != DLMS_ERROR_CODE_OK)
            {
                gxfree(it);
                break;
            }
            if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                gxfree(it);
                break;
            }
            it->lsId = (short)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                gxfree(it);
                break;
            }
            it->level = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 3, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                gxfree(it);
                break;
            }
            it->rxLevel = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 4, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                gxfree(it);
                break;
            }
            it->rxSnr = (signed char)var_toInteger(tmp2);
            arr_push(&object->availableSwitches, it);
        }
    }
    return 0;
}

int cosem_setCommunications(gxPrimeNbOfdmPlcMacNetworkAdministrationData *object, dlmsVARIANT *value)
{
    int ret = 0;
    int pos;
    gxMacPhyCommunication *it;
    arr_clear(&object->communications);
    if (value->Arr != NULL)
    {
        dlmsVARIANT *tmp;
        dlmsVARIANT *tmp2;
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            ret = va_getByIndex(value->Arr, pos, &tmp);
            if (ret != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it = (gxMacPhyCommunication *)gxmalloc(sizeof(gxMacPhyCommunication));
            if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if ((ret = bb_get(tmp2->byteArr, it->eui, sizeof(it->eui))) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->txPower = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 2, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->txCoding = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 3, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->rxCoding = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 4, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->rxLvl = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 5, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->snr = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 6, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->txPowerModified = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 7, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->txCodingModified = (signed char)var_toInteger(tmp2);
            if ((ret = va_getByIndex(tmp->Arr, 8, &tmp2)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            it->rxCodingModified = (signed char)var_toInteger(tmp2);
            arr_push(&object->communications, it);
        }
    }
    return 0;
}

int cosem_setPrimeNbOfdmPlcMacNetworkAdministrationData(dlmsSettings *settings,
                                                        gxPrimeNbOfdmPlcMacNetworkAdministrationData *object,
                                                        unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
int cosem_setPrimeNbOfdmPlcApplicationsIdentification(dlmsSettings *settings,
                                                      gxPrimeNbOfdmPlcApplicationsIdentification *object,
                                                      unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    (void)settings;
    switch (index)
    {
    case 2:
    {
        bb_clear(&object->firmwareVersion);
        bb_set2(&object->firmwareVersion, value->byteArr, 0, bb_size(value->byteArr));
    }
    break;
    case 3:
        object->vendorId = (uint16_t)var_toInteger(value);
        break;
    case 4:
        object->productId = (uint16_t)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_APPLICATIONS_IDENTIFICATION */

#ifndef DLMS_IGNORE_ARBITRATOR
int cosem_setArbitrator(dlmsSettings *settings, gxArbitrator *object, unsigned char index, dlmsVARIANT *value)
{
    int pos, ret = 0;
    gxActionItem *it;
    bitArray *ba;
    dlmsVARIANT *tmp, *tmp2;
    switch (index)
    {
    case 2:
    {
        arr_clear(&object->actions);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                it = (gxActionItem *)gxmalloc(sizeof(gxActionItem));
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                it->script = NULL;
#else
                memset(it->logicalName, 0, 6);
#endif
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK ||
                    (ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (!validateLogicalName(tmp2))
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                    break;
                }
#ifndef DLMS_IGNORE_OBJECT_POINTERS
                if ((ret = oa_findByLN(&settings->objects, DLMS_OBJECT_TYPE_SCRIPT_TABLE, tmp2->byteArr->data,
                                       (gxObject **)&it->script)) != 0)
                {
                    break;
                }
                if (it->script == NULL)
                {
                    if ((ret = cosem_createObject(DLMS_OBJECT_TYPE_SCRIPT_TABLE, (gxObject **)&it->script)) != 0)
                    {
                        return ret;
                    }
                    memcpy(it->script->base.logicalName, tmp2->byteArr->data, 6);
                    /*Add object to released objects list. */
                    ret = oa_push(&settings->releasedObjects, &it->script->base);
                    if (ret != DLMS_ERROR_CODE_OK)
                    {
                        return ret;
                    }
                }
#else
                memcpy(it->logicalName, tmp2->byteArr->data, 6);
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->scriptSelector = (uint16_t)var_toInteger(tmp2);
                arr_push(&object->actions, it);
            }
        }
    }
    break;
    case 3:
    {
        obj_clearBitArrayList(&object->permissionsTable);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                ba = (bitArray *)gxmalloc(sizeof(bitArray));
                ba_init(ba);
                if ((ba_copy(ba, tmp->bitArr->data, tmp->bitArr->size)) != 0)
                {
                    break;
                }
                arr_push(&object->permissionsTable, ba);
            }
        }
    }
    break;
    case 4:
    {
        arr_clear(&object->weightingsTable);
        if (value->Arr != NULL)
        {
            dlmsVARIANT *tmp2;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                ret = va_getByIndex(value->Arr, pos, &tmp);
                if (ret != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                tmp2 = (dlmsVARIANT *)gxmalloc(sizeof(dlmsVARIANT));
                var_init(tmp2);
                ret = var_copy(tmp2, tmp);
                if (ret != 0)
                {
                    break;
                }
                arr_push(&object->weightingsTable, tmp2);
            }
        }
    }
    break;
    case 5:
    {
        obj_clearBitArrayList(&object->mostRecentRequestsTable);
        if (value->Arr != NULL)
        {
            bitArray *it;
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (bitArray *)gxmalloc(sizeof(bitArray));
                ba_init(it);
                if ((ba_copy(it, tmp->bitArr->data, tmp->bitArr->size)) != 0)
                {
                    break;
                }
                arr_push(&object->mostRecentRequestsTable, it);
            }
        }
    }
    break;
    case 6:
        object->lastOutcome = (unsigned char)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_ARBITRATOR */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
int cosem_setIec8802LlcType1Setup(dlmsSettings *settings, gxIec8802LlcType1Setup *object, unsigned char index,
                                  dlmsVARIANT *value)
{
    int ret = DLMS_ERROR_CODE_OK;
    (void)settings;
    switch (index)
    {
    case 2:
        object->maximumOctetsUiPdu = (uint16_t)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP
int cosem_setIec8802LlcType2Setup(dlmsSettings *settings, gxIec8802LlcType2Setup *object, unsigned char index,
                                  dlmsVARIANT *value)
{
    int ret = DLMS_ERROR_CODE_OK;
    (void)settings;
    switch (index)
    {
    case 2:
        object->transmitWindowSizeK = (unsigned char)var_toInteger(value);
        break;
    case 3:
        object->transmitWindowSizeRW = (unsigned char)var_toInteger(value);
        break;
    case 4:
        object->maximumOctetsPdu = (uint16_t)var_toInteger(value);
        break;
    case 5:
        object->maximumNumberTransmissions = (unsigned char)var_toInteger(value);
        break;
    case 6:
        object->acknowledgementTimer = (uint16_t)var_toInteger(value);
        break;
    case 7:
        object->bitTimer = (uint16_t)var_toInteger(value);
        break;
    case 8:
        object->rejectTimer = (uint16_t)var_toInteger(value);
        break;
    case 9:
        object->busyStateTimer = (uint16_t)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE2_SETUP */
#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP
int cosem_setIec8802LlcType3Setup(dlmsSettings *settings, gxIec8802LlcType3Setup *object, unsigned char index,
                                  dlmsVARIANT *value)
{
    int ret = DLMS_ERROR_CODE_OK;
    (void)settings;
    switch (index)
    {
    case 2:
        object->maximumOctetsACnPdu = (uint16_t)var_toInteger(value);
        break;
    case 3:
        object->maximumTransmissions = (unsigned char)var_toInteger(value);
        break;
    case 4:
        object->acknowledgementTime = (uint16_t)var_toInteger(value);
        break;
    case 5:
        object->receiveLifetime = (uint16_t)var_toInteger(value);
        break;
    case 6:
        object->transmitLifetime = (uint16_t)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE3_SETUP */
#ifndef DLMS_IGNORE_SFSK_ACTIVE_INITIATOR
int cosem_setSFSKActiveInitiator(dlmsSettings *settings, gxSFSKActiveInitiator *object, unsigned char index,
                                 dlmsVARIANT *value)
{
    int ret = 0;
    dlmsVARIANT *tmp;
    (void)settings;
    switch (index)
    {
    case 2:
        if (value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            bb_clear(&object->systemTitle);
            if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            if (tmp->byteArr != NULL)
            {
                if ((ret = bb_set(&object->systemTitle, tmp->byteArr->data, bb_size(tmp->byteArr))) != 0)
                {
                    break;
                }
            }
            if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            object->macAddress = (uint16_t)var_toInteger(tmp);
            if ((ret = va_getByIndex(value->Arr, 2, &tmp)) != DLMS_ERROR_CODE_OK)
            {
                break;
            }
            object->lSapSelector = (unsigned char)var_toInteger(tmp);
        }
        else
        {
            bb_clear(&object->systemTitle);
            object->macAddress = 0;
            object->lSapSelector = 0;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_ACTIVE_INITIATOR */
#ifndef DLMS_IGNORE_SFSK_MAC_COUNTERS
int cosem_setFSKMacCounters(dlmsSettings *settings, gxFSKMacCounters *object, unsigned char index, dlmsVARIANT *value)
{
    int pos, ret = DLMS_ERROR_CODE_OK;
    gxUint16PairUint32 *it;
    dlmsVARIANT *tmp, *tmp2;
    (void)settings;
    switch (index)
    {
    case 2:
    {
        arr_clear(&object->synchronizationRegister);
        if (value->vt == DLMS_DATA_TYPE_ARRAY)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxUint16PairUint32 *)gxmalloc(sizeof(gxUint16PairUint32));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->first = (uint16_t)var_toInteger(tmp2);
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->second = var_toInteger(tmp2);
                arr_push(&object->synchronizationRegister, it);
            }
        }
    }
    break;
    case 3:
    {
        if (value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            if ((ret = va_getByIndex(value->Arr, 0, &tmp)) == DLMS_ERROR_CODE_OK)
            {
                object->physicalLayerDesynchronization = var_toInteger(tmp);
                if ((ret = va_getByIndex(value->Arr, 1, &tmp)) == DLMS_ERROR_CODE_OK)
                {
                    object->timeOutNotAddressedDesynchronization = var_toInteger(tmp);
                    if ((ret = va_getByIndex(value->Arr, 2, &tmp)) == DLMS_ERROR_CODE_OK)
                    {
                        object->timeOutFrameNotOkDesynchronization = var_toInteger(tmp);
                        if ((ret = va_getByIndex(value->Arr, 3, &tmp)) == DLMS_ERROR_CODE_OK)
                        {
                            object->writeRequestDesynchronization = var_toInteger(tmp);
                            if ((ret = va_getByIndex(value->Arr, 4, &tmp)) == DLMS_ERROR_CODE_OK)
                            {
                                object->wrongInitiatorDesynchronization = var_toInteger(tmp);
                            }
                        }
                    }
                }
            }
        }
        else
        {
            object->physicalLayerDesynchronization = 0;
            object->timeOutNotAddressedDesynchronization = 0;
            object->timeOutFrameNotOkDesynchronization = 0;
            object->writeRequestDesynchronization = 0;
            object->wrongInitiatorDesynchronization = 0;
        }
    }
    break;
    case 4:
    {
        arr_clear(&object->broadcastFramesCounter);
        if (value->vt == DLMS_DATA_TYPE_ARRAY)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxUint16PairUint32 *)gxmalloc(sizeof(gxUint16PairUint32));
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->first = (uint16_t)var_toInteger(tmp2);
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it->second = var_toInteger(tmp2);
                arr_push(&object->broadcastFramesCounter, it);
            }
        }
    }
    break;
    case 5:
        object->repetitionsCounter = var_toInteger(value);
        break;
    case 6:
        object->transmissionsCounter = var_toInteger(value);
        break;
    case 7:
        object->crcOkFramesCounter = var_toInteger(value);
        break;
    case 8:
        object->crcNOkFramesCounter = var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_MAC_COUNTERS */
#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
int cosem_setSFSKMacSynchronizationTimeouts(dlmsSettings *settings, gxSFSKMacSynchronizationTimeouts *object,
                                            unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    (void)settings;
    switch (index)
    {
    case 2:
        object->searchInitiatorTimeout = (uint16_t)var_toInteger(value);
        break;
    case 3:
        object->synchronizationConfirmationTimeout = (uint16_t)var_toInteger(value);
        break;
    case 4:
        object->timeOutNotAddressed = (uint16_t)var_toInteger(value);
        break;
    case 5:
        object->timeOutFrameNotOK = (uint16_t)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */
#ifndef DLMS_IGNORE_SFSK_PHY_MAC_SETUP
int cosem_setSFSKPhyMacSetUp(dlmsSettings *settings, gxSFSKPhyMacSetUp *object, unsigned char index, dlmsVARIANT *value)
{
    int pos, ret = 0;
    dlmsVARIANT *it;
    (void)settings;
    switch (index)
    {
    case 2:
        object->initiatorElectricalPhase = (DLMS_INITIATOR_ELECTRICAL_PHASE)var_toInteger(value);
        break;
    case 3:
        object->deltaElectricalPhase = (DLMS_DELTA_ELECTRICAL_PHASE)var_toInteger(value);
        break;
    case 4:
        object->maxReceivingGain = (unsigned char)var_toInteger(value);
        break;
    case 5:
        object->maxTransmittingGain = (unsigned char)var_toInteger(value);
        break;
    case 6:
        object->searchInitiatorThreshold = (unsigned char)var_toInteger(value);
        break;
    case 7:
    {
        if (value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            if ((ret = va_getByIndex(value->Arr, 0, &it)) == DLMS_ERROR_CODE_OK)
            {
                object->markFrequency = var_toInteger(it);
                if ((ret = va_getByIndex(value->Arr, 1, &it)) == DLMS_ERROR_CODE_OK)
                {
                    object->spaceFrequency = var_toInteger(it);
                }
            }
        }
        else
        {
            object->markFrequency = 0;
            object->spaceFrequency = 0;
        }
        break;
    }
    case 8:
        object->macAddress = (uint16_t)var_toInteger(value);
        break;
    case 9:
    {
        arr_clear(&object->macGroupAddresses);
        if (value->vt == DLMS_DATA_TYPE_ARRAY)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                uint16_t *v;

                if ((ret = va_getByIndex(value->Arr, pos, &it)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                v = gxmalloc(sizeof(uint16_t));
                *v = (uint16_t)var_toInteger(it);
                arr_push(&object->macGroupAddresses, v);
            }
        }
        break;
    }
    case 10:
        object->repeater = (DLMS_REPEATER)var_toInteger(value);
        break;
    case 11:
        object->repeaterStatus = value->boolVal;
        break;
    case 12:
        object->minDeltaCredit = (unsigned char)var_toInteger(value);
        break;
    case 13:
        object->initiatorMacAddress = (uint16_t)var_toInteger(value);
        break;
    case 14:
        object->synchronizationLocked = (unsigned char)var_toInteger(value);
        break;
    case 15:
        object->transmissionSpeed = (DLMS_BAUD_RATE)var_toInteger(value);
        break;
    default:
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        break;
    }
    return ret;
}
#endif /*DLMS_IGNORE_SFSK_PHY_MAC_SETUP */

#ifndef DLMS_IGNORE_SFSK_REPORTING_SYSTEM_LIST
int cosem_setSFSKReportingSystemList(dlmsSettings *settings, gxSFSKReportingSystemList *object, unsigned char index,
                                     dlmsVARIANT *value)
{
    int pos, ret = 0;
    dlmsVARIANT *tmp;
    gxByteBuffer *it;
    (void)settings;
    if (index == 2)
    {
        obj_clearByteBufferList(&object->reportingSystemList);
        if (value->vt == DLMS_DATA_TYPE_ARRAY)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                it = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
                BYTE_BUFFER_INIT(it);
                bb_set(it, tmp->byteArr->data, tmp->byteArr->size);
                if (it == NULL)
                {
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                arr_push(&object->reportingSystemList, it);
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
int cosem_setLteMonitoring(dlmsSettings *settings, gxLteMonitoring *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    dlmsVARIANT *it;
    (void)settings;
    if (index == 2 && object->base.version == 0)
    {
        dlmsVARIANT *fields[5];
        unsigned char pos;
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE || !value->Arr || value->Arr->size != 5)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        for (pos = 0; pos != 5; ++pos)
        {
            if ((ret = va_getByIndex(value->Arr, pos, &fields[pos])) != 0) return ret;
        }
        object->networkParameters.t3402 = var_toInteger(fields[0]);
        object->networkParameters.t3412 = var_toInteger(fields[1]);
        object->qualityOfService.signalQuality = var_toInteger(fields[2]);
        object->qualityOfService.signalLevel = var_toInteger(fields[3]);
        object->networkParameters.qRxlevMin = var_toInteger(fields[4]);
        return 0;
    }
    if (index == 2)
    {
        if (value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            if ((ret = va_getByIndex(value->Arr, 0, &it)) == DLMS_ERROR_CODE_OK)
            {
                object->networkParameters.t3402 = var_toInteger(it);
                if ((ret = va_getByIndex(value->Arr, 1, &it)) == DLMS_ERROR_CODE_OK)
                {
                    object->networkParameters.t3412 = var_toInteger(it);
                    if ((ret = va_getByIndex(value->Arr, 2, &it)) == DLMS_ERROR_CODE_OK)
                    {
                        object->networkParameters.t3412ext2 = var_toInteger(it);
                        if ((ret = va_getByIndex(value->Arr, 3, &it)) == DLMS_ERROR_CODE_OK)
                        {
                            object->networkParameters.t3324 = var_toInteger(it);
                            if ((ret = va_getByIndex(value->Arr, 4, &it)) == DLMS_ERROR_CODE_OK)
                            {
                                object->networkParameters.teDRX = var_toInteger(it);
                                if ((ret = va_getByIndex(value->Arr, 5, &it)) == DLMS_ERROR_CODE_OK)
                                {
                                    object->networkParameters.tPTW = var_toInteger(it);
                                    if ((ret = va_getByIndex(value->Arr, 6, &it)) == DLMS_ERROR_CODE_OK)
                                    {
                                        object->networkParameters.qRxlevMin = var_toInteger(it);
                                        if ((ret = va_getByIndex(value->Arr, 7, &it)) == DLMS_ERROR_CODE_OK)
                                        {
                                            object->networkParameters.qRxlevMinCE = var_toInteger(it);
                                            if ((ret = va_getByIndex(value->Arr, 8, &it)) == DLMS_ERROR_CODE_OK)
                                            {
                                                object->networkParameters.qRxLevMinCE1 = var_toInteger(it);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        else
        {
            object->networkParameters.t3402 = 0;
            object->networkParameters.t3412 = 0;
            object->networkParameters.t3412ext2 = 0;
            object->networkParameters.t3324 = 0;
            object->networkParameters.teDRX = 0;
            object->networkParameters.tPTW = 0;
            object->networkParameters.qRxlevMin = 0;
            object->networkParameters.qRxlevMinCE = 0;
            object->networkParameters.qRxLevMinCE1 = 0;
        }
    }
    else if (index == 3)
    {
        if (value->vt == DLMS_DATA_TYPE_STRUCTURE)
        {
            if ((ret = va_getByIndex(value->Arr, 0, &it)) == DLMS_ERROR_CODE_OK)
            {
                object->qualityOfService.signalQuality = var_toInteger(it);
                if ((ret = va_getByIndex(value->Arr, 1, &it)) == DLMS_ERROR_CODE_OK)
                {
                    object->qualityOfService.signalLevel = var_toInteger(it);
                    if ((ret = va_getByIndex(value->Arr, 2, &it)) == DLMS_ERROR_CODE_OK)
                    {
                        object->qualityOfService.signalToNoiseRatio = var_toInteger(it);
                        if ((ret = va_getByIndex(value->Arr, 3, &it)) == DLMS_ERROR_CODE_OK)
                        {
                            object->qualityOfService.coverageEnhancement =
                                (DLMS_LTE_COVERAGE_ENHANCEMENT)var_toInteger(it);
                        }
                    }
                }
            }
        }
        else
        {
            object->qualityOfService.signalQuality = 0;
            object->qualityOfService.signalLevel = 0;
            object->qualityOfService.signalToNoiseRatio = 0;
            object->qualityOfService.coverageEnhancement = DLMS_LTE_COVERAGE_ENHANCEMENT_LEVEL0;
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
    int ret = 0;
    uint16_t pos;
    gxKey3 *k;
    dlmsVARIANT *tmp, *tmp2;
    if (index == 2)
    {
        object->activated = var_toInteger(value);
    }
    else if (index == 3)
    {
        if ((ret = bb_clear(&object->serverAddress)) == 0 && bb_size(value->byteArr) != 0)
        {
            ret = bb_set(&object->serverAddress, value->byteArr->data, bb_size(value->byteArr));
        }
    }
    else if (index == 4)
    {
        object->port = var_toInteger(value);
    }
    else if (index == 5)
    {
        object->authentication = (DLMS_NTP_AUTHENTICATION_METHOD)var_toInteger(value);
    }
    else if (index == 6)
    {
        obj_clearNtpSetupKeys(&object->keys);
        if (value->Arr != NULL)
        {
            for (pos = 0; pos != value->Arr->size; ++pos)
            {
                if ((ret = va_getByIndex(value->Arr, pos, &tmp)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp->vt != DLMS_DATA_TYPE_STRUCTURE)
                {
                    ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    break;
                }
                if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    break;
                }
                if (tmp2->vt != DLMS_DATA_TYPE_UINT32)
                {
                    ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    break;
                }
                k = (gxKey3 *)gxmalloc(sizeof(gxKey3));
                k->key = tmp2->ulVal;
                if ((ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != DLMS_ERROR_CODE_OK)
                {
                    gxfree(k);
                    break;
                }
                if (tmp2->vt != DLMS_DATA_TYPE_OCTET_STRING)
                {
                    gxfree(k);
                    ret = DLMS_ERROR_CODE_INCONSISTENT_CLASS_OR_OBJECT;
                    break;
                }
                k->value = (gxByteBuffer *)gxmalloc(sizeof(gxByteBuffer));
                if (k->value == NULL)
                {
                    gxfree(k);
                    ret = DLMS_ERROR_CODE_OUTOFMEMORY;
                    break;
                }
                BYTE_BUFFER_INIT((gxByteBuffer *)k->value);
                bb_set(k->value, tmp2->byteArr->data, tmp2->byteArr->size);
                if ((ret = arr_push(&object->keys, k)) != 0)
                {
                    gxfree(k);
                    break;
                }
            }
        }
    }
    else if (index == 7)
    {
        if ((ret = bb_clear(&object->clientKey)) == 0 && bb_size(value->byteArr) != 0)
        {
            ret = bb_set(&object->clientKey, value->byteArr->data, bb_size(value->byteArr));
        }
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

int updateIntervals(gxInterval *interval, variantArray *value)
{
    int ret;
    dlmsVARIANT *tmp;
    if (value->size != 5)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = va_getByIndex(value, 0, &tmp)) != 0 || (ret = updateInterval(interval, tmp->bVal)) != 0 ||
        (ret = va_getByIndex(value, 1, &tmp)) != 0 || (ret = updateInterval(interval + 1, tmp->bVal)) != 0 ||
        (ret = va_getByIndex(value, 2, &tmp)) != 0 || (ret = updateInterval(interval + 2, tmp->bVal)) != 0 ||
        (ret = va_getByIndex(value, 3, &tmp)) != 0 || (ret = updateInterval(interval + 3, tmp->bVal)) != 0 ||
        (ret = va_getByIndex(value, 4, &tmp)) != 0 || (ret = updateInterval(interval + 4, tmp->bVal)) != 0)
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
            (ret = updateIntervals(season->workingDayIntervals, tmp->Arr)) != 0 ||
            (ret = va_getByIndex(value, 3, &tmp)) != 0 ||
            (ret = updateIntervals(season->saturdayIntervals, tmp->Arr)) != 0 ||
            (ret = va_getByIndex(value, 4, &tmp)) != 0 ||
            (ret = updateIntervals(season->holidayIntervals, tmp->Arr)) != 0)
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

int cosem_setTariffPlan(gxTariffPlan *object, unsigned char index, dlmsVARIANT *value)
{
    dlmsVARIANT tmp3;
    dlmsVARIANT *tmp, *tmp2;
    int ret = 0, pos;
    gxtime clock;
    switch (index)
    {
    case 2:
        if (value->vt == DLMS_DATA_TYPE_OCTET_STRING)
        {
            bb_clear(&object->calendarName);
            if (value->strVal != NULL)
            {
                ret = bb_set(&object->calendarName, value->byteArr->data, value->byteArr->size);
            }
        }
        else
        {
            bb_clear(&object->calendarName);
            if (value->strVal != NULL)
            {
                ret = bb_set(&object->calendarName, value->strVal->data, value->strVal->size);
            }
        }
        break;
    case 3:
        object->enabled = value->boolVal;
        break;
    case 4:
    {
        if (value->Arr->size == 4)
        {
            if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != 0)
            {
                return ret;
            }
            object->plan.defaultTariffBand = tmp->bVal;
            if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != 0)
            {
                return ret;
            }
            if ((ret = va_getByIndex(tmp->Arr, 0, &tmp2)) != 0 ||
                (ret = updateSeason(&object->plan.winterSeason, tmp2->Arr)) != 0 ||
                (ret = va_getByIndex(tmp->Arr, 1, &tmp2)) != 0 ||
                (ret = updateSeason(&object->plan.summerSeason, tmp2->Arr)) != 0)
            {
                return ret;
            }
            ba_clear(&object->plan.weeklyActivation);
            if ((ret = va_getByIndex(value->Arr, 2, &tmp)) != 0 ||
                (ret = ba_copy(&object->plan.weeklyActivation, tmp->bitArr->data, tmp->bitArr->size)) != 0)
            {
                return ret;
            }
            if ((ret = va_getByIndex(value->Arr, 3, &tmp)) != 0)
            {
                return ret;
            }
            va_clear(&object->plan.specialDays);
            if ((ret = va_capacity(&object->plan.specialDays, tmp->Arr->size)) != 0)
            {
                return ret;
            }
            for (pos = 0; pos != tmp->Arr->size; ++pos)
            {
                dlmsVARIANT *day;
                if ((ret = va_getByIndex(tmp->Arr, pos, &tmp2)) != 0)
                {
                    return ret;
                }
                day = (dlmsVARIANT *)gxmalloc(sizeof(dlmsVARIANT));
                if (day == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                var_init(day);
                if ((ret = var_copy(day, tmp2)) != 0 ||
                    (ret = va_push(&object->plan.specialDays, day)) != 0)
                {
                    var_clear(day);
                    gxfree(day);
                    break;
                }
            }
        }
        break;
    }
    case 5:
    {
        if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != 0)
        {
            return ret;
        }
        var_init(&tmp3);
        if ((ret = dlms_changeType2(tmp, DLMS_DATA_TYPE_TIME, &tmp3)) != 0)
        {
            return ret;
        }
        clock = *tmp3.dateTime;
        var_clear(&tmp3);
        if ((ret = va_getByIndex(value->Arr, 1, &tmp2)) != 0 ||
            (ret = dlms_changeType2(tmp2, DLMS_DATA_TYPE_DATE, &tmp3)) != 0)
        {
            var_clear(&tmp3);
            return ret;
        }
        object->activationOctets = tmp->vt == DLMS_DATA_TYPE_OCTET_STRING &&
                                  tmp2->vt == DLMS_DATA_TYPE_OCTET_STRING;
        object->activationTime = *tmp3.dateTime;
        var_clear(&tmp3);
        time_clearTime(&object->activationTime);
        object->activationTime.skip &= ~(DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MS);
        object->activationTime.skip |= clock.skip & (DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MS);
        object->activationTime.millisecond = clock.millisecond;
#ifdef DLMS_USE_EPOCH_TIME
        object->activationTime.value += clock.value % 86400;
#else
        object->activationTime.value.tm_hour = clock.value.tm_hour;
        object->activationTime.value.tm_min = clock.value.tm_min;
        object->activationTime.value.tm_sec = clock.value.tm_sec;
#endif
    }
    break;
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    return DLMS_ERROR_CODE_OK;
}
#endif /*DLMS_ITALIAN_STANDARD */

#ifndef DLMS_IGNORE_COAP_SETUP
int cosem_setCoAPSetup(gxCoAPSetup *object, unsigned char index, dlmsVARIANT *value)
{
    switch (index)
    {
    case 2:
        if (!validateLogicalName(value))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        memcpy(object->udpReference, value->byteArr->data, 6);
        return 0;
    case 3:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->ackTimeout = (uint16_t)var_toInteger(value);
        return 0;
    case 4:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->ackRandomFactor = (uint16_t)var_toInteger(value);
        return 0;
    case 5:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->maxRetransmit = (uint16_t)var_toInteger(value);
        return 0;
    case 6:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->nStart = (uint16_t)var_toInteger(value);
        return 0;
    case 7:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->delayAckTimeout = (uint16_t)var_toInteger(value);
        return 0;
    case 8:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->exponentialBackOff = (uint16_t)var_toInteger(value);
        return 0;
    case 9:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->probingRate = (uint16_t)var_toInteger(value);
        return 0;
    case 10:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->byteArr == NULL)
        {
            return bb_clear(&object->coAPUriPath);
        }
        bb_clear(&object->coAPUriPath);
        return bb_set(&object->coAPUriPath, value->byteArr->data, value->byteArr->size);
    case 11:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 255)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->transportMode = (unsigned char)var_toInteger(value);
        return 0;
    case 12:
        return var_copy(&object->wrapperVersion, value);
    case 13:
        if (var_toInteger(value) < 0 || var_toInteger(value) > 255)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->tokenLength = (unsigned char)var_toInteger(value);
        return 0;
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif
#ifndef DLMS_IGNORE_COAP_DIAGNOSTIC
int cosem_setCoAPDiagnostic(gxCoAPDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    dlmsVARIANT *tmp;
    gxCoAPDiagnostic parsed = *object;
    switch (index)
    {
    case 2:
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL || value->Arr->size != 10)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.tx = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.rx = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 2, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.txResend = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 3, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.txReset = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 4, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.rxReset = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 5, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.txAck = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 6, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.rxAck = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 7, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.rxDrop = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 8, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.txNonPiggybacked = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 9, &tmp)) != 0)
        {
            return ret;
        }
        parsed.messagesCounter.maxRtxExceeded = (uint32_t)var_toInteger(tmp);
        *object = parsed;
        return 0;
    case 3:
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL || value->Arr->size != 8)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.rxRequests = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.txRequests = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 2, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.rxResponse = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 3, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.txResponse = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 4, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.txClientError = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 5, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.rxClientError = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 6, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.txServerError = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 7, &tmp)) != 0)
        {
            return ret;
        }
        parsed.requestResponseCounter.rxServerError = (uint32_t)var_toInteger(tmp);
        *object = parsed;
        return 0;
    case 4:
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL || value->Arr->size != 3)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = va_getByIndex(value->Arr, 0, &tmp)) != 0)
        {
            return ret;
        }
        parsed.btCounter.blockWiseTransferStarted = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != 0)
        {
            return ret;
        }
        parsed.btCounter.blockWiseTransferCompleted = (uint32_t)var_toInteger(tmp);
        if ((ret = va_getByIndex(value->Arr, 2, &tmp)) != 0)
        {
            return ret;
        }
        parsed.btCounter.blockWiseTransferTimeout = (uint32_t)var_toInteger(tmp);
        *object = parsed;
        return 0;
    case 5:
        if (value->vt != DLMS_DATA_TYPE_STRUCTURE || value->Arr == NULL || value->Arr->size != 2)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = va_getByIndex(value->Arr, 1, &tmp)) != 0 || tmp->vt != DLMS_DATA_TYPE_DATETIME ||
            tmp->dateTime == NULL)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        parsed.captureTime.timeStamp = *tmp->dateTime;
        if ((ret = va_getByIndex(value->Arr, 0, &tmp)) == 0)
        {
            parsed.captureTime.attributeId = (unsigned char)var_toInteger(tmp);
        }
        if (ret == 0)
        {
            *object = parsed;
        }
        return ret;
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
        if (var_toInteger(value) < 0 || var_toInteger(value) > 65535)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        object->serverPort = (uint16_t)var_toInteger(value);
        return 0;
    case 3:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->byteArr == NULL)
        {
            return bb_clear(&object->userName);
        }
        bb_clear(&object->userName);
        return bb_set(&object->userName, value->byteArr->data, value->byteArr->size);
    case 4:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->byteArr == NULL)
        {
            return bb_clear(&object->loginPassword);
        }
        bb_clear(&object->loginPassword);
        return bb_set(&object->loginPassword, value->byteArr->data, value->byteArr->size);
    case 5:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->byteArr == NULL)
        {
            return bb_clear(&object->serverAddress);
        }
        bb_clear(&object->serverAddress);
        return bb_set(&object->serverAddress, value->byteArr->data, value->byteArr->size);
    case 6:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value->byteArr == NULL)
        {
            return bb_clear(&object->senderAddress);
        }
        bb_clear(&object->senderAddress);
        return bb_set(&object->senderAddress, value->byteArr->data, value->byteArr->size);
    default:
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
}

#endif

#if defined(DLMS_COSEM_EXACT_DATA_TYPES)
#if !defined(DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION) || !defined(DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP) ||        \
    !defined(DLMS_IGNORE_ISO_IEC_14908_STATUS) || !defined(DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC) ||                    \
    !defined(DLMS_IGNORE_HS_PLC_MAC_SETUP) || !defined(DLMS_IGNORE_HS_PLC_CPAS_SETUP) ||                               \
    !defined(DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP) || !defined(DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP) ||                      \
    !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS) || !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP) ||   \
    !defined(DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP)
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
#endif
#if !defined(DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION) || !defined(DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP) ||        \
    !defined(DLMS_IGNORE_ISO_IEC_14908_STATUS) || !defined(DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC) ||                    \
    !defined(DLMS_IGNORE_HS_PLC_MAC_SETUP) || !defined(DLMS_IGNORE_HS_PLC_CPAS_SETUP) ||                               \
    !defined(DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP) || !defined(DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP) ||                      \
    !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS) || !defined(DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP) ||   \
    !defined(DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP)
static int plc_number(dlmsVARIANT *value, uint64_t maximum, uint64_t *result)
{
    uint64_t number;
    int64_t signedNumber;
    switch (value->vt & ~DLMS_DATA_TYPE_BYREF)
    {
    case DLMS_DATA_TYPE_UINT64:
        number = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pullVal : value->ullVal;
        break;
    case DLMS_DATA_TYPE_UINT32:
        number = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pulVal : value->ulVal;
        break;
    case DLMS_DATA_TYPE_UINT16:
        number = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->puiVal : value->uiVal;
        break;
    case DLMS_DATA_TYPE_UINT8:
    case DLMS_DATA_TYPE_ENUM:
        number = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pbVal : value->bVal;
        break;
    case DLMS_DATA_TYPE_BOOLEAN:
        number = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pboolVal : value->boolVal;
        break;
    case DLMS_DATA_TYPE_INT64:
        signedNumber = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pllVal : value->llVal;
        if (signedNumber < 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        number = (uint64_t)signedNumber;
        break;
    case DLMS_DATA_TYPE_INT32:
        signedNumber = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->plVal : value->lVal;
        if (signedNumber < 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        number = (uint64_t)signedNumber;
        break;
    case DLMS_DATA_TYPE_INT16:
        signedNumber = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->piVal : value->iVal;
        if (signedNumber < 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        number = (uint64_t)signedNumber;
        break;
    case DLMS_DATA_TYPE_INT8:
        signedNumber = (value->vt & DLMS_DATA_TYPE_BYREF) ? *value->pcVal : value->cVal;
        if (signedNumber < 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        number = (uint64_t)signedNumber;
        break;
    default:
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    if (number > maximum)
    {
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
    *result = number;
    return 0;
}
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908Identification(gxIsoIec14908Identification *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (6))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->nodeId = (unsigned char)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->subnetId = (unsigned char)number;
        }
        break;
    case 4:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        if (value->byteArr == NULL)
        {
            bb_empty(&object->domainId);
            break;
        }
        /* Defaults use internal storage. Malloc builds may replace it with a longer value. */
        if (value->byteArr->size > bb_getCapacity(&object->domainId) &&
            object->domainId.data == object->domainIdStorage)
        {
            gxByteBuffer replacement;
            BYTE_BUFFER_INIT(&replacement);
            ret = bb_set(&replacement, value->byteArr->data, value->byteArr->size);
            if (!ret)
            {
                object->domainId = replacement;
            }
            else
            {
                bb_clear(&replacement);
            }
        }
        else
        {
            bb_empty(&object->domainId);
            ret = bb_set(&object->domainId, value->byteArr->data, value->byteArr->size);
        }
        break;
    case 5:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        if (value->byteArr == NULL)
        {
            bb_empty(&object->programId);
            break;
        }
        /* Defaults use internal storage. Malloc builds may replace it with a longer value. */
        if (value->byteArr->size > bb_getCapacity(&object->programId) &&
            object->programId.data == object->programIdStorage)
        {
            gxByteBuffer replacement;
            BYTE_BUFFER_INIT(&replacement);
            ret = bb_set(&replacement, value->byteArr->data, value->byteArr->size);
            if (!ret)
            {
                object->programId = replacement;
            }
            else
            {
                bb_clear(&replacement);
            }
        }
        else
        {
            bb_empty(&object->programId);
            ret = bb_set(&object->programId, value->byteArr->data, value->byteArr->size);
        }
        break;
    case 6:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        if (value->byteArr == NULL)
        {
            bb_empty(&object->uniqueNodeId);
            break;
        }
        /* Defaults use internal storage. Malloc builds may replace it with a longer value. */
        if (value->byteArr->size > bb_getCapacity(&object->uniqueNodeId) &&
            object->uniqueNodeId.data == object->uniqueNodeIdStorage)
        {
            gxByteBuffer replacement;
            BYTE_BUFFER_INIT(&replacement);
            ret = bb_set(&replacement, value->byteArr->data, value->byteArr->size);
            if (!ret)
            {
                object->uniqueNodeId = replacement;
            }
            else
            {
                bb_clear(&replacement);
            }
        }
        else
        {
            bb_empty(&object->uniqueNodeId);
            ret = bb_set(&object->uniqueNodeId, value->byteArr->data, value->byteArr->size);
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_IDENTIFICATION
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908Identification(gxIsoIec14908Identification *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908ProtocolSetup(gxIsoIec14908ProtocolSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (2))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->inactivityTimeout = (uint16_t)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_PROTOCOL_SETUP
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908ProtocolSetup(gxIsoIec14908ProtocolSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908Status(gxIsoIec14908Status *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (11))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->transmissionErrors = (uint16_t)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->transmitTxFailure = (uint16_t)number;
        }
        break;
    case 4:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->transmitTxRetries = (uint16_t)number;
        }
        break;
    case 5:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->receiveTxFull = (uint16_t)number;
        }
        break;
    case 6:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->lostMessages = (uint16_t)number;
        }
        break;
    case 7:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->missedMessages = (uint16_t)number;
        }
        break;
    case 8:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->layer2Received = (uint16_t)number;
        }
        break;
    case 9:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->layer3Received = (uint16_t)number;
        }
        break;
    case 10:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->messagesReceived = (uint32_t)number;
        }
        break;
    case 11:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->messagesValidated = (uint32_t)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_STATUS
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908Status(gxIsoIec14908Status *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908Diagnostic(gxIsoIec14908Diagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->plcSignalQualityStatus = (unsigned char)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->comModuleState = (unsigned char)number;
        }
        break;
    case 4:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->receivedMessageStatus = (unsigned char)number;
        }
        break;
    case 5:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->noReceiveBuffer = (uint16_t)number;
        }
        break;
    case 6:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->transmitNoData = (uint16_t)number;
        }
        break;
    case 7:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->backlogOverflows = (uint16_t)number;
        }
        break;
    case 8:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->lateAck = (uint16_t)number;
        }
        break;
    case 9:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->frequencyInvalid = (uint16_t)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_ISO_IEC_14908_DIAGNOSTIC
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setIsoIec14908Diagnostic(gxIsoIec14908Diagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcMacSetup(gxHsplcMacSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, UINT64_MAX, &number)) == 0)
        {
            object->groupId = (uint64_t)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, UINT64_MAX, &number)) == 0)
        {
            object->secondaryGroupId = (uint64_t)number;
        }
        break;
    case 4:
        if ((ret = plc_number(value, UINT64_MAX, &number)) == 0)
        {
            object->stationId = (uint64_t)number;
        }
        break;
    case 5:
        if ((ret = plc_number(value, UINT64_MAX, &number)) == 0)
        {
            object->parentStationId = (uint64_t)number;
        }
        break;
    case 6:
        if ((ret = plc_number(value, 1, &number)) == 0)
        {
            object->repeaterStatus = (unsigned char)number;
        }
        break;
    case 7:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->encryptionMode = (unsigned char)number;
        }
        break;
    case 8:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        if (value->byteArr == NULL)
        {
            bb_empty(&object->initialEncryptionKey);
            break;
        }
        /* Defaults use internal storage. Malloc builds may replace it with a longer value. */
        if (value->byteArr->size > bb_getCapacity(&object->initialEncryptionKey) &&
            object->initialEncryptionKey.data == object->initialEncryptionKeyStorage)
        {
            gxByteBuffer replacement;
            BYTE_BUFFER_INIT(&replacement);
            ret = bb_set(&replacement, value->byteArr->data, value->byteArr->size);
            if (!ret)
            {
                object->initialEncryptionKey = replacement;
            }
            else
            {
                bb_clear(&replacement);
            }
        }
        else
        {
            bb_empty(&object->initialEncryptionKey);
            ret = bb_set(&object->initialEncryptionKey, value->byteArr->data, value->byteArr->size);
        }
        break;
    case 9:
        if ((ret = plc_number(value, 1, &number)) == 0)
        {
            object->rtsCts = (unsigned char)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_HS_PLC_MAC_SETUP
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcMacSetup(gxHsplcMacSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcCpasSetup(gxHsplcCpasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (4))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, UINT64_MAX, &number)) == 0)
        {
            object->cpasAddress = (uint64_t)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->cpasEtherType = (uint16_t)number;
        }
        break;
    case 4:
        if ((ret = plc_number(value, UINT64_MAX, &number)) == 0)
        {
            object->masterStationCpasAddress = (uint64_t)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_HS_PLC_CPAS_SETUP
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcCpasSetup(gxHsplcCpasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcIpSsasSetup(gxHsplcIpSsasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (3))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->ipHeaderCompType = (unsigned char)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->ipAliveTime = (uint16_t)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_HS_PLC_IP_SSAS_SETUP
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcIpSsasSetup(gxHsplcIpSsasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcHdlcSsasSetup(gxHsplcHdlcSsasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (2))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, UINT64_MAX, &number)) == 0)
        {
            object->masterStationId = (uint64_t)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_HS_PLC_HDLC_SSAS_SETUP
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setHsplcHdlcSsasSetup(gxHsplcHdlcSsasSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setG3PlcHybridRfMacLayerCounters(gxG3PlcHybridRfMacLayerCounters *object, unsigned char index,
                                           dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (9))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macRetryCountRf = (uint32_t)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macMultipleRetryCountRf = (uint32_t)number;
        }
        break;
    case 4:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macTxFailCountRf = (uint32_t)number;
        }
        break;
    case 5:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macTxSuccessCountRf = (uint32_t)number;
        }
        break;
    case 6:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macFcsErrorCountRf = (uint32_t)number;
        }
        break;
    case 7:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macSecurityFailureCountRf = (uint32_t)number;
        }
        break;
    case 8:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macDuplicateFrameCountRf = (uint32_t)number;
        }
        break;
    case 9:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macRxSuccessCountRf = (uint32_t)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_LAYER_COUNTERS
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setG3PlcHybridRfMacLayerCounters(gxG3PlcHybridRfMacLayerCounters *object, unsigned char index,
                                           dlmsVARIANT *value)
{
    int ret = 0;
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
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setG3PlcHybridRfMacSetup(gxG3PlcHybridRfMacSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
    if (index < 2 || index > (object->base.version == 0 ? 15 : 38))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMaxBeRf = (unsigned char)number;
        }
        break;
    case 3:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMaxCsmaBackoffsRf = (unsigned char)number;
        }
        break;
    case 4:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMaxFrameRetriesRf = (unsigned char)number;
        }
        break;
    case 5:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMinBeRf = (unsigned char)number;
        }
        break;
    case 6:
        if ((ret = plc_number(value, UINT32_MAX, &number)) == 0)
        {
            object->macFrameCounterRf = (uint32_t)number;
        }
        break;
    case 7:
        if (object->base.version == 0 && value->vt == DLMS_DATA_TYPE_BIT_STRING && value->bitArr != NULL &&
            value->bitArr->size == 8)
        {
            uint32_t bits;
            ret = ba_toInteger(value->bitArr, &bits);
            if (!ret)
            {
                object->macDuplicateDetectionTtlRf = (unsigned char)bits;
            }
        }
        else if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macDuplicateDetectionTtlRf = (unsigned char)number;
        }
        break;
    case 8:
    {
        uint16_t count = 0xFFFF, pos, fields;
        gxHybridRfPosEntry *row;
        dlmsVARIANT *entry, *cell;
        if (value->vt != DLMS_DATA_TYPE_ARRAY || value->Arr == NULL)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        count = value->Arr->size;
        if (arr_isAttached(&object->macPosTableRf) && count > arr_getCapacity(&object->macPosTableRf))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL ||
                entry->Arr->size != (object->base.version == 0 ? 7 : 12))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 3, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 4, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 5, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 6, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 7, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 8, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 9, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 10, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 11, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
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
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            fields = entry->Arr->size;
            if (fields != (object->base.version == 0 ? 7 : 12))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->macPosTableRf))
            {
                if ((ret = arr_getByIndex4(&object->macPosTableRf, pos, (void **)&row, sizeof(gxHybridRfPosEntry),
                                           0)) != 0)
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
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->shortAddress = (uint16_t)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->forwardLqi = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->reverseLqi = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 3, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->dutyCycle = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 4, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->forwardTxPowerOffset = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 5, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->reverseTxPowerOffset = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 6, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->posValidTime = (unsigned char)number;
                    }
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 7, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->slotNumber = (uint16_t)number;
                    }
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 8, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->offset = (unsigned char)number;
                    }
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 9, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->clockDrift = (unsigned char)number;
                    }
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 10, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->timingAccuracy = (unsigned char)number;
                    }
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 11, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->reverseLqiValidTime = (unsigned char)number;
                    }
                }
            }
        }
        break;
    }
    case 9:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macOperatingModeRf = (unsigned char)number;
        }
        break;
    case 10:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macChannelNumberRf = (uint16_t)number;
        }
        break;
    case 11:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macDutyCycleUsageRf = (unsigned char)number;
        }
        break;
    case 12:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macDutyCyclePeriodRf = (uint16_t)number;
        }
        break;
    case 13:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macDutyCycleLimitRf = (uint16_t)number;
        }
        break;
    case 14:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macDutyCycleThresholdRf = (unsigned char)number;
        }
        break;
    case 15:
        if ((ret = plc_number(value, 1, &number)) == 0)
        {
            object->macDisablePhyRf = (unsigned char)number;
        }
        break;
    case 16:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macFrequencyBandRf = (unsigned char)number;
        }
        break;
    case 17:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macTransmitAttenRf = (unsigned char)number;
        }
        break;
    case 18:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macAdaptivePowerStepRf = (unsigned char)number;
        }
        break;
    case 19:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macAdaptivePowerHighBoundRf = (unsigned char)number;
        }
        break;
    case 20:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macAdaptivePowerLowBoundRf = (unsigned char)number;
        }
        break;
    case 21:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macPosRecentEntriesRf = (uint16_t)number;
        }
        break;
    case 22:
        if ((ret = plc_number(value, 1, &number)) == 0)
        {
            object->macHoppingEnabledRf = (unsigned char)number;
        }
        break;
    case 23:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macBroadcastIntervalDurationRf = (uint16_t)number;
        }
        break;
    case 24:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macBroadcastSlotDurationRf = (unsigned char)number;
        }
        break;
    case 25:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macUnicastSlotDurationRf = (unsigned char)number;
        }
        break;
    case 26:
        if (value->vt != DLMS_DATA_TYPE_BIT_STRING || value->bitArr == NULL)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        if (value->bitArr->size > ba_getCapacity(&object->macExtendedBitmapRf) &&
            object->macExtendedBitmapRf.data == object->macExtendedBitmapRfStorage)
        {
            bitArray replacement;
            ba_init(&replacement);
            ret = ba_copy(&replacement, value->bitArr->data, value->bitArr->size);
            if (!ret)
            {
                object->macExtendedBitmapRf = replacement;
            }
            else
            {
                ba_clear(&replacement);
            }
        }
        else
        {
            ret = ba_copy(&object->macExtendedBitmapRf, value->bitArr->data, value->bitArr->size);
        }
        break;
    case 27:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macBeaconRandomizationWindowLengthRf = (uint16_t)number;
        }
        break;
    case 28:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macAdditionalChannelScanTimeRf = (unsigned char)number;
        }
        break;
    case 29:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMaxCcaAttemptsRetriesRf = (unsigned char)number;
        }
        break;
    case 30:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macMinInterTxIntervalRf = (uint16_t)number;
        }
        break;
    case 31:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macInitialRetryTimeRf = (uint16_t)number;
        }
        break;
    case 32:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macMaximumRetryTimeRf = (uint16_t)number;
        }
        break;
    case 33:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMaxClockDriftRf = (unsigned char)number;
        }
        break;
    case 34:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macFhUnicastScheduleAddressRf = (uint16_t)number;
        }
        break;
    case 35:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->macFhUnicastSlotNumberRf = (uint16_t)number;
        }
        break;
    case 36:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macFhUnicastOffsetRf = (unsigned char)number;
        }
        break;
    case 37:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMinGuardTimeRf = (unsigned char)number;
        }
        break;
    case 38:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->macMaxBcastResyncWaitUnitRf = (unsigned char)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_RF_MAC_SETUP
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setG3PlcHybridRfMacSetup(gxG3PlcHybridRfMacSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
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
        uint16_t count, pos, fields;
        gxHybridRfPosEntry *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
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
                if ((ret = arr_getByIndex4(&object->macPosTableRf, pos, (void **)&row, sizeof(gxHybridRfPosEntry),
                                           0)) != 0)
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
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
#ifndef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setG3PlcHybrid6LoWPANAdaptationLayerSetup(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object,
                                                    unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    uint64_t number;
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
        dlmsVARIANT *entry, *cell;
        if (value->vt != DLMS_DATA_TYPE_ARRAY || value->Arr == NULL)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        count = value->Arr->size;
        if (arr_isAttached(&object->adpRoutingTable) && count > arr_getCapacity(&object->adpRoutingTable))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL ||
                entry->Arr->size != (object->base.version == 0 ? 7 : 8))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 3, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 4, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 5, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 6, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 7, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 1, &number);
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
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            fields = entry->Arr->size;
            if (fields != (object->base.version == 0 ? 7 : 8))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->adpRoutingTable))
            {
                if ((ret = arr_getByIndex4(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable),
                                           0)) != 0)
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
            if ((ret = arr_getByIndex4(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable),
                                       0)) != 0)
            {
                break;
            }
            memset(row, 0, sizeof(gxHybridRoutingTable));
            ++object->adpRoutingTable.size;
#endif
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->destinationAddress = (uint16_t)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->nextHopAddress = (uint16_t)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->routeCost = (uint16_t)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 3, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->hopCount = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 4, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->weakLinkCount = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 5, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->validTime = (uint16_t)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 6, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->mediaType = (unsigned char)number;
                    }
                }
            }
            if (object->base.version != 0)
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 7, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->isRouter = (unsigned char)number;
                    }
                }
            }
        }
        break;
    }
    case 3:
    {
        uint16_t count = 0xFFFF, pos, fields;
        gxHybridBlacklistEntry *row;
        dlmsVARIANT *entry, *cell;
        if (value->vt != DLMS_DATA_TYPE_ARRAY || value->Arr == NULL)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        count = value->Arr->size;
        if (arr_isAttached(&object->adpBlacklistTable) && count > arr_getCapacity(&object->adpBlacklistTable))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL || entry->Arr->size != (3))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 65535, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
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
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            fields = entry->Arr->size;
            if (fields != (3))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->adpBlacklistTable))
            {
                if ((ret = arr_getByIndex4(&object->adpBlacklistTable, pos, (void **)&row,
                                           sizeof(gxHybridBlacklistEntry), 0)) != 0)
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
            if ((ret = arr_getByIndex4(&object->adpBlacklistTable, pos, (void **)&row, sizeof(gxHybridBlacklistEntry),
                                       0)) != 0)
            {
                break;
            }
            memset(row, 0, sizeof(gxHybridBlacklistEntry));
            ++object->adpBlacklistTable.size;
#endif
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->blacklistedNeighbourAddress = (uint16_t)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->validTime = (uint16_t)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->mediaType = (unsigned char)number;
                    }
                }
            }
        }
        break;
    }
    case 4:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpLowLqiValueRf = (unsigned char)number;
        }
        break;
    case 5:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpHighLqiValueRf = (unsigned char)number;
        }
        break;
    case 6:
    {
        uint16_t count = 0xFFFF, pos, fields;
        gxHybridRoutingConfiguration *row;
        dlmsVARIANT *entry, *cell;
        if (value->vt != DLMS_DATA_TYPE_ARRAY || value->Arr == NULL)
        {
            ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
            break;
        }
        count = value->Arr->size;
        if (arr_isAttached(&object->adpRoutingConfigurationRf) &&
            count > arr_getCapacity(&object->adpRoutingConfigurationRf))
        {
            ret = DLMS_ERROR_CODE_OUTOFMEMORY;
            break;
        }
        for (pos = 0; !ret && pos != count; ++pos)
        {
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL || entry->Arr->size != (4))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 3, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, 255, &number);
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
            if ((ret = va_getByIndex(value->Arr, pos, &entry)) != 0)
            {
                break;
            }
            if (entry->vt != DLMS_DATA_TYPE_STRUCTURE || entry->Arr == NULL)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            fields = entry->Arr->size;
            if (fields != (4))
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (arr_isAttached(&object->adpRoutingConfigurationRf))
            {
                if ((ret = arr_getByIndex4(&object->adpRoutingConfigurationRf, pos, (void **)&row,
                                           sizeof(gxHybridRoutingConfiguration), 0)) != 0)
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
            if ((ret = arr_getByIndex4(&object->adpRoutingConfigurationRf, pos, (void **)&row,
                                       sizeof(gxHybridRoutingConfiguration), 0)) != 0)
            {
                break;
            }
            memset(row, 0, sizeof(gxHybridRoutingConfiguration));
            ++object->adpRoutingConfigurationRf.size;
#endif
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 0, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->kq = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 1, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->kh = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 2, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->krt = (unsigned char)number;
                    }
                }
            }
            {
                if (!ret)
                {
                    ret = va_getByIndex(entry->Arr, 3, &cell);
                }
                if (!ret)
                {
                    ret = plc_number(cell, UINT64_MAX, &number);
                    if (!ret)
                    {
                        row->kdc = (unsigned char)number;
                    }
                }
            }
        }
        break;
    }
    case 7:
        if ((ret = plc_number(value, 1, &number)) == 0)
        {
            object->adpUseBackupMedia = (unsigned char)number;
        }
        break;
    case 8:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpWeakLqiValueRf = (unsigned char)number;
        }
        break;
    case 9:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpTrickleLqiThresholdLowRf = (unsigned char)number;
        }
        break;
    case 10:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->adpDelayLowLqiRf = (uint16_t)number;
        }
        break;
    case 11:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->adpDelayHighLqiRf = (uint16_t)number;
        }
        break;
    case 12:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpRreqJitterLowLqiRf = (unsigned char)number;
        }
        break;
    case 13:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpRreqJitterHighLqiRf = (unsigned char)number;
        }
        break;
    case 14:
        if ((ret = plc_number(value, 65535, &number)) == 0)
        {
            object->adpClusterTrickleIRf = (uint16_t)number;
        }
        break;
    case 15:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpClusterTrickleKRf = (unsigned char)number;
        }
        break;
    case 16:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpClusterMinLqiRf = (unsigned char)number;
        }
        break;
    case 17:
        if ((ret = plc_number(value, 1, &number)) == 0)
        {
            object->adpLastGasp = (unsigned char)number;
        }
        break;
    case 18:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpProbingInterval = (unsigned char)number;
        }
        break;
    case 19:
        if ((ret = plc_number(value, 255, &number)) == 0)
        {
            object->adpTrickleLqiThresholdHighRf = (unsigned char)number;
        }
        break;
    default:
        ret = DLMS_ERROR_CODE_READ_WRITE_DENIED;
        break;
    }
    return ret;
}
#endif
#endif
#ifndef DLMS_IGNORE_G3_PLC_HYBRID_6LOWPAN_ADAPTATION_LAYER_SETUP
#ifdef DLMS_COSEM_EXACT_DATA_TYPES
int cosem_setG3PlcHybrid6LoWPANAdaptationLayerSetup(gxG3PlcHybrid6LoWPANAdaptationLayerSetup *object,
                                                    unsigned char index, dlmsVARIANT *value)
{
    int ret = 0;
    if (index < 2 || index > (object->base.version == 0 ? 7 : 19))
    {
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
    switch (index)
    {
    case 2:
    {
        uint16_t count, pos, fields;
        gxHybridRoutingTable *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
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
                if ((ret = arr_getByIndex4(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable),
                                           0)) != 0)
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
            if ((ret = arr_getByIndex4(&object->adpRoutingTable, pos, (void **)&row, sizeof(gxHybridRoutingTable),
                                       0)) != 0)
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
        uint16_t count, pos, fields;
        gxHybridBlacklistEntry *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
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
                if ((ret = arr_getByIndex4(&object->adpBlacklistTable, pos, (void **)&row,
                                           sizeof(gxHybridBlacklistEntry), 0)) != 0)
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
            if ((ret = arr_getByIndex4(&object->adpBlacklistTable, pos, (void **)&row, sizeof(gxHybridBlacklistEntry),
                                       0)) != 0)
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
        uint16_t count, pos, fields;
        gxHybridRoutingConfiguration *row;
        if ((ret = cosem_checkArray(value->byteArr, &count)) != 0)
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
                if ((ret = arr_getByIndex4(&object->adpRoutingConfigurationRf, pos, (void **)&row,
                                           sizeof(gxHybridRoutingConfiguration), 0)) != 0)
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
            if ((ret = arr_getByIndex4(&object->adpRoutingConfigurationRf, pos, (void **)&row,
                                       sizeof(gxHybridRoutingConfiguration), 0)) != 0)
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
#endif

#if !defined(DLMS_IGNORE_WI_SUN_SETUP) || !defined(DLMS_IGNORE_WI_SUN_DIAGNOSTIC) ||                                   \
    !defined(DLMS_IGNORE_RPL_DIAGNOSTIC) || !defined(DLMS_IGNORE_MPL_DIAGNOSTIC) ||                                    \
    !defined(DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP) || !defined(DLMS_IGNORE_SCHC_LPWAN_SETUP) ||                            \
    !defined(DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC) || !defined(DLMS_IGNORE_LORA_WAN_SETUP) ||                             \
    !defined(DLMS_IGNORE_LORA_WAN_DIAGNOSTIC)

/* Validate nested variants before using the general encoder, whose unsupported-type
 * branch asserts. Compact CHOICE values use the encoded attribute input below. */
static int gxnet_encodeVariant(gxByteBuffer *b, dlmsVARIANT *value, unsigned int depth)
{
    DLMS_DATA_TYPE type = (DLMS_DATA_TYPE)(value->vt & ~DLMS_DATA_TYPE_BYREF);
    int ret;
    uint16_t pos;
    dlmsVARIANT *it;
    if (depth > 32)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (type == DLMS_DATA_TYPE_COMPACT_ARRAY)
    {
        /* The legacy decoder retains element types but discards the descriptor.
         * Reconstruct nonempty homogeneous primitive arrays; use gxnet_set*
         * with original AXDR when a descriptor cannot be inferred. */
        gxByteBuffer payload, item;
        DLMS_DATA_TYPE element;
        if (value->Arr == NULL || value->Arr->size == 0)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = va_getByIndex(value->Arr, 0, &it)) != 0)
        {
            return ret;
        }
        element = (DLMS_DATA_TYPE)(it->vt & ~DLMS_DATA_TYPE_BYREF);
        if (element == DLMS_DATA_TYPE_NONE || element == DLMS_DATA_TYPE_ARRAY || element == DLMS_DATA_TYPE_STRUCTURE ||
            element == DLMS_DATA_TYPE_COMPACT_ARRAY)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        BYTE_BUFFER_INIT(&payload);
        BYTE_BUFFER_INIT(&item);
        ret = 0;
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            bb_empty(&item);
            if ((ret = va_getByIndex(value->Arr, pos, &it)) != 0)
            {
                break;
            }
            if ((it->vt & ~DLMS_DATA_TYPE_BYREF) != element)
            {
                ret = DLMS_ERROR_CODE_UNMATCH_TYPE;
                break;
            }
            if ((ret = gxnet_encodeVariant(&item, it, depth + 1)) != 0 ||
                (ret = bb_set(&payload, item.data + 1, item.size - 1)) != 0)
            {
                break;
            }
        }
        if (ret == 0 &&
            ((ret = bb_setUInt8(b, DLMS_DATA_TYPE_COMPACT_ARRAY)) != 0 ||
             (ret = bb_setUInt8(b, (unsigned char)element)) != 0 || (ret = hlp_setObjectCount(payload.size, b)) != 0 ||
             (ret = bb_set(b, payload.data, payload.size)) != 0))
        {
        }
        bb_clear(&payload);
        bb_clear(&item);
        return ret;
    }
    if (type == DLMS_DATA_TYPE_ARRAY || type == DLMS_DATA_TYPE_STRUCTURE)
    {
        if (value->Arr == NULL)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        if ((ret = bb_setUInt8(b, (unsigned char)type)) != 0 || (ret = hlp_setObjectCount(value->Arr->size, b)) != 0)
        {
            return ret;
        }
        for (pos = 0; pos != value->Arr->size; ++pos)
        {
            if ((ret = va_getByIndex(value->Arr, pos, &it)) != 0 || (ret = gxnet_encodeVariant(b, it, depth + 1)) != 0)
            {
                return ret;
            }
        }
        return 0;
    }
    switch (type)
    {
    case DLMS_DATA_TYPE_NONE:
    case DLMS_DATA_TYPE_BOOLEAN:
    case DLMS_DATA_TYPE_BIT_STRING:
    case DLMS_DATA_TYPE_INT32:
    case DLMS_DATA_TYPE_UINT32:
    case DLMS_DATA_TYPE_OCTET_STRING:
    case DLMS_DATA_TYPE_STRING:
    case DLMS_DATA_TYPE_STRING_UTF8:
    case DLMS_DATA_TYPE_BINARY_CODED_DESIMAL:
    case DLMS_DATA_TYPE_INT8:
    case DLMS_DATA_TYPE_INT16:
    case DLMS_DATA_TYPE_UINT8:
    case DLMS_DATA_TYPE_UINT16:
    case DLMS_DATA_TYPE_INT64:
    case DLMS_DATA_TYPE_UINT64:
    case DLMS_DATA_TYPE_ENUM:
    case DLMS_DATA_TYPE_DATETIME:
    case DLMS_DATA_TYPE_DATE:
    case DLMS_DATA_TYPE_TIME:
#ifndef DLMS_IGNORE_FLOAT32
    case DLMS_DATA_TYPE_FLOAT32:
#endif
#ifndef DLMS_IGNORE_FLOAT64
    case DLMS_DATA_TYPE_FLOAT64:
#endif
#ifndef DLMS_IGNORE_DELTA_VALUE
    case DLMS_DATA_TYPE_DELTA_INT8:
    case DLMS_DATA_TYPE_DELTA_INT16:
    case DLMS_DATA_TYPE_DELTA_INT32:
    case DLMS_DATA_TYPE_DELTA_UINT8:
    case DLMS_DATA_TYPE_DELTA_UINT16:
    case DLMS_DATA_TYPE_DELTA_UINT32:
#endif
        return dlms_setData(b, value->vt, value);
    default:
        return DLMS_ERROR_CODE_UNMATCH_TYPE;
    }
}
#endif
#ifndef DLMS_IGNORE_WI_SUN_SETUP
int cosem_setWiSunSetup(gxWiSunSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 15)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setWiSunSetup(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
int cosem_setWiSunDiagnostic(gxWiSunDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 6)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setWiSunDiagnostic(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_RPL_DIAGNOSTIC
int cosem_setRplDiagnostic(gxRplDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 9)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setRplDiagnostic(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_MPL_DIAGNOSTIC
int cosem_setMplDiagnostic(gxMplDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 13)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setMplDiagnostic(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_TUNNEL_SETUP
int cosem_setZigBeeTunnelSetup(gxZigBeeTunnelSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 5)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setZigBeeTunnelSetup(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
int cosem_setSchcLpwanSetup(gxSchcLpwanSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 4)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setSchcLpwanSetup(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_SCHC_LPWAN_DIAGNOSTIC
int cosem_setSchcLpwanDiagnostic(gxSchcLpwanDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 7)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setSchcLpwanDiagnostic(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_LORA_WAN_SETUP
int cosem_setLoRaWanSetup(gxLoRaWanSetup *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 11)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setLoRaWanSetup(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_LORA_WAN_DIAGNOSTIC
int cosem_setLoRaWanDiagnostic(gxLoRaWanDiagnostic *object, unsigned char index, dlmsVARIANT *value)
{
    int ret;
    gxByteBuffer b;
    if (index < 2 || index > 14)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    BYTE_BUFFER_INIT(&b);
    if ((ret = gxnet_encodeVariant(&b, value, 0)) == 0)
    {
        ret = gxnet_setLoRaWanDiagnostic(object, index, &b);
    }
    bb_clear(&b);
    return ret;
}
#endif

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_STARTUP
int cosem_setZigBeeSasStartup(gxZigBeeSasStartup *object, unsigned char index, dlmsVARIANT *value)
{
    switch (index)
    {
    case 2:
        object->shortAddress = (uint16_t)var_toInteger(value);
        return 0;
    case 3:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        bb_empty(&object->extendedPanId);
        if (value->byteArr == NULL)
        {
            return 0;
        }
        return bb_set(&object->extendedPanId, value->byteArr->data, value->byteArr->size);
    case 4:
        object->panId = (uint16_t)var_toInteger(value);
        return 0;
    case 5:
        object->channelMask = (uint32_t)var_toInteger(value);
        return 0;
    case 6:
        object->protocolVersion = (unsigned char)var_toInteger(value);
        return 0;
    case 7:
        object->stackProfile = (unsigned char)var_toInteger(value);
        return 0;
    case 8:
        object->startUpControl = (unsigned char)var_toInteger(value);
        return 0;
    case 9:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        bb_empty(&object->trustCenterAddress);
        if (value->byteArr == NULL)
        {
            return 0;
        }
        return bb_set(&object->trustCenterAddress, value->byteArr->data, value->byteArr->size);
    case 10:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        bb_empty(&object->linkKey);
        if (value->byteArr == NULL)
        {
            return 0;
        }
        return bb_set(&object->linkKey, value->byteArr->data, value->byteArr->size);
    case 11:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        bb_empty(&object->networkKey);
        if (value->byteArr == NULL)
        {
            return 0;
        }
        return bb_set(&object->networkKey, value->byteArr->data, value->byteArr->size);
    case 12:
        object->useInsecureJoin = (unsigned char)var_toInteger(value);
        return 0;
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_JOIN
int cosem_setZigBeeSasJoin(gxZigBeeSasJoin *object, unsigned char index, dlmsVARIANT *value)
{
    switch (index)
    {
    case 2:
        object->scanAttempts = (unsigned char)var_toInteger(value);
        return 0;
    case 3:
        object->timeBetweenScans = (uint16_t)var_toInteger(value);
        return 0;
    case 4:
        object->rejoinInterval = (uint16_t)var_toInteger(value);
        return 0;
    case 5:
        object->rejoinRetryInterval = (uint16_t)var_toInteger(value);
        return 0;
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
int cosem_setZigBeeSasApsFragmentation(gxZigBeeSasApsFragmentation *object, unsigned char index, dlmsVARIANT *value)
{
    switch (index)
    {
    case 2:
        object->apsInterframeDelay = (uint16_t)var_toInteger(value);
        return 0;
    case 3:
        object->apsMaxWindowSize = (uint16_t)var_toInteger(value);
        return 0;
    default:
        return DLMS_ERROR_CODE_READ_WRITE_DENIED;
    }
}
#endif
#ifndef DLMS_IGNORE_WIRELESS_MODE_Q_CHANNEL
int cosem_setWirelessModeQChannel(gxWirelessModeQChannel *object, unsigned char index, dlmsVARIANT *value)
{
    switch (index)
    {
    case 2:
        object->addressState = (unsigned char)var_toInteger(value);
        return 0;
    case 3:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        bb_empty(&object->deviceAddress);
        if (value->byteArr == NULL)
        {
            return 0;
        }
        return bb_set(&object->deviceAddress, value->byteArr->data, value->byteArr->size);
    case 4:
        if (value->vt != DLMS_DATA_TYPE_OCTET_STRING)
        {
            return DLMS_ERROR_CODE_UNMATCH_TYPE;
        }
        bb_empty(&object->addressMask);
        if (value->byteArr == NULL)
        {
            return 0;
        }
        return bb_set(&object->addressMask, value->byteArr->data, value->byteArr->size);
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
    gxByteBuffer encoded;
    int ret;
    BYTE_BUFFER_INIT(&encoded);
    ret = cosem_setVariant(&encoded, value);
    if (!ret)
    {
        ret = legacy_setZigbeeNetworkWire(object, index, &encoded);
    }
    bb_clear(&encoded);
    return ret;
}
#endif

#endif /*!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */

/* Keep disabled feature builds valid translation units. */
typedef int gx_gxsetmalloc_translation_unit;
