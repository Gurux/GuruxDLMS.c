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

#ifndef NOTIFY_H
#define NOTIFY_H
#include "gxignore.h"

#ifdef __cplusplus
extern "C"
{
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
        dlmsSettings *settings,
        gxByteBuffer *reply,
        gxReplyData *data);

    /**
     * Append one AXDR-encoded attribute for an application notification.
     * @param settings Initialized context. Server contexts call svr_preRead and,
     * after a successful read (including handled reads), svr_postRead. Client
     * contexts and DLMS_IGNORE_SERVER builds read the object directly.
     * @param obj Borrowed non-NULL source object.
     * @param index One-based attribute index; zero is invalid.
     * @param buff Initialized caller-owned destination, attached or growable.
     * @return Zero or a getter, callback, encoding or capacity error. On error
     * the original destination size/position is restored, not overwritten bytes.
     * @note Callbacks are synchronous internal reads, with no change to session
     * authentication. Active WELMEC scope is checked before server callbacks.
     * Set handled when supplying a value; byteArray identifies an encoded AXDR
     * result. The initial value.byteArr borrows buff: do not free that pointer.
     * Callback-owned results must follow variant ownership rules (BYREF for
     * borrowed storage) and remain valid until this function returns. No event
     * pointers may be retained. No transport I/O or callback collection heap
     * allocation occurs. The caller serializes access; do not call from an ISR.
     */
    int notify_addData(
        dlmsSettings *settings,
        gxObject *obj,
        unsigned char index,
        gxByteBuffer *buff);

    /**
     * Append a callback-aware AXDR sample, optionally selecting a data item.
     * @param settings Initialized settings; server reads call preRead/postRead.
     * @param obj Source object, borrowed for the duration of this call.
     * @param index Attribute index, greater than zero.
     * @param dataIndex COSEM data index, zero for the entire attribute.
     * @param buff Destination buffer, owned by the caller. Its extent is restored
     * on failure. Attached buffers retain their capacity and ownership.
     * @return Zero on success, otherwise a DLMS error, including callback errors.
     * No transport I/O is performed. The caller serializes access and must not
     * call this function from an interrupt. Callback values follow the same
     * ownership and lifetime contract as notify_addData.
     * Default structure/array getters select a one-based item. Handled callbacks
     * supply their selected value; Profile Generic retains its own semantics.
     * This sampler remains available with DLMS_IGNORE_NOTIFY.
     */
    int notify_addData2(dlmsSettings *settings, gxObject *obj,
        unsigned char index, uint16_t dataIndex, gxByteBuffer *buff);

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
        dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t time,
#else
    struct tm *time,
#endif /*DLMS_USE_EPOCH_TIME */
        gxByteBuffer *data,
        message *messages);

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
        dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t date,
#else
    struct tm *date,
