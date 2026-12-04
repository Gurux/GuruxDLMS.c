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

#ifndef GXPUBLICKEY_H
#define GXPUBLICKEY_H

#include "gxignore.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "enums.h"
#include "bytebuffer.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef DLMS_SECURITY_SUITE_2
#define PUBLIC_KEY_SIZE 97
#else
#define PUBLIC_KEY_SIZE 65
#endif
    typedef struct
    {
        /**
            Used scheme.
        */
        ECC scheme;
        /**
         Public key raw value.
        */
        gxByteBuffer rawValue;
        /*Access public key throught rawValue. Don't use buff directly. */
        unsigned char buff[PUBLIC_KEY_SIZE];
    } gxPublicKey;

    void pub_init(gxPublicKey *key);

    /*Clear the public key.*/
    void pub_clear(gxPublicKey *key);

    /**
    Create the public key from raw bytes.
    key: Public key.
    value: Raw data
    */
    int pub_fromRawBytes(
        gxPublicKey *key,
        gxByteBuffer *value);

    /**
     X Coordinate.
    */
    int pub_getX(gxPublicKey *key,
                 gxByteBuffer *value);

    /**
        Y Coordinate.
    */
    int pub_getY(gxPublicKey *key,
                 gxByteBuffer *value);

#ifdef __cplusplus
}
#endif
#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
#endif /*GXPUBLICKEY_H */
