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

#include <string.h>
#include "../include/gx509Certificate.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)

#include "../include/gxdefine.h"
#include "../include/helpers.h"
#include "../include/errorcodes.h"
#include "../include/asn1Parser.h"

#include "../include/gxecdsa.h"

/* Bounded DER views never outlive this call and never modify the input. */
typedef struct
{
    const unsigned char *begin;
    const unsigned char *value;
    const unsigned char *end;
    unsigned char tag;
} gx509Der;

static int gx509_derRead(const unsigned char **cursor, const unsigned char *end, gx509Der *item)
{
    const unsigned char *p = *cursor;
    size_t length = 0, bytes, pos;
    if (p >= end)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    item->begin = p;
    item->tag = *p++;
    /* X.509 fields used here have single-octet identifiers. */
    if ((item->tag & 31) == 31 || p >= end)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    length = *p++;
    if (length & 128)
    {
        bytes = length & 127;
        if (!bytes || bytes > sizeof(size_t) || (size_t)(end - p) < bytes || *p == 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        length = 0;
        for (pos = 0; pos < bytes; ++pos)
        {
            length = (length << 8) | *p++;
        }
        if (length < 128)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    if (length > (size_t)(end - p))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    item->value = p;
    item->end = p + length;
    *cursor = item->end;
    return 0;
}

static int gx509_derTree(const unsigned char *p, const unsigned char *end, unsigned int depth)
{
    gx509Der item;
    if (depth > 16)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    while (p < end)
    {
        if (gx509_derRead(&p, end, &item))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (item.tag == 0 || item.tag == 0xff)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (item.tag & 32)
        {
            if (gx509_derTree(item.value, item.end, depth + 1))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        else if (item.tag == 2)
        {
            size_t size = item.end - item.value;
            if (!size || (size > 1 && ((item.value[0] == 0 && !(item.value[1] & 128)) ||
                                       (item.value[0] == 255 && (item.value[1] & 128)))))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        else if (item.tag == 3)
        {
            size_t size = item.end - item.value;
            if (!size || item.value[0] > 7 || (size == 1 && item.value[0]) ||
                (size > 1 && item.value[0] && (item.end[-1] & ((1 << item.value[0]) - 1))))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        else if (item.tag == 1 && ((item.end - item.value) != 1 || (item.value[0] != 0 && item.value[0] != 255)))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    return 0;
}

static int gx509_derAlgorithm(gx509Der *algorithm, ECC scheme)
{
    static const unsigned char prefix[] = {6, 8, 0x2a, 0x86, 0x48, 0xce, 0x3d, 4, 3};
    if (algorithm->tag != 0x30 || algorithm->end - algorithm->value != 10 ||
        memcmp(algorithm->value, prefix, sizeof(prefix)) != 0 ||
        algorithm->value[9] != (scheme == ECC_P256 ? 2 : scheme == ECC_P384 ? 3
                                                                            : 0))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}

static int gx509_derScalar(const unsigned char **p, const unsigned char *end, unsigned char *output, unsigned int width)
{
    gx509Der integer;
    size_t size;
    if (gx509_derRead(p, end, &integer) || integer.tag != 2)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    size = integer.end - integer.value;
    if (!size || (integer.value[0] & 128))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (size > 1 && integer.value[0] == 0)
    {
        if (!(integer.value[1] & 128))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        ++integer.value;
        --size;
    }
    if (size > width)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    memset(output, 0, width);
    memcpy(output + width - size, integer.value, size);
    return 0;
}

/* Parse the DER inside extnValue, never the outer critical flag. */
static int gx509_basic_constraints(const gx509Der *octets, unsigned char *ca)
{
    const unsigned char *p = octets->value;
    gx509Der seq, field;
    if (gx509_derRead(&p, octets->end, &seq) || (p != octets->end) || (seq.tag != 0x30))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = seq.value;
    if (p == seq.end)
    {
        /* cA DEFAULT FALSE is omitted in DER. */
        *ca = 0;
        return 0;
    }
    if (gx509_derRead(&p, seq.end, &field) || (field.tag != 1) ||
        ((field.end - field.value) != 1) || (field.value[0] != 0xff))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (p != seq.end)
    {
        /* Optional non-negative pathLenConstraint. */
        if (gx509_derRead(&p, seq.end, &field) || (field.tag != 2) ||
            (field.value == field.end) || ((field.value[0] & 128) != 0) ||
            (((field.end - field.value) > 1) && (field.value[0] == 0) && ((field.value[1] & 128) == 0)) ||
            (p != seq.end))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    *ca = 1;
    return 0;
}

static int gx509_read_extensions(const gx509Der *extensions, unsigned char *ca)
{
    static const unsigned char basicConstraints[] = {0x55, 0x1d, 0x13};
    const unsigned char *p = extensions->value;
    const unsigned char *fields;
    gx509Der list, extension, oid, value;
    unsigned char found = 0;
    if (gx509_derRead(&p, extensions->end, &list) || (p != extensions->end) || (list.tag != 0x30))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = list.value;
    while (p < list.end)
    {
        if (gx509_derRead(&p, list.end, &extension) || (extension.tag != 0x30))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        fields = extension.value;
        if (gx509_derRead(&fields, extension.end, &oid) || (oid.tag != 6) ||
            gx509_derRead(&fields, extension.end, &value))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (value.tag == 1)
        {
            if (((value.end - value.value) != 1) || (value.value[0] != 0xff) ||
                gx509_derRead(&fields, extension.end, &value))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        if ((value.tag != 4) || (fields != extension.end))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (((oid.end - oid.value) == sizeof(basicConstraints)) &&
            (memcmp(oid.value, basicConstraints, sizeof(basicConstraints)) == 0))
        {
            if (found || gx509_basic_constraints(&value, ca))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            found = 1;
        }
    }
    return 0;
}

int gx509Certificate_getBasicConstraints(gxByteBuffer *encoded, unsigned char *ca)
{
    const unsigned char *p, *end;
    gx509Der certificate, tbs, field;
    unsigned char result = 0;
    unsigned int index;
    if (ca == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    *ca = 0;
    if ((encoded == NULL) || (encoded->data == NULL) || (encoded->size == 0) ||
        (encoded->size > bb_getCapacity(encoded)))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = encoded->data;
    end = p + encoded->size;
    if (gx509_derRead(&p, end, &certificate) || (certificate.tag != 0x30) || (p != end))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = certificate.value;
    if (gx509_derRead(&p, certificate.end, &tbs) || (tbs.tag != 0x30) ||
        gx509_derRead(&p, certificate.end, &field) || (field.tag != 0x30) ||
        gx509_derRead(&p, certificate.end, &field) || (field.tag != 3) || (p != certificate.end))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = tbs.value;
    /* Version, serial, signature, issuer, validity, subject and public key. */
    for (index = 0; index != 7; ++index)
    {
        if (gx509_derRead(&p, tbs.end, &field) ||
            (field.tag != (index == 0 ? 0xa0 : (index == 1 ? 2 : 0x30))))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    while (p < tbs.end)
    {
        if (gx509_derRead(&p, tbs.end, &field))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (field.tag == 0xa3)
        {
            if ((p != tbs.end) || gx509_read_extensions(&field, &result))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            *ca = result;
        }
        else if ((field.tag != 0x81) && (field.tag != 0x82))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    return 0;
}

int gx509Certificate_isCertified(gxByteBuffer *encoded, gxPublicKey *issuer)
{
    const unsigned char *p, *end, *fields;
    gx509Der certificate, tbs, outerAlgorithm, signature, field, innerAlgorithm, integers;
    gxByteBuffer signedData, rawSignature;
    unsigned char raw[96];
    unsigned int width, index;
    if (!encoded || !issuer || !encoded->data || !encoded->size ||
        encoded->size > bb_getCapacity(encoded) || encoded->position > encoded->size ||
        (issuer->scheme != ECC_P256 && issuer->scheme != ECC_P384))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = encoded->data;
    end = p + encoded->size;
    if (gx509_derRead(&p, end, &certificate) || certificate.tag != 0x30 || p != end ||
        gx509_derTree(certificate.value, certificate.end, 0))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = certificate.value;
    if (gx509_derRead(&p, certificate.end, &tbs) || tbs.tag != 0x30 ||
        gx509_derRead(&p, certificate.end, &outerAlgorithm) ||
        gx509_derAlgorithm(&outerAlgorithm, issuer->scheme) ||
        gx509_derRead(&p, certificate.end, &signature) || signature.tag != 3 || p != certificate.end ||
        signature.end - signature.value < 2 || signature.value[0] != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    fields = tbs.value;
    if (gx509_derRead(&fields, tbs.end, &field))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (field.tag == 0xa0)
    {
        const unsigned char *version = field.value;
        gx509Der integer;
        if (gx509_derRead(&version, field.end, &integer) || integer.tag != 2 || version != field.end ||
            integer.end - integer.value != 1 || integer.value[0] > 2 ||
            gx509_derRead(&fields, tbs.end, &field))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    if (field.tag != 2 || field.end - field.value > 20 || (field.value[0] & 128) ||
        gx509_derRead(&fields, tbs.end, &innerAlgorithm) || gx509_derAlgorithm(&innerAlgorithm, issuer->scheme) ||
        innerAlgorithm.end - innerAlgorithm.begin != outerAlgorithm.end - outerAlgorithm.begin ||
        memcmp(innerAlgorithm.begin, outerAlgorithm.begin, innerAlgorithm.end - innerAlgorithm.begin))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* issuer, validity, subject, and SubjectPublicKeyInfo are mandatory sequences. */
    for (index = 0; index < 4; ++index)
    {
        if (gx509_derRead(&fields, tbs.end, &field) || field.tag != 0x30)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    /* Optional issuer/subject unique identifiers and extensions occur once in order. */
    for (index = 0; fields < tbs.end; ++index)
    {
        unsigned int rank;
        if (gx509_derRead(&fields, tbs.end, &field))
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        rank = field.tag == 0x81 ? 1 : field.tag == 0x82 ? 2
                                   : field.tag == 0xa3   ? 3
                                                         : 0;
        if (!rank || rank <= index)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        index = rank - 1;
    }
    p = signature.value + 1;
    if (gx509_derRead(&p, signature.end, &integers) || integers.tag != 0x30 || p != signature.end)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    p = integers.value;
    width = issuer->scheme == ECC_P256 ? 32 : 48;
    if (gx509_derScalar(&p, integers.end, raw, width) || gx509_derScalar(&p, integers.end, raw + width, width) || p != integers.end)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    bb_attach(&signedData, (unsigned char *)tbs.begin, (unsigned int)(tbs.end - tbs.begin), (unsigned int)(tbs.end - tbs.begin));
    bb_attach(&rawSignature, raw, width * 2, sizeof(raw));
    return gxecdsa_verify(issuer, &rawSignature, &signedData);
}

void gx509Certificate_init(gx509Certificate *cert)
{
    cert->keyUsage = DLMS_KEY_USAGE_NONE;
    memset(cert->systemTitle, 0, sizeof(cert->systemTitle));
    cert->signatureAlgorithm = ECC_P256;
    cert->validFrom = cert->validTo = 0;
    bi_init(&cert->serialNumber);
    pub_init(&cert->publicKey);
}

void gx509Certificate_clear(gx509Certificate *cert)
{
    cert->keyUsage = DLMS_KEY_USAGE_NONE;
    memset(cert->systemTitle, 0, sizeof(cert->systemTitle));
    cert->signatureAlgorithm = ECC_P256;
    cert->validFrom = cert->validTo = 0;
    bi_clear(&cert->serialNumber);
    pub_clear(&cert->publicKey);
}

int gx509Certificate_validate(gx509Certificate *cert, uint32_t time)
{
    if ((cert->keyUsage & (DLMS_KEY_USAGE_KEY_AGREEMENT | DLMS_KEY_USAGE_DIGITAL_SIGNATURE)) == 0 ||
        memcmp(cert->systemTitle, EMPTY_SYSTEM_TITLE, sizeof(EMPTY_SYSTEM_TITLE)) == 0 ||
        (time != 0 && time < cert->validFrom) ||
        (time != 0 && time > cert->validTo) ||
        cert->serialNumber.size == 0 ||
        cert->publicKey.rawValue.size == 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}

int gx509Certificate_parse(gx509Certificate *cert,
                           DLMS_X509_CERTIFICATE_DATA info,
                           const char *data,
                           uint16_t index,
                           uint16_t length,
                           gxByteBuffer *out)
{
    int ret;
    if ((ret = hlp_fromBase64(data + index, length, out)) == 0)
    {
        ret = asn1Parser_parsex509Certificate(cert, out, info, 0, 0);
    }
    return ret;
}

int gx509Certificate_fromBytes(gx509Certificate *cert,
                               DLMS_X509_CERTIFICATE_DATA info,
                               gxByteBuffer *data)
{
    int ret = asn1Parser_parsex509Certificate(cert, data, info, 0, 0);
    data->position = 0;
    return ret;
}

int gx509Certificate_fromDer(gx509Certificate *cert,
                             DLMS_X509_CERTIFICATE_DATA info,
                             const char *data)
{
    unsigned char buff[DLMS_X509_CETRIFICATE_MAX_SIZE];
    gxByteBuffer bb;
    BB_ATTACH(bb, buff, 0);
    return gx509Certificate_parse(cert, info, data, 0, (uint16_t)strlen(data), &bb);
}

int gx509Certificate_fromPem2(gx509Certificate *cert,
                              DLMS_X509_CERTIFICATE_DATA info,
                              const char *data,
                              gxByteBuffer *bb)
{
    unsigned char buff[DLMS_X509_CETRIFICATE_MAX_SIZE];
    gxByteBuffer tmp;
    int ret;

    const char *START = GET_STR_FROM_EEPROM("CERTIFICATE-----\n");
    const char *END = GET_STR_FROM_EEPROM("-----END");
    int start = strstr(data, START) - data;
    int end = strstr(data, END) - data;
    if (start == -1 || end == -1)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }

    BB_ATTACH(tmp, buff, 0);
    ret = gx509Certificate_parse(cert, info, data, start + 17, end - start - 17, &tmp);
    if (ret == DLMS_ERROR_CODE_FALSE && bb != NULL)
    {
        bb_empty(bb);
        ret = bb_set(bb, tmp.data + tmp.position, bb_available(&tmp));
    }
    return ret;
}

int gx509Certificate_fromPem(gx509Certificate *cert,
                             DLMS_X509_CERTIFICATE_DATA info,
                             const char *data)
{
    return gx509Certificate_fromPem2(cert, info, data, NULL);
}

int gx509Certificate_getTag(gxByteBuffer *data, DLMS_X509_CERTIFICATE_DATA tag, gxByteBuffer *st)
{
#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    uint32_t size = data->size;
    uint32_t pos = data->position;
#else
    uint16_t size = data->size;
    uint16_t pos = data->position;
#endif
    int ret = asn1Parser_parsex509Certificate(NULL, data, tag, 0, 0);
    if (ret == DLMS_ERROR_CODE_FALSE)
    {
        ret = bb_attach(st, data->data + data->position, data->size - data->position, data->size - data->position);
    }
    data->position = pos;
    data->size = size;
    return ret;
}

int gx509Certificate_getSystemTitle(gxByteBuffer *data, gxByteBuffer *st)
{
    return gx509Certificate_getTag(data, DLMS_X509_CERTIFICATE_DATA_SYSTEM_TITLE, st);
}

int gx509Certificate_getValidFrom(gxByteBuffer *data, gxByteBuffer *st)
{
    return gx509Certificate_getTag(data, DLMS_X509_CERTIFICATE_DATA_VALID_FROM, st);
}

int gx509Certificate_getValidTo(gxByteBuffer *data, gxByteBuffer *st)
{
    return gx509Certificate_getTag(data, DLMS_X509_CERTIFICATE_DATA_VALID_TO, st);
}

int gx509Certificate_getSerialNumber(gxByteBuffer *data, gxByteBuffer *sn)
{
    return gx509Certificate_getTag(data, DLMS_X509_CERTIFICATE_DATA_SERIAL_NUMBER, sn);
}

int gx509Certificate_getIssuer(gxByteBuffer *data, gxByteBuffer *issuer)
{
    return gx509Certificate_getTag(data, DLMS_X509_CERTIFICATE_DATA_ISSUER, issuer);
}

int gx509Certificate_getSubject(gxByteBuffer *data, gxByteBuffer *subject)
{
    return gx509Certificate_getTag(data, DLMS_X509_CERTIFICATE_DATA_SUBJECT, subject);
}

int gx509Certificate_getSubjectAltName(gxByteBuffer *data, gxByteBuffer *subject)
{
    return gx509Certificate_getTag(data, DLMS_X509_CERTIFICATE_DATA_SUBJECT_ALT_NAME, subject);
}

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
int gx509Certificate_load(gx509Certificate *cert,
                          const char *path)
{
    char buff[DLMS_X509_CETRIFICATE_MAX_SIZE];
    uint16_t length = sizeof(buff);
    int ret = hlp_load(path, buff, &length);
    if (ret == 0)
    {
        ret = gx509Certificate_fromPem(cert, DLMS_X509_CERTIFICATE_DATA_NONE, buff);
    }
    return ret;
}

int gx509Certificate_load2(const char *path,
                           DLMS_X509_CERTIFICATE_DATA info,
                           gxByteBuffer *value)
{
    uint16_t length;
    int ret;

    value->size = value->position = 0;
    length = value->capacity;
    ret = hlp_load(path, (char *)value->data, &length);
    if (ret == 0)
    {
        ret = gx509Certificate_fromPem2(NULL, info, (const char *)value->data, value);
    }
    return ret;
}

#endif /*defined(_WIN32) || defined(_WIN64) || defined(__linux__) */
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
