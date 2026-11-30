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

#include "../include/gxecdsa.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "../include/helpers.h"
#include <string.h>
#include "../include/errorcodes.h"
#include "../include/bigInteger.h"
#include "../include/eccPoint.h"
#include "../include/curve.h"
#include "../include/shamirs.h"
#ifdef DLMS_SECURITY_SUITE_1
#include "../include/gxsha256.h"
#endif //DLMS_SECURITY_SUITE_1
#ifdef DLMS_SECURITY_SUITE_2
#include "../include/gxsha384.h"
#endif //DLMS_SECURITY_SUITE_2

#ifdef DLMS_SECURITY_SUITE_2
#define HASH_SIZE 48
#else
#define HASH_SIZE 32
#endif //DLMS_SECURITY_SUITE_1

static void gxecdsa_erase(void* value, size_t size);

static int gxecdsa_fixed(bigInteger* value, gxByteBuffer* output, unsigned int size)
{
    unsigned int pos;
    int ret = bb_capacity(output, output->size + size);
    if (ret) return ret;
    for (pos = size; pos > 0; --pos) {
        unsigned int i = pos - 1;
        output->data[output->size++] = i/4 < value->size ? (unsigned char)(value->data[i/4] >> (8*(i%4))) : 0;
    }
    return 0;
}

int gxecdsa_getSchemeSize(ECC scheme)
{
    return scheme == ECC_P256 ? 32 : 48;
}

static gxecdsa_randomProvider gxecdsa_rng;
static void* gxecdsa_rngContext;
void gxecdsa_setRandomProvider(gxecdsa_randomProvider provider, void* context)
{
    gxecdsa_rng = provider; gxecdsa_rngContext = context;
}
int gxecdsa_random(unsigned char* data, unsigned int count)
{
    if (!gxecdsa_rng || !data) return DLMS_ERROR_CODE_INVALID_PARAMETER;
    return gxecdsa_rng(gxecdsa_rngContext, data, count);
}

/* Rejection sampling avoids biased or out-of-range private scalars. */
int gxecdsa_getRandomNumber(bigInteger* N, gxByteBuffer* value)
{
    int ret;
    unsigned int tries, size = (bi_getUsedBits(N) + 7) / 8;
    bigInteger scalar;
    bi_init(&scalar);
    if ((ret = bb_capacity(value, size)) != 0) return ret;
    for (tries = 0; tries != 128; ++tries) {
        value->size = size; value->position = 0;
        if ((ret = gxecdsa_random(value->data, size)) != 0) break;
        if ((ret = bi_fromByteBuffer(&scalar, value)) != 0) break;
        if (!bi_isZero(&scalar) && bi_compare(&scalar, N) < 0) { gxecdsa_erase(&scalar, sizeof(scalar)); return 0; }
    }
    gxecdsa_erase(&scalar, sizeof(scalar));
    gxecdsa_erase(value->data, size);
    bb_empty(value);
    return ret ? ret : DLMS_ERROR_CODE_INVALID_PARAMETER;
}

