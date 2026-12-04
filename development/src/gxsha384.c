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
#ifndef DLMS_IGNORE_HIGH_SHA384
#include <string.h>
#include "../include/gxsha384.h"

/* Build SHA-384 constants from two C90 unsigned-long words. */
#define GX_SHA384_U64(HIGH, LOW) ((((uint64_t)(HIGH)) << 32) | ((uint64_t)(LOW)))


const uint64_t sha384_k[] = {
    GX_SHA384_U64(0x428a2f98UL, 0xd728ae22UL), GX_SHA384_U64(0x71374491UL, 0x23ef65cdUL), GX_SHA384_U64(0xb5c0fbcfUL, 0xec4d3b2fUL), GX_SHA384_U64(0xe9b5dba5UL, 0x8189dbbcUL),
    GX_SHA384_U64(0x3956c25bUL, 0xf348b538UL), GX_SHA384_U64(0x59f111f1UL, 0xb605d019UL), GX_SHA384_U64(0x923f82a4UL, 0xaf194f9bUL), GX_SHA384_U64(0xab1c5ed5UL, 0xda6d8118UL),
    GX_SHA384_U64(0xd807aa98UL, 0xa3030242UL), GX_SHA384_U64(0x12835b01UL, 0x45706fbeUL), GX_SHA384_U64(0x243185beUL, 0x4ee4b28cUL), GX_SHA384_U64(0x550c7dc3UL, 0xd5ffb4e2UL),
    GX_SHA384_U64(0x72be5d74UL, 0xf27b896fUL), GX_SHA384_U64(0x80deb1feUL, 0x3b1696b1UL), GX_SHA384_U64(0x9bdc06a7UL, 0x25c71235UL), GX_SHA384_U64(0xc19bf174UL, 0xcf692694UL),
    GX_SHA384_U64(0xe49b69c1UL, 0x9ef14ad2UL), GX_SHA384_U64(0xefbe4786UL, 0x384f25e3UL), GX_SHA384_U64(0x0fc19dc6UL, 0x8b8cd5b5UL), GX_SHA384_U64(0x240ca1ccUL, 0x77ac9c65UL),
    GX_SHA384_U64(0x2de92c6fUL, 0x592b0275UL), GX_SHA384_U64(0x4a7484aaUL, 0x6ea6e483UL), GX_SHA384_U64(0x5cb0a9dcUL, 0xbd41fbd4UL), GX_SHA384_U64(0x76f988daUL, 0x831153b5UL),
    GX_SHA384_U64(0x983e5152UL, 0xee66dfabUL), GX_SHA384_U64(0xa831c66dUL, 0x2db43210UL), GX_SHA384_U64(0xb00327c8UL, 0x98fb213fUL), GX_SHA384_U64(0xbf597fc7UL, 0xbeef0ee4UL),
    GX_SHA384_U64(0xc6e00bf3UL, 0x3da88fc2UL), GX_SHA384_U64(0xd5a79147UL, 0x930aa725UL), GX_SHA384_U64(0x06ca6351UL, 0xe003826fUL), GX_SHA384_U64(0x14292967UL, 0x0a0e6e70UL),
    GX_SHA384_U64(0x27b70a85UL, 0x46d22ffcUL), GX_SHA384_U64(0x2e1b2138UL, 0x5c26c926UL), GX_SHA384_U64(0x4d2c6dfcUL, 0x5ac42aedUL), GX_SHA384_U64(0x53380d13UL, 0x9d95b3dfUL),
    GX_SHA384_U64(0x650a7354UL, 0x8baf63deUL), GX_SHA384_U64(0x766a0abbUL, 0x3c77b2a8UL), GX_SHA384_U64(0x81c2c92eUL, 0x47edaee6UL), GX_SHA384_U64(0x92722c85UL, 0x1482353bUL),
    GX_SHA384_U64(0xa2bfe8a1UL, 0x4cf10364UL), GX_SHA384_U64(0xa81a664bUL, 0xbc423001UL), GX_SHA384_U64(0xc24b8b70UL, 0xd0f89791UL), GX_SHA384_U64(0xc76c51a3UL, 0x0654be30UL),
    GX_SHA384_U64(0xd192e819UL, 0xd6ef5218UL), GX_SHA384_U64(0xd6990624UL, 0x5565a910UL), GX_SHA384_U64(0xf40e3585UL, 0x5771202aUL), GX_SHA384_U64(0x106aa070UL, 0x32bbd1b8UL),
    GX_SHA384_U64(0x19a4c116UL, 0xb8d2d0c8UL), GX_SHA384_U64(0x1e376c08UL, 0x5141ab53UL), GX_SHA384_U64(0x2748774cUL, 0xdf8eeb99UL), GX_SHA384_U64(0x34b0bcb5UL, 0xe19b48a8UL),
    GX_SHA384_U64(0x391c0cb3UL, 0xc5c95a63UL), GX_SHA384_U64(0x4ed8aa4aUL, 0xe3418acbUL), GX_SHA384_U64(0x5b9cca4fUL, 0x7763e373UL), GX_SHA384_U64(0x682e6ff3UL, 0xd6b2b8a3UL),
    GX_SHA384_U64(0x748f82eeUL, 0x5defb2fcUL), GX_SHA384_U64(0x78a5636fUL, 0x43172f60UL), GX_SHA384_U64(0x84c87814UL, 0xa1f0ab72UL), GX_SHA384_U64(0x8cc70208UL, 0x1a6439ecUL),
    GX_SHA384_U64(0x90befffaUL, 0x23631e28UL), GX_SHA384_U64(0xa4506cebUL, 0xde82bde9UL), GX_SHA384_U64(0xbef9a3f7UL, 0xb2c67915UL), GX_SHA384_U64(0xc67178f2UL, 0xe372532bUL),
    GX_SHA384_U64(0xca273eceUL, 0xea26619cUL), GX_SHA384_U64(0xd186b8c7UL, 0x21c0c207UL), GX_SHA384_U64(0xeada7dd6UL, 0xcde0eb1eUL), GX_SHA384_U64(0xf57d4f7fUL, 0xee6ed178UL),
    GX_SHA384_U64(0x06f067aaUL, 0x72176fbaUL), GX_SHA384_U64(0x0a637dc5UL, 0xa2c898a6UL), GX_SHA384_U64(0x113f9804UL, 0xbef90daeUL), GX_SHA384_U64(0x1b710b35UL, 0x131c471bUL),
    GX_SHA384_U64(0x28db77f5UL, 0x23047d84UL), GX_SHA384_U64(0x32caab7bUL, 0x40c72493UL), GX_SHA384_U64(0x3c9ebe0aUL, 0x15c9bebcUL), GX_SHA384_U64(0x431d67c4UL, 0x9c100d4cUL),
    GX_SHA384_U64(0x4cc5d4beUL, 0xcb3e42b6UL), GX_SHA384_U64(0x597f299cUL, 0xfc657e2aUL), GX_SHA384_U64(0x5fcb6fabUL, 0x3ad6faecUL), GX_SHA384_U64(0x6c44198cUL, 0x4a475817UL)};

