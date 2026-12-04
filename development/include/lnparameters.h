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

#ifndef LN_PARAMETERS_H
#define LN_PARAMETERS_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "dlmssettings.h"
#include "bytebuffer.h"
#include "enums.h"

    /**
* LN Parameters
*/
    typedef struct
    {
        /**
     * DLMS settings.
     */
        dlmsSettings *settings;
        /**
     * DLMS command.
     */
        DLMS_COMMAND command;
        /**
     * Request type.
     */
        int requestType;
        /**
     * Attribute descriptor.
     */
        gxByteBuffer attributeDescriptor;
        /**
     * Data.
     */
        gxByteBuffer m_Data;

        /**
     * Send date and time. This is used in Data notification messages.
     */
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t time;
#else
    struct tm time;
#endif /*DLMS_USE_EPOCH_TIME */
        /**
     * Reply status.
     */
        int status;
        /**
     * Are there more data to send or more data to receive.
     */
        unsigned char multipleBlocks;
        /**
     * Is this last block in send.
     */
        unsigned char lastBlock;
        /**
     * Block index.
     */
        int blockIndex;
    } lnParameters;

#ifdef __cplusplus
}
#endif

#endif /*LN_PARAMETERS_H */
