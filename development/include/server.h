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

#ifndef SERVER_H
#define SERVER_H

#include "gxignore.h"
#ifndef DLMS_IGNORE_SERVER

#ifdef __cplusplus
extern "C"
{
#endif

#include "serverevents.h"
#include "dlms.h"

    /**
     * Read one initialized event through the application hooks and default getter.
     * @param settings Borrowed server context; no authentication fields are changed.
     * @param event Caller-owned event initialized with ve_init. Set target/index,
     * selectors and output storage as required by cosem_getValue. The caller sets
     * internal for autonomous work; this function never grants access rights.
     * @return Zero or the preRead, getter or postRead error. Successful handled
     * reads also call postRead. Existing event errors stop dispatch.
     * @note For application/background integrations, not a network request entry
     * point: the caller enforces authorization before calling. Active WELMEC
     * scope is checked before hooks. Calls are synchronous with a borrowed
     * one-event collection; no collection allocation or transport I/O occurs.
     * Output variants retain their normal ownership. The caller clears event
     * afterwards, detaching any borrowed output workspace first. Serialize calls
     * with the same meter/session lock as other server operations; not ISR safe.
     */
    int svr_read(dlmsSettings *settings, gxValueEventArg *event);

    /**
     * One request-processing descriptor with borrowed input bytes and an initialized reply buffer.
     * Initialize with sr_initialize for deterministic command/streaming fields. The library does not
     * retain this descriptor or adopt its input/output storage; consume output before buffers are reused.
     */
    typedef struct
    {
        /*Received data from the client.*/
        unsigned char *data;
        /*Data size.*/
        uint16_t dataSize;
        /*Server reply for the client.*/
        gxByteBuffer *reply;
        /*Is GBT streaming in progress.*/
        DLMS_DATA_REQUEST_TYPES moreData;
        /*GBT Message count to send.*/
        unsigned char gbtCount;
        /*HDLC window count to send.*/
        unsigned char hdlcWindowCount;
        /*Received command.*/
        DLMS_COMMAND command;
#ifndef DLMS_IGNORE_IEC
        /*Baudrate is changed when optical probe is used.*/
        uint16_t newBaudRate;
#endif /*DLMS_IGNORE_IEC */
    } gxServerReply;

    /**
     * Initialize a reply descriptor over caller-owned input and output buffers.
     * @param sr Descriptor storage.
     * @param data Input bytes, borrowed for the request processing call.
     * @param dataSize Number of readable input bytes.
     * @param reply Initialized output buffer; no bytes are copied by this initializer.
     * @return Zero. Streaming counters, command and optional baud-rate result are reset.
     */
    int sr_initialize(
        gxServerReply *sr,
        unsigned char *data,
        uint16_t dataSize,
        gxByteBuffer *reply);

    /**
     * Finalize a configured server's COSEM object/association setup.
     * @param settings Server initialized by svr_init or svr_init2, with its object table configured.
     * @return Zero on success or an initialization/object error.
     * @note Does not open a transport. Call before processing requests; failure can leave
     * partly initialized association/object state, so correct the configuration before use.
     */
    int svr_initialize(
        dlmsServerSettings *settings);

    /** Handle a complete ACCESS request body, after the command byte.
     * @param settings Initialized, exclusively accessed server session.
     * @param data Caller-owned request, replaced by the response or first GBT block.
     * @return Zero for successful encoding, a protocol/buffer error, or
     * NOT_IMPLEMENTED when DLMS_IGNORE_ACCESS is defined. The disabled stub
     * leaves the session and request unchanged.
     * Supports heap and static variants. DLMS_ACCESS_MAX_ITEMS defaults to 16;
     * override at compilation to change the operation bound. The complete input
     * is structurally checked before callbacks. Operations execute in request
     * order; effects already completed are not rolled back after a runtime error.
     * Static callers attach disjoint, session-lifetime transaction.data storage
     * for the full response, protection overhead and two GBT metadata bytes.
     * Pending GBT output is retained there; retransmission does not re-execute
     * operations. No transport I/O or timeout waiting occurs inside this function.
     */
    int svr_handleAccessRequest(dlmsServerSettings *settings, gxByteBuffer *data);

    /*Server handles received bytes from the client.*/
    /**
     * Process received bytes supplied in a byte-buffer descriptor.
     * @param settings Initialized server, used exclusively by this request processing call.
     * @param data Input descriptor; use position zero because the implementation reads from data->data
     * while deriving the byte count from bb_available(data). Input storage remains caller-owned.
     * @param reply Initialized output buffer, cleared before request processing.
     * @return Zero on successful processing (possibly no complete response yet), or a protocol/buffer error.
     * @note No transport I/O is performed. Application callbacks run synchronously. Receive fragments
     * are accumulated in server storage; transmit the returned bytes before reusing reply.
     */
    int svr_handleRequest(
        dlmsServerSettings *settings,
        gxByteBuffer *data,
        gxByteBuffer *reply);

    /*Server handles received bytes from the client.*/
    /**
     * Process a received byte span, accumulating incomplete frames in server storage.
     * @param settings Initialized server; concurrent calls on the same server are unsupported.
     * @param buff Readable input of size bytes, borrowed for this call.
     * @param size Number of received bytes.
     * @param reply Initialized output buffer, cleared before processing; may share frame storage
     * through a separate descriptor when the configured framing permits it.
     * @return Zero on successful processing, including incomplete frames, or a protocol/buffer error.
     * @note Calls application callbacks synchronously and performs no transport reads or writes.
     */
    int svr_handleRequest2(
        dlmsServerSettings *settings,
        unsigned char *buff,
        uint16_t size,
        gxByteBuffer *reply);

    /*Server handles received byte from the client.*/
    /**
     * Process one received byte through the frame-accumulation path.
     * @param settings Initialized server; serialize with other operations on this server.
     * @param data Received byte.
     * @param reply Initialized response buffer, cleared before processing.
     * @return The result of svr_handleRequest2; zero can mean more input is required.
     */
    int svr_handleRequest3(
        dlmsServerSettings *settings,
        unsigned char data,
        gxByteBuffer *reply);

    /*Server handles received bytes from the client.*/
    /**
     * Process a received span and report framing/streaming metadata.
     * @param settings Initialized server; its receive and response PDU workspaces are mutable.
     * @param sr Initialized descriptor with borrowed input and an initialized output buffer.
     * Its reply buffer is cleared even when no input is supplied.
     * @return Zero on successful processing (possibly an incomplete frame), NOT_INITIALIZED
     * for an uninitialized server, or a protocol/capacity/application error.
     * @note No transport I/O is performed. Application callbacks execute synchronously; synchronize
     * all access to a shared server. A distinct sendPdu is used as the request/response workspace,
     * otherwise the receive PDU is shared. Read response bytes before reusing their storage.
     */
    int svr_handleRequest4(
        dlmsServerSettings *settings,
        gxServerReply *sr);

    void svr_reset(
        dlmsServerSettings *settings);

    /*
    Run the background processes.
    */
    int svr_run(
        dlmsServerSettings *settings,
        /*Current EPOCH time. */
        uint32_t time,
        /*Next EPOCH execution time. */
        uint32_t *next);

#ifdef DLMS_WELMEC
    /* Internal dispatch helpers. Invalid classifications fail closed; an active
     * scope can never be changed by nested dispatch. Always restore saved scope. */
    /**
     * Enter an object's execution domain without changing an already active domain.
     * @param settings Non-NULL session with WELMEC execution-scope state.
     * @param target Object classified by svr_getObjectScope; NULL is rejected.
     * @param previous Receives the prior scope even on failure; restore it after the scoped operation.
     * @return Zero on success or READ_WRITE_DENIED for invalid classification or a domain mismatch.
     * @note Internal synchronous dispatch helper; the caller must restore scope on every exit path.
     */
    int svr_enterObjectScope(dlmsSettings *settings, gxObject *target, unsigned char *previous);
    /**
     * Check an object against the currently active WELMEC execution domain.
     * @param settings Non-NULL session.
     * @param target Object to check; NULL is rejected.
     * @return Zero when no scope is active or classification matches; otherwise READ_WRITE_DENIED.
     * @note Does not change scope; an invalid classification fails closed while a scope is active.
     */
    int svr_checkObjectScope(dlmsSettings *settings, gxObject *target);

    /* Run only background objects classified in scope. Resets next to UINT32_MAX
     * and returns the selected group's next EPOCH execution time in next.
     * Does not handle connection inactivity. Nested script actions and writes
     * are confined to the selected scope before application callbacks.
     * Use either svr_run or the selected runs, not both for the same tick. */
    /**
     * Run autonomous work only for one classified execution domain.
     * @param settings Initialized server with application-provided object classification.
     * @param time Current epoch time in seconds.
     * @param scope GX_SCOPE_LEGALLY_RELEVANT or GX_SCOPE_NON_RELEVANT.
     * @param next Receives the selected group's next epoch deadline, initially reset to the maximum uint32_t value.
     * @return Zero on success, INVALID_PARAMETER for invalid arguments/scope, READ_WRITE_DENIED
     * when nested dispatch tries to change an active scope, or an object/action error.
     * @note Restores the previous scope on return. Nested actions and writes are checked before
     * application callbacks. No inactivity maintenance is performed; call svr_handleInactivityTimeout
     * once using the minimum selected deadline. Use selected runs or svr_run for a tick, not both.
     */
    int svr_runSelected(
        dlmsServerSettings *settings,
        uint32_t time,
        GX_OBJECT_SCOPE scope,
        uint32_t *next);

    /* Call once after selected runs, passing the minimum of their deadlines.
     * Reduces next if connection maintenance is needed sooner. */
    /**
     * Apply connection inactivity maintenance after autonomous object runs.
     * @param settings Initialized server with configured HDLC/wrapper inactivity limits.
     * @param time Current epoch time in seconds, used to calculate the next deadline.
     * @param next Existing earliest epoch deadline; reduced if connection maintenance is due sooner.
     * @return Zero after maintenance.
     * @note Elapsed inactivity is measured using time_elapsed() in milliseconds. A timed-out
     * connection can be reset and synchronous disconnection callbacks can run. No transport is closed.
     */
    int svr_handleInactivityTimeout(
        dlmsServerSettings *settings,
        uint32_t time,
        uint32_t *next);
#endif /*DLMS_WELMEC */

#ifndef DLMS_IGNORE_REGISTER_MONITOR
    /**
     * @brief Samples a Register Monitor and executes threshold-crossing scripts.
     * @param settings Server context; the application serializes access to it and the objects.
     * @param object Configured monitor with equally sized thresholds, actions and lastValues.
     * @return Zero on success, or a read, configuration, numerical conversion or action error.
     * @note Call periodically under the meter lock. Reads and script actions are synchronous
     * internal operations and use the existing application callbacks; no transport is opened.
     * Only finite numerical samples are accepted. A failed action leaves that threshold's
     * last value unchanged so a later call can retry. Earlier successful actions are not
     * rolled back. Selector zero inhibits an action; other missing scripts/selectors fail.
     * The initial sample executes the matching upward/downward action. Equality executes
     * neither. WELMEC execution stays within the monitor's domain. No event/queue storage
     * is allocated; getters or scripts can allocate according to their normal contracts.
     * Persistence and physical acceptance remain the application's responsibility.
     */
    int svr_monitor(dlmsServerSettings *settings, gxRegisterMonitor *object);
    /*
   The server verifies that values of monitored objects don't cross the thresholds.
   Selected script is invoked if value is passed.
   */
    int svr_monitorAll(dlmsServerSettings *settings);
#endif /*DLMS_IGNORE_REGISTER_MONITOR */

#ifndef DLMS_IGNORE_LIMITER
    /**
     * @brief Samples a Limiter using its current normal or emergency threshold.
     * @param settings Server context; the application serializes access to it and the objects.
     * @param object Configured limiter and its measurement/action references.
     * @param now Current meter wall-clock time in Unix seconds, consistent with emergency dates.
     * @return Zero on success or a configuration, measurement or action error.
     * @note Call periodically under the meter lock. Emergency membership and thresholdActive
     * are refreshed before comparing the sample; the emergency interval is [start, end).
     * The first sample establishes an idle baseline without operating a load. Later sustained
     * crossings execute the configured script once after the minimum duration. Failed actions
     * remain pending for retry. A backward clock correction restarts the pending timer;
     * equality interrupts the measured duration. Selector zero inhibits an action.
     * Read/action callbacks are synchronous internal operations in the limiter's WELMEC
     * domain. No event/queue storage is allocated; getters or scripts may allocate.
     * Restart persistence and physical switching are provided by the application.
     */
    int svr_limiter(dlmsServerSettings *settings, gxLimiter *object, uint32_t now);
    /*
   The server verifies that values of monitored objects don't cross the thresholds.
   Selected script is invoked if value is passed.
   */
    int svr_limiterAll(dlmsServerSettings *settings, uint32_t now);
#endif /*DLMS_IGNORE_LIMITER */

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /**
    * Update short names.
    */
    int svr_updateShortNames(
        dlmsServerSettings *settings,
        unsigned char force);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#if !defined(DLMS_IGNORE_ACTIVITY_CALENDAR) && !defined(DLMS_IGNORE_OBJECT_POINTERS)
    int svr_handleActivityCalendar(
        dlmsServerSettings *settings,
        gxActivityCalendar *object,
        uint32_t time,
        uint32_t *next);
#endif /*!defined(DLMS_IGNORE_ACTIVITY_CALENDAR) && !defined(DLMS_IGNORE_OBJECT_POINTERS) */

#ifndef DLMS_IGNORE_SERIALIZER
    /*Check is client changing the settings with action. */
    /*This can be used to check is meter data changed. */
    /*Return value is saved atribute index or zero if nothing hasn't change. */
    uint32_t svr_isChangedWithAction(DLMS_OBJECT_TYPE objectType, unsigned char methodIndex);
#endif /*DLMS_IGNORE_SERIALIZER */

#ifdef __cplusplus
}
#endif
#endif /*DLMS_IGNORE_SERVER */
#endif /*SERVER_H */
