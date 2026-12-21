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

#ifndef CLIENT_H
#define CLIENT_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#if !(defined(DLMS_IGNORE_CLIENT) || defined(DLMS_IGNORE_MALLOC))
#ifdef DLMS_DEBUG
#include "serverevents.h"
#endif /*DLMS_DEBUG */

#include "dlms.h"

    /**
     * Parse received framing and a client reply without performing transport I/O.
     * @param settings Initialized client session, used exclusively during parsing.
     * @param reply Initialized receive buffer; parser position advances as bytes are handled.
     * @param data Reply state initialized with reply_init and preserved across fragments/blocks.
     * @return Zero on successful parsing, including incomplete input, or a protocol/encoding error.
     * @note Check data->complete and reply_isMoreData rather than equating zero with a complete reply.
     * Decoded data remains in data until normal reply cleanup. Input and session remain caller-owned.
     */
    int cl_getData(
        dlmsSettings *settings,
        gxByteBuffer *reply,
        gxReplyData *data);

    /**
     * Parse a client reply while separating unsolicited notifications.
     * @param settings Initialized session; concurrent parsing on the same session is unsupported.
     * @param reply Initialized input buffer; position is updated as framing is consumed.
     * @param data Initialized solicited-reply state, retained across fragments/blocks.
     * @param notify Separate initialized notification state, or NULL when separation is not needed.
     * @param isNotify Non-NULL in/out notification flag; initialize to zero for a new receive operation.
     * @return Zero on successful parsing, including incomplete input, or a protocol/encoding error.
     * @note Complete notifications are moved into notify, including decoded variant ownership;
     * clear each reply state normally. Notification longInvokeId is retained at full width.
     * No transport reads or writes are performed.
     */
    int cl_getData2(
        dlmsSettings *settings,
        gxByteBuffer *reply,
        gxReplyData *data,
        gxReplyData *notify,
        unsigned char *isNotify);

    /* Get size of the frame. */
    /* size: Size of received bytes on the frame. */
    /* Returns: Zero if succeeded, or rccurred error code. */
    int cl_getFrameSize(dlmsSettings *settings, gxByteBuffer *data, uint32_t *size);

#ifndef DLMS_IGNORE_HDLC
    int cl_snrmRequest(
        dlmsSettings *settings,
        message *messages);

    int cl_parseUAResponse(
        dlmsSettings *settings,
        gxByteBuffer *data);

    /* Returns the number of bytes to read before the frame is complete. */
    /* When WRAPPER is used this method can be used to check how many bytes we need to read. */
    /* data: Received data. */
    /* size: Size of received bytes on the frame. */
    /* Returns: Zero if succeeded, or rccurred error code. */
    int cl_getRemainingFrameSize(dlmsSettings *settings, gxByteBuffer *data, uint32_t *size);
#endif /*DLMS_IGNORE_HDLC */

    int cl_aarqRequest(
        dlmsSettings *settings,
        message *messages);

    int cl_parseAAREResponse(
        dlmsSettings *settings,
        gxByteBuffer *data);

    int cl_getApplicationAssociationRequest(
        dlmsSettings *settings,
        message *messages);

    int cl_parseApplicationAssociationResponse(
        dlmsSettings *settings,
        gxByteBuffer *reply);

    /*Read association view. Association view is not available if malloc is not used.*/
    int cl_getObjectsRequest(
        dlmsSettings *settings,
        message *messages);

#ifndef DLMS_IGNORE_MALLOC
    /*Parse association view. Association view is not available if malloc is not used.*/
    int cl_parseObjects(
        dlmsSettings *settings,
        gxByteBuffer *data);
#endif /*DLMS_IGNORE_MALLOC */

    /*Get objects count in association view. */
    int cl_parseObjectCount(
        gxByteBuffer *data,
        uint16_t *count);

    /*Parse next association view object.
    This method can be used when malloc is not used or there is a limited amount of the memory in use.*/
    int cl_parseNextObject(
        dlmsSettings *settings,
        gxByteBuffer *data,
        gxObject *object);

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    int cl_readSN(
        dlmsSettings *settings,
        uint16_t address,
        unsigned char attributeOrdinal,
        gxByteBuffer *data,
        message *messages);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

    int cl_readLN(
        dlmsSettings *settings,
        const unsigned char *name,
        DLMS_OBJECT_TYPE interfaceClass,
        unsigned char attributeOrdinal,
        gxByteBuffer *data,
        message *messages);

    /*This method is used to read list of objects.*/
    int cl_readList(
        dlmsSettings *settings,
        gxArray *list,
        message *messages);

    int cl_read(
        dlmsSettings *settings,
        gxObject *object,
        unsigned char attributeOrdinal,
        message *messages);

    int cl_getKeepAlive(
        dlmsSettings *settings,
        message *messages);

