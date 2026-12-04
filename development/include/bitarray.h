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

#ifndef BIT_ARRAY_H
#define BIT_ARRAY_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#include "bytebuffer.h"

/**
 * Owned bit-array growth increment, measured in bits.
 */
#define BIT_ARRAY_CAPACITY 8

    /**
     * Packed bit storage with lengths measured in bits and bit zero in the high bit of data[0].
     * Initialize with ba_init or ba_attach; finish with ba_clear. The high bit of capacity
     * marks borrowed storage. Mutations of the same instance require caller synchronization.
     */
    typedef struct
    {
        unsigned char *data;
        uint16_t capacity;
        uint16_t size;
#ifndef GX_DLMS_MICROCONTROLLER
        uint16_t position;
#endif /*GX_DLMS_MICROCONTROLLER */
    } bitArray;

    /*Initialize gxByteBuffer. */
    /**
     * Initialize an empty bit array without allocating storage.
     * @param arr Array to initialize; release existing owned storage before reinitializing.
     * @see ba_clear
     */
    void ba_init(
        bitArray *arr);

    /*Attach bit array. */
    /**
     * Use caller-owned packed bits without copying or freeing them.
     * @param arr Destination array; release existing owned storage first.
     * @param value Storage that remains valid while attached; bit zero is the most significant bit.
     * @param count Initial number of valid bits, at most capacity.
     * @param capacity Storage capacity in bits, below 0x8000.
     * @note Attachment resets the sequential read position when that field is enabled.
     */
    void ba_attach(
        bitArray *arr,
        unsigned char *value,
        uint16_t count,
        uint16_t capacity);

    /*
    * Is static buffer used.
    */
    /**
     * Test the caller-owned-storage flag.
     * @param arr Initialized array.
     * @return Nonzero for attached storage; zero for owned storage.
     */
    char ba_isAttached(
        bitArray *arr);

    /*Bit array capacity. */
    /**
     * Read storage capacity without the attachment flag.
     * @param arr Initialized array.
     * @return Capacity in bits.
     */
    uint16_t ba_getCapacity(
        bitArray *arr);

    /*
    * Get size.
    */
    /**
     * Read the number of valid bits.
     * @param bb Array, or NULL.
     * @return Bit count, or zero when bb is NULL.
     */
    uint16_t ba_size(bitArray *bb);

    /*How many bytes bit array will take. */
    /**
     * Calculate packed storage length.
     * @param bitCount Number of bits.
     * @return Number of bytes required, rounded upward to a whole byte.
     */
    uint16_t ba_getByteCount(
        uint16_t bitCount);

    /*Allocate new size for the array in bits. */
    /**
     * Request storage capacity without changing the valid bit count.
     * @param arr Initialized array; shrinking must preserve space for its valid bits.
     * @param capacity Requested capacity in bits, below 0x8000.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY.
     * @note Attached and no-malloc storage cannot grow. A zero request releases owned storage.
     */
    int ba_capacity(
        bitArray *arr,
        uint16_t capacity);

    /*Push new data to the bit array. */
    /**
     * Append one bit, growing owned storage when malloc is enabled.
     * @param arr Initialized array.
     * @param item Zero clears the bit; any nonzero value sets it.
     * @return Zero on success or a capacity/allocation error.
     */
    int ba_set(
        bitArray *arr,
        unsigned char item);

    /*Push new data to the bit array. */
    /**
     * Write a bit and extend the valid bit count when needed.
     * @param arr Initialized array.
     * @param index Zero-based bit index, below the maximum representable capacity.
     * @param item Zero clears the bit; any nonzero value sets it.
     * @return Zero on success or a capacity/allocation error.
     */
    int ba_setByIndex(
        bitArray *arr,
        uint16_t index,
        unsigned char item);

    /*Copy bit array. */
    /**
     * Replace array contents with packed source bits.
     * @param target Initialized destination, cleared before copying.
     * @param source Readable packed bytes, at least ba_getByteCount(count); must not alias released storage.
     * @param count Number of bits to copy.
     * @return Zero on success or a capacity/allocation error; old contents have already been cleared.
     */
    int ba_copy(
        bitArray *target,
        unsigned char *source,
        uint16_t count);

    /*Clear bit array. */
    /**
     * Reset bit count and read position, releasing only owned storage.
     * @param arr Initialized array. Attached storage and its capacity are retained.
     */
    void ba_clear(
        bitArray *arr);

    /*Get bit value. */
    /**
     * Read the next bit and advance the sequential position on success.
     * @param arr Initialized array. Available only outside GX_DLMS_MICROCONTROLLER builds.
     * @param value Receives zero or one.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY at end of data.
     */
    int ba_get(
        bitArray *arr,
        unsigned char *value);

    /*Get bit value by index. */
    /**
     * Read one packed bit without changing the read position.
     * @param arr Initialized array.
     * @param index Nonnegative zero-based bit index.
     * @param value Receives zero or one on success.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY when index reaches size.
     */
    int ba_getByIndex(
        bitArray *arr,
        int index,
        unsigned char *value);

    /*Convert bit array to integer. */
    /**
     * Combine bits into an unsigned integer with array bit zero as integer bit zero.
     * @param arr Initialized array containing at most 32 bits.
     * @param value Receives the result; initialized to zero before conversion.
     * @return Zero on success or a bit-read error.
     */
    int ba_toInteger(
        bitArray *arr,
        uint32_t *value);

#ifndef DLMS_IGNORE_MALLOC
    /*Get bit array as a string. */
    char *ba_toString(
        bitArray *arr);
#endif /*DLMS_IGNORE_MALLOC */

    /*Add bit array as a string. */
    /**
     * Append one ASCII digit per bit to a byte buffer, without a NUL terminator.
     * @param bb Initialized destination with room for its existing size plus ba->size bytes.
     * @param ba Initialized source bit array.
     * @return Zero on success or a buffer/bit-read error; a prefix may be appended on error.
     */
    int ba_toString2(
        gxByteBuffer *bb,
        bitArray *ba);

/**
 * Attach a complete byte array V to bit array X with S valid bits.
 * V must be an actual array, not a pointer; storage remains caller-owned.
 * The macro takes X by address and derives bit capacity using sizeof(V).
 */
#define BIT_ATTACH(X, V, S) ba_attach(&X, V, S, 8 * sizeof(V) / sizeof(V[0]))

#ifdef __cplusplus
}
#endif

#endif /*BYTE_ARRAY_H */
