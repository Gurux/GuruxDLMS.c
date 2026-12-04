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
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif
#include <time.h>
#include <string.h>

#ifndef DLMS_IGNORE_STRING_CONVERTER
#include <stdio.h> /*printf needs this or error is generated. */
#endif             /*DLMS_IGNORE_STRING_CONVERTER */

#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include "../include/date.h"
#include "../include/helpers.h"

/* Private parsing components; public storage is always gxtime. */
typedef struct
{
    uint16_t year;
    unsigned char month, dayOfWeek, hour, minute, second;
} weekday_parts;

static unsigned char weekday_value(const gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    return value->weekday;
#else
    return (unsigned char)(value->value.tm_wday == 0 ? 7 : value->value.tm_wday);
#endif
}

static int weekday_active(const gxtime *value)
{
    return value != NULL && (value->skip & DATETIME_SKIPS_DAY) != 0 &&
        (value->skip & DATETIME_SKIPS_DAYOFWEEK) == 0;
}

static int weekday_extract(const gxtime *value, weekday_parts *parts)
{
    unsigned char day;
    if (!weekday_active(value))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    time_fromUnixTime3(value, &parts->year, &parts->month, &day,
        &parts->hour, &parts->minute, &parts->second, NULL);
    parts->dayOfWeek = weekday_value(value);
    if (value->skip & DATETIME_SKIPS_YEAR) { parts->year = 0xFFFF; }
    if (value->skip & DATETIME_SKIPS_MONTH) { parts->month = 0xFF; }
    if (value->skip & DATETIME_SKIPS_HOUR) { parts->hour = 0xFF; }
    if (value->skip & DATETIME_SKIPS_MINUTE) { parts->minute = 0xFF; }
    if (value->skip & DATETIME_SKIPS_SECOND) { parts->second = 0xFF; }
    return 0;
}

static uint32_t weekday_next(uint32_t start, const weekday_parts *schedule);
#ifndef DLMS_USE_EPOCH_TIME
/*Get UTC offset in minutes. */
void time_getUtcOffset(short *hours, short *minutes)
{
    time_t zero = 24 * 60 * 60L;
    struct tm tm;

    /* local time for Jan 2, 1900 00:00 UTC */
#if _MSC_VER > 1000
    localtime_s(&tm, &zero);
#else
    tm = *localtime(&zero);
#endif
    *hours = (short)tm.tm_hour;

    /*If the local time is the "day before" the UTC, subtract 24 hours from the hours to get the UTC offset */
    if (tm.tm_mday < 2)
    {
        *hours -= 24;
    }
    *minutes = (short)tm.tm_min;
}

void time_init3(
    gxtime *time,
    int year,
    int month,
    int day,
    int hour,
    int minute,
    int second,
    int millisecond)
{
    short devitation, hours, minutes;
    time_getUtcOffset(&hours, &minutes);
    devitation = -(hours * 60 + minutes);
    time_init(time, (uint16_t)year, (unsigned char)month, (unsigned char)day, (unsigned char)hour, (unsigned char)minute, (unsigned char)second, (unsigned char)millisecond, devitation);
}
#endif /*DLMS_USE_EPOCH_TIME */

#ifndef DLMS_USE_EPOCH_TIME
time_t gxmktime(struct tm *value)
{
    struct tm orig = *value;
    time_t ret;
    if ((ret = mktime(value)) == (time_t)-1)
    {
        return ret;
    }
    if (value->tm_isdst == 1)
    {
        *value = orig;
        value->tm_isdst = 1;
        if ((ret = mktime(value)) == (time_t)-1)
        {
            return ret;
        }
        value->tm_isdst = 0;
    }
    return ret;
}
#endif /*DLMS_USE_EPOCH_TIME */

/* Constructor. */
void time_init(
    gxtime *time,
    uint16_t year,
    unsigned char month,
    unsigned char day,
    unsigned char hour,
    unsigned char minute,
    unsigned char second,
    uint16_t millisecond,
    int16_t devitation)
{
#ifdef DLMS_USE_EPOCH_TIME
    uint32_t tmp;
#endif

#if !defined(DLMS_USE_EPOCH_TIME)
    int skip;
#endif

    if (devitation == -1)
    {
        devitation = GX_DATETIME_DEVIATION_UNSPECIFIED;
    }
#ifdef DLMS_USE_EPOCH_TIME
    /*multiply to tmp variable or it'll fails for some compilers. */
    /*January and February are counted as months 13 and 14 of the previous year */
    if (month != 0xFF && month <= 2)
    {
        month += 12;
        if (year != 0xFFFF)
        {
            year -= 1;
        }
    }
    time->skip = DATETIME_SKIPS_NONE;
    time->status = DLMS_CLOCK_STATUS_OK;
    time->extraInfo = 0;
    /*Convert years to days */
    time->value = 0;
    time->weekday = 0xFF;
    if (year == 0xFFFF)
    {
        time->skip = (unsigned char)(DATETIME_SKIPS_YEAR | DATETIME_SKIPS_DEVITATION);
        year = 1970;
    }
    time->value = year;
    time->value *= 365L;
    tmp = year;
    tmp /= 4L;
    time->value += tmp;
    tmp = year;
    tmp /= 100L;
    time->value -= tmp;
    tmp = year;
    tmp /= 400L;
    time->value += tmp;
    /*Convert months to days */
    if (month == 0xFF)
    {
        time->skip |= DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DEVITATION;
        month = 1;
    }
    else if (month == 0xFE)
    {
        time->extraInfo = DLMS_DATE_TIME_EXTRA_INFO_DST_BEGIN;
        month = 1;
    }
    else if (month == 0xFD)
    {
        time->extraInfo = DLMS_DATE_TIME_EXTRA_INFO_DST_END;
        month = 1;
    }
    if (day == 0xFF)
    {
        time->skip |= DATETIME_SKIPS_DAY | DATETIME_SKIPS_DEVITATION;
        day = 1;
    }
    else if (day == 0xFE)
    {
        time->extraInfo = DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY;
        day = 1;
    }
    else if (day == 0xFD)
    {
        time->extraInfo = DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2;
        day = 1;
    }
    else if ((time->skip & DATETIME_SKIPS_MONTH) != 0)
    {
        /*If month is skipped. */
        day += 2;
    }
    tmp = month;
    tmp *= 30L;
    time->value += tmp;
    tmp = 1 + month;
    tmp = tmp * 3L;
    tmp = tmp / 5L;
    time->value += tmp;
    time->value += day;
    /*Unix time starts on January 1st, 1970 */
    if (time->value < 719561)
    {
        time->value = 0;
    time->weekday = 0xFF;
    }
    else
    {
        time->value -= 719561L;
    }
    /*Convert days to seconds */
    if (time->value != 0)
    {
        time->value *= 86400L;
    }
    /*Add hours, minutes and seconds */
    if (hour != 0xFF)
    {
        time->value += (3600L * hour);
    }
    else
    {
        time->skip |= DATETIME_SKIPS_HOUR;
    }
    if (minute != 0xFF)
    {
        time->value += (60L * minute);
    }
    else
    {
        time->skip |= DATETIME_SKIPS_MINUTE;
    }
    if (second != 0xFF)
    {
        time->value += second;
    }
    else
    {
        time->skip |= DATETIME_SKIPS_SECOND;
    }
    if (millisecond >= 1000)
    {
        time->skip |= DATETIME_SKIPS_MS;
        millisecond = 0;
    }
    if (devitation == (short)0x8000)
    {
        time->skip |= DATETIME_SKIPS_DEVITATION;
    }
    time->deviation = devitation;
    time->millisecond = millisecond;
#else
    skip = DATETIME_SKIPS_NONE;
    memset(&time->value, 0, sizeof(time->value));
    time->extraInfo = 0;
    time->status = DLMS_CLOCK_STATUS_OK;
    if (year < 1 || year == 0xFFFF)
    {
        skip |= DATETIME_SKIPS_YEAR;
        year = 2000;
    }
    if (month == 0xFF)
    {
        skip |= DATETIME_SKIPS_MONTH;
        month = 0;
    }
    else if (month == 0xFE)
    {
        time->extraInfo |= DLMS_DATE_TIME_EXTRA_INFO_DST_BEGIN;
        month = 0;
    }
    else if (month == 0xFD)
    {
        time->extraInfo |= DLMS_DATE_TIME_EXTRA_INFO_DST_END;
        month = 0;
    }
    else
    {
        --month;
    }
    if (day == 0xFF)
    {
        skip |= DATETIME_SKIPS_DAY;
        day = 1;
    }
    else if (day == 0xFD)
    {
        time->extraInfo = DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2;
    }
    else if (day == 0xFE)
    {
        time->extraInfo = DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY;
    }
    if (hour == 0xFF)
    {
        skip |= DATETIME_SKIPS_HOUR;
        hour = 1;
    }
    if (minute == 0xFF)
    {
        skip |= DATETIME_SKIPS_MINUTE;
        minute = 0;
    }
    if (second == 0xFF)
    {
        skip |= DATETIME_SKIPS_SECOND;
        second = 0;
    }
    if (millisecond == 0xFFFF)
    {
        skip |= DATETIME_SKIPS_MS;
        millisecond = 0;
    }
    time->skip = (DATETIME_SKIPS)skip;
    if (year != 0)
    {
        time->value.tm_year = year - 1900;
    }
    time->value.tm_mon = month;
    time->value.tm_mday = day;
    time->value.tm_hour = hour;
    time->value.tm_min = minute;
    time->value.tm_sec = second;
    time->deviation = devitation;
    time->millisecond = millisecond;
    if (gxmktime(&time->value) == (time_t)-1)
    {
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
    }
#endif /*DLMS_USE_EPOCH_TIME */
#ifdef DLMS_USE_EPOCH_TIME
    time->weekday = (unsigned char)((time->value / 86400UL + 3) % 7 + 1);
#endif
    if ((time->skip & DATETIME_SKIPS_DAY) != 0)
    {
        time->skip = (DATETIME_SKIPS)(time->skip | DATETIME_SKIPS_DAYOFWEEK);
    }
}

