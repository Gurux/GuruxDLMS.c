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

#ifndef COSEM_H
#define COSEM_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxobjects.h"
#include "dlmssettings.h"

#ifndef DLMS_IGNORE_MALLOC
    /**
     * Allocate and initialize a COSEM object of a supported class.
     * @param type Object class enabled in this build.
     * @param object Receives the allocated object on success; points to caller-owned output storage.
     * @return Zero on success, UNAVAILABLE_OBJECT for an unsupported class, or OUTOFMEMORY.
     * @note Caller owns the resulting object. Clear its members with obj_clear before gxfree,
     * or transfer it to an object array whose cleanup releases objects.
     */
    int cosem_createObject(
        DLMS_OBJECT_TYPE type,
        gxObject **object);

    /**
     * Allocate a COSEM object and set its logical name from dotted decimal text.
     * @param type Object class enabled in this build.
     * @param ln Valid NUL-terminated logical-name text, for example 1.0.1.8.0.255.
     * @param object Receives the allocated initialized object on success.
     * @return The allocation/initialization result; this wrapper does not report logical-name conversion errors.
     * @note Release object contents with obj_clear and the allocated structure with gxfree.
     */
    int cosem_createObject2(
        DLMS_OBJECT_TYPE type,
        const char *ln,
        gxObject **object);
#endif /*DLMS_IGNORE_MALLOC */

    /**
     * Copy a six-byte logical name into an existing object.
     * @param object Non-NULL object whose logical name is updated.
     * @param value Readable six-byte source, copied without taking ownership.
     * @return Zero on success or DLMS_ERROR_CODE_INVALID_PARAMETER for a NULL argument.
     */
    int cosem_setLogicalName(
        gxObject *object,
        const unsigned char *value);

#ifndef DLMS_IGNORE_MALLOC
    /**
     * Initialize caller-provided object storage using a textual logical name.
     * @param object Storage large enough for the complete class selected by type.
     * @param type Object class enabled in this build.
     * @param logicalNameString Valid NUL-terminated dotted decimal logical name.
     * @return The result of cosem_init2; textual-name conversion errors are not propagated.
     * @note Initialization zeroes class storage; clear existing owned contents before reinitializing.
     */
    int cosem_init(
        gxObject *object,
        DLMS_OBJECT_TYPE type,
        const char *logicalNameString);
