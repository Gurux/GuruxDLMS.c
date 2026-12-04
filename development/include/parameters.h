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

#ifndef PARAMETERS_H
#define PARAMETERS_H

#ifdef __cplusplus
extern "C"
{
#endif
#include "../include/gxignore.h"
#include "dlmssettings.h"

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /**
    * SN Parameters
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
         * Encrypted DLMS command.
         */
        DLMS_COMMAND encryptedCommand;
        /**
         * Request type.
         */
        unsigned char requestType;
        /**
         * Attribute descriptor.
         */
        gxByteBuffer *attributeDescriptor;
        /**
         * Data.
         */
        gxByteBuffer *data;
        /**
         * Send date and time. This is used in Data notification messages.
         */
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t time;
#else
        struct tm *time;
#endif /*DLMS_USE_EPOCH_TIME */
        /**
         * Item Count.
         */
        int count;

        /**
         * Are there more data to send or more data to receive.
         */
        unsigned char multipleBlocks;

        /**
        * Is this last block.
        */
        unsigned char lastBlock;
        /**
         * Block index.
         */
        uint16_t blockIndex;
        /*Serialize data to this PDU. */
#ifdef DLMS_IGNORE_MALLOC
        gxByteBuffer *serializedPdu;
#endif /*DLMS_IGNORE_MALLOC */
    } gxSNParameters;

    void params_initSN(
        gxSNParameters *target,
        dlmsSettings *settings,
        DLMS_COMMAND command,
        int count,
        unsigned char commandType,
        gxByteBuffer *attributeDescriptor,
        gxByteBuffer *data,
        DLMS_COMMAND encryptedCommand);

#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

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
        * Encrypted DLMS command.
        */
        DLMS_COMMAND encryptedCommand;
        /**
         * Request type.
         */
        unsigned char requestType;
        /**
         * Attribute descriptor.
         */
        gxByteBuffer *attributeDescriptor;
        /**
         * Data.
         */
        gxByteBuffer *data;
        /**
         * Send date and time. This is used in Data notification messages.
         */
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t time;
#else
    struct tm *time;
#endif /* DLMS_USE_EPOCH_TIME */
        /**
         * Reply status.
         */
        unsigned char status;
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
        uint32_t blockIndex;
        /**
        * Received invoke ID.
        */
        uint32_t invokeId;
        /*Serialize data to this PDU. */
        gxByteBuffer *serializedPdu;
        /**
         * Association LN v3 access mask for this service. In static client builds
         * set the signed-request/response bits after params_initLN as applicable.
         */
        unsigned char accessMode;
    } gxLNParameters;

    void params_initLN(
        gxLNParameters *target,
        dlmsSettings *settings,
        uint32_t invokeId,
        DLMS_COMMAND command,
        unsigned char commandType,
        gxByteBuffer *attributeDescriptor,
        gxByteBuffer *data,
        unsigned char status,
        DLMS_COMMAND encryptedCommand,
        unsigned char multipleBlocks,
        unsigned char lastBlock);

#ifdef __cplusplus
}
#endif

#endif /*PARAMETERS_H */