uint32_t time_getDate(uint32_t value)
{
    /*Remove hours, minutes and seconds */
    value -= value % 60;
    value -= value % 3600;
    value -= value % 86400;
    return value;
}

void time_clearDate(
    gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    /*Get hours, minutes and seconds */
    if (value->value > 60)
    {
        unsigned char minutes;
        unsigned char hours;

        unsigned char seconds = value->value % 60;
        uint32_t t = value->value;
        t /= 60;
        minutes = t % 60;
        t /= 60;
        hours = t % 24;
        value->value = seconds;
        value->value += 60 * minutes;
        value->value += 3600 * hours;
    }
#else
    value->value.tm_year = value->value.tm_yday =
        value->value.tm_wday = value->value.tm_mon =
            value->value.tm_mday = value->value.tm_isdst = 0;
#endif
#ifdef DLMS_USE_EPOCH_TIME
    value->weekday = 0xFF;
#endif
    value->skip &= ~(DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY | DATETIME_SKIPS_DAYOFWEEK | DATETIME_SKIPS_DEVITATION);
}

uint32_t time_getTime(uint32_t value)
{
    unsigned char minutes;
    unsigned char hours;

    unsigned char seconds = value % 60;
    uint32_t t = value;
    t /= 60;
    minutes = t % 60;
    t /= 60;
    hours = t % 24;
    value = seconds;
    value += 60 * minutes;
    value += 3600 * hours;
    return value;
}

void time_clearTime(
    gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    if (value->value != 0)
    {
        /*Remove hours, minutes and seconds */
        value->value -= value->value % 60;
        value->value -= value->value % 3600;
        value->value -= value->value % 86400;
    }
#else
    value->value.tm_sec = value->value.tm_min = value->value.tm_hour = 0;
#endif
    value->skip &= ~(DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MS);
}

void time_clearHours(gxtime *value)
{
    time_addHours(value, -time_getHours(value));
}

void time_clearMinutes(gxtime *value)
{
    time_addMinutes(value, -time_getMinutes(value));
}

void time_clearSeconds(gxtime *value)
{
    time_addSeconds(value, -time_getSeconds(value));
}

uint16_t time_getYears2(
    uint32_t value)
{
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t e;

    /*remove hours, minutes and seconds */
    value /= 86400;
    /*Convert Unix time to date */
    a = (uint32_t)((4 * value + 102032) / 146097 + 15);
    b = (uint32_t)(value + 2442113 + a - (a / 4));
    c = (20 * b - 2442) / 7305;
    d = b - 365 * c - (c / 4);
    e = d * 1000 / 30601;
    /*January and February are counted as months 13 and 14 of the previous year */
    if (e <= 13)
    {
        c -= 4716;
    }
    else
    {
        c -= 4715;
    }
    return (uint16_t)c;
}

uint16_t time_getYears(
    const gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    return time_getYears2(value->value);
#else
    return (uint16_t)(1900 + value->value.tm_year);
#endif /* DLMS_USE_EPOCH_TIME */
}

unsigned char time_getMonths2(
    uint32_t value)
{
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t e;

    /*remove hours, minutes and seconds */
    value /= 86400;
    /*Convert Unix time to date */
    a = (uint32_t)((4 * value + 102032) / 146097 + 15);
    b = (uint32_t)(value + 2442113 + a - (a / 4));
    c = (20 * b - 2442) / 7305;
    d = b - 365 * c - (c / 4);
    e = d * 1000 / 30601;
    /*January and February are counted as months 13 and 14 of the previous year */
    if (e <= 13)
    {
        e -= 1;
    }
    else
    {
        e -= 13;
    }
    return (unsigned char)e;
}

unsigned char time_getMonths(
    const gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    return time_getMonths2(value->value);
#else
    return (unsigned char)(1 + value->value.tm_mon);
#endif /* DLMS_USE_EPOCH_TIME */
}

unsigned char time_getDays2(uint32_t value)
{
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t e;
    uint32_t f;

    /*remove hours, minutes and seconds */
    value /= 86400;
    /*Convert Unix time to date */
    a = (uint32_t)((4 * value + 102032) / 146097 + 15);
    b = (uint32_t)(value + 2442113 + a - (a / 4));
    c = (20 * b - 2442) / 7305;
    d = b - 365 * c - (c / 4);
    e = d * 1000 / 30601;
    f = d - e * 30 - e * 601 / 1000;
    return (unsigned char)f;
}

