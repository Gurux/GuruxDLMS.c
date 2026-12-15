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

#include <stddef.h>
#include "../include/gxPkcs10.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "../include/errorcodes.h"
#include "../include/gxecdsa.h"
#include "../include/helpers.h"

/* DER INTEGER is signed. Remove redundant zeroes and keep one sign
 * octet only when the high bit of the magnitude is set. */
static int pkcs10_integer(gxByteBuffer *out, const unsigned char *part, unsigned char size)
{
    int ret;
    unsigned char pad;
    while ((size > 1) && (*part == 0))
    {
        ++part;
        --size;
    }
    pad = (unsigned char)(*part >> 7);
    if (((ret = bb_setUInt8(out, 2)) != 0) ||
        ((ret = bb_setUInt8(out, (unsigned char)(size + pad))) != 0) ||
        ((pad != 0) && ((ret = bb_setUInt8(out, 0)) != 0)))
    {
        return ret;
    }
    return bb_set(out, part, size);
}

int pkcs10_createCertificateSigningRequest(
    gxPrivateKey *priv,
    const unsigned char *subject,
    gxByteBuffer *value)
{
    static const unsigned char name[] = {
        2, 1, 0, 0x30, 0x1B, 0x31, 0x19, 0x30, 0x17, 6, 3, 0x55, 4, 3, 0x0C, 16};
    static const unsigned char p256[] = {
        0x30, 0x59, 0x30, 0x13, 6, 7, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 2, 1,
        6, 8, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 3, 1, 7, 3, 66, 0};
    static const unsigned char p384[] = {
        0x30, 0x76, 0x30, 0x10, 6, 7, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 2, 1,
        6, 5, 0x2B, 0x81, 4, 0, 0x22, 3, 98, 0};
    static const unsigned char algorithm[] = {
        0x30, 10, 6, 8, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 4, 3};
    static const unsigned char emptyAttributes[] = {0xA0, 0};
    static const unsigned char signatureHeader[] = {3, 0, 0, 0x30, 0};
    int ret;
    gxByteBuffer signature;
    unsigned char width;
    uint16_t start, size, offset;
    char title[16];
#ifdef DLMS_SECURITY_SUITE_2
    unsigned char raw[96];
#else
    unsigned char raw[64];
#endif
    if (value == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    bb_empty(value);
    if ((subject == NULL) || (priv == NULL) || (priv->rawValue.size == 0) ||
        ((priv->scheme != ECC_P256) && (priv->scheme != ECC_P384)))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    width = (unsigned char)(priv->scheme == ECC_P256 ? 32 : 48);
    if ((2u * width) > sizeof(raw))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((priv->publicKey.rawValue.size == 0) &&
        ((ret = priv_getPublicKey(priv, &priv->publicKey)) != 0))
    {
        return ret;
    }
    if ((priv->publicKey.rawValue.size != (1u + 2u * width)) ||
        (priv->publicKey.rawValue.data == NULL) || (priv->publicKey.rawValue.data[0] != 4))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* CertificationRequestInfo contains the title, EC SubjectPublicKeyInfo
     * and empty attributes. Its size depends only on the selected curve. */
    BB_ATTACH(signature, raw, 0);
    if (((ret = hlp_bytesToHex3(subject, 8, title, sizeof(title), 0)) != 0) ||
        ((ret = bb_setUInt8(value, 0x30)) != 0) ||
        ((ret = hlp_setObjectCount(width == 32 ? 125 : 154, value)) != 0) ||
        ((ret = bb_set(value, name, sizeof(name))) != 0) ||
        ((ret = bb_set(value, (const unsigned char *)title, sizeof(title))) != 0) ||
        ((ret = bb_set(value, width == 32 ? p256 : p384, width == 32 ? sizeof(p256) : sizeof(p384))) != 0) ||
        ((ret = bb_set(value, priv->publicKey.rawValue.data, priv->publicKey.rawValue.size)) != 0) ||
        ((ret = bb_set(value, emptyAttributes, sizeof(emptyAttributes))) != 0) ||
        ((ret = gxecdsa_sign(priv, value, &signature)) != 0) ||
        ((ret = bb_set(value, algorithm, sizeof(algorithm))) != 0) ||
        ((ret = bb_setUInt8(value, (unsigned char)(width == 32 ? 2 : 3))) != 0))
    {
        bb_empty(value);
        return ret;
    }
    if (signature.size != (2u * width))
    {
        bb_empty(value);
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    start = (uint16_t)value->size;
    if (((ret = bb_set(value, signatureHeader, sizeof(signatureHeader))) != 0) ||
        ((ret = pkcs10_integer(value, raw, width)) != 0) ||
        ((ret = pkcs10_integer(value, raw + width, width)) != 0))
    {
        bb_empty(value);
        return ret;
    }
    /* Both the BIT STRING and the ECDSA SEQUENCE use short DER lengths. */
    value->data[start + 1] = (unsigned char)(value->size - start - 2);
    value->data[start + 4] = (unsigned char)(value->size - start - 5);
    size = (uint16_t)value->size;
    offset = (uint16_t)(1 + hlp_getObjectCountSizeInBytes(size));
    ret = bb_move(value, 0, offset, size);
    if (ret == 0)
    {
        bb_empty(value);
        ret = bb_setUInt8(value, 0x30);
        if (ret == 0)
        {
            ret = hlp_setObjectCount(size, value);
        }
    }
    if (ret != 0)
    {
        bb_empty(value);
        return ret;
    }
    value->size += size;
    return 0;
}
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
