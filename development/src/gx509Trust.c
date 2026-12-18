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

#include "../include/gx509Trust.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "../include/gxecdsa.h"
#include "../include/gxsha256.h"
#include "../include/gxsha384.h"
#include <string.h>

static const unsigned char oid_ecdsa384[] = {0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x04, 0x03, 0x03};
static const unsigned char oid_curve384[] = {0x2B, 0x81, 0x04, 0x00, 0x22};
static const unsigned char oid_curve256[] = {0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x03, 0x01, 0x07};
static const unsigned char oid_ecdsa256[] = {0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x04, 0x03, 0x02};
static const unsigned char oid_ec[] = {0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x02, 0x01};
static int same(gx509View a, gx509View b)
{
    return a.size == b.size && !memcmp(a.data, b.data, a.size);
}
static int take(gx509View* input, unsigned char tag, gx509View* body, gx509View* encoded)
{
    const unsigned char* start = input->data;
    unsigned int size, count, header = 2, i;
    if (input->size < 2 || input->data[0] != tag)
    {
        return 1;
    }
    size = input->data[1];
    if (size & 0x80)
    {
        count = size & 0x7F;
        size = 0;
        if (!count || count > 2 || input->size < count + 2 || input->data[2] == 0)
        {
            return 1;
        }
        for (i = 0; i < count; ++i)
        {
            size = (size << 8) | input->data[2 + i];
        }
        if (size < 128 || (count == 2 && size < 256))
        {
            return 1;
        }
        header += count;
    }
    if (size > input->size - header)
    {
        return 1;
    }
    body->data = start + header;
    body->size = size;
    if (encoded)
    {
        encoded->data = start;
        encoded->size = header + size;
    }
    input->data += header + size;
    input->size -= header + size;
    return 0;
}
static int oid(gx509View* input, const unsigned char* expected, unsigned int size)
{
    gx509View value;
    return take(input, 6, &value, NULL) || value.size != size || memcmp(value.data, expected, size);
}
static int signature_algorithm(gx509View* input, unsigned int width)
{
    gx509View value;
    return take(input, 0x30, &value, NULL) ||
           oid(&value, width == 32 ? oid_ecdsa256 : oid_ecdsa384, sizeof(oid_ecdsa256)) || value.size != 0;
}
static int scalar(gx509View* input, unsigned int width)
{
    gx509View value;
    if (take(input, 2, &value, NULL) || !value.size || (value.data[0] & 0x80))
    {
        return 1;
    }
    if (!value.data[0])
    {
        if (value.size == 1 || !(value.data[1] & 0x80))
        {
            return 1;
        }
        --value.size;
    }
    return value.size > width;
}
static int decimal(const unsigned char* bytes, unsigned int size)
{
    unsigned int i;
    int value = 0;
    for (i = 0; i < size; ++i)
    {
        if (bytes[i] < '0' || bytes[i] > '9')
        {
            return -1;
        }
        value = value * 10 + bytes[i] - '0';
    }
    return value;
}
static int date_time(gx509View* input, uint32_t* output)
{
    gx509View value;
    unsigned char tag;
    int year, month, day, hour, minute, second, i, leap;
    uint64_t days = 0, total;
    const unsigned char* p;
    static const unsigned char lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (!input->size)
    {
        return 1;
    }
    tag = input->data[0];
    if ((tag != 0x17 && tag != 0x18) || take(input, tag, &value, NULL) || value.size != (tag == 0x17 ? 13u : 15u) ||
        value.data[value.size - 1] != 'Z')
    {
        return 1;
    }
    p = value.data;
    year = decimal(p, tag == 0x17 ? 2 : 4);
    p += tag == 0x17 ? 2 : 4;
    if (year < 0)
    {
        return 1;
    }
    if (tag == 0x17)
    {
        year += year < 50 ? 2000 : 1900;
    }
    month = decimal(p, 2);
    day = decimal(p + 2, 2);
    hour = decimal(p + 4, 2);
    minute = decimal(p + 6, 2);
    second = decimal(p + 8, 2);
    leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (year < 1970 || year > 2106 || month < 1 || month > 12 || day < 1 ||
        day > lengths[month - 1] + (month == 2 && leap) || hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
        second < 0 || second > 59)
    {
        return 1;
    }
    for (i = 1970; i < year; ++i)
    {
        days += 365 + (i % 4 == 0 && (i % 100 != 0 || i % 400 == 0));
    }
    for (i = 1; i < month; ++i)
    {
        days += lengths[i - 1] + (i == 2 && leap);
    }
    total = ((days + day - 1) * 24 + hour) * 3600 + minute * 60 + second;
    if (total > 0xFFFFFFFFUL)
    {
        return 1;
    }
    *output = (uint32_t)total;
    return 0;
}
static int hex_digit(unsigned char value)
{
    return value >= '0' && value <= '9'   ? value - '0'
           : value >= 'A' && value <= 'F' ? value - 'A' + 10
           : value >= 'a' && value <= 'f' ? value - 'a' + 10
                                          : -1;
}
static int subject_title(gx509View input, gx509Profile* cert)
{
    gx509View name, set, attribute, value;
    unsigned int i;
    int a, b;
    if (take(&input, 0x30, &name, NULL) || input.size)
    {
        return 1;
    }
    while (name.size)
    {
        if (take(&name, 0x31, &set, NULL))
        {
            return 1;
        }
        while (set.size)
        {
            if (take(&set, 0x30, &attribute, NULL) || take(&attribute, 6, &value, NULL))
            {
                return 1;
            }
            if (value.size == 3 && !memcmp(value.data, "\x55\x04\x03", 3))
            {
                if (cert->has_title || !attribute.size || (attribute.data[0] != 0x0C && attribute.data[0] != 0x13) ||
                    take(&attribute, attribute.data[0], &value, NULL) || attribute.size)
                {
                    return 1;
                }
                if (value.size != 16)
                {
                    continue;
                }
                for (i = 0; i < 8; ++i)
                {
                    a = hex_digit(value.data[2 * i]);
                    b = hex_digit(value.data[2 * i + 1]);
                    if (a < 0 || b < 0)
                    {
                        break;
                    }
                    cert->title[i] = (unsigned char)((a << 4) | b);
                }
                if (i != 8)
                {
                    memset(cert->title, 0, sizeof(cert->title));
                    continue;
                }
                cert->has_title = 1;
            }
        }
    }
    return 0;
}
int gx509Trust_parse(const unsigned char* data, unsigned int size, ECC scheme, gx509Profile* cert)
{
    gxByteBuffer raw;
    gxPublicKey key;
    int ret;
    unsigned int width = scheme == ECC_P256 ? 32u : 48u;
    unsigned char constraints = 0;
    gx509View input, outer, tbs, value, body, extension, ext_oid, encoded, bits, algorithm, extension_encoded;
    unsigned char critical, tag;
    if (!cert || (scheme != ECC_P256 && scheme != ECC_P384))
    {
        return 1;
    }
    input.data = data;
    input.size = size;
    memset(cert, 0, sizeof(*cert));
    cert->scheme = scheme;
    cert->encoded = input;
    cert->path_limit = -1;
    if (!data || !size || size > 32767u || take(&input, 0x30, &outer, NULL) || input.size ||
        take(&outer, 0x30, &tbs, NULL) || signature_algorithm(&outer, width) || take(&outer, 3, &bits, NULL) ||
        outer.size || bits.size < 1 || bits.data[0] != 0)
    {
        return 1;
    }
    ++bits.data;
    --bits.size;
    if (take(&bits, 0x30, &value, NULL) || bits.size || scalar(&value, width) || scalar(&value, width) || value.size)
    {
        return 1;
    }
    if (take(&tbs, 0xA0, &value, NULL) || value.size != 3 || memcmp(value.data, "\x02\x01\x02", 3))
    {
        return 1;
    }
    if (take(&tbs, 2, &value, &cert->serial) || !value.size || value.size > 21 || (value.data[0] & 0x80) ||
        signature_algorithm(&tbs, width) || take(&tbs, 0x30, &value, &cert->issuer) || take(&tbs, 0x30, &value, NULL) ||
        date_time(&value, &cert->valid_from) || date_time(&value, &cert->valid_to) || value.size ||
        cert->valid_from > cert->valid_to || take(&tbs, 0x30, &value, &cert->subject) ||
        subject_title(cert->subject, cert) || take(&tbs, 0x30, &body, NULL) || take(&body, 0x30, &algorithm, NULL) ||
        oid(&algorithm, oid_ec, sizeof(oid_ec)) ||
        oid(&algorithm, width == 32 ? oid_curve256 : oid_curve384,
            width == 32 ? sizeof(oid_curve256) : sizeof(oid_curve384)) ||
        algorithm.size || take(&body, 3, &bits, NULL) || body.size || bits.size != ((2u * width) + 2) ||
        bits.data[0] != 0 || bits.data[1] != 4)
    {
        return 1;
    }
    memcpy(cert->public_key, bits.data + 2, (2u * width));
    while (tbs.size)
    {
        tag = tbs.data[0];
        if (tag == 0x81 || tag == 0x82)
        {
            if (take(&tbs, tag, &value, NULL))
            {
                return 1;
            }
            continue;
        }
        if (tag != 0xA3 || take(&tbs, tag, &value, NULL) || tbs.size || take(&value, 0x30, &body, NULL) || value.size)
        {
            return 1;
        }
        while (body.size)
        {
            critical = 0;
            if (take(&body, 0x30, &extension, &extension_encoded) || take(&extension, 6, &ext_oid, NULL))
            {
                return 1;
            }
            if (extension.size && extension.data[0] == 1)
            {
                if (take(&extension, 1, &value, NULL) || value.size != 1 ||
                    (value.data[0] != 0 && value.data[0] != 0xFF))
                {
                    return 1;
                }
                critical = value.data[0] != 0;
            }
            if (take(&extension, 4, &value, &encoded) || extension.size)
            {
                return 1;
            }
            if (ext_oid.size == 3 && !memcmp(ext_oid.data, "\x55\x1D\x0F", 3))
            {
                if (cert->usage || take(&value, 3, &bits, NULL) || value.size || bits.size < 2 || bits.size > 3 ||
                    bits.data[0] > 7)
                {
                    return 1;
                }
                cert->usage = bits.data[1];
            }
            else if (ext_oid.size == 3 && !memcmp(ext_oid.data, "\x55\x1D\x13", 3))
            {
                if (constraints || take(&value, 0x30, &bits, NULL) || value.size)
                {
                    return 1;
                }
                constraints = 1;
                if (bits.size && bits.data[0] == 1)
                {
                    if (take(&bits, 1, &value, NULL) || value.size != 1 || value.data[0] != 0xFF)
                    {
                        return 1;
                    }
                    cert->ca = 1;
                }
                if (bits.size)
                {
                    if (take(&bits, 2, &value, NULL) || bits.size || value.size != 1 || value.data[0] > 127 ||
                        !cert->ca)
                    {
                        return 1;
                    }
                    cert->path_limit = value.data[0];
                }
            }
            else if (ext_oid.size == 3 && !memcmp(ext_oid.data, "\x55\x1D\x11", 3))
            {
                cert->alt = extension_encoded;
            }
            else if (critical)
            {
                return 1; /* Unsupported critical semantics cannot be ignored. */
            }
        }
    }
    pub_init(&key);
    ret = bb_attach(&raw, cert->public_key, 2u * width, 2u * width);
    if (!ret)
    {
        ret = pub_fromRawBytes(&key, &raw);
    }
    if (!ret)
    {
        ret = gxecdsa_validatePublic(&key);
    }
    pub_clear(&key);
    return ret;
}
static int is_current(const gx509Profile* cert, uint32_t now)
{
    return cert && now && now >= cert->valid_from && now <= cert->valid_to;
}