#define SHA2_SHFR(x, n) (x >> n)
#define SHA2_ROTR(x, n) ((x >> n) | (x << ((sizeof(x) << 3) - n)))
#define SHA2_CH(x, y, z) ((x & y) ^ (~x & z))
#define SHA2_MAJ(x, y, z) ((x & y) ^ (x & z) ^ (y & z))
#define SHA364_F1(x) (SHA2_ROTR(x, 28) ^ SHA2_ROTR(x, 34) ^ SHA2_ROTR(x, 39))
#define SHA364_F2(x) (SHA2_ROTR(x, 14) ^ SHA2_ROTR(x, 18) ^ SHA2_ROTR(x, 41))
#define SHA364_F3(x) (SHA2_ROTR(x, 1) ^ SHA2_ROTR(x, 8) ^ SHA2_SHFR(x, 7))
#define SHA364_F4(x) (SHA2_ROTR(x, 19) ^ SHA2_ROTR(x, 61) ^ SHA2_SHFR(x, 6))
#define SHA2_UNPACK64(x, str)                      \
    {                                              \
        *((str) + 7) = (unsigned char)((x));       \
        *((str) + 6) = (unsigned char)((x) >> 8);  \
        *((str) + 5) = (unsigned char)((x) >> 16); \
        *((str) + 4) = (unsigned char)((x) >> 24); \
        *((str) + 3) = (unsigned char)((x) >> 32); \
        *((str) + 2) = (unsigned char)((x) >> 40); \
        *((str) + 1) = (unsigned char)((x) >> 48); \
        *((str) + 0) = (unsigned char)((x) >> 56); \
    }
