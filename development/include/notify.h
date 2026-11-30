//
// --------------------------------------------------------------------------
//  Gurux Ltd
//
//
//
// Filename:        $HeadURL$
//
// Version:         $Revision$,
//                  $Date$
//                  $Author$
//
// Copyright (c) Gurux Ltd
//
//---------------------------------------------------------------------------
//
//  DESCRIPTION
//
// This file is a part of Gurux Device Framework.
//
// Gurux Device Framework is Open Source software; you can redistribute it
// and/or modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; version 2 of the License.
// Gurux Device Framework is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU General Public License for more details.
//
// This code is licensed under the GNU General Public License v2.
// Full text may be retrieved at http://www.gnu.org/licenses/gpl-2.0.txt
//---------------------------------------------------------------------------

#ifndef NOTIFY_H
#define NOTIFY_H
#include "gxignore.h"

#ifdef  __cplusplus
extern "C" {
#endif

#include "dlms.h"
#include "gxget.h"
#include "gxkey.h"

/**
     * Removes the HDLC frame from the packet, and returns COSEM data only.
     *
     * @param reply
     *            The received data from the device.
     * @param data
     *            Information from the received data.
     * @return Is frame complete.
     */
int notify_getData(
    dlmsSettings* settings,
    gxByteBuffer* reply,
    gxReplyData *data);

/**
 * Add value of COSEM object to byte buffer. AddData method can be used with
 * GetDataNotificationMessage -method. DLMS specification do not specify the
 * structure of Data-Notification body. So each manufacture can sent
 * different data.
 *
 * @param obj
 *            COSEM object.
 * @param index
 *            Attribute index.
 * @param buff
 *            Byte buffer.
 */
int notify_addData(
    dlmsSettings* settings,
    gxObject* obj,
    unsigned char index,
    gxByteBuffer* buff);

/**
 * Generates data notification message.
 *
 * @param date
 *            Date time. Set to null or Date(0) if not used
 * @param data
 *            Notification body.
 * @return Generated data notification message(s).
 */
int notify_generateDataNotificationMessages2(
    dlmsSettings* settings,
#ifdef DLMS_USE_EPOCH_TIME
    uint32_t time,
#else
    struct tm* time,
#endif //DLMS_USE_EPOCH_TIME
    gxByteBuffer* data,
    message* messages);

/**
 * Generates data notification message.
 *
 * @param date
 *            Date time. Set To Min or Max if not added.
 * @param objects
 *            List of objects and attribute indexes to notify.
 * @return Generated data notification message(s).
 */
int notify_generateDataNotificationMessages(
    dlmsSettings* settings,
#ifdef DLMS_USE_EPOCH_TIME
    uint32_t date,
#else
    struct tm* date,
#endif //DLMS_USE_EPOCH_TIME
    gxArray* objects,
    message* messages);

#ifndef DLMS_IGNORE_PUSH_SETUP
/**
 * Generates push setup message.
 * On success the state is GENERATED: report the actual transport outcome using
 * notify_pushSendResult before expecting an ACK. With notify_startPush, retries
 * reuse the captured clear body, timestamp and invoke ID and encrypt again.
 *
 * @param date
 *            Date time. Set to null or Date(0) if not used.
 * @param push
 *            Target Push object.
 * @return Generated data notification message(s).
 */
int notify_generatePushSetupMessages(
    dlmsSettings* settings,
#ifdef DLMS_USE_EPOCH_TIME
    uint32_t date,
#else
    struct tm* date,
#endif //DLMS_USE_EPOCH_TIME
    gxPushSetup* push,
    message* messages);

/* Generate an ACK only after a complete confirmed notification was accepted.
 * date is the optional acknowledgement timestamp (NULL/0 omits it). */
int notify_generateDataNotificationConfirmMessages(
    dlmsSettings* settings,
#ifdef DLMS_USE_EPOCH_TIME
    uint32_t date,
#else
    struct tm* date,
#endif
    gxReplyData* notification,
    message* messages);

/* Match the ACK to the pending Push. receivedAt is the local receipt time;
 * NULL leaves lastConfirmationDateTime unchanged when no local clock exists. */
int notify_handlePushConfirmation(gxPushSetup* push, gxReplyData* confirmation,
    const gxtime* receivedAt);

/* Cancel a delivery cycle and its timers. Stop/drain any asynchronous transport
 * before cancel/restart so its old callback cannot affect a new operation.
 * Keep the attached/allocated body buffer
 * available for the next operation. */
void notify_resetPushConfirmation(gxPushSetup* push);

/* Attach persistent clear-body storage before start (required without malloc).
 * Storage must not overlap serializedPdu or output frame buffers. */
int notify_attachPushBuffer(gxPushSetup* push, unsigned char* buffer, uint16_t capacity);

/* Start timed retries. now/ackTimeout are monotonic seconds; ackTimeout must be
 * 1..0x7FFFFFFF for modes waiting for a confirmation. Initial transmission does
 * not count against numberOfRetries. Generate frames when status is SEND. */
int notify_startPush(gxPushSetup* push, uint32_t now, uint32_t ackTimeout);

/* Report completion exactly once for each generated batch of frames.
 * Report success before dispatching its returned ACK. A late completion after
 * a previous attempt's ACK does not revive the completed operation.
 * Success starts the ACK timer in confirmed mode, or the supporting-layer
 * confirmation timer in UNCONFIRMED_MISSING mode. Mode 0 completes immediately. */
int notify_pushSendResult(gxPushSetup* push, uint32_t now, unsigned char success);

/* Report the supporting protocol's confirmation in UNCONFIRMED_MISSING mode.
 * Report failures only for the current successful send, not an obsolete attempt.
 * Negative results while a new send callback is outstanding are rejected.
 * A supporting-layer success never substitutes for the remote confirmed ACK. */
int notify_pushTransportConfirmation(gxPushSetup* push, uint32_t now, unsigned char success);

/* Poll timers and return the next action. nextAttempt is optional and contains
 * a modulo-uint32 deadline for WAITING/RETRY_WAIT or now for SEND. GENERATED has
 * no timer: caller must report its send result. An operation completed by a late
 * ACK still requires any outstanding transport callback before a new start.
 * SEND indicates that the retry
 * delay has elapsed; the caller enforces communication windows and transport
 * availability before generating/sending. A one-shot ACK wait has no
 * automatic deadline until notify_startPush is used. */
DLMS_PUSH_STATUS notify_getPushStatus(gxPushSetup* push, uint32_t now, uint32_t* nextAttempt);

/**
   * Returns collection of push objects. If this method is used Push object
   * must be set for first object on push object list.
   *
   * @param data
   *            Received value.
   * @return Array of objects and called indexes.
   */
int notify_parsePush(
    dlmsSettings* settings,
    variantArray* data,
    gxArray* items);

#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
int notify_getPushValues(
    dlmsSettings* settings,
    gxPushSetup* pushSetup,
    variantArray* data,
    gxArray* items);
#endif //!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)

//Sends Event Notification Request.
int notify_generateEventNotificationMessages2(
    dlmsSettings* settings,
#ifdef DLMS_USE_EPOCH_TIME
    uint32_t time,
#else
    struct tm* time,
#endif //DLMS_USE_EPOCH_TIME
    gxListItem* item,
    gxByteBuffer* data,
    gxByteBuffer* pdu,
    message* messages);

//Sends Event Notification Request.
int notify_generateEventNotificationMessages(
    dlmsSettings* settings,
#ifdef DLMS_USE_EPOCH_TIME
    uint32_t time,
#else
    struct tm* time,
#endif //DLMS_USE_EPOCH_TIME
    gxListItem* item,
    variantArray* data,
    gxByteBuffer* pdu,
    message* messages);

#endif //DLMS_IGNORE_PUSH_SETUP

#ifdef  __cplusplus
}
#endif
#endif //NOTIFY_H
