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

#include "../include/parameters.h"
#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME

void params_initSN(gxSNParameters *target, dlmsSettings *settings,
                   DLMS_COMMAND command, int count, unsigned char commandType,
                   gxByteBuffer *attributeDescriptor, gxByteBuffer *data,
                   DLMS_COMMAND encryptedCommand)
{
    target->settings = settings;
    target->blockIndex = (uint16_t)settings->blockIndex;
    target->command = command;
    target->encryptedCommand = encryptedCommand;
    target->count = count;
    target->requestType = commandType;
    target->attributeDescriptor = attributeDescriptor;
    target->data = data;
    target->multipleBlocks = 0;
    target->time = 0;
    target->lastBlock = 1;
#ifdef DLMS_IGNORE_MALLOC
    target->serializedPdu = settings->serializedPdu;
#endif /*DLMS_IGNORE_MALLOC */
}
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

void params_initLN(gxLNParameters *target, dlmsSettings *settings,
                   uint32_t invokeId, DLMS_COMMAND command,
                   unsigned char commandType, gxByteBuffer *attributeDescriptor,
                   gxByteBuffer *data, unsigned char status,
                   DLMS_COMMAND encryptedCommand, unsigned char multipleBlocks,
                   unsigned char lastBlock)
{
    target->accessMode = 0;
    target->invokeId = invokeId;
    target->settings = settings;
    target->blockIndex = settings->blockIndex;
    target->command = command;
    target->encryptedCommand = encryptedCommand;
    target->requestType = commandType;
    target->attributeDescriptor = attributeDescriptor;
    target->data = data;
    target->time = 0;
    target->status = status;
    target->multipleBlocks = multipleBlocks;
    target->lastBlock = lastBlock;
    /*Serialize data to this PDU. */
    target->serializedPdu = settings->serializedPdu;
}
