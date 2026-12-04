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

#include "../include/publicKey.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)

#include "../include/errorcodes.h"

void pub_init(gxPublicKey *key)
{
    key->scheme = ECC_P256;
    BB_ATTACH(key->rawValue, key->buff, 0);
}

void pub_clear(gxPublicKey *key)
{
    key->scheme = ECC_P256;
    bb_clear(&key->rawValue);
}

int pub_fromRawBytes(
    gxPublicKey *key,
    gxByteBuffer *value)
{
    int ret = 0;
    bb_clear(&key->rawValue);
    if (bb_size(value) == 65)
    {
        key->scheme = ECC_P256;
    }
    else if (bb_size(value) == 97)
    {
        key->scheme = ECC_P384;
    }
    else if (bb_size(value) == 64)
    {
        /*Compression tag is not send in DLMS messages. */
        key->scheme = ECC_P256;
        ret = bb_setUInt8(&key->rawValue, 4);
    }
    else if (bb_size(value) == 96)
    {
        /*Compression tag is not send in DLMS messages. */
        key->scheme = ECC_P384;
        ret = bb_setUInt8(&key->rawValue, 4);
    }
    else
    {
        /*Invalid key. */
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (ret == 0)
    {
        ret = bb_set(&key->rawValue, value->data, value->size);
    }
    return ret;
}

int pub_getX(gxPublicKey *key, gxByteBuffer *value)
{
    int size;
    int ret;

    bb_clear(value);
    size = bb_size(&key->rawValue) / 2;
    ret = bb_subArray(&key->rawValue, 1, size, value);
    key->rawValue.position = 0;
    return ret;
}

int pub_getY(gxPublicKey *key, gxByteBuffer *value)
{
    int size;
    int ret;

    bb_clear(value);
    size = bb_size(&key->rawValue) / 2;
    ret = bb_subArray(&key->rawValue, 1 + size, size, value);
    key->rawValue.position = 0;
    return ret;
}

#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */

/* Keep disabled feature builds valid translation units. */
typedef int gx_publicKey_translation_unit;
