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

#ifndef BYTE_BUFFER_H
#define BYTE_BUFFER_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxint.h"
#include "gxignore.h"

/*Arduino DOIT ESP32 uses bb_init. bb_Init is used instead. */
/**
 * Select the buffer initializer symbol; ESP_PLATFORM uses bb_Init to avoid an SDK name collision.
 */
#ifndef ESP_PLATFORM
#define BYTE_BUFFER_INIT bb_init
#else
#define BYTE_BUFFER_INIT bb_Init
#endif /*DESP_PLATFORM */

/**
 * Owned byte-buffer growth increment, measured in bytes.
 */
#define VECTOR_CAPACITY 50
    /**
     * Mutable byte storage with logical size, read position and byte capacity.
     * Initialize with BYTE_BUFFER_INIT or bb_attach and release with bb_clear.
     * The high bit of capacity marks caller-owned storage and is excluded by bb_getCapacity.
     * Do not copy this structure to create another owner of the same allocation. Callers must
     * serialize access to shared instances; buffer operations provide no locking or transport I/O.
     */
    typedef struct
    {
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
        unsigned char *data;
        uint32_t capacity;
        uint32_t size;
        uint32_t position;
#else
    unsigned char *data;
    uint16_t capacity;
    uint16_t size;
    uint16_t position;
#endif
    } gxByteBuffer;

    /*
    * Is static buffer used.
    */
    char bb_isAttached(
        gxByteBuffer *arr);

    /*Get maximum buffer size.*/
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /**
     * Read capacity with the attachment flag removed.
     * @param arr Initialized buffer.
     * @return Storage capacity in bytes, or zero for NULL.
     */
    uint32_t bb_getCapacity(
        gxByteBuffer *arr);
#else
/**
 * Read capacity with the attachment flag removed.
 * @param arr Initialized buffer.
 * @return Storage capacity in bytes, or zero for NULL.
 */
uint16_t bb_getCapacity(
    gxByteBuffer *arr);
#endif

    /*Returns amount of the available bytes.*/
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /**
     * Read the number of unconsumed bytes.
     * @param arr Initialized buffer with position no greater than size.
     * @return Size minus position, or zero for NULL.
     */
    uint32_t bb_available(gxByteBuffer *arr);
#else
/**
 * Read the number of unconsumed bytes.
 * @param arr Initialized buffer with position no greater than size.
 * @return Size minus position, or zero for NULL.
 */
uint16_t bb_available(gxByteBuffer *arr);
#endif
    /*
    * Initialize gxByteBuffer.
    */
    /**
     * Initialize empty buffer metadata without allocation.
     * @param bb Buffer to initialize; release existing owned storage first.
     * @return Zero on success, or OUTOFMEMORY for a NULL buffer.
     */
    int BYTE_BUFFER_INIT(
        gxByteBuffer *bb);

    /*
    * Allocate new size for the array in bytes.
    */
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_capacity(
        gxByteBuffer *bb,
        uint32_t capacity);
#else
int bb_capacity(
    gxByteBuffer *bb,
    uint16_t capacity);
#endif

    /*
    * Get size.
    */
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /**
     * Read logical byte count.
     * @param bb Initialized buffer, or NULL.
     * @return Size in bytes, or zero for NULL.
     */
    uint32_t bb_size(
        gxByteBuffer *bb);
#else
/**
 * Read logical byte count.
 * @param bb Initialized buffer, or NULL.
 * @return Size in bytes, or zero for NULL.
 */
uint16_t bb_size(
    gxByteBuffer *bb);
#endif

    /*
    * Fill buffer it with zeros.
    */
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_zero(
        gxByteBuffer *bb,
        uint32_t index,
        uint32_t count);
#else
int bb_zero(
    gxByteBuffer *bb,
    uint16_t index,
    uint16_t count);
#endif

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_insertUInt8(
        gxByteBuffer *arr,
        uint32_t index,
        unsigned char item);
