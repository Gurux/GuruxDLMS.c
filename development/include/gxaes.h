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

#ifndef GXAES
#define GXAES

#include "gxignore.h"
#ifndef DLMS_IGNORE_AES
#include "bytebuffer.h"
#include "enums.h"

#ifdef __cplusplus
extern "C"
{
#endif
    void gxaes_keyExpansion(
        const DLMS_AES eas,
        const unsigned char *key,
        unsigned char *roundKeys);

    void gxaes_cipher(const DLMS_AES eas,
                      unsigned char encrypt,
                      const unsigned char *input,
                      const unsigned char *roundKeys,
                      unsigned char *output);

    /* Encrypt the AES data.*/
    int gxaes_encrypt(const DLMS_AES eas,
                      gxByteBuffer *data,
                      gxByteBuffer *secret,
                      gxByteBuffer *output);

    /* Decrypt the AES data.*/
    int gxaes_decrypt(const DLMS_AES eas,
                      gxByteBuffer *data,
                      gxByteBuffer *secret,
                      gxByteBuffer *output);

#ifdef __cplusplus
}
#endif
#endif /*DLMS_IGNORE_AES */
#endif /*GXAES */
