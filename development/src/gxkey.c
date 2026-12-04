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

#include "../include/gxmem.h"
#include "../include/gxkey.h"
#ifndef DLMS_IGNORE_MALLOC
gxKey *key_init(void *key, void *value)
{
    gxKey *obj = (gxKey *)gxmalloc(sizeof(gxKey));
    if (obj != NULL)
    {
        obj->key = key;
        obj->value = value;
    }
    return obj;
}

gxKey2 *key_init2(unsigned char key, void *value)
{
    gxKey2 *obj = (gxKey2 *)gxmalloc(sizeof(gxKey2));
    if (obj != NULL)
    {
        obj->key = key;
        obj->value = value;
    }
    return obj;
}

gxKey3 *key_init3(uint32_t key, void *value)
{
    gxKey3 *obj = (gxKey3 *)gxmalloc(sizeof(gxKey3));
    if (obj != NULL)
    {
        obj->key = key;
        obj->value = value;
    }
    return obj;
}

#endif /*DLMS_IGNORE_MALLOC */