#else
int bb_insertUInt8(
    gxByteBuffer *arr,
    uint16_t index,
    unsigned char item);
#endif

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_allocate(
        gxByteBuffer *arr,
        uint32_t index,
        uint32_t dataSize);
#else
int bb_allocate(
    gxByteBuffer *arr,
    uint16_t index,
    uint16_t dataSize);
#endif
    /*Set new data to the gxByteBuffer. */
    /**
     * Append a 8-bit unsigned integer.
     * @param bb Initialized destination buffer.
     * @param item Value to encode.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 1 byte(s).
     */
    int bb_setUInt8(
        gxByteBuffer *bb,
        unsigned char item);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_setUInt8ByIndex(
        gxByteBuffer *arr,
        uint32_t index,
        unsigned char item);
#else
int bb_setUInt8ByIndex(
    gxByteBuffer *arr,
    uint16_t index,
    unsigned char item);
#endif

    /**
     * Append a 16-bit unsigned integer in most-significant-byte-first order.
     * @param bb Initialized destination buffer.
     * @param item Value to encode.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 2 byte(s).
     */
    int bb_setUInt16(
        gxByteBuffer *bb,
        uint16_t item);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_setUInt16ByIndex(
        gxByteBuffer *arr,
        uint32_t index,
        uint16_t item);
#else
int bb_setUInt16ByIndex(
    gxByteBuffer *arr,
    uint16_t index,
    uint16_t item);
#endif

    /**
     * Append a 32-bit unsigned integer in most-significant-byte-first order.
     * @param bb Initialized destination buffer.
     * @param item Value to encode.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 4 byte(s).
     */
    int bb_setUInt32(
        gxByteBuffer *bb,
        uint32_t item);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_setUInt32ByIndex(
        gxByteBuffer *arr,
        uint32_t index,
        uint32_t item);
#else
int bb_setUInt32ByIndex(
    gxByteBuffer *arr,
    uint16_t index,
    uint32_t item);
#endif /*!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)) */

    /**
     * Append a 64-bit unsigned integer in most-significant-byte-first order.
     * @param bb Initialized destination buffer.
     * @param item Value to encode.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 8 byte(s).
     */
    int bb_setUInt64(
        gxByteBuffer *bb,
        uint64_t item);

#ifndef DLMS_IGNORE_FLOAT32
    int bb_setFloat(
        gxByteBuffer *arr,
        float value);
#endif /*DLMS_IGNORE_FLOAT32 */

#ifndef DLMS_IGNORE_FLOAT64
    int bb_setDouble(
        gxByteBuffer *arr,
        double value);
#endif /*DLMS_IGNORE_FLOAT64 */

    /**
     * Append a 8-bit signed integer.
     * @param bb Initialized destination buffer.
     * @param item Value to encode; signed values are converted to the corresponding unsigned representation.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 1 byte(s).
     */
    int bb_setInt8(
        gxByteBuffer *bb,
        char item);

    /**
     * Append a 16-bit signed integer in most-significant-byte-first order.
     * @param bb Initialized destination buffer.
     * @param item Value to encode; signed values are converted to the corresponding unsigned representation.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 2 byte(s).
     */
    int bb_setInt16(
        gxByteBuffer *bb,
        int16_t item);

    /**
     * Append a 32-bit signed integer in most-significant-byte-first order.
     * @param bb Initialized destination buffer.
     * @param item Value to encode; signed values are converted to the corresponding unsigned representation.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 4 byte(s).
     */
    int bb_setInt32(
        gxByteBuffer *bb,
        int32_t item);

    /**
     * Append a 64-bit signed integer in most-significant-byte-first order.
     * @param bb Initialized destination buffer.
     * @param item Value to encode; signed values are converted to the corresponding unsigned representation.
     * @return Zero on success or a capacity/allocation error. Logical size increases by 8 byte(s).
     */
    int bb_setInt64(
        gxByteBuffer *bb,
        int64_t item);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_insert(
        const unsigned char *src,
        uint32_t count,
        gxByteBuffer *target,
        uint32_t index);