int gxecdsa_verify(gxPublicKey* key,
    gxByteBuffer* signature,
    gxByteBuffer* data)
{
    int ret;
    unsigned char BUFFER[HASH_SIZE];
    gxByteBuffer bb;
    BB_ATTACH(bb, BUFFER, 0);
    if (!key || !signature || !data || key->rawValue.size != 1+2*gxecdsa_getSchemeSize(key->scheme) || signature->size != 2*gxecdsa_getSchemeSize(key->scheme))
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    /* Validate the peer point before using it in signature arithmetic. */
    {
        gxPrivateKey unit;
        gxByteBuffer checked;
        unsigned char checkedRaw[48];
        unsigned int size = gxecdsa_getSchemeSize(key->scheme);
        priv_init(&unit); unit.scheme = key->scheme;
        memset(unit.buff, 0, sizeof(unit.buff)); unit.buff[size - 1] = 1; unit.rawValue.size = size;
        BB_ATTACH(checked, checkedRaw, 0);
        ret = gxecdsa_generateSecret(&unit, key, &checked);
        priv_clear(&unit); gxecdsa_erase(checkedRaw, sizeof(checkedRaw));
        if (ret) return ret;
    }
    if (key->scheme == ECC_P256)
    {
#ifdef DLMS_SECURITY_SUITE_1
        ret = gxsha256_hash(data, &bb);
#else
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif //DLMS_SECURITY_SUITE_1
    }
#ifdef DLMS_SECURITY_SUITE_2
    else if (key->scheme == ECC_P384)
    {
        ret = gxsha384_hash(data, &bb);
    }
#endif //DLMS_SECURITY_SUITE_2
    else
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (ret == 0)
    {
        bigInteger u1;
        bi_init(&u1);
        gxCurve curve;
        if ((ret = curve_init(&curve, key->scheme)) == 0 &&
            (ret = bi_fromByteBuffer(&u1, &bb)) == 0)
        {
            int size = gxecdsa_getSchemeSize(key->scheme);
            //u2 = sigR
            bigInteger u2, sigR;
            bi_init(&u2);
            bi_init(&sigR);
            if ((ret = bb_subArray(signature, 0, size, &bb)) == 0 &&
                (ret = bi_fromByteBuffer(&u2, &bb)) == 0)
            {
                ret = bb_subArray(signature, size, size, &bb);
                //w = sigS;
                bigInteger w;
                bi_init(&w);
                if ((ret = bi_fromByteBuffer(&w, &bb)) == 0)
                {
                    if (bi_isZero(&w) || bi_compare(&w, &curve.n) >= 0 || bi_isZero(&u2) || bi_compare(&u2, &curve.n) >= 0)
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    bi_inv(&w, &curve.n);
                    bi_multiply(&u1, &w);
                    bi_mod(&u1, &curve.n);
                    bi_copy(&sigR, &u2);
                    bi_multiply(&u2, &w);
                    bi_mod(&u2, &curve.n);
                    gxEccPoint tmp;
                    if ((ret = eccPoint_init(&tmp)) == 0 &&
                        (ret = shamirs_trick(&curve, key, &tmp, &u1, &u2)) == 0)
                    {
                        bi_mod(&tmp.x, &curve.n);
                        ret = bi_compare(&tmp.x, &sigR) == 0 ? 0 : DLMS_ERROR_CODE_VERIFY_FAILED;
                    }
                }
            }
        }
    }
    return ret;
}

int gxecdsa_sign(gxPrivateKey* key, gxByteBuffer* data, gxByteBuffer* signature)
{
    unsigned char hashRaw[48], randomRaw[48];
    gxByteBuffer hash, random;
    gxCurve curve;
    gxEccPoint point;
    bigInteger message, nonce, privateScalar, sum;
    int ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    unsigned int tries, size;
    BB_ATTACH(hash, hashRaw, 0); BB_ATTACH(random, randomRaw, 0);
    bi_init(&message); bi_init(&nonce); bi_init(&privateScalar); bi_init(&sum); eccPoint_init(&point);
    if (!key || !data || !signature) return ret;
    bb_empty(signature);
    size = gxecdsa_getSchemeSize(key->scheme);
    if (key->rawValue.size != size || curve_init(&curve, key->scheme) != 0) goto done;
    if ((ret = bi_fromByteBuffer(&privateScalar, &key->rawValue)) != 0) goto done;
    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    if (bi_isZero(&privateScalar) || bi_compare(&privateScalar, &curve.n) >= 0) goto done;
#ifdef DLMS_SECURITY_SUITE_1
    if (key->scheme == ECC_P256) ret = gxsha256_hash(data, &hash);
#endif
#ifdef DLMS_SECURITY_SUITE_2
    if (key->scheme == ECC_P384) ret = gxsha384_hash(data, &hash);
#endif
    if (ret || (ret = bi_fromByteBuffer(&message, &hash)) != 0) goto done;
    for (tries = 0; tries < 128; ++tries) {
        bb_empty(&random);
        if ((ret = gxecdsa_getRandomNumber(&curve.n, &random)) != 0 ||
            (ret = bi_fromByteBuffer(&nonce, &random)) != 0 ||
            (ret = shamirs_pointMulti(&curve, &point, &curve.g, &nonce)) != 0 ||
            (ret = bi_mod(&point.x, &curve.n)) != 0) goto done;
        if (bi_isZero(&point.x)) continue;
        bi_copy(&sum, &privateScalar); bi_multiply(&sum, &point.x);
        bi_addBigInteger(&sum, &message); bi_inv(&nonce, &curve.n);
        bi_multiply(&sum, &nonce); bi_mod(&sum, &curve.n);
        if (bi_isZero(&sum)) continue;
        if ((ret = gxecdsa_fixed(&point.x, signature, size)) == 0)
            ret = gxecdsa_fixed(&sum, signature, size);
        goto done;
    }
    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
done:
    if (ret) bb_empty(signature);
    gxecdsa_erase(hashRaw, sizeof(hashRaw)); gxecdsa_erase(randomRaw, sizeof(randomRaw));
    gxecdsa_erase(&message, sizeof(message)); gxecdsa_erase(&nonce, sizeof(nonce));
    gxecdsa_erase(&privateScalar, sizeof(privateScalar)); gxecdsa_erase(&sum, sizeof(sum));
    gxecdsa_erase(&point, sizeof(point));
    return ret;
}

