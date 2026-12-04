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

#include "../include/shamirs.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)

#include <stddef.h>
#include "../include/gxmem.h"
#include "../include/errorcodes.h"

static void shamirs_erase(void *value, size_t size)
{
    volatile unsigned char *p = (volatile unsigned char *)value;
    while (size--)
    {
        *p++ = 0;
    }
}

#if _MSC_VER > 1400
#include <crtdbg.h>
#endif

int shamirs_trick(gxCurve *curve,
                  gxPublicKey *pub,
                  gxEccPoint *value,
                  bigInteger *u1,
                  bigInteger *u2)
{
    int ret;
    gxEccPoint peer, tmp;
    gxByteBuffer x, y;
    unsigned char xraw[48], yraw[48];
    uint16_t pos, bits1 = bi_getUsedBits(u1), bits2 = bi_getUsedBits(u2);
    BB_ATTACH(x, xraw, 0);
    BB_ATTACH(y, yraw, 0);
    eccPoint_init(&peer);
    eccPoint_init(&tmp);
    eccPoint_init(value);
    if ((ret = pub_getX(pub, &x)) != 0 || (ret = pub_getY(pub, &y)) != 0 ||
        (ret = bi_fromByteBuffer(&peer.x, &x)) != 0 ||
        (ret = bi_fromByteBuffer(&peer.y, &y)) != 0)
    {
        return ret;
    }
    /* (0,0) denotes infinity; neither supported curve contains this point. */
    pos = bits1 > bits2 ? bits1 : bits2;
    while (pos > 0)
    {
        --pos;
        bi_copy(&tmp.x, &value->x);
        bi_copy(&tmp.y, &value->y);
        if ((ret = shamirs_pointDouble(curve, value, &tmp)) != 0)
        {
            return ret;
        }
        if (bi_isBitSet(u1, pos))
        {
            bi_copy(&tmp.x, &value->x);
            bi_copy(&tmp.y, &value->y);
            if ((ret = shamirs_pointAdd(curve, value, &tmp, &curve->g)) != 0)
            {
                return ret;
            }
        }
        if (bi_isBitSet(u2, pos))
        {
            bi_copy(&tmp.x, &value->x);
            bi_copy(&tmp.y, &value->y);
            if ((ret = shamirs_pointAdd(curve, value, &tmp, &peer)) != 0)
            {
                return ret;
            }
        }
    }
    return bi_isZero(&value->x) && bi_isZero(&value->y) ? DLMS_ERROR_CODE_VERIFY_FAILED : 0;
}

int shamirs_pointAdd(gxCurve *curve,
                     gxEccPoint *ret,
                     gxEccPoint *p1,
                     gxEccPoint *p2)
{
    bigInteger negy;
    bigInteger ydiff;
    bigInteger xdiff;
    bigInteger lambda;

    if (bi_isZero(&p1->x) && bi_isZero(&p1->y))
    {
        bi_copy(&ret->x, &p2->x);
        return bi_copy(&ret->y, &p2->y);
    }
    if (bi_isZero(&p2->x) && bi_isZero(&p2->y))
    {
        bi_copy(&ret->x, &p1->x);
        return bi_copy(&ret->y, &p1->y);
    }
    if (bi_compare(&p1->x, &p2->x) == 0)
    {
        if (bi_compare(&p1->y, &p2->y) == 0)
        {
            return shamirs_pointDouble(curve, ret, p1);
        }
        bi_clear(&ret->x);
        bi_clear(&ret->y);
        return 0;
    }
    bi_init(&negy);
    bi_copy(&negy, &curve->p);
    bi_sub(&negy, &p2->y);
    /* Calculate lambda. */
    bi_init(&ydiff);
    bi_copy(&ydiff, &p2->y);
    bi_sub(&ydiff, &p1->y);
    bi_init(&xdiff);
    bi_copy(&xdiff, &p2->x);
    bi_sub(&xdiff, &p1->x);
    bi_inv(&xdiff, &curve->p);
    bi_init(&lambda);
    bi_copy(&lambda, &ydiff);
    bi_multiply(&lambda, &xdiff);
    bi_mod(&lambda, &curve->p);
    /* calculate resulting x coord. */
    bi_copy(&ret->x, &lambda);
    bi_multiply(&ret->x, &lambda);
    bi_sub(&ret->x, &p1->x);
    bi_sub(&ret->x, &p2->x);
    bi_mod(&ret->x, &curve->p);
    /*calculate resulting y coord */
    bi_copy(&ret->y, &p1->x);
    bi_sub(&ret->y, &ret->x);
    bi_multiply(&ret->y, &lambda);
    bi_sub(&ret->y, &p1->y);
    bi_mod(&ret->y, &curve->p);
    shamirs_erase(&negy, sizeof(negy));
    shamirs_erase(&ydiff, sizeof(ydiff));
    shamirs_erase(&xdiff, sizeof(xdiff));
    shamirs_erase(&lambda, sizeof(lambda));
    return 0;
}