#else
int bb_insert(
    const unsigned char *src,
    uint16_t count,
    gxByteBuffer *target,
    uint16_t index);
#endif

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /**
     * Append a copy of raw bytes without adding a terminator.
     * @param bb Initialized destination.
     * @param pSource Readable source of count bytes; must not overlap destination or be invalidated by growth.
     * @param count Number of bytes to append.
     * @return Zero on success or a capacity/allocation error.
     */
    int bb_set(
        gxByteBuffer *bb,
        const unsigned char *pSource,
        uint32_t count);
#else
/**
 * Append a copy of raw bytes without adding a terminator.
 * @param bb Initialized destination.
 * @param pSource Readable source of count bytes; must not overlap destination or be invalidated by growth.
 * @param count Number of bytes to append.
 * @return Zero on success or a capacity/allocation error.
 */
int bb_set(
    gxByteBuffer *bb,
    const unsigned char *pSource,
    uint16_t count);
#endif

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /**
     * Append a source-buffer range and advance the source position by count on success.
     * @param bb Initialized destination.
     * @param data Initialized source; NULL produces no output.
     * @param index Start of the source range in bytes.
     * @param count Number of bytes; the maximum value of the count type means all bytes after index.
     * @return Zero on success or the bb_set error.
     * @note Caller must validate the source range and avoid aliasing that is invalidated by growth.
     */
    int bb_set2(
        gxByteBuffer *bb,
        gxByteBuffer *data,
        uint32_t index,
        uint32_t count);
#else
/**
 * Append a source-buffer range and advance the source position by count on success.
 * @param bb Initialized destination.
 * @param data Initialized source; NULL produces no output.
 * @param index Start of the source range in bytes.
 * @param count Number of bytes; the maximum value of the count type means all bytes after index.
 * @return Zero on success or the bb_set error.
 * @note Caller must validate the source range and avoid aliasing that is invalidated by growth.
 */
int bb_set2(
    gxByteBuffer *bb,
    gxByteBuffer *data,
    uint16_t index,
    uint16_t count);
#endif

    /**
     * Append a NUL-terminated string, keeping the trailing NUL outside logical size.
     * @param bb Initialized destination with room for text and its terminator.
     * @param value NUL-terminated text; NULL or empty text adds nothing.
     * @return Zero on success or a capacity/allocation error.
     * @note Text is copied. The implementation converts its length to uint16_t.
     */
    int bb_addString(
        gxByteBuffer *bb,
        const char *value);

    int bb_attachString(
        gxByteBuffer *bb,
        char *value);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /**
     * Attach caller-owned writable storage without copying it.
     * @param arr Buffer metadata; release existing owned storage first.
     * @param value Non-NULL storage remaining valid while attached.
     * @param count Initial valid byte count, at most capacity.
     * @param capacity Storage length in bytes, below the high-bit attachment flag.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for invalid arguments.
     * @note Resets position to zero. A capacity-range failure can already replace the data pointer.
     */
    int bb_attach(
        gxByteBuffer *arr,
        unsigned char *value,
        uint32_t count,
        uint32_t capacity);
    /**
     * Attach caller-owned character storage without copying or adding a terminator.
     * @param arr Buffer metadata; release existing owned storage first.
     * @param value Non-NULL character storage remaining valid while attached.
     * @param count Initial logical byte count, at most capacity.
     * @param capacity Storage capacity in bytes, below the high-bit attachment flag.
     * @return The result of bb_attach; position becomes zero on success.
     */
    int bb_attachString2(
        gxByteBuffer *arr,
        char *value,
        uint32_t count,
        uint32_t capacity);
