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
#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif

#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <string.h>
#include "../include/errorcodes.h"
#include "../include/bigInteger.h"
#include "../include/helpers.h"

char bi_isAttached(bigInteger *arr)
{
    if (arr == NULL)
    {
        return 0;
    }
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /*If byte buffer is attached. */
    return (arr->capacity & 0x80000000) == 0x80000000;
#else
    return (arr->capacity & 0x8000) == 0x8000;
#endif
}

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
int bi_capacity(
    bigInteger *arr,
    uint32_t capacity)
#else
int bi_capacity(
    bigInteger *arr,
    uint16_t capacity)
#endif
{
#ifndef DLMS_IGNORE_MALLOC
    /*Capacity can't change if it's attached. */
    if (!bi_isAttached(arr))
    {
        size_t bytes = (size_t)capacity * sizeof(uint32_t);
        if (capacity > 0x7FFF || bytes / sizeof(uint32_t) != capacity)
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        if (capacity == 0)
        {
            if (arr->data != NULL)
            {
                gxfree(arr->data);
                arr->data = NULL;
                arr->size = 0;
            }
        }
        else
        {
            if (arr->capacity == 0)
            {
                arr->data = (uint32_t *)gxmalloc(bytes);
                if (arr->data == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
            }
            else
            {
#ifdef gxrealloc
                /*If compiler supports realloc. */
                uint32_t *tmp = (uint32_t *)gxrealloc(arr->data, bytes);
                /*If not enought memory available. */
                if (tmp == NULL)
                {
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                arr->data = tmp;
#else
                /*If compiler doesn't support realloc. */
                uint32_t *old = arr->data;
                arr->data = (uint32_t *)gxmalloc(bytes);
                /*If not enought memory available. */
                if (arr->data == NULL)
                {
                    arr->data = old;
                    return DLMS_ERROR_CODE_OUTOFMEMORY;
                }
                memcpy(arr->data, old, (arr->size < capacity ? arr->size : capacity) * sizeof(uint32_t));
                gxfree(old);
#endif /* gxrealloc        */
            }
            if (arr->size > capacity)
            {
                arr->size = capacity;
            }
        }
        arr->capacity = capacity;
    }
#endif /*DLMS_IGNORE_MALLOC */
    if (bi_getCapacity(arr) < capacity)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    return DLMS_ERROR_CODE_OK;
}

uint16_t bi_getCapacity(bigInteger *arr)
{
    return arr->capacity & 0x7FFF;
}

uint16_t bi_size(bigInteger *bb)
{
    return bb != NULL ? bb->size : 0;
}

void bi_init(bigInteger *arr)
{
    bi_attach(arr, arr->buff, 0, sizeof(arr->buff) / sizeof(arr->buff[0]));
    arr->isNegative = 0;
}

void bi_append(bigInteger *arr, uint32_t value)
{
    arr->data[arr->size] = value;
    ++arr->size;
}

int bi_attach(
    bigInteger *arr,
    uint32_t *value,
    uint16_t count,
    uint16_t capacity)
{
    if (count > capacity || capacity > 0x7FFF ||
        ((size_t)capacity * sizeof(uint32_t)) / sizeof(uint32_t) != capacity)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    arr->data = value;
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    arr->capacity = 0x80000000 | capacity;
#else
    arr->capacity = (uint16_t)(0x8000 | capacity);
#endif
    arr->size = count;
    arr->isNegative = 0;
    return 0;
}

int bi_addRange(
    bigInteger *arr,
    const uint32_t *values, uint16_t count)
{
    uint16_t capacity = bi_getCapacity(arr);
    if (arr->size > capacity || count > capacity - arr->size)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    if (count == 0)
    {
        return DLMS_ERROR_CODE_OK;
    }
    memcpy(arr->data + arr->size, values, sizeof(uint32_t) * count);
    arr->size += count;
    return 0;
}

int bi_add(bigInteger *arr, const uint32_t value)
{
    return bi_addRange(arr, &value, 1);
}

int bi_addValue2(uint32_t *list,
                 uint16_t length,
                 uint32_t value,
                 uint16_t index)
{
    uint64_t tmp;
    if (index < length)
    {
        uint32_t reminer;

        tmp = list[index];
        tmp += value;
        list[index] = (uint32_t)tmp;
        reminer = (uint32_t)(tmp >> 32);
        if (reminer > 0)
        {
            bi_addValue2(list, length, reminer, index + 1);
        }
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}

unsigned char bi_isZero(bigInteger *arr)
{
    uint32_t pos;
    for (pos = 0; pos < arr->size; ++pos)
    {
        if (arr->data[pos])
        {
            return 0;
        }
    }
    return 1;
}

unsigned char bi_isEven(bigInteger *arr)
{
    return arr->size != 0 &&
           arr->data[0] % 2 == 0;
}

unsigned char bi_isOne(bigInteger *arr)
{
    uint32_t pos;
    if (arr->size == 0 || arr->data[0] != 1)
    {
        return 0;
    }
    for (pos = 1; pos < arr->size; ++pos)
    {
        if (arr->data[pos])
        {
            return 0;
        }
    }
    return 1;
}

int bi_toArray(bigInteger *arr, gxByteBuffer *data)
{
    int ret = 0;
    uint32_t pos;
    uint32_t value;
    for (pos = 0; pos != arr->size; ++pos)
    {
        value = arr->data[pos];
        if ((ret = bb_setUInt8(data, value)) != 0 ||
            (ret = bb_setUInt8(data, value >> 8)) != 0 ||
            (ret = bb_setUInt8(data, value >> 16)) != 0 ||
            (ret = bb_setUInt8(data, value >> 24)) != 0)
        {
            break;
        }
    }
    if (ret == 0)
    {
        ret = bb_reverse(data, 0, data->size);
    }
    return ret;
}

void bi_or(bigInteger *arr, bigInteger *value)
{
    uint32_t pos;
    if (arr->size < value->size)
    {
        arr->size = value->size;
    }
    for (pos = 0; pos < value->size; ++pos)
    {
        arr->data[pos] |= value->data[pos];
    }
}

int bi_compare(bigInteger *arr, bigInteger *value)
{
    int ret = 0;
    if (arr->isNegative != value->isNegative)
    {
        /*If other value is isNegative. */
        if (arr->isNegative)
        {
            ret = -1;
        }
        else
        {
            ret = 1;
        }
    }
    else if (bi_isZero(arr) && bi_isZero(value))
    {
        ret = 0;
    }
    else
    {
        int cntB;

        int cntA = (int)arr->size;
        cntA -= 1;
        /*Skip zero values. */
        while (cntA != -1 && arr->data[cntA] == 0)
        {
            --cntA;
        }
        cntB = (int)value->size;
        cntB -= 1;
        /*Skip zero values. */
        while (cntB != -1 && value->data[cntB] == 0)
        {
            --cntB;
        }
        if (cntA > cntB)
        {
            ret = 1;
        }
        else if (cntA < cntB)
        {
            ret = -1;
        }
        else
        {
            do
            {
                if (arr->data[cntA] > value->data[cntA])
                {
                    ret = 1;
                    break;
                }
                else if (arr->data[cntA] < value->data[cntA])
                {
                    ret = -1;
                    break;
                }
                cntA -= 1;
            } while (cntA != -1);
        }
    }
    return ret;
}

int bi_compareValue(bigInteger *arr, uint32_t value)
{
    if (arr->size == 0)
    {
        return -1;
    }
    if (arr->data[0] == value)
    {
        return 0;
    }
    return arr->data[0] < value ? -1 : 1;
}

int bi_addBigInteger(bigInteger *arr, bigInteger *value)
{
    if (value->isNegative)
    {
        value->isNegative = 0;
        bi_sub(arr, value);
        value->isNegative = 1;
    }
    else
    {
        uint64_t overflow;

        while (arr->size < value->size)
        {
            bi_add(arr, 0);
        }
        overflow = 0;
        {
            uint32_t pos;
            for (pos = 0; pos != arr->size; ++pos)
            {
                uint64_t tmp = arr->data[pos];
                if (pos < value->size)
                {
                    tmp += value->data[pos];
                }
                tmp += overflow;
                arr->data[pos] = (uint32_t)tmp;
                overflow = tmp >> 32;
            }
        }
        if (overflow != 0)
        {
            bi_add(arr, (uint32_t)overflow);
        }
    }
    return 0;
}

int bi_fromByteBuffer(bigInteger *value, gxByteBuffer *bb)
{
    int ret = 0;
    uint32_t tmp;
    unsigned char ch;
    uint16_t ival;
    int pos;
    if ((ret = bi_clear(value)) == 0 &&
        (ret = bi_capacity(value, bb_size(bb) / 4)) == 0)
    {
        for (pos = bb_size(bb) - 4; pos > -1; pos = pos - 4)
        {
            if ((ret = bb_getUInt32ByIndex(bb, pos, &tmp)) != 0 ||
                (ret = bi_add(value, tmp)) != 0)
            {
                break;
            }
        }
        if (ret == 0)
        {
            switch (bb_size(bb) % 4)
            {
            case 1:
                if ((ret = bb_getUInt8(bb, &ch)) != 0 ||
                    (ret = bi_add(value, ch)) != 0)
                {
                    break;
                }
                break;
            case 2:
                if ((ret = bb_getUInt16(bb, &ival)) != 0 ||
                    (ret = bi_add(value, ival)) != 0)
                {
                    break;
                }
                break;
            case 3:
                if ((ret = bb_getUInt8(bb, &ch)) != 0 ||
                    (ret = bb_getUInt16(bb, &ival)) != 0)
                {
                    break;
                }
                tmp = ch;
                tmp <<= 16;
                tmp |= ival;
                ret = bi_add(value, tmp);
                break;
            default:
                break;
            }
        }
    }
    return ret;
}

void bi_sub(bigInteger *arr, bigInteger *value)
{
    int c = bi_compare(arr, value);
    if (c == 0)
    {
        bi_clear(arr);
    }
    else if (value->isNegative || c == -1)
    {
        if (!value->isNegative && !arr->isNegative)
        {
            /*If biger value is decreased from smaller value. */
            bigInteger tmp;
            bi_init(&tmp);
            bi_addBigInteger(&tmp, value);
            bi_sub(&tmp, arr);
            bi_clear(arr);
            bi_addRange(arr, tmp.data, tmp.size);
            arr->size = tmp.size;
            arr->isNegative = 1;
        }
        else
        {
            /*If isNegative value is decreased from the value. */
            unsigned char ret = value->isNegative;
            value->isNegative = 0;
            bi_addBigInteger(arr, value);
            value->isNegative = ret;
            arr->isNegative = !ret;
        }
    }
    else
    {
        if (!bi_isZero(value))
        {
            if (bi_isZero(arr))
            {
                arr->isNegative = 1;
                bi_clear(arr);
                bi_addRange(arr, value->data, value->size);
                arr->size = value->size;
            }
            else
            {
                unsigned char borrow;
                uint64_t tmp;
                uint32_t pos;

                while (arr->size < value->size)
                {
                    bi_add(arr, (uint32_t)0);
                }
                borrow = 0;

                for (pos = 0; pos != value->size; ++pos)
                {
                    tmp = arr->data[pos];
                    tmp += ((uint64_t)0xFFFFFFFFUL + 1);
                    tmp -= value->data[pos];
                    tmp -= borrow;
                    arr->data[pos] = (uint32_t)tmp;
                    borrow = (unsigned char)((tmp < ((uint64_t)0xFFFFFFFFUL + 1)) ? 1 : 0);
                }
                if (borrow != 0)
                {
                    for (; pos != arr->size; ++pos)
                    {
                        tmp = arr->data[pos];
                        tmp += ((uint64_t)0xFFFFFFFFUL + 1);
                        tmp -= borrow;
                        arr->data[pos] = (uint32_t)tmp;
                        borrow = (unsigned char)((tmp < ((uint64_t)0xFFFFFFFFUL + 1)) ? 1 : 0);
                        if (borrow == 0)
                        {
                            break;
                        }
                    }
                }
                /*Remove empty last item(s). */
                while (arr->size != 1 && arr->data[arr->size - 1] == 0)
                {
                    --arr->size;
                }
            }
        }
    }
}

int bi_multiply(bigInteger *arr, bigInteger *value)
{
    if (bi_isZero(value) || bi_isZero(arr))
    {
        arr->size = 0;
    }
    else if (!bi_isOne(value))
    {
        uint32_t ret[BIG_INTERER_CAPACITY];
        uint32_t overflow;
        uint32_t index;

        int ret2;
        uint16_t lenght = 1 + value->size + arr->size;
        bi_capacity(arr, lenght);
        memset(ret, 0, BIG_INTERER_CAPACITY * sizeof(uint32_t));
        overflow = 0;
        index = 0;
        {
            uint32_t i;
            for (i = 0; i != value->size; ++i)
            {
                overflow = 0;
                {
                    uint32_t j;
                    for (j = 0; j != arr->size; ++j)
                    {
                        uint64_t result = value->data[i];
                        result *= arr->data[j];
                        result += overflow;
                        overflow = (uint32_t)(result >> 32);
                        index = i + j;
                        if ((ret2 = bi_addValue2(ret, lenght, (uint32_t)result, index)) != 0)
                        {
                            return ret2;
                        }
                    }
                }
                if (overflow > 0)
                {
                    if ((ret2 = bi_addValue2(ret, lenght, overflow, 1 + index)) != 0)
                    {
                        return ret2;
                    }
                }
            }
        }
        index = lenght - 1;
        while (index != 0 && ret[index] == 0)
        {
            --index;
        }
        ++index;
        memcpy(arr->data, ret, index * sizeof(uint32_t));
        arr->size = index;
    }
    if (value->isNegative != arr->isNegative)
    {
        if (!arr->isNegative)
        {
            arr->isNegative = 1;
        }
    }
    else if (arr->isNegative)
    {
        /*If both values are isNegative. */
        arr->isNegative = 0;
    }
    return 0;
}

void bi_multiplyInt32(bigInteger *arr, int32_t value)
{
    if (value == 0 || bi_isZero(arr))
    {
        arr->size = 0;
    }
    else if (value != 1)
    {
        uint32_t ret[BIG_INTERER_CAPACITY];
        uint32_t overflow;
        uint32_t index;

        uint16_t lenght = 1 + 1 + arr->size;
        bi_capacity(arr, lenght);
        memset(ret, 0, BIG_INTERER_CAPACITY * sizeof(uint32_t));
        overflow = 0;
        for (index = 0; index != arr->size; ++index)
        {
            uint64_t result = value;
            result *= arr->data[index];
            result += overflow;
            overflow = (uint32_t)(result >> 32);
            bi_addValue2(ret, lenght, (uint32_t)result, index);
        }
        if (overflow > 0)
        {
            bi_addValue2(ret, lenght, overflow, index);
        }
        index = lenght - 1;
        while (index != 0 && ret[index] == 0)
        {
            --index;
        }
        ++index;
        memcpy(arr->data, ret, index * sizeof(uint32_t));
        arr->size = index;
    }
    if (value < 0 && !arr->isNegative)
    {
        arr->isNegative = 1;
    }
    else if (value < 0 && arr->isNegative)
    {
        /*If both values are isNegative. */
        arr->isNegative = 0;
    }
}

void bi_lshift(bigInteger *arr, uint32_t amount)
{
    /*Move dwords. */
    uint16_t dwshift = (uint16_t)(amount / (8 * sizeof(uint32_t)));
    if (dwshift != 0)
    {
        memmove(arr->data + dwshift, arr->data, sizeof(uint32_t) * arr->size);
        memset(arr->data, 0, sizeof(uint32_t) * dwshift);
        arr->size += dwshift;
        amount -= dwshift * 8 * sizeof(uint32_t);
    }
    if (amount != 0)
    {
        uint32_t overflow = 0;
        {
            uint32_t pos;
            for (pos = 0; pos != arr->size; ++pos)
            {
                uint64_t tmp = arr->data[pos];
                tmp <<= amount;
                tmp |= overflow;
                arr->data[pos] = (uint32_t)tmp;
                overflow = (uint32_t)(tmp >> 32);
            }
        }
        if (overflow != 0)
        {
            bi_add(arr, overflow);
        }
    }
}

void bi_rshift(bigInteger *arr, uint32_t amount)
{
    while (amount > 8 * sizeof(uint32_t))
    {
        bi_rshift(arr, 8 * sizeof(uint32_t));
        /*--m_Count; */
        amount -= 8 * sizeof(uint32_t);
    }
    if (amount != 0)
    {
        uint32_t cnt;

        int pos;
        uint64_t overflow = 0;
        uint32_t mask = (uint32_t)0xFFFFFFFF;
        mask = mask >> (32 - amount);
        cnt = arr->size - 1;
        for (pos = cnt; pos != -1; --pos)
        {
            uint64_t tmp = arr->data[pos];
            arr->data[pos] = (uint32_t)((tmp >> amount) | overflow);
            overflow = (tmp & mask) << (32 - amount);
        }
        /*Remove last item if it's empty. */
        while (arr->size != 1 && arr->data[cnt] == 0)
        {
            --arr->size;
            --cnt;
        }
    }
}

int bi_clear(bigInteger *arr)
{
    if (arr == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    arr->size = 0;
    arr->isNegative = 0;
    return 0;
}

int bi_copy(bigInteger *target, bigInteger *source)
{
    if (target->capacity < source->capacity)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    memcpy(target->data, source->data, sizeof(uint32_t) * source->size);
    target->size = source->size;
    target->isNegative = source->isNegative;
    return 0;
}

void bi_pow(bigInteger *arr, uint32_t exponent)
{
    if (exponent != 1)
    {
        uint32_t pos = 1;
        bigInteger tmp;
        bi_copy(&tmp, arr);
        while (pos <= exponent / 2)
        {
            bi_multiply(arr, arr);
            pos <<= 1;
        }
        while (pos < exponent)
        {
            bi_multiply(arr, &tmp);
            ++pos;
        }
    }
}

/* Binary long division, including equal operands and leading zero words. */
static void bi_divide(bigInteger *arr, bigInteger *divisor, unsigned char remainder)
{
    bigInteger rem, quotient, magnitude;
    uint16_t bits, index;
    unsigned char negative = arr->isNegative;
    bi_init(&rem);
    bi_init(&quotient);
    bi_init(&magnitude);
    bi_copy(&magnitude, arr);
    magnitude.isNegative = 0;
    if (bi_isZero(divisor))
    {
        bi_clear(arr);
        return;
    }
    bits = bi_getUsedBits(&magnitude);
    for (index = bits; index > 0; --index)
    {
        bi_lshift(&rem, 1);
        if (bi_isBitSet(&magnitude, index - 1))
        {
            if (rem.size == 0)
            {
                bi_append(&rem, 1);
            }
            else
            {
                rem.data[0] |= 1;
            }
        }
        bi_lshift(&quotient, 1);
        if (bi_compare(&rem, divisor) >= 0)
        {
            bi_sub(&rem, divisor);
            if (quotient.size == 0)
            {
                bi_append(&quotient, 1);
            }
            else
            {
                quotient.data[0] |= 1;
            }
        }
    }
    bi_copy(arr, remainder ? &rem : &quotient);
    if (negative && !bi_isZero(arr))
    {
        if (remainder)
        {
            bi_copy(&magnitude, divisor);
            bi_sub(&magnitude, arr);
            bi_copy(arr, &magnitude);
        }
        else
        {
            arr->isNegative = 1;
        }
    }
}

void bi_div(bigInteger *arr, bigInteger *value)
{
    bi_divide(arr, value, 0);
}

int bi_mod(bigInteger *arr, bigInteger *mod)
{
    if (bi_isZero(mod))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    bi_divide(arr, mod, 1);
    return 0;
}

int bi_inv(bigInteger *arr, bigInteger *value)
{
    if (!bi_isZero(arr))
    {
        bigInteger lm, hm, low, high, r, tmp, nm;
        bi_init(&lm);
        bi_init(&hm);
        bi_init(&low);
        bi_init(&high);
        bi_init(&r);
        bi_init(&tmp);
        bi_init(&nm);
        bi_append(&lm, 1);
        bi_append(&hm, 0);
        bi_copy(&low, arr);
        bi_mod(&low, value);
        bi_copy(&high, value);
        while (!(bi_isZero(&low) || bi_isOne(&low)))
        {
            bi_copy(&r, &high);
            bi_div(&r, &low);
            bi_copy(&tmp, &lm);
            bi_multiply(&tmp, &r);
            bi_copy(&nm, &hm);
            bi_sub(&nm, &tmp);
            bi_copy(&tmp, &low);
            bi_multiply(&tmp, &r);
            bi_sub(&high, &tmp);

            bi_copy(&tmp, &low);
            bi_copy(&low, &high);
            bi_copy(&high, &tmp);
            bi_copy(&hm, &lm);
            bi_copy(&lm, &nm);
        }
        memcpy(arr->data, lm.data, sizeof(uint32_t) * lm.size);
        arr->size = lm.size;
        arr->isNegative = lm.isNegative;
        bi_mod(arr, value);
    }
    return 0;
}

uint16_t bi_getUsedBits(bigInteger *bi)
{
    uint16_t words = (uint16_t)bi->size, count;
    uint32_t top;
    while (words && bi->data[words - 1] == 0)
    {
        --words;
    }
    if (!words)
    {
        return 0;
    }
    count = (uint16_t)(32 * (words - 1));
    top = bi->data[words - 1];
    while (top)
    {
        ++count;
        top >>= 1;
    }
    return count;
}

unsigned char bi_isBitSet(bigInteger *bi, uint16_t index)
{
    uint16_t pos = (uint16_t)(index / 32);
    return pos < bi->size && (bi->data[pos] & ((uint32_t)1 << (index % 32))) != 0;
}