unsigned char time_getDays(
    const gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    return time_getDays2(value->value);
#else
    return (unsigned char)value->value.tm_mday;
#endif /* DLMS_USE_EPOCH_TIME */
}

unsigned char time_getHours(
    const gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    return (unsigned char)((value->value % 86400L) / 3600L);
#else
    return (unsigned char)value->value.tm_hour;
#endif /* DLMS_USE_EPOCH_TIME */
}

unsigned char time_getHours2(
    uint32_t value)
{
    return (unsigned char)((value % 86400L) / 3600L);
}

unsigned char time_getMinutes(
    const gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    return (unsigned char)((value->value % 3600L) / 60L);
#else
    return (unsigned char)value->value.tm_min;
#endif /* DLMS_USE_EPOCH_TIME */
}

unsigned char time_getMinutes2(
    uint32_t value)
{
    return (unsigned char)((value % 3600L) / 60L);
}

unsigned char time_getSeconds(
    const gxtime *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    return (unsigned char)(value->value % 60);
#else
    return (unsigned char)value->value.tm_sec;
#endif /* DLMS_USE_EPOCH_TIME */
}

unsigned char time_getSeconds2(
    uint32_t value)
{
    return value % 60;
}

void time_addYears(
    gxtime *value,
    int years)
{
#ifdef DLMS_USE_EPOCH_TIME
    time_addMonths(value, years * 12);
#else
    value->value.tm_year += years;
    if (gxmktime(&value->value) == (time_t)-1)
    {
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
    }
#endif /*DLMS_USE_EPOCH_TIME */
}

void time_addMonths(
    gxtime *value,
    int months)
{
#ifdef DLMS_USE_EPOCH_TIME
    int pos;
    unsigned char days;
    if (months < 0)
    {
        for (pos = 0; pos != months; --pos)
        {
            days = date_daysInMonth(time_getYears(value), time_getMonths(value));
            time_addDays(value, -days);
        }
    }
    else
    {
        for (pos = 0; pos != months; ++pos)
        {
            days = date_daysInMonth(time_getYears(value), time_getMonths(value));
            time_addDays(value, days);
        }
    }
#else
    value->value.tm_mon += months;
    if (gxmktime(&value->value) == (time_t)-1)
    {
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
    }
#endif /*DLMS_USE_EPOCH_TIME */
}

void time_addDays(
    gxtime *value,
    int days)
{
#ifdef DLMS_USE_EPOCH_TIME
    time_addHours(value, 24L * days);
#else
    value->value.tm_mday += days;
    if (gxmktime(&value->value) == (time_t)-1)
    {
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
    }
#endif /*DLMS_USE_EPOCH_TIME */
}

void time_addHours(
    gxtime *value,
    int hours)
{
#ifdef DLMS_USE_EPOCH_TIME
    time_addMinutes(value, 60L * hours);
#else
    value->value.tm_hour += hours;
    if (gxmktime(&value->value) == (time_t)-1)
    {
        /*If OS */
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
    }
#endif /*DLMS_USE_EPOCH_TIME */
}

void time_addMinutes(
    gxtime *value,
    int minutes)
{
#ifdef DLMS_USE_EPOCH_TIME
    time_addSeconds(value, 60L * minutes);
#else
    value->value.tm_min += minutes;
    if (gxmktime(&value->value) == (time_t)-1)
    {
        /*If OS */
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
    }
#endif /*DLMS_USE_EPOCH_TIME */
}

void time_addSeconds(
    gxtime *value,
    int seconds)
{
#ifdef DLMS_USE_EPOCH_TIME
    value->value += seconds;
#else
    value->value.tm_sec += seconds;
    if (gxmktime(&value->value) == (time_t)-1)
    {
        /*If OS */
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
        assert(0);
#endif
    }
#endif /*DLMS_USE_EPOCH_TIME */
}

#ifndef DLMS_USE_EPOCH_TIME
void time_init2(
    gxtime *time,
    struct tm *value)
{
#ifdef DLMS_USE_EPOCH_TIME
    uint16_t y;
    unsigned char m, d;
    /*Year */
    y = value->tm_year;
    /*Month of year */
    m = value->tm_mon;
    /*Day of month */
    d = value->tm_mday;

    /*January and February are counted as months 13 and 14 of the previous year */
    if (m <= 2)
    {
        m += 12;
        y -= 1;
    }

    /*Convert years to days */
    time->value = (365 * y) + (y / 4) - (y / 100) + (y / 400);
    /*Convert months to days */
    time->value += (30 * m) + (3 * (m + 1) / 5) + d;
    /*Unix time starts on January 1st, 1970 */
    time->value -= 719561;
    /*Convert days to seconds */
    time->value *= 86400;
    /*Add hours, minutes and seconds */
    time->value += (3600 * value->tm_hour) + (60 * value->tm_min) + value->tm_sec;
#else
    short devitation, hours, minutes;
    time_getUtcOffset(&hours, &minutes);
    devitation = -(hours * 60 + minutes);
    time_init(time, (uint16_t)(value->tm_year + 1900), (unsigned char)(value->tm_mon + 1), (unsigned char)value->tm_mday, (unsigned char)value->tm_hour, (unsigned char)value->tm_min,
              (unsigned char)value->tm_sec, 0, devitation);
#endif /*DLMS_USE_EPOCH_TIME */
}
#endif /*DLMS_USE_EPOCH_TIME */

void time_initUnix(
    gxtime *time,
    uint32_t value)
{
    time->deviation = 0;
    time->millisecond = 0;
#ifdef DLMS_USE_EPOCH_TIME
    time->value = value;
    time->weekday = (unsigned char)((value / 86400UL + 3) % 7 + 1);
#else
    time_fromUnixTime(value, &time->value);
    gxmktime(&time->value);
#endif /*DLMS_USE_EPOCH_TIME */
    time->extraInfo = 0;
    time->status = DLMS_CLOCK_STATUS_OK;
    time->skip = DATETIME_SKIPS_NONE;
}

void time_clear(
    gxtime *time)
{
#ifdef DLMS_USE_EPOCH_TIME
    time->value = 0;
    time->weekday = 0xFF;
#else
    memset(&time->value, 0, sizeof(struct tm));
#endif /*DLMS_USE_EPOCH_TIME */
    time->skip = DATETIME_SKIPS_NONE;
    time->extraInfo = 0;
    time->status = DLMS_CLOCK_STATUS_OK;
}