int gxecdsa_generateKeyPair(
    ECC scheme,
    gxPublicKey* pub, gxPrivateKey* priv)
{
    gxByteBuffer rn;
#ifdef GX_DLMS_MICROCONTROLLER
    static unsigned char RANDOM_NUMBER[PRIVATE_KEY_SIZE];
#else
    unsigned char RANDOM_NUMBER[PRIVATE_KEY_SIZE];
#endif //GX_DLMS_MICROCONTROLLER
    BB_ATTACH(rn, RANDOM_NUMBER, 0);
    gxCurve curve;
    int ret;
    if ((ret = curve_init(&curve, scheme)) == 0 &&
        (ret = gxecdsa_getRandomNumber(&curve.n, &rn)) == 0 &&
        (ret = priv_fromRawBytes(&rn, priv)) == 0 &&
        (ret = priv_getPublicKey(priv, pub)) == 0)
    {
    }
    gxecdsa_erase(RANDOM_NUMBER, sizeof(RANDOM_NUMBER));
    return ret;
}

/* Volatile writes keep secret erasure observable to the compiler. */
static void gxecdsa_erase(void* value, size_t size)
{
    volatile unsigned char* p = (volatile unsigned char*)value;
    while (size--) *p++ = 0;
}

static int gxecdsa_schemeAvailable(ECC scheme)
{
#ifdef DLMS_SECURITY_SUITE_1
    if (scheme == ECC_P256) return 1;
#endif
#ifdef DLMS_SECURITY_SUITE_2
    if (scheme == ECC_P384) return 1;
#endif
    return 0;
}