#endif /*DLMS_IGNORE_MALLOC */

    /**
     * Initialize caller-provided object storage with a binary logical name.
     * @param object Storage large enough for the complete class selected by type.
     * @param type Object class enabled in this build.
     * @param ln Readable six-byte logical name, copied into the object.
     * @return Zero on success or UNAVAILABLE_OBJECT for an unsupported class.
     * @note This form does not check the supplied structure size. Use cosem_init3 or cosem_init4
     * with sizeof the complete object to detect a class/layout mismatch. Clear old contents first.
     */
    int cosem_init2(
        gxObject *object,
        DLMS_OBJECT_TYPE type,
        const unsigned char *ln);

    /*This initialize method will also check the size of the object type and compare it with the expected size. */
    /**
     * Check the concrete object size before zeroing and initializing it.
     * @param object Caller-provided storage for the complete class, not merely gxObject.
     * @param expectedSize sizeof the concrete object structure in bytes; zero disables this check.
     * @param type Object class enabled in this build.
     * @param ln Readable six-byte logical name, copied into the initialized object.
     * @return Zero on success, UNAVAILABLE_OBJECT for an unsupported class, or UNMATCH_TYPE
     * when the nonzero expected size does not match the compiled class size.
     * @note Size/type failures precede mutation. Successful initialization discards old bytes;
     * clear previously owned object resources first.
     */
    int cosem_init3(
        gxObject *object,
        const uint16_t expectedSize,
        DLMS_OBJECT_TYPE type,
        const unsigned char *ln);

    /*This initialize method will also check the size of the object type and compare it with the expected size. */
    /**
     * Initialize a concrete object through an untyped pointer with an optional size check.
     * @param object Caller-provided storage for the complete class selected by type.
     * @param expectedSize sizeof the concrete object in bytes; zero disables size checking.
     * @param type Object class enabled in this build.
     * @param ln Readable six-byte logical name, copied into object storage.
     * @return Zero on success, UNAVAILABLE_OBJECT for an unsupported class, or UNMATCH_TYPE
     * for a nonzero size mismatch. These failures leave storage untouched.
     * @note Initialization zeroes the class-sized storage and sets class defaults; release any
     * previously owned contents first. Caller retains ownership of the structure itself.
     */
    int cosem_init4(
        void *object,
        const uint16_t expectedSize,
        DLMS_OBJECT_TYPE type,
        const unsigned char *ln);

    int cosem_checkStructure(gxByteBuffer *bb, uint16_t expectedItemCount);

    int cosem_getStructure(gxByteBuffer *bb, uint16_t *count);

    int cosem_checkArray(gxByteBuffer *bb, uint16_t *count);

    int cosem_checkArray2(gxByteBuffer *bb, uint16_t *count, unsigned char checkDataType);

    int cosem_getUInt8(gxByteBuffer *bb, unsigned char *value);

    int cosem_getUInt16(gxByteBuffer *bb, uint16_t *value);

    int cosem_getUInt32(gxByteBuffer *bb, uint32_t *value);

    int cosem_getInt8(gxByteBuffer *bb, signed char *value);

    int cosem_getInt16(gxByteBuffer *bb, int16_t *value);

    int cosem_getInt32(gxByteBuffer *bb, int32_t *value);

    int cosem_getOctetString(gxByteBuffer *bb, gxByteBuffer *value);

    int cosem_getString(gxByteBuffer *bb, gxByteBuffer *value);

    int cosem_getOctetString2(gxByteBuffer *bb, unsigned char *value, uint16_t capacity, uint16_t *size);

    int cosem_getOctetString3(gxByteBuffer *bb, gxByteBuffer *value, unsigned char exact);

    int cosem_getString2(gxByteBuffer *bb, char *value, uint16_t capacity);

    /**
     * @name Read date-time, date and time from octet strings
     * Read 12, 5 or 4 payload bytes respectively from the caller's buffer
     * @p bb into caller-owned @p value. The variants ending in 2 accept
     * @p checkDataType set to zero when the tag was already consumed.
     * Returns zero on success, DLMS_ERROR_CODE_INVALID_PARAMETER for a
     * truncated payload, DLMS_ERROR_CODE_UNMATCH_TYPE for a wrong tag or
     * length, or a buffer error. Use the output only on success.
     * @{
     */
    int cosem_getDateTimeFromOctetString(gxByteBuffer *bb, gxtime *value);

    /*Get date-time value from the octet-string. */
    int cosem_getDateFromOctetString(gxByteBuffer *bb, gxtime *value);

    /*Get date-time value from the octet-string. */
    int cosem_getTimeFromOctetString(gxByteBuffer *bb, gxtime *value);

    /*Get date-time value from the octet-string. */
    int cosem_getDateTimeFromOctetString2(gxByteBuffer *bb, gxtime *value, unsigned char checkDataType);

    /*Get date-time value from the octet-string. */
    int cosem_getDateFromOctetString2(gxByteBuffer *bb, gxtime *value, unsigned char checkDataType);

    /*Get date-time value from the octet-string. */
    int cosem_getTimeFromOctetString2(gxByteBuffer *bb, gxtime *value, unsigned char checkDataType);

    /*Get date-time value from the byte array. */
    int cosem_getDateTime(gxByteBuffer *bb, gxtime *value);

    /*Get date value from the byte array. */
    int cosem_getDate(gxByteBuffer *bb, gxtime *value);

    /*Get time value from the byte array. */
    int cosem_getTime(gxByteBuffer *bb, gxtime *value);

    /*Get date-time value from the byte array. */
    int cosem_getDateTime2(gxByteBuffer *bb, gxtime *value, unsigned char checkDataType);

    /*Get date value from the byte array. */
    int cosem_getDate2(gxByteBuffer *bb, gxtime *value, unsigned char checkDataType);

    /*Get time value from the byte array. */
    int cosem_getTime2(gxByteBuffer *bb, gxtime *value, unsigned char checkDataType);

    /*Get get bit string from the byte array. */
    int cosem_getBitString(gxByteBuffer *bb, bitArray *value);
    /*Get get bit string from the byte array. */
    int cosem_getBitString2(gxByteBuffer *bb, unsigned char *value, uint16_t capacity, uint16_t *size);

    /*Get integer value from bit string. */
    int cosem_getIntegerFromBitString(gxByteBuffer *bb, uint32_t *value);

    int cosem_getVariant(gxByteBuffer *bb, dlmsVARIANT *value);
    /* Validate one AXDR value without changing the source position or destination. */
    int cosem_validateVariant(gxByteBuffer *bb);
    /**
     * Skip one complete AXDR value without allocating storage.
     * @param bb Initialized input buffer; position advances on success and may
     * advance on malformed input. Storage remains owned by the caller.
     * @return Zero on success, otherwise a malformed-value or bounds error.
     * @note Synchronous; serialize access to bb. Uses bounded nesting (32 levels).
     */
    int cosem_skipVariant(gxByteBuffer *bb);
    /* Decode a complete value. Static variable-size values require attached BYREF storage. */
    int cosem_getVariantStrict(gxByteBuffer *bb, dlmsVARIANT *value);

    /*Updated variant data type must be the same as the existing value.
  E.g. limiter uses this.*/
    int cosem_getVariantExact(gxByteBuffer *bb, dlmsVARIANT *value);

    int cosem_getEnum(gxByteBuffer *bb, unsigned char *value);

    int cosem_getBoolean(gxByteBuffer *bb, unsigned char *value);

    int cosem_getUtf8String(gxByteBuffer *bb, gxByteBuffer *value);

    int cosem_getUtf8String2(gxByteBuffer *bb, char *value, uint16_t capacity, uint16_t *size);

    int cosem_setDateTimeAsOctetString(gxByteBuffer *bb, gxtime *value);

    int cosem_setDateAsOctetString(gxByteBuffer *bb, gxtime *value);

    int cosem_setBitString(gxByteBuffer *bb, uint32_t value, uint16_t count);

    int cosem_setTimeAsOctetString(gxByteBuffer *bb, gxtime *value);

    int cosem_setDateTime(gxByteBuffer *bb, gxtime *value);

    int cosem_setDate(gxByteBuffer *bb, gxtime *value);

    int cosem_setTime(gxByteBuffer *bb, gxtime *value);

    int cosem_setOctetString(gxByteBuffer *bb, gxByteBuffer *value);

    int cosem_setString(gxByteBuffer *bb, const char *value, uint16_t len);

    int cosem_setString2(gxByteBuffer *bb, gxByteBuffer *value);

    int cosem_setOctetString2(
        gxByteBuffer *bb,
        const unsigned char *value,
        uint16_t size);

    int cosem_setUInt8(gxByteBuffer *bb, unsigned char value);
    int cosem_setUInt16(gxByteBuffer *bb, uint16_t value);
    int cosem_setUInt32(gxByteBuffer *bb, uint32_t value);
    int cosem_setUInt64(gxByteBuffer *bb, uint64_t *value);

    int cosem_setInt8(gxByteBuffer *bb, char value);
    int cosem_setInt16(gxByteBuffer *bb, int16_t value);
    int cosem_setInt32(gxByteBuffer *bb, int32_t value);
    int cosem_setInt64(gxByteBuffer *bb, int64_t *value);
    int cosem_setVariant(gxByteBuffer *bb, dlmsVARIANT *value);

    int cosem_setStructure(gxByteBuffer *bb, uint16_t count);
    int cosem_setArray(gxByteBuffer *bb, uint16_t count);
    int cosem_setEnum(gxByteBuffer *bb, unsigned char value);
    int cosem_setBoolean(gxByteBuffer *bb, unsigned char value);