int date_isleap(uint16_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

unsigned char date_daysInMonth(
    uint16_t year,
    uint8_t month)
{
    switch (month)
    {
    case 0:
        return -1;
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 10:
    case 12:
        return 31;
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    }
    if (date_isleap(year))
    {
        return 29;
    }
    return 28;
}

uint16_t date_getYearDay(uint8_t day, uint8_t mon, uint16_t year)
{
    static const uint16_t days[2][13] = {
        {0, 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
        {0, 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335}};
    return days[date_isleap(year)][mon] + day;
}

/*Constants for different orders of date components. */
typedef enum
{
    GXDLMS_DATE_FORMAT_INVALID = -1,
    GXDLMS_DATE_FORMAT_DMY = 0,
    GXDLMS_DATE_FORMAT_MDY = 1,
    GXDLMS_DATE_FORMAT_YMD = 2,
    GXDLMS_DATE_FORMAT_YDM = 3
} GXDLMS_DATE_FORMAT;

#if !defined(DLMS_IGNORE_STRING_CONVERTER)
int getDateFormat(GXDLMS_DATE_FORMAT *format, char *separator)
{
    /*If OS is used. */
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
    int ret = 0, value, lastPos = 0, pos;
    char buff[10];
    struct tm order = {0};
    order.tm_year = 0;
    order.tm_mday = 1;
    order.tm_mon = 1; /*Month is zero based. */
    ret = (int)strftime(buff, 10, "%x", &order);
    if (ret > 0)
    {
        for (pos = 0; pos != ret; ++pos)
        {
            /*If numeric value */
            if (buff[pos] >= '0' && buff[pos] <= '9')
            {
            }
            else /*If date time separator. */
            {
                *separator = buff[pos];
#if _MSC_VER > 1000
                if (sscanf_s(buff + lastPos, "%d", &value) == 1)
#else
                if (sscanf(buff + lastPos, "%d", &value) == 1)
#endif
                {
                    if (value == 1)
                    {
                        *format = lastPos == 0 ? GXDLMS_DATE_FORMAT_DMY : GXDLMS_DATE_FORMAT_YDM;
                        break;
                    }
                    else if (value == 2)
                    {
                        *format = lastPos == 0 ? GXDLMS_DATE_FORMAT_MDY : GXDLMS_DATE_FORMAT_YMD;
                        break;
                    }
                }
                lastPos = pos + 1;
            }
        }
    }
    return 0;
#else
    *format = GXDLMS_DATE_FORMAT_MDY;
    *separator = '/';
    return 0;
#endif
}

int time_print(const char *format, gxtime *time)
{
    int ret;
    char buff[50];
    if ((ret = time_toString2(time, buff, 50)) != 0)
    {
        return ret;
    }
    if (format != NULL)
    {
        printf(format, buff);
    }
    else
    {
        printf("%s", buff);
    }
    return 0;
}

int time_toString2(
    const gxtime *time,
    char *buff,
    uint16_t len)
{
    int ret;
    gxByteBuffer bb;
    bb_attach(&bb, (unsigned char *)buff, 0, len);
    ret = time_toString(time, &bb);
    if (ret != 0)
    {
        buff[0] = 0;
    }
    return ret;
}

int time_toString(
    const gxtime *time,
    gxByteBuffer *ba)
{
    unsigned char addTime;

    int ret = 0;
    unsigned char empty = 1;
    GXDLMS_DATE_FORMAT format;
    char separator;
    uint16_t year = 0;
    unsigned char addDate = 0;
    unsigned char mon = 0, day = 0, hour = 0, min = 0, sec = 0;
    char weekday_text[32];
    if (weekday_active(time))
    {
        ret = time_weekdayScheduleToString(time, weekday_text, sizeof(weekday_text));
        if (ret != 0)
        {
            return ret;
        }
        return bb_addString(ba, weekday_text);
    }
#ifdef DLMS_USE_EPOCH_TIME
    time_fromUnixTime2(time->value, &year, &mon, &day, &hour, &min, &sec, NULL);
#else
    year = (uint16_t)time->value.tm_year;
    if (year != 0xFFFF)
    {
        year += 1900;
    }
    mon = (unsigned char)time->value.tm_mon;
    if (mon != 0xFF)
    {
        mon += 1;
    }
    day = (unsigned char)time->value.tm_mday;
    hour = (unsigned char)time->value.tm_hour;
    min = (unsigned char)time->value.tm_min;
    sec = (unsigned char)time->value.tm_sec;
#endif /*DLMS_USE_EPOCH_TIME */
    /*Add year, month and date if used. */
    if ((time->skip & (DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY)) != (DATETIME_SKIPS_YEAR | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_DAY))
    {
        if ((ret = getDateFormat(&format, &separator)) != 0)
        {
            return ret;
        }
        switch (format)
        {
        case GXDLMS_DATE_FORMAT_DMY:
        {
            if ((time->skip & DATETIME_SKIPS_DAY) == 0)
            {
                empty = 0;
                ret = bb_addIntAsString2(ba, day, 2);
            }
            if ((time->skip & DATETIME_SKIPS_MONTH) == 0)
            {
                if (!empty)
                {
                    ret = bb_setUInt8(ba, separator);
                }
                else
                {
                    empty = 0;
                }
                ret = bb_addIntAsString2(ba, mon, 2);
            }
            else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
            {
                if (!empty)
                {
                    ret = bb_setUInt8(ba, separator);
                }
                else
                {
                    empty = 0;
                }
                ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
            }
            if (ret == 0)
            {
                if ((time->skip & DATETIME_SKIPS_YEAR) == 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addIntAsString(ba, year);
                }
                else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
                }
            }
        }
        break;
        case GXDLMS_DATE_FORMAT_YMD:
        {
            if ((time->skip & DATETIME_SKIPS_YEAR) == 0)
            {
                empty = 0;
                ret = bb_addIntAsString(ba, year);
            }
            else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
            {
                if (!empty)
                {
                    ret = bb_setUInt8(ba, separator);
                }
                else
                {
                    empty = 0;
                }
                ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
            }
            if (ret == 0)
            {
                if ((time->skip & DATETIME_SKIPS_MONTH) == 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addIntAsString2(ba, mon, 2);
                }
                else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
                {
                    if (!empty)
                    {
                        bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
                }
                if ((time->skip & DATETIME_SKIPS_DAY) == 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addIntAsString2(ba, day, 2);
                }
            }
        }
        break;
        case GXDLMS_DATE_FORMAT_YDM:
        {
            if ((time->skip & DATETIME_SKIPS_YEAR) == 0)
            {
                ret = bb_addIntAsString(ba, year);
                empty = 0;
            }
            else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
            {
                if (!empty)
                {
                    ret = bb_setUInt8(ba, separator);
                }
                else
                {
                    empty = 0;
                }
                ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
            }
            if (ret == 0)
            {
                if ((time->skip & DATETIME_SKIPS_DAY) == 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addIntAsString2(ba, day, 2);
                }
                if ((time->skip & DATETIME_SKIPS_MONTH) == 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addIntAsString2(ba, mon, 2);
                }
                else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
                }
            }
        }
        break;
        default: /*GXDLMS_DATE_FORMAT_MDY */
        {
            if ((time->extraInfo & DLMS_DATE_TIME_EXTRA_INFO_DST_BEGIN) != 0)
            {
                empty = 0;
                addDate = 1;
                ret = bb_addString(ba, GET_STR_FROM_EEPROM("BEGIN"));
            }
            else if ((time->extraInfo & DLMS_DATE_TIME_EXTRA_INFO_DST_END) != 0)
            {
                empty = 0;
                addDate = 1;
                ret = bb_addString(ba, GET_STR_FROM_EEPROM("END"));
            }
            else if ((time->skip & DATETIME_SKIPS_MONTH) == 0)
            {
                empty = 0;
                ret = bb_addIntAsString2(ba, mon, 2);
            }
            else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
            {
                if (!empty)
                {
                    ret = bb_setUInt8(ba, separator);
                }
                else
                {
                    empty = 0;
                }
                ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
            }
            if ((time->skip & DATETIME_SKIPS_DAY) == 0)
            {
                if (!empty)
                {
                    ret = bb_setUInt8(ba, separator);
                }
                else
                {
                    empty = 0;
                }
                if ((time->extraInfo & DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY) != 0)
                {
                    ret = bb_addString(ba, GET_STR_FROM_EEPROM("LASTDAY"));
                }
                else if ((time->extraInfo & DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2) != 0)
                {
                    ret = bb_addString(ba, GET_STR_FROM_EEPROM("LASTDAY2"));
                }
                else
                {
                    ret = bb_addIntAsString2(ba, day, 2);
                }
            }
            else if (addDate)
            {
                if (!empty)
                {
                    ret = bb_setUInt8(ba, separator);
                }
                else
                {
                    empty = 0;
                }
                ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
            }
            if (ret == 0)
            {
                if ((time->skip & DATETIME_SKIPS_YEAR) == 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addIntAsString(ba, (time->skip & DATETIME_SKIPS_YEAR) == 0 ? year : 0);
                }
                else if ((time->extraInfo & (DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY | DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY2)) != 0)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
                }
                else if (addDate)
                {
                    if (!empty)
                    {
                        ret = bb_setUInt8(ba, separator);
                    }
                    else
                    {
                        empty = 0;
                    }
                    ret = bb_addString(ba, GET_STR_FROM_EEPROM("*"));
                }
            }
        }
        break;
        }
    }
    addTime = (time->skip & (DATETIME_SKIPS_HOUR | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_SECOND)) != 0;
    if (!empty)
    {
        ret = bb_setUInt8(ba, ' ');
    }
    /*Add hours. */
    if ((time->skip & DATETIME_SKIPS_HOUR) == 0)
    {
        empty = 0;
        ret = bb_addIntAsString2(ba, hour, 2);
    }
    else if (addTime)
    {
        if (!empty)
        {
            ret = bb_setUInt8(ba, ':');
        }
        else
        {
            empty = 0;
        }
        ret = bb_setUInt8(ba, '*');
    }
    /*Add minutes. */
    if ((time->skip & DATETIME_SKIPS_MINUTE) == 0)
    {
        if (!empty)
        {
            ret = bb_setUInt8(ba, ':');
        }
        else
        {
            empty = 0;
        }
        ret = bb_addIntAsString2(ba, min, 2);
    }
    else if (addTime)
    {
        if (!empty)
        {
            ret = bb_setUInt8(ba, ':');
        }
        else
        {
            empty = 0;
        }
        ret = bb_setUInt8(ba, '*');
    }
    if (ret == 0)
    {
        /*Add seconds. */
        if ((time->skip & DATETIME_SKIPS_SECOND) == 0)
        {
            if (!empty)
            {
                ret = bb_setUInt8(ba, ':');
            }
            empty = 0;
            ret = bb_addIntAsString2(ba, sec, 2);
        }
        else if (addTime)
        {
            if (!empty)
            {
                ret = bb_setUInt8(ba, ':');
            }
            else
            {
                empty = 0;
            }
            ret = bb_setUInt8(ba, '*');
        }
    }
    /*Add milliseconds. */
    if (ret == 0 &&
        (time->skip & DATETIME_SKIPS_MS) == 0 &&
        time->millisecond != 0)
    {
        if (!empty)
        {
            ret = bb_setUInt8(ba, '.');
        }
        empty = 0;
        if (ret == 0)
        {
            ret = bb_addIntAsString2(ba, time->millisecond, 2);
        }
    }
    if (ret == 0 &&
        time->deviation != (short)0x8000 && (time->skip & DATETIME_SKIPS_DEVITATION) == 0)
    {
        short tmp = time->deviation;
#ifndef DLMS_USE_UTC_TIME_ZONE
        tmp = -tmp;
#endif /*DLMS_USE_UTC_TIME_ZONE */
        if ((ret = bb_addString(ba, " UTC")) == 0)
        {
            if (tmp < 0)
            {
                ret = bb_addString(ba, "-");
            }
            else
            {
                ret = bb_addString(ba, "+");
            }
            if (ret == 0 &&
                (ret = bb_addIntAsString2(ba, (int)(tmp / 60), 2)) == 0 &&
                (ret = bb_addString(ba, ":")) == 0 &&
                (ret = bb_addIntAsString2(ba, (int)(tmp % 60), 2)) == 0)
            {
            }
        }
    }
    /*Add end of string, but that is not added to the length. */
    if (ret == 0)
    {
        ret = bb_setUInt8(ba, '\0');
        --ba->size;
    }
    return ret;
}
#endif /*!defined(GX_DLMS_MICROCONTROLLER) */

