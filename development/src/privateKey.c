//
// --------------------------------------------------------------------------
//  Gurux Ltd
//
//
//
// Filename:        $HeadURL$
//
// Version:         $Revision$,
//                  $Date$
//                  $Author$
//
// Copyright (c) Gurux Ltd
//
//---------------------------------------------------------------------------
//
//  DESCRIPTION
//
// This file is a part of Gurux Device Framework.
//
// Gurux Device Framework is Open Source software; you can redistribute it
// and/or modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; version 2 of the License.
// Gurux Device Framework is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU General Public License for more details.
//
// This code is licensed under the GNU General Public License v2.
// Full text may be retrieved at http://www.gnu.org/licenses/gpl-2.0.txt
//---------------------------------------------------------------------------

#include "../include/privateKey.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)

#include "../include/bytebuffer.h"
#include "../include/errorcodes.h"
#include "../include/bigInteger.h"
#include "../include/curve.h"
#include "../include/shamirs.h"

void priv_init(gxPrivateKey* key)
{
    key->scheme = ECC_P256;
    BB_ATTACH(key->rawValue, key->buff, 0);
    pub_init(&key->publicKey);
}
void priv_clear(gxPrivateKey* key)
{
    volatile unsigned char* p = key->buff;
    unsigned int count = sizeof(key->buff);
    while (count--) *p++ = 0;
    key->scheme = ECC_P256;
    bb_clear(&key->rawValue);
    pub_clear(&key->publicKey);
}

int priv_fromRawBytes(
    gxByteBuffer* value,
    gxPrivateKey* key)
{
    int ret = 0;
    //If private key is given
    if (bb_size(value) == 32)
    {
        key->scheme = ECC_P256;
    }
    else if (bb_size(value) == 48)
    {
        key->scheme = ECC_P384;
    }
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (ret == 0)
    {
        bigInteger scalar;
        gxCurve curve;
        bi_init(&scalar);
        if ((ret = curve_init(&curve, key->scheme)) != 0 ||
            (ret = bi_fromByteBuffer(&scalar, value)) != 0) return ret;
        if (bi_isZero(&scalar) || bi_compare(&scalar, &curve.n) >= 0)
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        { volatile unsigned char* p = (volatile unsigned char*)&scalar; unsigned int n = sizeof(scalar); while(n--) *p++=0; }
        if (ret) return ret;
        //Clear the public key associated with the private key.
        pub_clear(&key->publicKey);
        bb_clear(&key->rawValue);
        ret = bb_set(&key->rawValue, value->data, value->size);
    }
    return ret;
}

int priv_getPublicKey(gxPrivateKey* key, gxPublicKey* pub)
{
    int ret = 0;
    if (bb_size(&key->publicKey.rawValue) == 0)
    {
        //Public key = private key multiple by curve.G.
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
                for (pos = 0; pos < size; ++pos) {
                    raw[size-pos] = pos/4 < p.x.size ? (unsigned char)(p.x.data[pos/4] >> (8*(pos%4))) : 0;
                    raw[2*size-pos] = pos/4 < p.y.size ? (unsigned char)(p.y.data[pos/4] >> (8*(pos%4))) : 0;
                }
                bb_attach(&bb, raw, 1+2*size, sizeof(raw));
                ret = pub_fromRawBytes(&key->publicKey, &bb);
            }
        }
        { volatile unsigned char* p = (volatile unsigned char*)&pk; unsigned int n = sizeof(pk); while(n--) *p++=0; }
    }
    if (ret == 0 && pub != &key->publicKey)
    {
        pub->scheme = key->publicKey.scheme;
        bb_clear(&pub->rawValue);
        ret = bb_set(&pub->rawValue, key->publicKey.rawValue.data, key->publicKey.rawValue.size);
    }
    return ret;
}
#endif //defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