#ifndef DLMS_IGNORE_PROFILE_GENERIC
    int cl_readRowsByEntry(
        dlmsSettings *settings,
        gxProfileGeneric *object,
        uint32_t index,
        uint32_t count,
        message *messages);

    int cl_readRowsByEntry2(
        dlmsSettings *settings,
        gxProfileGeneric *object,
        uint32_t index,
        uint32_t count,
        uint16_t colStart,
        uint16_t colEnd,
        message *messages);

#ifdef DLMS_USE_EPOCH_TIME
    int cl_readRowsByRange(
        dlmsSettings *settings,
        gxProfileGeneric *object,
        uint32_t start,
        uint32_t end,
        message *messages);
#else
    int cl_readRowsByRange(
        dlmsSettings *settings,
        gxProfileGeneric *object,
        struct tm *start,
        struct tm *end,
        message *messages);
#endif /*DLMS_USE_EPOCH_TIME */

    /*/////////////////////////////////////////////////////////////////////// */
    /*Read profile generic using start and end times. */
    int cl_readRowsByRange2(
        dlmsSettings *settings,
        gxProfileGeneric *object,
        gxtime *start,
        gxtime *end,
        message *messages);

    /*/////////////////////////////////////////////////////////////////////// */
    /*Read profile generic using Indonesia standard. */
#ifdef DLMS_INDONESIA_STANDARD
    int cl_readRowsByRange3(
        dlmsSettings *settings,
        gxProfileGeneric *object,
        gxtime *start,
        gxtime *end,
        unsigned char startRegister,
        unsigned char numberOfRegisters,
        message *messages)
#endif /*DLMS_INDONESIA_STANDARD */

#endif /*DLMS_IGNORE_PROFILE_GENERIC */

        /*This method is used to write object.*/
        int cl_write(
            dlmsSettings *settings,
            gxObject *object,
            unsigned char index,
            message *messages);

    /*This method is used to write list of objects.*/
    int cl_writeList(
        dlmsSettings *settings,
        gxArray *list,
        message *messages);

    int cl_writeLN(
        dlmsSettings *settings,
        const unsigned char *name,
        DLMS_OBJECT_TYPE interfaceClass,
        unsigned char index,
        dlmsVARIANT *data,
        unsigned char byteArray,
        message *messages);

    int cl_writeSN(
        dlmsSettings *settings,
        uint16_t address,
        int index,
        dlmsVARIANT *data,
        message *messages);

    int cl_changeType(
        gxByteBuffer *value,
        DLMS_DATA_TYPE type,
        dlmsVARIANT *newValue);

    /**
     * Apply one decoded attribute value to an existing client-side object.
     * @param settings Initialized session for object-reference lookup.
     * @param object Existing target object; NULL returns INVALID_PARAMETER.
     * @param attributeOrdinal One-based COSEM attribute index.
     * @param value Input variant passed to the class setter; its representation must match that attribute.
     * @return The class setter result. Earlier mutation can remain on error.
     * @note This calls cosem_setValue without server application callbacks and does not adopt the target.
     */
    int cl_updateValue(
        dlmsSettings *settings,
        gxObject *object,
        unsigned char attributeOrdinal,
        dlmsVARIANT *value);

    /**
         * Update list of values.
         *
         * @param list
         *            read objects.
         * @param data
         *            Received reply from the meter.
         */
    int cl_updateValues(
        dlmsSettings *settings,
        gxArray *list,
        gxByteBuffer *data);

    int cl_receiverReady(
        dlmsSettings *settings,
        DLMS_DATA_REQUEST_TYPES type,
        gxByteBuffer *message);

    /**
    * Generates a release request.
    *
    * @return Release request, as byte array.
    */
    int cl_releaseRequest(
        dlmsSettings *settings,
        message *packets);

    /**
* Generates a release request.
*
* @return Release request, as byte array.
*/
    int cl_releaseRequest2(
        dlmsSettings *settings,
        message *packets,
        unsigned char useProtectedRelease);

    int cl_disconnectRequest(
        dlmsSettings *settings,
        message *messages);

    /**
        * Generate Method (Action) request.
        *
        * @param object
        *            Method object.
        * @param index
        *            Method index.
        * @param data
        *            Method data.
        * @param messages DLMS action messages.
        */
    int cl_method(
        dlmsSettings *settings,
        gxObject *object,
        unsigned char index,
        dlmsVARIANT *data,
        message *messages);

