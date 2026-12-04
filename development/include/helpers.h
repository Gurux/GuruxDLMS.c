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

#ifndef GXHELPERS_H
#define GXHELPERS_H

#ifdef __cplusplus
extern "C"
{
#endif
#include "gxignore.h"
#ifdef USE_AVR
    /*If AVR is used. */
#include <avr/pgmspace.h>
#endif /*USE_AVR */

#include "bytebuffer.h"
#include "variant.h"

    static const unsigned char EMPTY_SYSTEM_TITLE[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    static const unsigned char EMPTY_LN[6] = {0, 0, 0, 0, 0, 0};
    static const unsigned char DEFAULT_ASSOCIATION[6] = {0, 0, 40, 0, 0, 255};
    /*Security Suite 2 needs 32 bytes. */
    static const unsigned char EMPTY_KEY[32] = {0};

/*Get error message directly from EEPROM to save RAM. */
#if defined(ARDUINO) || defined(ARDUINO_ARCH_AVR) || defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ARCH_ESP8266)
    /*If AVR is used. */
#ifdef IDF_VER /*espressif is using the different folder. */
#include <pgmspace.h>
#else
#include <avr/pgmspace.h>
#endif /*ESP_PLATFORM */
#define GET_STR_FROM_EEPROM(x) PSTR(x)
#else
#define GET_STR_FROM_EEPROM(x) (const char *)x
#endif /*defined(ARDUINO) || defined(ARDUINO_ARCH_AVR) || defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ARCH_ESP8266) */

/*Get UInt32. */
#define GETU32(pt) (((uint32_t)(pt)[0] << 24) | \
                    ((uint32_t)(pt)[1] << 16) | \
                    ((uint32_t)(pt)[2] << 8) |  \
                    ((uint32_t)(pt)[3]))

/*Set Int32 as Big Endian value. */
#define PUT32(ct, st)                          \
    {                                          \
        (ct)[0] = (unsigned char)((st) >> 24); \
        (ct)[1] = (unsigned char)((st) >> 16); \
        (ct)[2] = (unsigned char)((st) >> 8);  \
        (ct)[3] = (unsigned char)(st);         \
    }

    /*Check byte order. */
    unsigned char hlp_isBigEndian(void);

    /*Convert ASCII value to numeric unsigned char value. */
    unsigned char hlp_getValue(char c);

    const char *hlp_getErrorMessage(int error);

    /*Returns items count. Use hlp_getObjectCount2. */
    int hlp_getObjectCount(gxByteBuffer *buff);

    /*Returns items count. */
    int hlp_getObjectCount2(
        gxByteBuffer *buff,
        uint16_t *count);

    /*Get count size in bytes. */
    unsigned char hlp_getObjectCountSizeInBytes(uint32_t count);

    /* Set count of items. */
    int hlp_setObjectCount(
        uint32_t count,
        gxByteBuffer *buff);

#ifndef DLMS_IGNORE_MALLOC
    /**
    * Convert byte array to hex string. This method use malloc to allocate enough memory.
    */
    char *hlp_bytesToHex(const unsigned char *pBytes, int count);
#endif /*DLMS_IGNORE_MALLOC */

    /**
    * Convert byte array to hex string.
    */
    int hlp_bytesToHex2(const unsigned char *bytes, uint16_t count, char *buff, uint16_t size);

    /**
    * Convert byte array to hex string.
    */
    int hlp_bytesToHex3(const unsigned char *bytes, uint16_t count, char *buff, uint16_t size, unsigned char addSpace);

#ifndef DLMS_IGNORE_MALLOC
    /**
    * Convert hex string to byte array. This method use malloc to allocate enough memory.
    */
    int hlp_hexToBytes(
        const char *str,
        unsigned char **arr,
        uint16_t *count);
#endif /*DLMS_IGNORE_MALLOC */

    /**
    * Convert hex string to byte array.
    */
    int hlp_hexToBytes2(
        const char *str,
        unsigned char *arr,
        uint16_t *count);

#if !defined(DLMS_IGNORE_MALLOC)
    /*Set logical name from string. */
    int hlp_setLogicalName(unsigned char ln[6], const char *name);
#endif /*!defined(DLMS_IGNORE_MALLOC) */

#if !defined(DLMS_IGNORE_STRING_CONVERTER) && !defined(DLMS_IGNORE_MALLOC)
    void hlp_trace(unsigned char *data, int index, int count, unsigned char send);
    /*Get Logical Name from string. */
    int hlp_parseLogicalName(gxByteBuffer *value, unsigned char ln[6]);

    /*Set logical name from string. */
    int hlp_setLogicalName2(dlmsVARIANT *ln, const char *name);

    int hlp_appendLogicalName(gxByteBuffer *bb, const unsigned char value[6]);

    /*Print logical name to cout. */
    int hlp_printLogicalName(
        /*Format. */
        const char *format,
        /*Logical name. */
        const unsigned char value[6]);
#endif /*!defined(DLMS_IGNORE_STRING_CONVERTER) && !defined(DLMS_IGNORE_MALLOC) */

    int hlp_getLogicalNameToString(const unsigned char value[6], char *ln);

    void hlp_replace(gxByteBuffer *str, char oldCh, char newCh);

    double hlp_getScaler(int scaler);

    /**
    * Get data type in bytes.
    *
    * @param type
    *            Data type.
    * @return Size of data type in bytes.
    */
    int hlp_getDataTypeSize(DLMS_DATA_TYPE type);

    /**
     * Convert an integer to a NUL-terminated decimal string.
     * @param str Caller-owned output storage; ownership is not transferred.
     * @param bufsize Writable capacity in bytes, including the NUL terminator.
     * @param value Signed value when isSigned is nonzero; otherwise its unsigned bit pattern.
     * @param isSigned Nonzero to emit a minus sign for negative values.
     * @param digits Minimum number of digits, padded with leading zeros;
     * excludes the sign and does not truncate longer values.
     * @return Number of characters excluding NUL, or -1 for NULL storage,
     * nonpositive capacity or insufficient space. Output is unchanged on failure.
     * No allocation or blocking occurs. Reentrant with separate output storage;
     * callers must synchronize access to shared storage.
     */
    int hlp_intToString(
        char *str,
        int bufsize,
        int32_t value,
        unsigned char isSigned,
        unsigned char digits);

    /**
     * Convert an integer to a NUL-terminated decimal string.
     * @param str Caller-owned output storage; ownership is not transferred.
     * @param bufsize Writable capacity in bytes, including the NUL terminator.
     * @param value Unsigned integer value.
     * @param digits Minimum number of digits, padded with leading zeros;
     * excludes the sign and does not truncate longer values.
     * @return Number of characters excluding NUL, or -1 for NULL storage,
     * nonpositive capacity or insufficient space. Output is unchanged on failure.
     * No allocation or blocking occurs. Reentrant with separate output storage;
     * callers must synchronize access to shared storage.
     */
    int hlp_uint64ToString(
        char *str,
        int bufsize,
        uint64_t value,
        unsigned char digits);

    /**
    * Convert string to integer.
    *
    * @param str
    *            Parsed string.
    * @return Value of string as integer.
    */
    int32_t hlp_stringToInt(
        const char *str);

    /**
    * Convert string to integer.
    *
    * @param str
    *            Parsed string.
    * @return Value of string as integer.
    */
    int32_t hlp_stringToInt2(
        const char *str, const char *end);

    /**
     * Convert an integer to a NUL-terminated decimal string.
     * @param str Caller-owned output storage; ownership is not transferred.
     * @param bufsize Writable capacity in bytes, including the NUL terminator.
     * @param value Signed value when isSigned is nonzero; otherwise its unsigned bit pattern.
     * @param isSigned Nonzero to emit a minus sign for negative values.
     * @return Number of characters excluding NUL, or -1 for NULL storage,
     * nonpositive capacity or insufficient space. Output is unchanged on failure.
     * No allocation or blocking occurs. Reentrant with separate output storage;
     * callers must synchronize access to shared storage.
     */
    int hlp_int64ToString(
        char *str,
        int bufsize,
        int64_t value,
        unsigned char isSigned);

    /**
    * Convert string to integer64.
    *
    * @param str
    *            Parsed string.
    * @return Value of string as integer.
    */
    int64_t hlp_stringToInt64(
        const char *str);

#ifndef DLMS_SECURE_RANDOM_GENERATOR
    /**
     * Fill bytes from the operating system random source, or the legacy LFSR
     * on targets without a supported operating system random source.
     * @param data Caller-owned writable storage for at least size bytes; may be
     * NULL only when size is zero. Ownership is not transferred.
     * @param size Number of bytes to read. Zero succeeds without accessing a source.
     * @return Zero on success, DLMS_ERROR_CODE_INVALID_PARAMETER for invalid
     * storage, or DLMS_ERROR_CODE_HARDWARE_FAULT if a source is unavailable or fails.
     * On read failure, data may contain partial output and must be discarded.
     * @note Non-MCU Windows uses RtlGenRandom from the system Advapi32 DLL;
     * non-MCU Linux uses /dev/urandom. MCU and other targets use hlp_rand.
     * A failing operating system source returns an error without LFSR fallback.
     * Calls are synchronous with no library-imposed timeout. Each call releases
     * its own platform resources. OS paths are reentrant with separate buffers;
     * the LFSR path shares state and requires external serialization. Not interrupt-safe.
     * Windows requires the documented SystemFunction036 export (Windows XP or
     * later); a missing export is an error. No additional import library is needed.
     * Platform APIs may allocate internally, including in DLMS_IGNORE_MALLOC mode.
     * On Linux the OS random generator must be initialized before use; applications
     * requiring randomness during early boot should supply a secure callback.
     * Available when DLMS_SECURE_RANDOM_GENERATOR is not defined.
     * @warning The LFSR fallback is deterministic, uses a fixed seed, and is not
     * cryptographically secure. For secure authentication on MCU and other
     * unsupported targets, configure DLMS_SECURE_RANDOM_GENERATOR instead.
     */
    int hlp_getRandomBytes(unsigned char *data, uint16_t size);
#endif

#ifndef DLMS_SECURE_RANDOM_GENERATOR
    /**
    * Random generator using Linear-feedback shift register.
    * https://en.wikipedia.org/wiki/Linear-feedback_shift_register
    * @warning Deterministic, shared-state generator. Not suitable for secrets
    * or authentication challenges. Not reentrant or interrupt-safe.
    *
    * @return Random number.
    */
    unsigned char hlp_rand(void);
#endif /*DLMS_SECURE_RANDOM_GENERATOR */

    /*Add bits from byte array to bit array. */
    int hlp_add(
        bitArray *arr,
        gxByteBuffer *bytes,
        uint16_t count);

    /*Swap bits. Reserved for internal use. */
    unsigned char hlp_swapBits(unsigned char value);

    /*Load file.*/
    int hlp_load(const char *path, char *value, uint16_t *length);

    /*Save file.*/
    int hlp_save(const char *path, const char *value);

    /*Create new directory.*/
    int hlp_createDir(const char *path);

    /*Check if the directory exists.*/
    unsigned char hlp_directoryExists(const char *path);

    /**
     * Convert Base64 string to byte array.
     *
     * @param input
     *            Base64 string.
     * @return Converted byte array.
     */
    int hlp_fromBase64(const char *input, uint16_t length, gxByteBuffer *decoded);

#ifdef __cplusplus
}
#endif

#endif /*GXHELPERS_H */
