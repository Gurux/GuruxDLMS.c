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

#ifndef GXPKCS10_H
#define GXPKCS10_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)

#include "bytebuffer.h"
#include "privateKey.h"
    /**
     * Generate a DER PKCS#10 request for a DLMS system title.
     * @param priv Initialized P-256 or P-384 key. Caches its public key if absent.
     * @param subject Eight-byte system title, borrowed for this call.
     * @param value Initialized caller-owned buffer. Reserve 217 bytes for P-256
     * or 280 for P-384 when attached. Empty on failure. Clear with bb_clear.
     * @return Zero on success, otherwise a DLMS error code.
     * Synchronous. Requires a configured secure random provider. Do not share
     * the key or output concurrently or call from an interrupt handler.
     */
    int pkcs10_createCertificateSigningRequest(
        gxPrivateKey *priv,
        const unsigned char *subject,
        gxByteBuffer *value);

#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
#ifdef __cplusplus
}
#endif

#endif /*GXPKCS10_H */
