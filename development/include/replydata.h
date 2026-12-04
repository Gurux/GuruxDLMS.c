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

#ifndef GXREPLYDATA_H
#define GXREPLYDATA_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "variant.h"

    typedef struct
    {
        /**
        * Is more data available.
        */
        DLMS_DATA_REQUEST_TYPES moreData;
        /**
         * Received command.
         */
        DLMS_COMMAND command;
        /**
         * Encrypted command.
         */
        DLMS_COMMAND encryptedCommand;

        unsigned char commandType;

        /**
        * Received data.
        */
        gxByteBuffer data;

        /**
         * Is frame complete.
         */
        unsigned char complete;

        /**
         * Read value.
         */
        dlmsVARIANT dataValue;

        /**
         * Expected count of element in the array.
         */
        uint16_t totalCount;

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
        /**
        * Last read position. This is used in peek to solve how far data is read.
        */
        uint32_t readPosition;
        /**
        * Packet length.
        */
        uint32_t packetLength;
#else
    /**
        * Last read position. This is used in peek to solve how far data is read.
        */
    uint16_t readPosition;
    /**
        * Packet length.
        */
    uint16_t packetLength;
#endif
        /**
         * Try Get value.
         */
        unsigned char peek;

        /**
        * Value is not try to parse. This is used in data collector.
        */
        unsigned char ignoreValue;

        DLMS_DATA_TYPE dataType;

        /**
        * Cipher index is position where data is decrypted.
        */
        uint16_t cipherIndex;

        /**
         * Data notification date time.
         */
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t time;
#else
    struct tm time;
#endif /* DLMS_USE_EPOCH_TIME */
        /**
        * Pre-established connection.
        */
        unsigned char preEstablished;
        unsigned char invokeId;
        /* Full Long-Invoke-Id-And-Priority for DataNotification and its confirmation. */
        uint32_t longInvokeId;

        /*GBT block number. */
        uint16_t blockNumber;
        /*GBT block number ACK. */
        uint16_t blockNumberAck;
        /*GBT is streaming used. */
        unsigned streaming;
        /*GBT window size */
        unsigned windowSize;
        /*Server address. */
        uint16_t serverAddress;
        /*Client address. */
        uint16_t clientAddress;
    } gxReplyData;

    /**
     * Test whether more frame or block data is expected.
     * @param reply Initialized reply state.
     * @return Nonzero when moreData differs from DLMS_DATA_REQUEST_TYPES_NONE.
     */
    unsigned char reply_isMoreData(gxReplyData *reply);

    /**
    * Initialize reply structure.
    */
    /**
     * Initialize reply parsing state and its empty data buffer and variant.
     * @param reply State to initialize; release existing owned contents before reinitializing.
     * @see reply_clear
     */
    void reply_init(gxReplyData *reply);

    /**
     * Reset reply state and release owned data-buffer and variant storage.
     * @param reply Initialized reply state; attached data-buffer storage is retained.
     * @see reply_clear2
     */
    void reply_clear(gxReplyData *reply);

    /**
     * Reset decoded value and reply metadata, optionally clearing raw data.
     * @param reply Initialized reply state.
     * @param clearData Nonzero calls bb_clear on data and resets preEstablished; zero preserves both.
     * @note The decoded variant is cleared in either case. commandType is retained.
     */
    void reply_clear2(gxReplyData *reply, unsigned char clearData);

#ifdef __cplusplus
}
#endif

#endif /*GXREPLYDATA_H */