static int signed_by(const gx509Profile* cert, const gx509Profile* issuer)
{
    gxByteBuffer encoded, raw;
    gxPublicKey key;
    unsigned int length = issuer->scheme == ECC_P256 ? 64u : 96u;
    int ret;
    if (!issuer->ca || !(issuer->usage & 4) || cert->scheme != issuer->scheme || !same(cert->issuer, issuer->subject))
    {
        return 0;
    }
    pub_init(&key);
    ret = bb_attach(&raw, (unsigned char*)issuer->public_key, length, length);
    if (!ret)
    {
        ret = pub_fromRawBytes(&key, &raw);
    }
    if (!ret)
    {
        ret = bb_attach(&encoded, (unsigned char*)cert->encoded.data, cert->encoded.size, cert->encoded.size);
    }
    if (!ret)
    {
        ret = gx509Certificate_isCertified(&encoded, &key);
    }
    pub_clear(&key);
    return ret == 0;
}

int gx509Trust_checkRoot(const gx509Profile* cert, uint32_t now)
{
    return !is_current(cert, now) || !signed_by(cert, cert);
}

int gx509Trust_direct(const gx509Profile* cert, uint32_t now, const unsigned char* pins, unsigned int count)
{
    unsigned char hash[48];
    gxByteBuffer digest, data;
    int ret = 1;
    unsigned int i;
    if (!is_current(cert, now) || cert->ca || !pins || count > 255 ||
        bb_attach(&data, (unsigned char*)cert->encoded.data, cert->encoded.size, cert->encoded.size))
    {
        return 1;
    }
    BB_ATTACH(digest, hash, 0);
#if defined(DLMS_SECURITY_SUITE_1) && !defined(DLMS_IGNORE_HIGH_SHA256)
    if (cert->scheme == ECC_P256)
    {
        ret = gxsha256_hash(&data, &digest);
    }
#endif
#if defined(DLMS_SECURITY_SUITE_2) && !defined(DLMS_IGNORE_HIGH_SHA384)
    if (cert->scheme == ECC_P384)
    {
        ret = gxsha384_hash(&data, &digest);
    }
#endif
    if (ret || digest.size != (cert->scheme == ECC_P256 ? 32u : 48u))
    {
        return 1;
    }
    for (i = 0; i < count; ++i)
    {
        if (!memcmp(hash, pins, digest.size))
        {
            return 0;
        }
        pins += digest.size;
    }
    return 1;
}