#ifndef DLMS_IGNORE_DELTA_VALUE
    /**
   * @brief Stores or encodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Integer value to store.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_setDeltaInt8(gxByteBuffer *bb, char value);
    /**
   * @brief Stores or encodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Integer value to store.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_setDeltaInt16(gxByteBuffer *bb, int16_t value);
    /**
   * @brief Stores or encodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Integer value to store.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_setDeltaInt32(gxByteBuffer *bb, int32_t value);
    /**
   * @brief Stores or encodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Integer value to store.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_setDeltaUInt8(gxByteBuffer *bb, unsigned char value);
    /**
   * @brief Stores or encodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Integer value to store.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_setDeltaUInt16(gxByteBuffer *bb, uint16_t value);
    /**
   * @brief Stores or encodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Integer value to store.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_setDeltaUInt32(gxByteBuffer *bb, uint32_t value);
    /**
   * @brief Reads or decodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Receives the decoded integer; reading a variant preserves its value.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_getDeltaUInt8(gxByteBuffer *bb, unsigned char *value);
    /**
   * @brief Reads or decodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Receives the decoded integer; reading a variant preserves its value.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_getDeltaUInt16(gxByteBuffer *bb, uint16_t *value);
    /**
   * @brief Reads or decodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Receives the decoded integer; reading a variant preserves its value.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_getDeltaUInt32(gxByteBuffer *bb, uint32_t *value);
    /**
   * @brief Reads or decodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Receives the decoded integer; reading a variant preserves its value.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_getDeltaInt8(gxByteBuffer *bb, signed char *value);
    /**
   * @brief Reads or decodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Receives the decoded integer; reading a variant preserves its value.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_getDeltaInt16(gxByteBuffer *bb, int16_t *value);
    /**
   * @brief Reads or decodes a delta-typed integer without accumulating a previous value.
   * @param bb DLMS byte buffer.
   * @param value Receives the decoded integer; reading a variant preserves its value.
   * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
   */
    int cosem_getDeltaInt32(gxByteBuffer *bb, int32_t *value);
#endif /*DLMS_IGNORE_DELTA_VALUE */
#ifndef DLMS_IGNORE_PROFILE_GENERIC
    int cosem_getColumns(
        gxArray *captureObjects,
        unsigned char selector,
        dlmsVARIANT *parameters,
        gxArray *columns);
#endif /*DLMS_IGNORE_PROFILE_GENERIC */

    /*Find object from settings object and create if not found. */
    int cosem_findObjectByLN(
        dlmsSettings *settings,
        DLMS_OBJECT_TYPE ot,
        const unsigned char *ln,
        gxObject **object);

#ifdef __cplusplus
}
#endif

#endif /*COSEM_H */