#else
/**
 * Attach caller-owned writable storage without copying it.
 * @param arr Buffer metadata; release existing owned storage first.
 * @param value Non-NULL storage remaining valid while attached.
 * @param count Initial valid byte count, at most capacity.
 * @param capacity Storage length in bytes, below the high-bit attachment flag.
 * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for invalid arguments.
 * @note Resets position to zero. A capacity-range failure can already replace the data pointer.
 */
int bb_attach(
    gxByteBuffer *arr,
    unsigned char *value,
    uint16_t count,
    uint16_t capacity);
/**
 * Attach caller-owned character storage without copying or adding a terminator.
 * @param arr Buffer metadata; release existing owned storage first.
 * @param value Non-NULL character storage remaining valid while attached.
 * @param count Initial logical byte count, at most capacity.
 * @param capacity Storage capacity in bytes, below the high-bit attachment flag.
 * @return The result of bb_attach; position becomes zero on success.
 */
int bb_attachString2(
    gxByteBuffer *arr,
    char *value,
    uint16_t count,
    uint16_t capacity);
#endif
    /*Clean byte buffer and release allocated memory. */
    /**
     * Reset size and position, freeing only owned storage when malloc is enabled.
     * @param bb Initialized buffer; attached storage and capacity are retained.
     * @return Zero on success or OUTOFMEMORY for NULL.
     */
    int bb_clear(
        gxByteBuffer *bb);

    /*Set size and position to zero. Allocated memory is not released. */
    /**
     * Reset size and position while retaining all storage.
     * @param bb Initialized buffer.
     * @return Zero on success or OUTOFMEMORY for NULL.
     */
    int bb_empty(
        gxByteBuffer *bb);

    /**
     * Read a 8-bit unsigned integer.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances only on success.
     */
    int bb_getUInt8(
        gxByteBuffer *bb,
        unsigned char *value);

    /**
     * Read a 8-bit unsigned integer without changing position.
     * @param bb Initialized source buffer.
     * @param index Zero-based byte offset; index plus 1 must fit without integer overflow.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     */
    int bb_getUInt8ByIndex(
        gxByteBuffer *bb,
        uint32_t index,
        unsigned char *value);

    /**
     * Read a 16-bit unsigned integer from most-significant-byte-first bytes.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances only on success.
     */
    int bb_getUInt16(
        gxByteBuffer *bb,
        uint16_t *value);

    /**
     * Read a 24-bit unsigned integer from most-significant-byte-first bytes.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note The implementation advances position by three even if the indexed read fails.
     */
    int bb_getUInt24(
        gxByteBuffer *bb,
        uint32_t *value);

    /**
     * Read a 32-bit unsigned integer from most-significant-byte-first bytes.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances only on success.
     */
    int bb_getUInt32(
        gxByteBuffer *bb,
        uint32_t *value);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /**
     * Copy bytes from the current position and advance position on success.
     * @param bb Initialized source with position no greater than size.
     * @param value Non-NULL output storage of at least count bytes; must not overlap the source range.
     * @param count Number of bytes to consume.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for NULL arguments or insufficient bytes.
     */
    int bb_get(
        gxByteBuffer *bb,
        unsigned char *value,
        uint32_t count);
#else
/**
 * Copy bytes from the current position and advance position on success.
 * @param bb Initialized source with position no greater than size.
 * @param value Non-NULL output storage of at least count bytes; must not overlap the source range.
 * @param count Number of bytes to consume.
 * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for NULL arguments or insufficient bytes.
 */
int bb_get(
    gxByteBuffer *bb,
    unsigned char *value,
    uint16_t count);