void time_copy(
    gxtime *trg,
    gxtime *src)
{
    trg->extraInfo = src->extraInfo;
    trg->skip = src->skip;
    trg->status = src->status;
    trg->value = src->value;
#ifdef DLMS_USE_EPOCH_TIME
    trg->weekday = src->weekday;
#endif
    trg->deviation = src->deviation;
    trg->millisecond = src->millisecond;
}

void time_addTime(
    gxtime *time,
    int hours,
    int minutes,
    int seconds)
{
#ifdef DLMS_USE_EPOCH_TIME
    time_addHours(time, hours);
    time_addMinutes(time, minutes);
    time_addSeconds(time, seconds);
#else
    time->value.tm_hour += hours;
    time->value.tm_min += minutes;
    time->value.tm_sec += seconds;
    gxmktime(&time->value);
#endif /* DLMS_USE_EPOCH_TIME */
}

int time_compareWithDiff(
    gxtime *value1,
    uint32_t value2,
    short deviationDiff)
{
    uint16_t year1;
    unsigned char month1, day1, hour1, minute1, second1;
    uint16_t year2;
    unsigned char month2, day2, hour2, minute2, second2;

    if (value2 == 0xFFFFFFFF)
    {
        return 1;
    }

#ifdef DLMS_USE_EPOCH_TIME
    time_fromUnixTime2(time_toUnixTime2(value1), &year1, &month1,
                       &day1, &hour1, &minute1, &second1, NULL);
#else
    year1 = (uint16_t)(1900 + value1->value.tm_year);
    month1 = (unsigned char)(1 + value1->value.tm_mon);
    day1 = (unsigned char)(value1->value.tm_mday);
    hour1 = (unsigned char)(value1->value.tm_hour);
    minute1 = (unsigned char)(value1->value.tm_min);
    second1 = (unsigned char)(value1->value.tm_sec);
#endif /*DLMS_USE_EPOCH_TIME */

    if (deviationDiff != (short)0x8000)
    {
#ifndef DLMS_USE_UTC_TIME_ZONE
        value2 += (60 * deviationDiff);
#else
        value2 -= (60 * deviationDiff);
#endif /*DLMS_USE_UTC_TIME_ZONE */
    }
    time_fromUnixTime2(value2, &year2, &month2,
                       &day2, &hour2, &minute2, &second2, NULL);
    if ((value1->skip & (DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_HOUR | DATETIME_SKIPS_DAY | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_YEAR)) != 0)
    {
        uint32_t val1 = 0, val2 = 0;
        if ((value1->skip & DATETIME_SKIPS_SECOND) == 0)
        {
            val1 = second1;
            val2 = second2;
        }
        if ((value1->skip & DATETIME_SKIPS_MINUTE) == 0)
        {
            val1 += 60L * minute1;
            val2 += 60L * minute2;
        }
        if ((value1->skip & DATETIME_SKIPS_HOUR) == 0)
        {
            val1 += 3600L * hour1;
            val2 += 3600L * hour2;
        }
        if ((value1->skip & DATETIME_SKIPS_DAY) == 0)
        {
            val1 += 24L * 3600L * day1;
            val2 += 24L * 3600L * day2;
        }
        if ((value1->skip & DATETIME_SKIPS_MONTH) == 0)
        {
            if ((value1->skip & DATETIME_SKIPS_YEAR) == 0)
            {
                if (year1 != year2)
                {
                    return year1 < year2 ? -1 : 1;
                }
                if (month1 != month2)
                {
                    return month1 < month2 ? -1 : 1;
                }
            }
            else if (month1 != month2)
            {
                return month1 < month2 ? -1 : 1;
            }
        }
        else if ((value1->skip & DATETIME_SKIPS_YEAR) == 0)
        {
            if (year1 != year2)
            {
                return year1 < year2 ? -1 : 1;
            }
        }
        if (val1 != val2)
        {
            return val1 < val2 ? -1 : 1;
        }
        return 0;
    }
    if (time_toUnixTime2(value1) == value2)
    {
        return 0;
    }
    return time_toUnixTime2(value1) < value2 ? -1 : 1;
}

