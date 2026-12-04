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

#include <string.h> /* memset */
#include "../include/gxmem.h"
#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include "../include/replydata.h"

/**
 * @return Is more data available.
 */
unsigned char reply_isMoreData(gxReplyData *reply)
{
    return reply->moreData != DLMS_DATA_REQUEST_TYPES_NONE;
}

/**
 * Initialize reply structure.
 */
void reply_init(gxReplyData *reply)
{
    reply->invokeId = 0;
    reply->longInvokeId = 0;
    reply->commandType = 0;
    reply->moreData = DLMS_DATA_REQUEST_TYPES_NONE;
    reply->encryptedCommand = reply->command = DLMS_COMMAND_NONE;
    BYTE_BUFFER_INIT(&reply->data);
    reply->complete = 0;
    var_init(&reply->dataValue);
    reply->totalCount = 0;
    reply->readPosition = 0;
    reply->packetLength = 0;
    reply->peek = 0;
    reply->ignoreValue = 0;
    reply->dataType = DLMS_DATA_TYPE_NONE;
    reply->cipherIndex = 0;
#ifdef DLMS_USE_EPOCH_TIME
    reply->time = 0;
#else
    memset(&reply->time, 0, sizeof(struct tm));
#endif /* DLMS_USE_EPOCH_TIME */
    reply->preEstablished = 0;
    reply->blockNumber = 0;
    reply->blockNumberAck = 0;
    reply->streaming = 0;
    reply->windowSize = 0;
    reply->serverAddress = 0;
    reply->clientAddress = 0;
}

void reply_clear2(gxReplyData *reply, unsigned char clearData)
{
    reply->invokeId = 0;
    reply->longInvokeId = 0;
    reply->moreData = DLMS_DATA_REQUEST_TYPES_NONE;
    reply->encryptedCommand = reply->command = DLMS_COMMAND_NONE;
    if (clearData)
    {
        bb_clear(&reply->data);
        reply->preEstablished = 0;
    }
    reply->complete = 0;
    var_clear(&reply->dataValue);
    reply->totalCount = 0;
    reply->readPosition = 0;
    reply->packetLength = 0;
    reply->peek = 0;
    reply->ignoreValue = 0;
    reply->dataType = DLMS_DATA_TYPE_NONE;
    reply->cipherIndex = 0;
#ifdef DLMS_USE_EPOCH_TIME
    reply->time = 0;
#else
    memset(&reply->time, 0, sizeof(struct tm));
#endif /* DLMS_USE_EPOCH_TIME */
    reply->blockNumber = 0;
    reply->blockNumberAck = 0;
    reply->streaming = 0;
    reply->windowSize = 0;
    reply->serverAddress = 0;
    reply->clientAddress = 0;
}

void reply_clear(gxReplyData *reply)
{
    reply_clear2(reply, 1);
}