int gxecdsa_generateSecret(gxPrivateKey* key, gxPublicKey* peer, gxByteBuffer* secret)
{
    gxCurve curve;
    gxEccPoint point, result;
    bigInteger scalar, lhs, rhs, temp;
    gxByteBuffer part;
    int ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    unsigned int size, pos;
    if (!key || !peer || !secret) return ret;
    bb_empty(secret);
    if (!gxecdsa_schemeAvailable(key->scheme) || key->scheme != peer->scheme) return ret;
    size = gxecdsa_getSchemeSize(key->scheme);
    if (key->rawValue.size != size || peer->rawValue.size != 1 + 2 * size || peer->rawValue.data[0] != 4) return ret;
    bi_init(&scalar); bi_init(&lhs); bi_init(&rhs); bi_init(&temp);
    eccPoint_init(&point); eccPoint_init(&result);
    if ((ret = curve_init(&curve, key->scheme)) != 0) goto done;
    bb_attach(&part, key->rawValue.data, size, size);
    if ((ret = bi_fromByteBuffer(&scalar, &part)) != 0) goto done;
    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    if (bi_isZero(&scalar) || bi_compare(&scalar, &curve.n) >= 0) goto done;
    bb_attach(&part, peer->rawValue.data + 1, size, size);
    if ((ret = bi_fromByteBuffer(&point.x, &part)) != 0) goto done;
    bb_attach(&part, peer->rawValue.data + 1 + size, size, size);
    if ((ret = bi_fromByteBuffer(&point.y, &part)) != 0) goto done;
    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    if (bi_compare(&point.x, &curve.p) >= 0 || bi_compare(&point.y, &curve.p) >= 0) goto done;
    /* Both curves have cofactor one: a finite point on the curve is in the group. */
    bi_copy(&lhs, &point.y); bi_multiply(&lhs, &point.y); bi_mod(&lhs, &curve.p);
    bi_copy(&rhs, &point.x); bi_multiply(&rhs, &point.x); bi_multiply(&rhs, &point.x);
    bi_copy(&temp, &curve.a); bi_multiply(&temp, &point.x);
    bi_addBigInteger(&rhs, &temp); bi_addBigInteger(&rhs, &curve.b); bi_mod(&rhs, &curve.p);
    if (bi_compare(&lhs, &rhs) != 0) goto done;
    if (bi_isOne(&scalar)) {
        bi_copy(&result.x, &point.x); ret = 0;
    } else ret = shamirs_pointMulti(&curve, &result, &point, &scalar);
    if (ret == 0 && (ret = bb_capacity(secret, size)) == 0) {
        /* Serialize directly to preserve all leading zero octets. */
        for (pos = 0; pos < size; ++pos)
            secret->data[size - 1 - pos] = pos / 4 < result.x.size ? (unsigned char)(result.x.data[pos / 4] >> (8 * (pos % 4))) : 0;
        secret->size = size;
    }
done:
    gxecdsa_erase(&scalar, sizeof(scalar)); gxecdsa_erase(&result, sizeof(result));
    gxecdsa_erase(&lhs, sizeof(lhs)); gxecdsa_erase(&rhs, sizeof(rhs)); gxecdsa_erase(&temp, sizeof(temp));
    return ret;
}

int gxecdsa_deriveKey(ECC scheme, gxByteBuffer* secret, gxByteBuffer* otherInfo, gxByteBuffer* key)
{
    /* DLMS OtherInfo contains a seven-byte algorithm ID, two system titles,
       and optional transaction/nonce material (maximum transaction ID is 255). */
    unsigned char inputRaw[4 + 48 + 7 + 16 + 256 + 64], digestRaw[48];
    gxByteBuffer input, digest;
    int ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    unsigned int size;
    if (!secret || !otherInfo || !key || !gxecdsa_schemeAvailable(scheme)) return ret;
    bb_empty(key);
    size = gxecdsa_getSchemeSize(scheme);
    if (secret->size != size || otherInfo->size > sizeof(inputRaw) - 4 - size) return ret;
    BB_ATTACH(input, inputRaw, 0); BB_ATTACH(digest, digestRaw, 0);
    if ((ret = bb_setUInt32(&input, 1)) == 0 &&
        (ret = bb_set(&input, secret->data, secret->size)) == 0 &&
        (ret = bb_set(&input, otherInfo->data, otherInfo->size)) == 0) {
#ifdef DLMS_SECURITY_SUITE_1
        if (scheme == ECC_P256) ret = gxsha256_hash(&input, &digest);
#endif
#ifdef DLMS_SECURITY_SUITE_2
        if (scheme == ECC_P384) ret = gxsha384_hash(&input, &digest);
#endif
        if (ret == 0) ret = bb_set(key, digest.data, scheme == ECC_P256 ? 16 : 32);
    }
    gxecdsa_erase(inputRaw, sizeof(inputRaw)); gxecdsa_erase(digestRaw, sizeof(digestRaw));
    return ret;
}

#endif //defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