int time_compare2(
    gxtime *value1,
    uint32_t value2)
{
    return time_compareWithDiff(value1, value2, value1->deviation);
}

int time_compare(
    gxtime *value1,
    gxtime *value2)
{
    /*Compare using UTC times. */
    return time_compareWithDiff(value1, time_toUnixTime2(value2), value1->deviation);
}

int time_fromUnixTime2(
    uint32_t epoch,
    uint16_t *year,
    unsigned char *month,
    unsigned char *day,
    unsigned char *hour,
    unsigned char *minute,
    unsigned char *second,
    unsigned char *dayOfWeek)
{
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t e;
    uint32_t f;

    /*Retrieve hours, minutes and seconds */
    if (second != NULL)
    {
        *second = epoch % 60;
    }
    epoch /= 60;
    if (minute != NULL)
    {
        *minute = epoch % 60;
    }
    epoch /= 60;
    if (hour != NULL)
    {
        *hour = epoch % 24;
    }
    epoch /= 24;
    /*Convert Unix time to date */
    a = (uint32_t)((4 * epoch + 102032) / 146097 + 15);
    b = (uint32_t)(epoch + 2442113 + a - (a / 4));
    c = (20 * b - 2442) / 7305;
    d = b - 365 * c - (c / 4);
    e = d * 1000 / 30601;
    f = d - e * 30 - e * 601 / 1000;
    /*January and February are counted as months 13 and 14 of the previous year */
    if (e <= 13)
    {
        c -= 4716;
        e -= 1;
    }
    else
    {
        c -= 4715;
        e -= 13;
    }
    /*Retrieve year, month and day */
    if (year != NULL)
    {
        *year = (uint16_t)c;
    }
    if (month != NULL)
    {
        *month = (unsigned char)e;
    }
    if (day != NULL)
    {
        *day = (unsigned char)f;
    }
    if (dayOfWeek != NULL)
    {
        /*Calculate day of week */
        *dayOfWeek = time_dayOfWeek((uint16_t)c, (unsigned char)e, (unsigned char)f);
    }
    return 0;
}

int time_fromUnixTime3(
    const gxtime *time,
    uint16_t *year,
    unsigned char *month,
    unsigned char *day,
    unsigned char *hour,
    unsigned char *minute,
    unsigned char *second,
    unsigned char *dayOfWeek)
{
#ifdef DLMS_USE_EPOCH_TIME
    int ret = time_fromUnixTime2(time->value, year, month,
                                day, hour, minute, second, dayOfWeek);
    if (ret == 0 && dayOfWeek != NULL && weekday_active(time))
    {
        *dayOfWeek = weekday_value(time);
    }
    return ret;
#else
    if (year != NULL)
    {
        *year = (uint16_t)(1900 + time->value.tm_year);
    }
    if (month != NULL)
    {
        *month = (unsigned char)(1 + time->value.tm_mon);
    }
    if (day != NULL)
    {
        *day = (unsigned char)(time->value.tm_mday);
    }
    if (hour != NULL)
    {
        *hour = (unsigned char)(time->value.tm_hour);
    }
    if (minute != NULL)
    {
        *minute = (unsigned char)(time->value.tm_min);
    }
    if (second != NULL)
    {
        *second = (unsigned char)(time->value.tm_sec);
    }
    if (dayOfWeek != NULL)
    {
        *dayOfWeek = weekday_active(time) ? weekday_value(time) :
            time_dayOfWeek((uint16_t)(1900 + time->value.tm_year),
                                  (unsigned char)(1 + time->value.tm_mon),
                                  (unsigned char)time->value.tm_mday);
    }
    return 0;
#endif /*DLMS_USE_EPOCH_TIME */
}

/*https://en.wikipedia.org/wiki/Zeller%27s_congruence */
unsigned char time_dayOfWeek(
    uint16_t year,
    unsigned char month,
    unsigned char day)
{
    uint16_t h, j, k;
    if (month <= 2)
    {
        month += 12;
        year -= 1;
    }
    j = year / 100;
    k = year % 100;
    h = day + (26 * (month + 1) / 10) + k + (k / 4) + (5 * j) + (j / 4);
    return ((h + 5) % 7) + 1;
}

#ifndef DLMS_USE_EPOCH_TIME
/*Get date time from Epoch time. */
int time_fromUnixTime(uint32_t epoch, struct tm *time)
{
    uint16_t year;
    unsigned char month, day, hour, minute, second, dayOfWeek;
    time_fromUnixTime2(epoch, &year, &month,
                       &day, &hour, &minute, &second, &dayOfWeek);
    memset(time, 0, sizeof(struct tm));
    time->tm_sec = second;
    time->tm_min = minute;
    time->tm_hour = hour;
    time->tm_year = year - 1900;
    time->tm_mon = month - 1;
    time->tm_mday = day;
    time->tm_wday = dayOfWeek;
    return 0;
}

/* Convert date time to Epoch time. */
uint32_t time_toUnixTime(struct tm *time)
{
    return (uint32_t)gxmktime(time);
}
#endif /*DLMS_USE_EPOCH_TIME */

/* Convert date time to Epoch time. */
uint32_t time_toUnixTime2(gxtime *time)
{
    uint32_t value;

    gxtime tmp = *time;
    if ((time->extraInfo & DLMS_DATE_TIME_EXTRA_INFO_LAST_DAY) != 0)
    {
        unsigned char days = time_getDays(time);
        unsigned char max = date_daysInMonth(time_getYears(time), time_getMonths(time));
        time_addDays(&tmp, max - days);
    }
#ifdef DLMS_USE_EPOCH_TIME
    value = tmp.value;
    if (tmp.deviation != 0 && time->deviation != (short)0x8000)
    {
#ifdef DLMS_USE_UTC_TIME_ZONE
        value -= 60 * tmp.deviation;
#else
        value += 60 * tmp.deviation;
#endif /*DLMS_USE_UTC_TIME_ZONE */
    }
#else
    value = (uint32_t)gxmktime(&tmp.value);
#endif /*DLMS_USE_EPOCH_TIME */
    return value;
}