int shamirs_pointDouble(gxCurve *curve,
                        gxEccPoint *ret,
                        gxEccPoint *p1)
{
    bigInteger numer;
    bigInteger denom;
    bigInteger lambda;

    if (bi_isZero(&p1->y))
    {
        bi_clear(&ret->x);
        bi_clear(&ret->y);
        return 0;
    }

    bi_init(&numer);
    bi_init(&denom);
    bi_copy(&numer, &p1->x);
    bi_multiply(&numer, &p1->x);
    bi_multiplyInt32(&numer, 3);
    bi_addBigInteger(&numer, &curve->a);
    bi_copy(&denom, &p1->y);
    bi_multiplyInt32(&denom, 2);
    bi_inv(&denom, &curve->p);
    bi_init(&lambda);
    bi_copy(&lambda, &numer);
    bi_multiply(&lambda, &denom);
    bi_mod(&lambda, &curve->p);
    /*x coordinate. */
    bi_copy(&ret->x, &lambda);
    bi_multiply(&ret->x, &lambda);
    bi_sub(&ret->x, &p1->x);
    bi_sub(&ret->x, &p1->x);
    bi_mod(&ret->x, &curve->p);
    /*y coordinate. */
    bi_copy(&ret->y, &p1->x);
    bi_sub(&ret->y, &ret->x);
    bi_multiply(&ret->y, &lambda);
    bi_sub(&ret->y, &p1->y);
    bi_mod(&ret->y, &curve->p);
    shamirs_erase(&numer, sizeof(numer));
    shamirs_erase(&denom, sizeof(denom));
    shamirs_erase(&lambda, sizeof(lambda));
    return 0;
}

int shamirs_pointMulti(gxCurve *curve,
                       gxEccPoint *value,
                       gxEccPoint *point,
                       bigInteger *scalar)
{
    gxEccPoint R0;
    gxEccPoint R1;
    gxEccPoint tmp;

    int ret;
    if (bi_isZero(scalar))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (bi_isOne(scalar))
    {
        bi_copy(&value->x, &point->x);
        return bi_copy(&value->y, &point->y);
    }

    eccPoint_init(&R0);
    eccPoint_init(&R1);
    eccPoint_init(&tmp);
    if ((ret = bi_copy(&R0.x, &point->x)) == 0 &&
        (ret = bi_copy(&R0.y, &point->y)) == 0)
    {
        if ((ret = shamirs_pointDouble(curve, &R1, point)) == 0)
        {
            uint16_t dbits = bi_getUsedBits(scalar);
            dbits -= 2;
            while (1)
            {
                if (bi_isBitSet(scalar, dbits))
                {
                    if ((ret = bi_copy(&tmp.x, &R0.x)) != 0 ||
                        (ret = bi_copy(&tmp.y, &R0.y)) != 0)
                    {
                        break;
                    }
                    if ((ret = shamirs_pointAdd(curve, &R0, &R1, &tmp)) != 0 ||
                        (ret = bi_copy(&tmp.x, &R1.x)) != 0 ||
                        (ret = bi_copy(&tmp.y, &R1.y)) != 0)
                    {
                        break;
                    }
                    if ((ret = shamirs_pointDouble(curve, &R1, &tmp)) != 0)
                    {
                        break;
                    }
                }
                else
                {
                    if ((ret = bi_copy(&tmp.x, &R1.x)) != 0 ||
                        (ret = bi_copy(&tmp.y, &R1.y)) != 0)
                    {
                        break;
                    }
                    if ((ret = shamirs_pointAdd(curve, &R1, &R0, &tmp)) != 0 ||
                        (ret = bi_copy(&tmp.x, &R0.x)) != 0 ||
                        (ret = bi_copy(&tmp.y, &R0.y)) != 0)
                    {
                        break;
                    }
                    if ((ret = shamirs_pointDouble(curve, &R0, &tmp)) != 0)
                    {
                        break;
                    }
                }
                if (dbits == 0)
                {
                    break;
                }
                --dbits;
            }
            if ((ret = bi_copy(&value->x, &R0.x)) == 0 &&
                (ret = bi_copy(&value->y, &R0.y)) == 0)
            {
            }
        }
    }
    shamirs_erase(&R0, sizeof(R0));
    shamirs_erase(&R1, sizeof(R1));
    shamirs_erase(&tmp, sizeof(tmp));
    return ret;
}

#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */

/* Keep disabled feature builds valid translation units. */
typedef int gx_shamirs_translation_unit;
