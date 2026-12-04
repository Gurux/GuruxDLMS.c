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

#ifndef GXECDSA_H
#define GXECDSA_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)

#include "gxignore.h"
#include "privateKey.h"

    /* Supply cryptographically secure entropy; unset provider fails closed. */
    typedef int (*gxecdsa_randomProvider)(void *context, unsigned char *data, unsigned int count);
    void gxecdsa_setRandomProvider(gxecdsa_randomProvider provider, void *context);
    int gxecdsa_random(unsigned char *data, unsigned int count);

    /* ECDH fixed-width affine X; rejects invalid scalars and public points. */
    int gxecdsa_generateSecret(gxPrivateKey *key, gxPublicKey *peer, gxByteBuffer *secret);
    /* DLMS counter-mode concatenation KDF; OtherInfo is supplied in protocol order.
       Returns the first 16 (P256) or 32 (P384) bytes of SHA(counter || Z || OtherInfo). */
    int gxecdsa_deriveKey(ECC scheme, gxByteBuffer *secret, gxByteBuffer *otherInfo, gxByteBuffer *key);

    /**
     * Validate the curve, raw encoding and curve membership of a peer public point.
     * @param key Borrowed public key using an enabled curve.
     * @return Zero for a valid point, otherwise a curve or key validation error.
     */
    int gxecdsa_validatePublic(gxPublicKey *key);

    /*Verify signature.
        signature: Generated signature.
        data: Data to valuate.
    */
    int gxecdsa_verify(gxPublicKey *key, gxByteBuffer *signature, gxByteBuffer *data);

    /*Sign data.
    data: Signed data.
    signature: Generated signature.
    */
    int gxecdsa_sign(gxPrivateKey *key, gxByteBuffer *data, gxByteBuffer *signature);

    /**
     * Sign a message using a caller-owned synchronous entropy provider.
     * @param key Local private signing key.
     * @param data Message bytes at position zero.
     * @param signature Output buffer for the 64- or 96-byte raw signature.
     * @param provider Cryptographically secure random bytes callback.
     * @param context Borrowed callback context, valid until the call returns.
     * @return Zero on success, otherwise a key, entropy or capacity error.
     */
    int gxecdsa_signWithRandom(gxPrivateKey *key, gxByteBuffer *data,
                               gxByteBuffer *signature, gxecdsa_randomProvider provider,
                               void *context);

    /**
     Generates public and private key pair.
    */
    int gxecdsa_generateKeyPair(
        ECC scheme,
        gxPublicKey *pub, gxPrivateKey *priv);

#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
#ifdef __cplusplus
}
#endif

#endif /*GXECDSA_H */