/* Breadth-first traversal visits each reachable issuer at its shortest depth.
 * A longer path cannot satisfy a stricter path length limit. Reparse queued
 * slots instead of storing an entire certificate per level on the stack. */
int gx509Trust_chain(const gx509Profile* cert, uint32_t now, const gx509View* roots, unsigned int rootCount,
                     const gx509View* intermediates, unsigned int count)
{
    unsigned char queue[16], depth[16] = {0};
    unsigned int head = 0, tail = 0, i, below;
    gx509Profile current, issuer;
    const gx509Profile* child = cert;
    const gx509View* view;
    if (!is_current(cert, now) || !roots || !rootCount || rootCount > 255 || count > 16 || (count && !intermediates))
    {
        return 1;
    }
    below = cert->ca ? 1u : 0u;
    for (;;)
    {
        for (i = 0; i < rootCount + count; ++i)
        {
            if (i >= rootCount && depth[i - rootCount])
            {
                continue;
            }
            view = i < rootCount ? roots + i : intermediates + (i - rootCount);
            if (!view->size || gx509Trust_parse(view->data, view->size, cert->scheme, &issuer) ||
                !is_current(&issuer, now) || (issuer.path_limit >= 0 && below > (unsigned int)issuer.path_limit) ||
                !signed_by(child, &issuer))
            {
                continue;
            }
            if (i < rootCount)
            {
                if (!gx509Trust_checkRoot(&issuer, now))
                {
                    return 0;
                }
            }
            else
            {
                queue[tail++] = (unsigned char)(i - rootCount);
                depth[i - rootCount] = (unsigned char)(below + 1);
            }
        }
        if (head == tail)
        {
            return 1;
        }
        i = queue[head++];
        below = depth[i];
        view = intermediates + i;
        if (gx509Trust_parse(view->data, view->size, cert->scheme, &current))
        {
            return 1;
        }
        child = &current;
    }
}
#else
typedef int gx509_trust_disabled_translation_unit;
#endif