#endif /*DLMS_USE_EPOCH_TIME */
        gxArray *objects,
        message *messages);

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
    /**
     * Generate frames for a Push version at most DLMS_PUSH_SETUP_VERSION.
     * @param settings Initialized session and serialization/frame workspaces.
     * @param date Optional notification timestamp (NULL, or zero in epoch mode).
     * @param push Initialized caller-owned Push Setup and capture descriptors.
     * @param messages Initialized destination frame collection owned by caller.
     * @return Zero or a DLMS error; unsupported versions return INVALID_PARAMETER.
     * Frame/buffer errors can leave partial output, which the caller must clear.
     * @note Nonblocking; caller synchronizes the session, Push and output buffers.
     */
    int notify_generatePushSetupMessages(
        dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t date,
#else
        struct tm *date,
#endif /*DLMS_USE_EPOCH_TIME */
        gxPushSetup *push,
        message *messages);

    /* Generate an ACK only after a complete confirmed notification was accepted.
 * date is the optional acknowledgement timestamp (NULL/0 omits it). */
    int notify_generateDataNotificationConfirmMessages(
        dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t date,
#else
        struct tm *date,
#endif
        gxReplyData *notification,
        message *messages);

    /* Match the ACK to the pending Push. receivedAt is the local receipt time;
 * NULL leaves lastConfirmationDateTime unchanged when no local clock exists. */
    /**
     * Match an ACK to a pending version-2 Push.
     * @param push Initialized Push Setup with a pending confirmation.
     * @param confirmation Caller-owned complete notification confirmation.
     * @param receivedAt Optional local receipt timestamp, copied on success.
     * @return Zero on success; INVALID_PARAMETER on mismatch, unsupported object
     * version or when DLMS_PUSH_SETUP_VERSION is less than 2. No input is freed.
     * @note Nonblocking; caller synchronizes object and confirmation access.
     */
    int notify_handlePushConfirmation(gxPushSetup *push, gxReplyData *confirmation,
                                      const gxtime *receivedAt);

    /* Cancel a delivery cycle and its timers. Stop/drain any asynchronous transport
 * before cancel/restart so its old callback cannot affect a new operation.
 * Keep the attached/allocated body buffer
 * available for the next operation. */
    void notify_resetPushConfirmation(gxPushSetup *push);

    /* Attach persistent clear-body storage before start (required without malloc).
 * Storage must not overlap serializedPdu or output frame buffers. */
    int notify_attachPushBuffer(gxPushSetup *push, unsigned char *buffer, uint16_t capacity);

    /* Start timed retries. now/ackTimeout are monotonic seconds; ackTimeout must be
 * 1..0x7FFFFFFF for modes waiting for a confirmation. Initial transmission does
 * not count against numberOfRetries. Generate frames when status is SEND. */
    /**
     * Start delivery for a Push version at most DLMS_PUSH_SETUP_VERSION.
     * @param push Initialized Push with persistent body storage in static mode.
     * @param now Current monotonic time in seconds, with uint32 wraparound.
     * @param ackTimeout Confirmation timeout in seconds (0..0x7FFFFFFF); a
     * version-2 operation waiting for confirmation requires a nonzero timeout.
     * @return Zero, INVALID_PARAMETER for invalid state/version/timeouts, or
     * OUTOFMEMORY for missing static body storage. No transport I/O is performed.
     * @note Nonblocking; caller synchronizes all delivery callbacks.
     */
    int notify_startPush(gxPushSetup *push, uint32_t now, uint32_t ackTimeout);

    /* Report completion exactly once for each generated batch of frames.
 * Report success before dispatching its returned ACK. A late completion after
 * a previous attempt's ACK does not revive the completed operation.
 * Success starts the ACK timer in confirmed mode, or the supporting-layer
 * confirmation timer in UNCONFIRMED_MISSING mode. Mode 0 completes immediately. */
    int notify_pushSendResult(gxPushSetup *push, uint32_t now, unsigned char success);

    /* Report the supporting protocol's confirmation in UNCONFIRMED_MISSING mode.
 * Report failures only for the current successful send, not an obsolete attempt.
 * Negative results while a new send callback is outstanding are rejected.
 * A supporting-layer success never substitutes for the remote confirmed ACK. */
    /**
     * Report a supporting-layer result for version-2 UNCONFIRMED_MISSING mode.
     * @param push Initialized active Push Setup, owned by the caller.
     * @param now Current monotonic time in seconds.
     * @param success Nonzero for success; zero to schedule a retry.
     * @return Zero, or INVALID_PARAMETER for invalid state/version or when
     * DLMS_PUSH_SETUP_VERSION is less than 2. Does not perform transport I/O.
     * @note Nonblocking; caller synchronizes delivery callbacks.
     */
    int notify_pushTransportConfirmation(gxPushSetup *push, uint32_t now, unsigned char success);

    /* Poll timers and return the next action. nextAttempt is optional and contains
 * a modulo-uint32 deadline for WAITING/RETRY_WAIT or now for SEND. GENERATED has
 * no timer: caller must report its send result. An operation completed by a late
 * ACK still requires any outstanding transport callback before a new start.
 * SEND indicates that the retry
 * delay has elapsed; the caller enforces communication windows and transport
 * availability before generating/sending. A one-shot ACK wait has no
 * automatic deadline until notify_startPush is used. */
    DLMS_PUSH_STATUS notify_getPushStatus(gxPushSetup *push, uint32_t now, uint32_t *nextAttempt);

    /**
   * Returns collection of push objects. If this method is used Push object
   * must be set for first object on push object list.
   *
   * @param data
   *            Received value.
   * @return Array of objects and called indexes.
   */
    int notify_parsePush(
        dlmsSettings *settings,
        variantArray *data,
        gxArray *items);

#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
    int notify_getPushValues(
        dlmsSettings *settings,
        gxPushSetup *pushSetup,
        variantArray *data,
        gxArray *items);
#endif /*!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */

#endif /*DLMS_IGNORE_PUSH_SETUP */

    /**
     * Build an Event Notification from caller-encoded attribute data.
     * @param settings Initialized context. Static builds require serializedPdu.
     * @param time Optional notification timestamp (NULL, or zero in epoch mode).
     * @param item Borrowed source object and one-based attribute index.
     * @param data Borrowed AXDR-encoded attribute value, starting at position.
     * @param pdu Initialized caller-owned assembly buffer with enough capacity.
     * @param messages Initialized caller-owned output frame collection.
     * @return Zero or an encoding/capacity error; failed framing can leave partial
     * output. No callbacks are needed because the caller supplies the value.
     * @note No transport I/O. Synchronize context and buffers; not ISR safe.
     * Buffers may share exactly the serializedPdu workspace, but must not
     * partially overlap. No input/event ownership is transferred.
     */
    int notify_generateEventNotificationMessages2(
        dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t time,
#else
        struct tm *time,
#endif /*DLMS_USE_EPOCH_TIME */
        gxListItem *item,
        gxByteBuffer *data,
        gxByteBuffer *pdu,
        message *messages);

    /**
     * Build an Event Notification, optionally sampling an application value.
     * @param settings Initialized context. Static builds require serializedPdu.
     * @param time Optional notification timestamp (NULL, or zero in epoch mode).
     * @param item Borrowed source object and one-based attribute index.
     * @param data Optional caller-owned array of values. NULL reads item through
     * notify_addData and its server preRead/postRead callbacks.
     * @param pdu Initialized caller-owned assembly buffer with enough capacity.
     * @param messages Initialized output frame collection, cleared before use.
     * @return Zero or a callback/encoding/capacity error. No frames are generated
     * after a read failure. Failed framing can leave partial output.
     * @note No transport I/O; no Push Setup object is required. Synchronize
     * context/buffers and supply stable callback values; not ISR safe. Buffers
     * may share exactly serializedPdu, but must not partially overlap.
     */
    int notify_generateEventNotificationMessages(
        dlmsSettings *settings,
#ifdef DLMS_USE_EPOCH_TIME
        uint32_t time,
#else
        struct tm *time,
#endif /*DLMS_USE_EPOCH_TIME */
        gxListItem *item,
        variantArray *data,
        gxByteBuffer *pdu,
        message *messages);

#ifdef __cplusplus
}
#endif
#endif /*NOTIFY_H */
