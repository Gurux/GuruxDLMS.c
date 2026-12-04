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

#ifndef APDU_H
#define APDU_H

#include "dlmssettings.h"
#include "bytebuffer.h"

#ifdef __cplusplus
extern "C"
{
#endif
#ifndef DLMS_IGNORE_CLIENT
    /**
     * Generates Aarq.
     */
    int apdu_generateAarq(
        dlmsSettings *settings,
        gxByteBuffer *data);
#endif /*DLMS_IGNORE_CLIENT */

    /**
     * Parse APDU.
     */
    int apdu_parsePDU(
        dlmsSettings *settings,
        gxByteBuffer *buff,
        DLMS_ASSOCIATION_RESULT *result,
        unsigned char *diagnostic,
        unsigned char *command);

#ifndef DLMS_IGNORE_SERVER
    /**
     * Server generates AARE message.
     */
    int apdu_generateAARE(
        dlmsSettings *settings,
        gxByteBuffer *data,
        DLMS_ASSOCIATION_RESULT result,
        unsigned char diagnostic,
        gxByteBuffer *errorData,
        gxByteBuffer *encryptedData,
        unsigned char command);
#endif /*DLMS_IGNORE_SERVER */

    /**
    * Generate user information.
    *
    * @param settings
    *            DLMS settings
    * @param cipher
    * @param data
    *            Generated user information.
    */
    int apdu_generateUserInformation(
        dlmsSettings *settings,
        gxByteBuffer *data);

    int apdu_getUserInformation(
        dlmsSettings *settings,
        gxByteBuffer *data,
        unsigned char command);

    /**
     * Verify User Information from PDU.
     */
    int apdu_verifyUserInformation(
        dlmsSettings *settings,
        gxByteBuffer *data);

#ifdef __cplusplus
}
#endif

#endif /*APDU_H */