#ifndef DLMS_IGNORE_MBUS_CLIENT
    /** Build M-Bus Client v2 method 9 using a borrowed, unencoded SITP command.
     * @param settings Initialized session, updated by cl_method.
     * @param object Caller-owned M-Bus Client version 2 or later.
     * @param command Readable command octets, retained by caller.
     * @param length Number of command octets.
     * @param messages Initialized output list to release with mes_clear.
     * @return Zero on success, otherwise a DLMS error. No transport I/O. */
    int cl_mbusTransferSecurityInformation(dlmsSettings *settings, gxMBusClient *object,
        unsigned char *command, uint16_t length, message *messages);

    /** Build M-Bus Client v2 method 10.
     * @param settings Initialized session, updated by cl_method.
     * @param object Caller-owned M-Bus Client version 2 or later.
     * @param selection All (0), successful (1), failed (2) or pending (3).
     * @param messages Initialized output list to release with mes_clear.
     * @return Zero on success, otherwise a DLMS error. No transport I/O. */
    int cl_mbusInvocationsReset(dlmsSettings *settings, gxMBusClient *object,
        signed char selection, message *messages);
#endif

    /**
    * Generate Method (Action) request.
    *
    * @param object
    *            Method object.
    * @param index
    *            Method index.
    * @param data
    *            Method data.
    * @param bytearray
    *            Is data bytearray.
    * @param messages DLMS action messages.
    */
    /**
     * Build an action request using an already encoded AXDR parameter span.
     * @param settings Initialized client session; referencing mode selects the LN or SN encoder.
     * @param object Target object, retained by the caller.
     * @param index One-based method index.
     * @param value Readable encoded parameter bytes; copied while constructing the request.
     * @param length Number of readable parameter bytes.
     * @param messages Initialized output frame list, released using mes_clear according to its ownership.
     * @return Zero on success or an encoding/capacity/protocol error.
     * @note Generates messages only; caller performs transport transmission. Request generation updates session state.
     */
    int cl_method2(
        dlmsSettings *settings,
        gxObject *object,
        unsigned char index,
        unsigned char *value,
        uint32_t length,
        message *messages);

    /**
        * Generate Method (Action) request..
        *
        * @param name
        *            Method object short name or Logical Name.
        * @param objectType
        *            Object type.
        * @param index
        *            Method index.
        * @param value
        *            Method data.
        * @param dataType
        *            Data type.
        * @return DLMS action message.
        */
    int cl_methodLN(
        dlmsSettings *settings,
        const unsigned char *name,
        DLMS_OBJECT_TYPE objectType,
        unsigned char index,
        dlmsVARIANT *data,
        message *messages);

    /**
        * Generate Method (Action) request..
        *
        * @param name
        *            Method object short name or Logical Name.
        * @param objectType
        *            Object type.
        * @param index
        *            Method index.
        * @param value
        *            byte array.
        * @param length
        *            Length of byte array.
        * @return DLMS action message.
        */
    /**
     * Build a logical-name action request from an encoded AXDR parameter span.
     * @param settings Initialized client session; block/invoke state can be updated.
     * @param name Readable six-byte logical name.
     * @param objectType Target COSEM interface class.
     * @param index One-based method index; zero is invalid.
     * @param value Encoded parameter span, copied during construction.
     * @param length Readable parameter length in bytes.
     * @param messages Initialized output frame list; caller owns generated messages and clears them with mes_clear.
     * @return Zero on success or an encoding/capacity/protocol error; partial output can remain on failure.
     * @note No transport I/O is performed.
     */
    int cl_methodLN2(
        dlmsSettings *settings,
        unsigned char *name,
        DLMS_OBJECT_TYPE objectType,
        unsigned char index,
        unsigned char *value,
        uint32_t length,
        message *messages);

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /**
        * Generate Method (Action) request.
        *
        * @param name
        *            Method object short name or Logical Name.
        * @param objectType
        *            Object type.
        * @param index
        *            Method index.
        * @param value
        *            Method data.
        * @param dataType
        *            Data type.
        * @return DLMS action message.
        */
    int cl_methodSN(
        dlmsSettings *settings,
        uint16_t address,
        DLMS_OBJECT_TYPE objectType,
        int index,
        dlmsVARIANT *data,
        message *messages);

    /**
        * Generate Method (Action) request.
        *
        * @param name
        *            Method object short name or Logical Name.
        * @param objectType
        *            Object type.
        * @param index
        *            Method index.
        * @param value
        *            byte array.
        * @param lenght
        *            Length of the byte array.
        * @return DLMS action message.
        */
    int cl_methodSN2(
        dlmsSettings *settings,
        uint16_t address,
        DLMS_OBJECT_TYPE objectType,
        int index,
        unsigned char *value,
        uint32_t length,
        message *messages);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

    /*/////////////////////////////////////////////////////////////////////// */
    /* Convert physical address and logical address to server address. */
    /* logicalAddress: Server logical address. */
    /* physicalAddress: Server physical address. */
    /* addressSize: Address size in bytes. */
    /* Returns Server address. */
    uint16_t cl_getServerAddress(
        uint16_t logicalAddress,
        uint16_t physicalAddress,
        unsigned char addressSize);
#ifdef __cplusplus
}
#endif
#endif /*!(defined(DLMS_IGNORE_CLIENT) || defined(DLMS_IGNORE_MALLOC)) */
#endif /*CLIENT_H */