int time_getDeviation(gxtime *value1)
{
#ifdef DLMS_USE_UTC_TIME_ZONE
    return -value1->deviation;
#else
    return value1->deviation;
#endif /*DLMS_USE_UTC_TIME_ZONE */
}

int time_toUTC(gxtime *value)
{
    /*Convert time to UCT if time zone is given. */
    if (value->deviation != 0 && value->deviation != (short)0x8000)
    {
        time_addMinutes(value, time_getDeviation(value));
        value->deviation = 0;
        /*DST deviation is included to deviation. Remove status. */
        value->status &= ~DLMS_CLOCK_STATUS_DAYLIGHT_SAVE_ACTIVE;
    }
    return 0;
}

/* Get next scheduled date in UTC time. */
uint32_t time_getNextScheduledDate(uint32_t start, gxtime *value)
{
    weekday_parts parts;
    if (weekday_active(value))
    {
        if (weekday_extract(value, &parts) != 0)
        {
            return 0xFFFFFFFFUL;
        }
        return weekday_next(start, &parts);
    }
    if ((value->skip & (DATETIME_SKIPS_SECOND | DATETIME_SKIPS_MINUTE | DATETIME_SKIPS_HOUR | DATETIME_SKIPS_DAY | DATETIME_SKIPS_MONTH | DATETIME_SKIPS_YEAR)) == 0)
    {
        /*If time is in the past. */
        if (time_toUnixTime2(value) < start)
        {
            start = 0xFFFFFFFF;
        }
        else
        {
            start = time_toUnixTime2(value);
        }
    }
    else
    {
        uint32_t offset;
        if ((value->skip & DATETIME_SKIPS_SECOND) == 0)
        {
            offset = ((60 + (time_toUnixTime2(value) % 60)) - (start % 60));
            if (offset % 60 == 0)
            {
                start += 60;
            }
            else
            {
                start += offset % 60;
            }
        }
        if ((value->skip & DATETIME_SKIPS_MINUTE) == 0)
        {
            offset = ((3600L + (time_toUnixTime2(value) % 3600L)) - (start % 3600L));
            if (offset % 3600L == 0)
            {
                start += 3600L;
            }
            else
            {
                start += offset % 3600L;
            }
        }
        if ((value->skip & DATETIME_SKIPS_HOUR) == 0)
        {
            offset = ((24 * 3600L + (time_toUnixTime2(value) % (24 * 3600L))) - (start % (24 * 3600L)));
            if (offset % (24L * 3600L) == 0)
            {
                start += 24L * 3600L;
            }
            else
            {
                start += offset % (24L * 3600L);
            }
        }
        if ((value->skip & DATETIME_SKIPS_DAY) == 0)
        {
            /*Get current time. */
            unsigned char currentMonth = time_getMonths2(start);
            uint16_t currentYear = time_getYears2(start);
            uint16_t currentDay = date_getYearDay(time_getDays2(start), currentMonth, currentYear);
            /*Get executed time. */
            uint16_t executed;
            unsigned char month;
            uint16_t year;
            /*If year is not given it's count from the current date. */
            if ((value->skip & DATETIME_SKIPS_YEAR) == 0)
            {
                year = time_getYears(value);
            }
            else
            {
                year = time_getYears2(start);
            }
            /*If month is not given it's count from the current date. */
            if ((value->skip & DATETIME_SKIPS_MONTH) == 0)
            {
                month = time_getMonths(value);
            }
            else
            {
                month = time_getMonths2(start);
                if (date_getYearDay(time_getDays(value), month, year) < currentDay)
                {
                    ++month;
                }
            }
            executed = date_getYearDay(time_getDays(value), month, year);
            if (executed < currentDay)
            {
                if (date_isleap(year))
                {
                    executed += 366;
                }
                else
                {
                    executed += 365;
                }
            }
            if (executed != currentDay)
            {
                offset = (executed - currentDay);
                offset *= 24;
                offset *= 3600;
                start += offset;
            }
        }
        else if ((value->skip & DATETIME_SKIPS_MONTH) == 0)
        {
            uint16_t year = time_getYears2(start);
            uint32_t offset;
            if (date_isleap(year))
            {
                offset = 367;
            }
            else
            {
                offset = 366;
            }
            offset -= date_getYearDay(time_getDays2(start), time_getMonths2(start), year);
            offset *= 24;
            offset *= 3600;
            start += offset;
        }
    }
    return start;
}

/* Fixed English vocabulary: no locale state, heap or writable global state. */
static const char weekday_names[] = "Monday\0Tuesday\0Wednesday\0Thursday\0Friday\0Saturday\0Sunday";

const char *time_getDayOfWeekName(unsigned char dayOfWeek)
{
    const char *name = weekday_names;
    unsigned char i;
    if (dayOfWeek < 1 || dayOfWeek > 7)
    {
        return NULL;
    }
    for (i = 1; i < dayOfWeek; ++i)
    {
        name += strlen(name) + 1;
    }
    return name;
}

static char weekday_ascii_lower(char ch)
{
    return ch >= 'A' && ch <= 'Z' ? (char)(ch + ('a' - 'A')) : ch;
}

