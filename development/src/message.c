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
#ifndef DLMS_IGNORE_MALLOC
#include "../include/gxmem.h"
#endif /*DLMS_IGNORE_MALLOC */

#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <limits.h>
#include <string.h>
#include "../include/message.h"
#include "../include/errorcodes.h"

#ifndef DLMS_IGNORE_MALLOC
/*Initialize gxByteBuffer. */
void mes_init(message *mes)
{
    mes->capacity = MESSAGE_CAPACITY;
    mes->data = (gxByteBuffer **)gxmalloc(mes->capacity * sizeof(gxByteBuffer *));
    if (mes->data == NULL)
    {
        mes->capacity = 0;
    }
    mes->size = 0;
    mes->attached = 0;
}
#endif /*DLMS_IGNORE_MALLOC */

void mes_attach(message *mes, gxByteBuffer **data, unsigned char capacity)
{
    mes->capacity = capacity;
    mes->data = data;
    mes->size = 0;
#ifndef DLMS_IGNORE_MALLOC
    mes->attached = 1;
#endif /*DLMS_IGNORE_MALLOC */
}

#ifndef DLMS_IGNORE_MALLOC
/*Push new message. */
int mes_push(message *mes, gxByteBuffer *item)
{
    if (mes->size == mes->capacity)
    {
        /* Reject a full growth step before narrowing or calling realloc with zero bytes. */
        if (mes->attached || (mes->capacity > UCHAR_MAX - MESSAGE_CAPACITY))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        mes->capacity += MESSAGE_CAPACITY;
        if (mes->data == NULL)
        {
            mes->data =
                (gxByteBuffer **)gxmalloc(mes->capacity * sizeof(gxByteBuffer *));
            if (mes->data == NULL)
            {
                mes->capacity = 0;
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
        }
        else
        {
            gxByteBuffer **old = mes->data;
#ifdef gxrealloc
            /*If compiler supports realloc. */
            mes->data = (gxByteBuffer **)gxrealloc(
                mes->data, mes->capacity * sizeof(gxByteBuffer *));
            if (mes->data == NULL)
            {
                mes->capacity -= MESSAGE_CAPACITY;
                mes->data = old;
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
#else
            /*If compiler doesn't support realloc. */
            mes->data =
                (gxByteBuffer **)gxmalloc(mes->capacity * sizeof(gxByteBuffer *));
            /*If not enought memory available. */
            if (mes->data == NULL)
            {
                mes->capacity -= MESSAGE_CAPACITY;
                mes->data = old;
                return DLMS_ERROR_CODE_OUTOFMEMORY;
            }
            memcpy(mes->data, old, sizeof(gxByteBuffer *) * mes->size);
            gxfree(old);
#endif /* gxrealloc       */
        }
    }
    mes->data[mes->size] = item;
    ++mes->size;
    return 0;
}
#endif /*DLMS_IGNORE_MALLOC */

void mes_clear(message *mes)
{
    int pos;
#ifdef DLMS_IGNORE_MALLOC
    for (pos = 0; pos != mes->capacity; ++pos)
    {
        mes->data[pos]->size = mes->data[pos]->position = 0;
    }
#else
    if (!mes->attached)
    {
        if (mes->size != 0)
        {
            for (pos = 0; pos != mes->size; ++pos)
            {
                gxfree(mes->data[pos]->data);
                gxfree(mes->data[pos]);
            }
        }
        if (mes->data != NULL)
        {
            gxfree(mes->data);
            mes->data = NULL;
        }
        mes->capacity = 0;
    }
#endif /*DLMS_IGNORE_MALLOC */
    mes->size = 0;
}
