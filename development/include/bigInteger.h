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

#ifndef BIG_INTEGER_H
#define BIG_INTEGER_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#include "bytebuffer.h"

#ifdef DLMS_SECURITY_SUITE_2
#define BIG_INTERER_CAPACITY 80
#else
#define BIG_INTERER_CAPACITY 26
#endif /*DLMS_SECURITY_SUITE_2 */

    /**
     * Signed multiprecision integer represented by least-significant-first 32-bit words.
     * Initialize using bi_init before arithmetic. Size and capacity count 32-bit words.
     * bi_init attaches the inline buffer. Keep arithmetic within the actual word storage.
     * The data pointer normally refers to buff; use the API instead of accessing buff directly.
     * A raw structure copy does not rebase this pointer. Arithmetic is bounded by the configured
     * BIG_INTERER_CAPACITY and callers must synchronize mutations of a shared instance.
     */
    typedef struct
    {
        /*List of values. Least Significated is in the first item. */
        uint32_t *data;

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
        uint32_t capacity;
        /*Bit array size. */
        uint32_t size;
#else
    uint16_t capacity;
    /*Bit array size. */
    uint16_t size;
#endif
        /** Is value IsNegative.*/
        unsigned char isNegative;
        /*Access big integer throught data. Don't use buff directly. */
        uint32_t buff[BIG_INTERER_CAPACITY];
    } bigInteger;

    /** Initialize @p arr as an empty integer backed by its own word array. */
    void bi_init(bigInteger *arr);

    /*Append value.*/
    void bi_append(bigInteger *arr,
                   uint32_t value);

    /**
     * Attach caller-owned @p value for the lifetime of its use by @p arr.
     * @param arr Integer to initialize.
     * @param value Storage for capacity words.
     * @param count Initial number of words.
     * @param capacity Available words, at most 32767 and representable in bytes.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for invalid sizes.
     */
    int bi_attach(
        bigInteger *arr,
        uint32_t *value,
        uint16_t count,
        uint16_t capacity);

    /*
    * Is static big integer buffer used.
    */
    char bi_isAttached(
        bigInteger *arr);

    int bi_clear(bigInteger *arr);

    /*Copy big integer. */
    int bi_copy(bigInteger *target, bigInteger *source);

    /** @return Available storage in 32-bit words for initialized @p arr. */
    uint16_t bi_getCapacity(
        bigInteger *arr);

    /**
     * Request @p capacity 32-bit words for @p arr. Attached storage stays fixed.
     * For owned storage, shrinking truncates the value and zero releases it.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY if unavailable.
     */
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bi_capacity(
        bigInteger *arr,
        uint32_t capacity);
#else
int bi_capacity(
    bigInteger *arr,
    uint16_t capacity);
#endif

    /*
    * Get size.
    */
    uint16_t bi_size(bigInteger *bb);

    /*Invert value. */
    int bi_inv(bigInteger *arr, bigInteger *value);
    /*Multiply value. */
    int bi_multiply(bigInteger *arr, bigInteger *value);
    /*Multiply value. */
    void bi_multiplyInt32(bigInteger *arr, int32_t value);
    /*Modulus. */
    int bi_mod(bigInteger *arr, bigInteger *mod);

    /**
     * Append @p count words from non-overlapping @p values to initialized @p arr.
     * A zero count reads no data. The caller retains ownership of values.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY without changes.
     */
    int bi_addRange(
        bigInteger *arr,
        const uint32_t *values, uint16_t count);

    /*Push new value to big integer. */
    int bi_add(
        bigInteger *arr,
        const uint32_t item);

    /*Push new value to the big integer. */
    int bi_addBigInteger(bigInteger *arr, bigInteger *value);

    void bi_sub(bigInteger *arr, bigInteger *value);

/** Attach array V to integer X with S used words. Returns the bi_attach status. */
#define BI_ATTACH(X, V, S) bi_attach(&(X), (V), (S), sizeof(V) / sizeof((V)[0]))

    unsigned char bi_isZero(bigInteger *arr);

    unsigned char bi_isEven(bigInteger *arr);

    unsigned char bi_isOne(bigInteger *arr);

    /*Create biginteger from byte buffer. */
    int bi_fromByteBuffer(bigInteger *value, gxByteBuffer *bb);

    /*Convert big integer to byte buffer. */
    int bi_toArray(bigInteger *arr, gxByteBuffer *data);

    /*Used bits. */
    uint16_t bi_getUsedBits(bigInteger *bi);

    /*This method checks if the bit is set. */
    unsigned char bi_isBitSet(bigInteger *bi, uint16_t index);

    /**
     Compare biginter value to other big integer value.

     Returns 1 is compared value is bigger, -1 if smaller and 0 if values are equals.     
    */
    int bi_compare(bigInteger *arr, bigInteger *value);

#ifdef __cplusplus
}
#endif

#endif /*BIG_INTEGER_H */