int time_parseDayOfWeek(const char *name, unsigned char *dayOfWeek)
{
    unsigned char i;
    unsigned int j, length;
    const char *candidate;
    if (name == NULL || dayOfWeek == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* Bound the scan to the longest supported name. */
    for (length = 0; length < 10 && name[length] != 0; ++length)
    {
    }
    for (i = 1; i <= 7; ++i)
    {
        candidate = time_getDayOfWeekName(i);
        if (length != 3 && length != strlen(candidate))
        {
            continue;
        }
        for (j = 0; j < length; ++j)
        {
            if (weekday_ascii_lower(name[j]) != weekday_ascii_lower(candidate[j]))
            {
                break;
            }
        }
        if (j == length)
        {
            *dayOfWeek = i;
            return 0;
        }
    }
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
}

static int weekday_field(const char **text, unsigned int minimum, unsigned int maximum, unsigned int *value)
{
    const char *p = *text;
    unsigned int number = 0, digit;
    if (*p == '*')
    {
        do
        {
            ++p;
        } while (*p == '*');
        *value = 0xFFFF;
    }
    else
    {
        if (*p < '0' || *p > '9')
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        do
        {
            digit = (unsigned int)(*p - '0');
            if (number > (maximum - digit) / 10)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            number = number * 10 + digit;
            ++p;
        } while (*p >= '0' && *p <= '9');
        if (number < minimum || number > maximum)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        *value = number;
    }
    *text = p;
    return 0;
}

static int weekday_schedule_valid(const weekday_parts *s)
{
    return s != NULL && s->dayOfWeek >= 1 && s->dayOfWeek <= 7 &&
        (s->year == 0xFFFF || (s->year >= 1970 && s->year <= 2106)) &&
        (s->month == 0xFF || (s->month >= 1 && s->month <= 12)) &&
        (s->hour == 0xFF || s->hour <= 23) &&
        (s->minute == 0xFF || s->minute <= 59) &&
        (s->second == 0xFF || s->second <= 59);
}

static int weekday_parse(const char *text, weekday_parts *schedule)
{
    weekday_parts parsed;
    char name[10], date_separator, time_separator;
    unsigned int i = 0, field;
    if (text == NULL || schedule == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    memset(&parsed, 0, sizeof(parsed));
    while (i < sizeof(name) - 1 && ((*text >= 'A' && *text <= 'Z') || (*text >= 'a' && *text <= 'z')))
    {
        name[i++] = *text++;
    }
    name[i] = 0;
    if (time_parseDayOfWeek(name, &parsed.dayOfWeek) != 0 || (*text != '/' && *text != '.'))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    date_separator = *text++;
    if (weekday_field(&text, 1, 12, &field) != 0 || *text != date_separator)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    parsed.month = field == 0xFFFF ? 0xFF : (unsigned char)field;
    ++text;
    if (weekday_field(&text, 1970, 2106, &field) != 0 || *text != ' ')
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    parsed.year = (uint16_t)field;
    while (*text == ' ')
    {
        ++text;
    }
    if (weekday_field(&text, 0, 23, &field) != 0 || (*text != ':' && *text != '.'))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    parsed.hour = field == 0xFFFF ? 0xFF : (unsigned char)field;
    time_separator = *text++;
    if (weekday_field(&text, 0, 59, &field) != 0 || *text != time_separator)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    parsed.minute = field == 0xFFFF ? 0xFF : (unsigned char)field;
    ++text;
    if (weekday_field(&text, 0, 59, &field) != 0 || *text != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    parsed.second = field == 0xFFFF ? 0xFF : (unsigned char)field;
    *schedule = parsed;
    return 0;
}

static char *weekday_write_field(char *p, unsigned int value, unsigned int wildcard, unsigned int width)
{
    unsigned int divisor = 1, i;
    if (value == wildcard)
    {
        *p++ = '*';
        return p;
    }
    for (i = 1; i < width; ++i)
    {
        divisor *= 10;
    }
    do
    {
        *p++ = (char)('0' + value / divisor);
        value %= divisor;
        divisor /= 10;
    } while (divisor != 0);
    return p;
}

static int weekday_format(const weekday_parts *schedule, char *buffer, uint16_t capacity)
{
    char text[32], *p = text;
    const char *name;
    size_t size;
    if (!weekday_schedule_valid(schedule) || buffer == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    name = time_getDayOfWeekName(schedule->dayOfWeek);
    while (*name != 0)
    {
        *p++ = *name++;
    }
    *p++ = '/';
    p = weekday_write_field(p, schedule->month, 0xFF, 2);
    *p++ = '/';
    p = weekday_write_field(p, schedule->year, 0xFFFF, 4);
    *p++ = ' ';
    p = weekday_write_field(p, schedule->hour, 0xFF, 2);
    *p++ = ':';
    p = weekday_write_field(p, schedule->minute, 0xFF, 2);
    *p++ = ':';
    p = weekday_write_field(p, schedule->second, 0xFF, 2);
    *p++ = 0;
    size = (size_t)(p - text);
    if (size > capacity)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    memcpy(buffer, text, size);
    return 0;
}

static uint32_t weekday_next(uint32_t start, const weekday_parts *schedule)
{
    uint32_t date, offset, candidate;
    uint16_t year;
    unsigned char month;
    unsigned int hour, minute, second;
    if (!weekday_schedule_valid(schedule) || start == 0xFFFFFFFFUL)
    {
        return 0xFFFFFFFFUL;
    }
    date = start - start % 86400UL;
    for (;;)
    {
        time_fromUnixTime2(date, &year, &month, NULL, NULL, NULL, NULL, NULL);
        if (schedule->year != 0xFFFF && year > schedule->year)
        {
            break;
        }
        if ((schedule->year == 0xFFFF || schedule->year == year) &&
            (schedule->month == 0xFF || schedule->month == month) &&
            ((date / 86400UL + 3) % 7 + 1) == schedule->dayOfWeek)
        {
            for (hour = schedule->hour == 0xFF ? 0 : schedule->hour; hour < 24; ++hour)
            {
                for (minute = schedule->minute == 0xFF ? 0 : schedule->minute; minute < 60; ++minute)
                {
                    for (second = schedule->second == 0xFF ? 0 : schedule->second; second < 60; ++second)
                    {
                        offset = hour * 3600UL + minute * 60UL + second;
                        if (offset >= start - date && offset < 0xFFFFFFFFUL - date)
                        {
                            candidate = date + offset;
                            return candidate;
                        }
                        if (schedule->second != 0xFF)
                        {
                            break;
                        }
                    }
                    if (schedule->minute != 0xFF)
                    {
                        break;
                    }
                }
                if (schedule->hour != 0xFF)
                {
                    break;
                }
            }
        }
        if (date > 0xFFFFFFFFUL - 86400UL)
        {
            break;
        }
        date += 86400UL;
        /* Once past the first day, every second of the day is eligible. */
        start = date;
    }
    return 0xFFFFFFFFUL;
}
int time_parseWeekdaySchedule(const char *text, gxtime *schedule)
{
    weekday_parts parts;
    gxtime parsed;
    int ret;
    if (schedule == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    ret = weekday_parse(text, &parts);
    if (ret != 0)
    {
        return ret;
    }
    memset(&parsed, 0, sizeof(parsed));
    /* Valid anchor date prevents wildcard placeholders from changing fields. */
    time_init(&parsed, parts.year == 0xFFFF ? 2000 : parts.year,
        parts.month == 0xFF ? 1 : parts.month, 1,
        parts.hour == 0xFF ? 0 : parts.hour,
        parts.minute == 0xFF ? 0 : parts.minute,
        parts.second == 0xFF ? 0 : parts.second, 0xFFFF, 0);
#ifdef DLMS_USE_EPOCH_TIME
    if (parts.year != 0xFFFF && time_getYears(&parsed) != parts.year)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif
    parsed.skip = (DATETIME_SKIPS)(DATETIME_SKIPS_DAY | DATETIME_SKIPS_MS |
        (parts.year == 0xFFFF ? DATETIME_SKIPS_YEAR : 0) |
        (parts.month == 0xFF ? DATETIME_SKIPS_MONTH : 0) |
        (parts.hour == 0xFF ? DATETIME_SKIPS_HOUR : 0) |
        (parts.minute == 0xFF ? DATETIME_SKIPS_MINUTE : 0) |
        (parts.second == 0xFF ? DATETIME_SKIPS_SECOND : 0));
#ifdef DLMS_USE_EPOCH_TIME
    parsed.weekday = parts.dayOfWeek;
#else
    parsed.value.tm_wday = parts.dayOfWeek;
#endif
    *schedule = parsed;
    return 0;
}

int time_weekdayScheduleToString(const gxtime *schedule, char *buffer, uint16_t capacity)
{
    weekday_parts parts;
    if (weekday_extract(schedule, &parts) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return weekday_format(&parts, buffer, capacity);
}