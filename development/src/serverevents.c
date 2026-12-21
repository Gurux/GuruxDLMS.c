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
#include "../include/serverevents.h"
#include "../include/bytebuffer.h"
#ifndef DLMS_IGNORE_SERVER
#include "../include/gxget.h"
#ifdef DLMS_WELMEC
#include "../include/server.h"
#endif
#endif

#ifdef DLMS_DEBUG
#include <stdio.h>
#include <inttypes.h>
#endif /*DLMS_DEBUG */

#ifndef DLMS_IGNORE_SERVER
int svr_read(dlmsSettings *settings, gxValueEventArg *event)
{
    gxValueEventCollection args;
#ifndef DLMS_IGNORE_MALLOC
    gxValueEventArg *reference;
#endif
    int ret;
    if (settings == NULL || event == NULL || event->target == NULL || event->index == 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (event->error != 0)
    {
        return event->error;
    }
#ifdef DLMS_WELMEC
    if ((ret = svr_checkObjectScope(settings, event->target)) != 0)
    {
        return ret;
    }
#endif
    vec_init(&args);
#ifdef DLMS_IGNORE_MALLOC
    vec_attach(&args, event, 1, 1);
#else
    reference = event;
    args.data = &reference;
    args.capacity = 0x81;
    args.size = 1;
#endif
    svr_preRead(settings, &args);
    ret = event->error;
    if (ret == 0 && !event->handled)
    {
        ret = cosem_getValue(settings, event);
    }
    if (ret == 0)
    {
        svr_postRead(settings, &args);
        ret = event->error;
    }
    return ret;
}
#endif /* DLMS_IGNORE_SERVER */

void svr_notifyTrace(const char *str, int32_t err)
{
#ifdef DLMS_DEBUG
    if (err != 0)
    {
        char tmp[20];
        sprintf(tmp, " Error: %" PRId32, err);
        svr_trace(str, tmp);
    }
    else
    {
        svr_trace(str, " succeeded.");
    }
#else
    (void)str;
    (void)err;
#endif /* DLMS_DEBUG */
}

void svr_notifyTrace2(const char *str, const short ot, const unsigned char *ln,
                      int32_t err)
{
#ifdef DLMS_DEBUG
    if (err != 0)
    {
        char tmp[20];
        sprintf(tmp, " %d:%d.%d.%d.%d.%d.%d Error: %d", ot, ln[0], ln[1], ln[2],
                ln[3], ln[4], ln[5], err);
        svr_trace(str, tmp);
    }
    else
    {
        svr_trace(str, " succeeded.");
    }
#else
    (void)str;
    (void)ot;
    (void)ln;
    (void)err;
#endif /* DLMS_DEBUG */
}

void svr_notifyTrace3(const char *str, const char *value)
{
#ifdef DLMS_DEBUG
    svr_trace(str, value);
#else
    (void)str;
    (void)value;
#endif /* DLMS_DEBUG */
}

void svr_notifyTrace4(const char *str, gxByteBuffer *value)
{
#ifdef DLMS_DEBUG
    svr_notifyTrace5(str, value->data, value->size);
#else
    (void)str;
    (void)value;
#endif /* DLMS_DEBUG */
}

/*Server uses notify trace if DLMS_DEBUG is defined. */
void svr_notifyTrace5(const char *str, const unsigned char *value,
                      uint16_t length)
{
#ifdef DLMS_DEBUG
    int pos, index = 0;
#define COUNT 20
    static char tmp[3 * COUNT];
    for (pos = 0; pos != length; ++pos)
    {
        sprintf(tmp + (3 * index), "%02X ", value[pos]);
        ++index;
        if (index == COUNT)
        {
            tmp[sizeof(tmp) - 1] = '\0';
            svr_trace(str, tmp);
            index = 0;
        }
    }
    if (index != 0)
    {
        tmp[(3 * index) - 1] = '\0';
        svr_trace(str, tmp);
    }
#else
    (void)str;
    (void)value;
    (void)length;
#endif /* DLMS_DEBUG */
}