#endif

    /**
     * Read a 8-bit signed integer.
     * @param arr Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances only on success.
     */
    int bb_getInt8(
        gxByteBuffer *arr,
        signed char *value);

    /**
     * Read a 16-bit signed integer from most-significant-byte-first bytes.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances only on success.
     */
    int bb_getInt16(
        gxByteBuffer *bb,
        int16_t *value);

    /**
     * Read a 32-bit signed integer from most-significant-byte-first bytes.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances by four even when the indexed read fails.
     */
    int bb_getInt32(
        gxByteBuffer *bb,
        int32_t *value);

    /**
     * Read a 64-bit signed integer from most-significant-byte-first bytes.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances only on success.
     */
    int bb_getInt64(
        gxByteBuffer *bb,
        int64_t *value);

    /**
     * Read a 64-bit unsigned integer from most-significant-byte-first bytes.
     * @param bb Initialized source buffer.
     * @param value Non-NULL output receiving the decoded value.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     * @note Position advances only on success.
     */
    int bb_getUInt64(
        gxByteBuffer *bb,
        uint64_t *value);

#ifndef DLMS_IGNORE_FLOAT32
    int bb_getFloat(
        gxByteBuffer *bb,
        float *value);
#endif /*DLMS_IGNORE_FLOAT32 */

#ifndef DLMS_IGNORE_FLOAT64
    int bb_getDouble(
        gxByteBuffer *bb,
        double *value);
#endif /*DLMS_IGNORE_FLOAT64 */

    /**
     * Read a 16-bit unsigned integer without changing position.
     * @param bb Initialized source buffer.
     * @param index Zero-based byte offset; index plus 2 must fit without integer overflow.
     * @param value Non-NULL output receiving the decoded value in most-significant-byte-first order.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     */
    int bb_getUInt16ByIndex(
        gxByteBuffer *bb,
        uint32_t index,
        uint16_t *value);

    /**
     * Read a 24-bit unsigned integer without changing position.
     * @param bb Initialized source buffer.
     * @param index Zero-based byte offset; index plus 3 must fit without integer overflow.
     * @param value Non-NULL output receiving the decoded value in most-significant-byte-first order.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     */
    int bb_getUInt24ByIndex(
        gxByteBuffer *bb,
        uint32_t index,
        uint32_t *value);

    /**
     * Read a 32-bit unsigned integer without changing position.
     * @param bb Initialized source buffer.
     * @param index Zero-based byte offset; index plus 4 must fit without integer overflow.
     * @param value Non-NULL output receiving the decoded value in most-significant-byte-first order.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     */
    int bb_getUInt32ByIndex(
        gxByteBuffer *bb,
        uint32_t index,
        uint32_t *value);

    /**
     * Read a 64-bit unsigned integer without changing position.
     * @param bb Initialized source buffer.
     * @param index Zero-based byte offset; index plus 8 must fit without integer overflow.
     * @param value Non-NULL output receiving the decoded value in most-significant-byte-first order.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for insufficient data or NULL buffer.
     */
    int bb_getUInt64ByIndex(
        gxByteBuffer *bb,
        uint32_t index,
        uint64_t *value);

    int bb_getUInt128ByIndex(
        gxByteBuffer *bb,
        uint32_t index,
        unsigned char *value);

#ifndef DLMS_IGNORE_MALLOC
    /*Add hex string to byte buffer. */
    int bb_addHexString(
        gxByteBuffer *arr,
        const char *str);
#endif /*DLMS_IGNORE_MALLOC */

    /*Add hex string to byte buffer. */
    int bb_addHexString2(
        gxByteBuffer *arr,
        const char *str);

    /*Add hex string to byte buffer. */
    int bb_addLogicalName(
        gxByteBuffer *arr,
        const unsigned char *str);

    /*Get byte array as hex string. */
    int bb_toHexString2(
        gxByteBuffer *arr,
        char *buffer,
        uint16_t size);