#define SHA2_PACK64(str, x)                                                                                                                                                                                                                                                                    \
    {                                                                                                                                                                                                                                                                                          \
        *(x) = ((uint64_t) * ((str) + 7)) | ((uint64_t) * ((str) + 6) << 8) | ((uint64_t) * ((str) + 5) << 16) | ((uint64_t) * ((str) + 4) << 24) | ((uint64_t) * ((str) + 3) << 32) | ((uint64_t) * ((str) + 2) << 40) | ((uint64_t) * ((str) + 1) << 48) | ((uint64_t) * ((str) + 0) << 56); \
    }

void gxsha384_transform(uint64_t *h, const unsigned char *message, uint32_t messageLength)
{
    uint64_t w[80];
    uint64_t wv[8];
    uint64_t t1, t2;
    unsigned char pos;
    (void)messageLength;
    for (pos = 0; pos < 16; pos++)
    {
        SHA2_PACK64(&message[pos << 3], &w[pos]);
    }
    for (pos = 16; pos < 80; pos++)
    {
        w[pos] = SHA364_F3(w[pos - 15]) + w[pos - 7] + SHA364_F4(w[pos - 2]) + w[pos - 16];
    }
    for (pos = 0; pos < 8; pos++)
    {
        wv[pos] = h[pos];
    }
    for (pos = 0; pos < 80; pos++)
    {
        t1 = wv[7] + SHA364_F2(wv[4]) + SHA2_CH(wv[4], wv[5], wv[6]) + sha384_k[pos] + w[pos];
        t2 = SHA364_F1(wv[0]) + SHA2_MAJ(wv[0], wv[1], wv[2]);
        wv[7] = wv[6];
        wv[6] = wv[5];
        wv[5] = wv[4];
        wv[4] = wv[3] + t1;
        wv[3] = wv[2];
        wv[2] = wv[1];
        wv[1] = wv[0];
        wv[0] = t1 + t2;
    }
    for (pos = 0; pos < 8; pos++)
    {
        h[pos] += wv[pos];
    }
}

int gxsha384_hash(gxByteBuffer *data, gxByteBuffer *digest)
{
    int ret;

    uint32_t len = data->size;
    uint32_t position = data->position;
    uint64_t h[8] = {
        GX_SHA384_U64(0xcbbb9d5dUL, 0xc1059ed8UL),
        GX_SHA384_U64(0x629a292aUL, 0x367cd507UL),
        GX_SHA384_U64(0x9159015aUL, 0x3070dd17UL),
        GX_SHA384_U64(0x152fecd8UL, 0xf70e5939UL),
        GX_SHA384_U64(0x67332667UL, 0xffc00b31UL),
        GX_SHA384_U64(0x8eb44a87UL, 0x68581511UL),
        GX_SHA384_U64(0xdb0c2e0dUL, 0x64f98fa7UL),
        GX_SHA384_U64(0x47b5481dUL, 0xbefa4fa4UL)};
    unsigned char block[128];
    unsigned char pos, size = sizeof(block);
    unsigned char bidsAdded = 0;
    unsigned char eofAdded = 0;
    while (!bidsAdded)
    {
        if (bb_available(data) < 128)
        {
            size = (unsigned char)bb_available(data);
        }
        memcpy(block, data->data + data->position, size);
        memset(block + size, 0, sizeof(block) - size);
        if (bb_available(data) < 128 && !eofAdded)
        {
            /* Append a bit 1. */
            block[size] = 0x80;
            eofAdded = 1;
        }
        if (bb_available(data) < 112)
        {
            uint64_t len_b;

            bidsAdded = 1;
            /*Add bit length to the end of last block. */
            len_b = len;
            len_b <<= 3;
            SHA2_UNPACK64(len_b, block + sizeof(block) - 8);
        }
        gxsha384_transform(h, block, size);
        data->position += size;
    }
    ret = bb_capacity(digest, 48);
    if (ret == 0)
    {
        digest->size = 0;
        for (pos = 0; pos < 6; ++pos)
        {
            bb_setUInt64(digest, h[pos]);
        }
        digest->size = 48;
    }
    data->position = position;
    return ret;
}

#endif /*DLMS_IGNORE_HIGH_SHA384 */

/* A disabled module still needs a declaration in an ISO C90 translation unit. */
#ifdef DLMS_IGNORE_HIGH_SHA384
typedef int gx_gxsha384_disabled_translation_unit;
#endif
