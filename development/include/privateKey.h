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

#ifndef GXPRIVATEKEY_H
#define GXPRIVATEKEY_H

#include "gxignore.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "enums.h"
#include "bytebuffer.h"
#include "publicKey.h"

#ifdef __cplusplus
extern "C"
{
#endif
#ifdef DLMS_SECURITY_SUITE_2
#define PRIVATE_KEY_SIZE 48
#else
#define PRIVATE_KEY_SIZE 32
#endif
    typedef struct
    {
        /**
            Used scheme.
        */
        ECC scheme;
        /**
         Private key raw value.
        */
        gxByteBuffer rawValue;
        gxPublicKey publicKey;
        /*Access private key throught rawValue. Don't use buff directly. */
        unsigned char buff[PRIVATE_KEY_SIZE];
    } gxPrivateKey;

    void priv_init(gxPrivateKey *key);

    /*Clear the private key.*/
    void priv_clear(gxPrivateKey *key);

    /**
     * Validate a fixed-width big-endian scalar against the selected curve order.
     * @param scheme P-256 or P-384 curve.
     * @param value Borrowed 32- or 48-byte scalar occupying the entire buffer.
     * @return Zero for a scalar in [1, n-1], otherwise a validation error.
     */
    int priv_validateScalar(ECC scheme, gxByteBuffer *value);

    /**
        Create the private key from raw bytes.
        value: Raw data
        key: Private key.
    */
    int priv_fromRawBytes(
        gxByteBuffer *value,
        gxPrivateKey *key);

    /**
        Get public key from private key.
        Returns Public key.
    */
    int priv_getPublicKey(gxPrivateKey *priv,
                          gxPublicKey *pub);

#ifdef __cplusplus
}
#endif
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
#endif /*GXPRIVATEKEY_H */