#if !(defined(DLMS_IGNORE_STRING_CONVERTER) || defined(DLMS_IGNORE_MALLOC))
    /*Get byte array as a string. */
    char *bb_toString(
        gxByteBuffer *bb);

    /*Get byte array as hex string. */
    char *bb_toHexString(
        gxByteBuffer *bb);

    /**
     * Append a double as an integer when representable as int, otherwise with
     * six fractional digits in the current locale. Uses DBL_MAX_10_EXP + 32
     * bytes of automatic scratch space. The caller must not change the global
     * locale concurrently. No blocking I/O is performed.
     * @param ba Initialized destination; retains ownership of its buffer.
     * @param value Value to format.
     * @return Zero on success, allocation error, or INVALID_PARAMETER when the
     * locale decimal point exceeds 16 bytes or formatting fails.
     */
    int bb_addDoubleAsString(
        gxByteBuffer *ba,
        double value);
#endif /*!(defined(DLMS_IGNORE_STRING_CONVERTER) || defined(DLMS_IGNORE_MALLOC)) */

    /*Add integer value to byte array as a string. */
    int bb_addIntAsString(
        gxByteBuffer *ba,
        int value);

    /*Add integer value to byte array as a string. */
    int bb_addIntAsString2(
        gxByteBuffer *ba,
        int value,
        unsigned char digits);

    /**
        * Returns data as byte array.
        *
        * @param bb Byte buffer as a byte array.
        */
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_subArray(
        gxByteBuffer *bb,
        uint32_t index,
        uint32_t count,
        gxByteBuffer *target);
#else
int bb_subArray(
    gxByteBuffer *bb,
    uint16_t index,
    uint16_t count,
    gxByteBuffer *target);
#endif

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /*Move data insize byte array. */
    int bb_move(
        gxByteBuffer *ba,
        uint32_t srcPos,
        uint32_t destPos,
        uint32_t count);
#else
/*Move data insize byte array. */
int bb_move(
    gxByteBuffer *ba,
    uint16_t srcPos,
    uint16_t destPos,
    uint16_t count);
#endif

    /**
     * Remove handled bytes. This can be used in debugging to remove handled
     * bytes.
     */
    int bb_trim(
        gxByteBuffer *bb);

    /**
       * Compares, whether two given arrays are similar starting from current
       * position.
       *
       * @param bb
       *            Bytebuffer to compare.
       * @param arr
       *            Array to compare.
       * @param length
       *            Array length.
       * @return True, if arrays are similar. False, if the arrays differ.
       */
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    unsigned char bb_compare(
        gxByteBuffer *bb,
        unsigned char *buff,
        uint32_t length);
#else
unsigned char bb_compare(
    gxByteBuffer *bb,
    unsigned char *buff,
    uint16_t length);
#endif

    /*Find index of given char. */
    /**
     * Search unconsumed bytes without advancing position.
     * @param bb Initialized source, or NULL.
     * @param ch Byte value to find.
     * @return Absolute zero-based index, or (uint32_t)-1 when absent or bb is NULL.
     */
    uint32_t bb_indexOf(
        gxByteBuffer *bb,
        char ch);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    int bb_reverse(gxByteBuffer *bb,
                   uint32_t index,
                   uint32_t count);
#else
int bb_reverse(gxByteBuffer *bb,
               uint16_t index,
               uint16_t count);
#endif

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
    /*Print content of byte buffer to cout. */
    int bb_print(gxByteBuffer *bb);
#endif /*defined(_WIN32) || defined(_WIN64) || defined(__linux__) */

/**
 * Attach actual byte array V to buffer X with S valid bytes.
 * Storage remains caller-owned; V must be an array because capacity uses sizeof(V).
 */
#define BB_ATTACH(X, V, S) bb_attach(&X, V, S, sizeof(V))

/**
 * Attach actual character array V to buffer X with S valid bytes.
 * Capacity includes any terminator storage; this macro neither copies nor appends a NUL.
 */
#define BB_ATTACH_STR(X, V, S) bb_attachString2(&X, V, S, sizeof(V))

#ifdef __cplusplus
}
#endif

#endif /*BYTE_BUFFER_H */
