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

#include <stddef.h>
#include "../include/privateKey.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)

#include "../include/bytebuffer.h"
#include "../include/errorcodes.h"
#include "../include/bigInteger.h"
#include "../include/curve.h"
#include "../include/shamirs.h"

void priv_init(gxPrivateKey *key)
{
    key->scheme = ECC_P256;
    BB_ATTACH(key->rawValue, key->buff, 0);
    pub_init(&key->publicKey);
}
void priv_clear(gxPrivateKey *key)
{
    volatile unsigned char *p = key->buff;
    unsigned int count = sizeof(key->buff);
    while (count--)
    {
        *p++ = 0;
    }
    key->scheme = ECC_P256;
    bb_clear(&key->rawValue);
    pub_clear(&key->publicKey);
}

int priv_validateScalar(ECC scheme, gxByteBuffer *value)
{
    gxCurve curve;
    bigInteger scalar;
    volatile unsigned char *p = (volatile unsigned char *)&scalar;
    unsigned int n = sizeof(scalar);
    int ret;
    if (value == NULL || value->data == NULL || (scheme != ECC_P256 && scheme != ECC_P384) ||
        value->size != (scheme == ECC_P256 ? 32 : 48) || value->size > bb_getCapacity(value))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    bi_init(&scalar);
    ret = curve_init(&curve, scheme);
    if (ret == 0 && (ret = bi_fromByteBuffer(&scalar, value)) == 0 &&
        (bi_isZero(&scalar) || bi_compare(&scalar, &curve.n) >= 0))
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    while (n-- != 0)
    {
        *p++ = 0;
    }
    return ret;
}

int priv_fromRawBytes(gxByteBuffer *value, gxPrivateKey *key)
{
    ECC scheme;
    int ret;
    if (key == NULL || value == NULL || (value->size != 32 && value->size != 48))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    scheme = value->size == 32 ? ECC_P256 : ECC_P384;
    ret = priv_validateScalar(scheme, value);
    if (ret == 0)
    {
        key->scheme = scheme;
        pub_clear(&key->publicKey);
        bb_clear(&key->rawValue);
        ret = bb_set(&key->rawValue, value->data, value->size);
    }
    return ret;
}

int priv_getPublicKey(gxPrivateKey *key, gxPublicKey *pub)
{
    int ret = 0;
    if (bb_size(&key->publicKey.rawValue) == 0)
    {
        /*Public key = private key multiple by curve.G. */
        bigInteger pk;
        bigInteger tmp;
        gxCurve curve;
        bi_init(&pk);
        bi_init(&tmp);
        if ((ret = bi_fromByteBuffer(&pk, &key->rawValue)) == 0 &&
            (ret = curve_init(&curve, key->scheme)) == 0)
        {
            gxEccPoint p;
            eccPoint_init(&p);
            ret = shamirs_pointMulti(&curve, &p, &curve.g, &pk);
            if (ret == 0)
            {
                unsigned int size = key->scheme == ECC_P256 ? 32 : 48, pos;
                unsigned char raw[PUBLIC_KEY_SIZE];
                gxByteBuffer bb;
                raw[0] = 4;
                for (pos = 0; pos < size; ++pos)
                {
                    raw[size - pos] = pos / 4 < p.x.size ? (unsigned char)(p.x.data[pos / 4] >> (8 * (pos % 4))) : 0;
                    raw[2 * size - pos] = pos / 4 < p.y.size ? (unsigned char)(p.y.data[pos / 4] >> (8 * (pos % 4))) : 0;
                }
                bb_attach(&bb, raw, 1 + 2 * size, sizeof(raw));
                ret = pub_fromRawBytes(&key->publicKey, &bb);
            }
        }
        {
            volatile unsigned char *p = (volatile unsigned char *)&pk;
            unsigned int n = sizeof(pk);
            while (n--)
            {
                *p++ = 0;
            }
        }
    }
    if (ret == 0 && pub != &key->publicKey)
    {
        pub->scheme = key->publicKey.scheme;
        bb_clear(&pub->rawValue);
        ret = bb_set(&pub->rawValue, key->publicKey.rawValue.data, key->publicKey.rawValue.size);
    }
    return ret;
}
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */

/* Keep disabled feature builds valid translation units. */
typedef int gx_privateKey_translation_unit;
