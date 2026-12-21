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

#ifndef SERVER_EVENTS_H
#define SERVER_EVENTS_H

#include "gxignore.h"
#if !defined(DLMS_IGNORE_SERVER) || (defined(DLMS_DEBUG) || defined(DLMS_NOTIFY_AUTHENTICATION_ERROR))
#include "dlmssettings.h"
#include "bytebuffer.h"

#ifdef __cplusplus
extern "C"
{
#endif
#ifndef DLMS_IGNORE_SERVER
#ifdef DLMS_WELMEC
    typedef enum
    {
        GX_SCOPE_LEGALLY_RELEVANT = 1,
        GX_SCOPE_NON_RELEVANT = 2
    } GX_OBJECT_SCOPE;

    /* Application-owned classification, e.g. from a protected constant table.
     * Return one of the two scopes. Other values exclude the object from both
     * selected runs and reject autonomous dispatch. Scoped script actions and
     * writes are checked before application callbacks. */
    /**
     * Classify an object for selected background execution and nested dispatch.
     * @param settings Session performing the classification; its authentication is not changed for background work.
     * @param object Borrowed object to classify from trusted application configuration.
     * @return GX_SCOPE_LEGALLY_RELEVANT or GX_SCOPE_NON_RELEVANT. Any other value excludes the
     * object from selected runs and denies scoped dispatch.
     * @note Classification is application-owned, for example a protected constant table. It must not
     * be inferred from client-controlled attributes. Scoped action/write checks precede application callbacks.
     */
    extern GX_OBJECT_SCOPE svr_getObjectScope(
        dlmsSettings *settings,
        gxObject *object);
#endif /*DLMS_WELMEC */

    /**
  * Check is data sent to this server.
  *
  * @param serverAddress
  *            Server address.
  * @param clientAddress
  *            Client address.
  * @return True, if data is sent to this server.
  */
    extern unsigned char svr_isTarget(
        dlmsSettings *settings,
        uint32_t serverAddress,
        uint32_t clientAddress);

    /**
    * Get attribute access level.
    * Return legacy access modes for versions 1/2 and DLMS_ACCESS_MODE3 flags for version 3.
    */
    extern DLMS_ATTRIBUTE_ACCESS svr_getAttributeAccess(
        dlmsSettings *settings,
        gxObject *obj,
        unsigned char index);

    /**
    * Get method access level.
    */
    extern DLMS_METHOD_ACCESS_MODE svr_getMethodAccess(
        dlmsSettings *settings,
        gxObject *obj,
        unsigned char index);

#ifdef DLMS_USE_ACCESS_SELECTOR
    /**
    * Get access selectors.
    */
    extern int svr_getAccessSelector(
        dlmsSettings *settings,
        gxObject *obj,
        unsigned char index,
        gxByteBuffer *data);
#endif /*DLMS_USE_ACCESS_SELECTOR */

    /**
    * called when client makes connection to the server.
    */
    extern int svr_connected(
        dlmsServerSettings *settings);

    /**
        * Client has try to made invalid connection. Password is incorrect.
        *
        * @param connectionInfo
        *            Connection information.
        */
    extern int svr_invalidConnection(
        dlmsServerSettings *settings);

    /**
    * called when client clses connection to the server.
    */
    extern int svr_disconnected(
        dlmsServerSettings *settings);

    extern void svr_preGet(
        dlmsSettings *settings,
        gxValueEventCollection *args);

    extern void svr_postGet(
        dlmsSettings *settings,
        gxValueEventCollection *args);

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
        * Read selected item(s).
        *
        * @param args
        *            Handled read requests.
        */
    extern void svr_preRead(
        dlmsSettings *settings,
        gxValueEventCollection *args);

    /**
        * Write selected item(s).
        *
        * @param args
        *            Handled write requests.
        */
    /**
     * Application hook before a write is performed by the built-in setter.
     * @param settings Session performing the operation.
     * @param args Borrowed event collection, valid only during the callback; do not free its events.
     * For each event, target/index select the attribute and value carries the write argument.
     * @note Set handled to nonzero when the application performs the write, or error to reject it.
     * The internal flag identifies server-initiated work and is propagated through nested scripts;
     * it does not exempt image checks or other application policy. With DLMS_WELMEC active,
     * scoped script targets are checked before this callback. Calls are synchronous.
     */
    extern void svr_preWrite(
        dlmsSettings *settings,
        gxValueEventCollection *args);

    /**
         * Action is occurred.
         *
         * @param args
         *            Handled action requests.
         */
    /**
     * Application hook before a COSEM method is dispatched.
     * @param settings Session performing the operation; server scheduling preserves its authentication state.
     * @param args Borrowed events, valid only during the callback. target/index select the method,
     * parameters carries its argument, and value can carry the result.
     * @note Set handled when the application performs the action, or error to reject it. Do not retain
     * or free the collection/events. Use internal to distinguish autonomous origin, without treating it
     * as blanket authorization. Script actions inherit the original internal flag and start unhandled;
     * WELMEC domain checks precede callbacks for scoped targets. Calls are synchronous.
     */
    extern void svr_preAction(
        dlmsSettings *settings,
        gxValueEventCollection *args);

    /**
    * Read selected item(s).
    *
    * @param args
    *            Handled read requests.
    */
    extern void svr_postRead(
        dlmsSettings *settings,
        gxValueEventCollection *args);

    /**
    * Write selected item(s).
    *
    * @param args
    *            Handled write requests.
    */
    extern void svr_postWrite(
        dlmsSettings *settings,
        gxValueEventCollection *args);

    /**
    * Action is occurred.
    *
    * @param args
    *            Handled action requests.
    */
    extern void svr_postAction(
        dlmsSettings *settings,
        gxValueEventCollection *args);

    /**
        * Check whether the authentication and password are correct.
        *
        * @param authentication
        *            Authentication level.
        * @param password
        *            Password.
        * @return Source diagnostic.
        */
    extern DLMS_SOURCE_DIAGNOSTIC svr_validateAuthentication(
        dlmsServerSettings *settings,
        DLMS_AUTHENTICATION authentication,
        gxByteBuffer *password);

    /**
         * Find object.
         *
         * @param objectType
         *            Object type.
         * @param sn
         *            Short Name. In Logical name referencing this is not used.
         * @param ln
         *            Logical Name. In Short Name referencing this is not used.
         * @return Found object or NULL if object is not found.
         */
    extern int svr_findObject(
        dlmsSettings *settings,
        DLMS_OBJECT_TYPE objectType,
        int sn,
        unsigned char *ln,
        gxValueEventArg *e);

    /**
    * This is reserved for future use.
    *
    * @param args
    *            Handled data type requests.
    */
    extern void svr_getDataType(
        dlmsSettings *settings,
        gxValueEventCollection *args);
#endif /*DLMS_IGNORE_SERVER */
#ifdef DLMS_DEBUG
    /**
    * Trace that can be used in debugging.
    *
    * str: Method info.
    * Data: optional data.
    */
    extern void svr_trace(
        const char *str,
        const char *data);
#endif /*DLMS_DEBUG */

    /*Server uses notify trace if DLMS_DEBUG is defined. */
    void svr_notifyTrace(const char *str, int32_t err);

    /*Server uses notify trace if DLMS_DEBUG is defined. */
    void svr_notifyTrace2(const char *str, const short ot, const unsigned char *ln, int32_t err);

    /*Server uses notify trace if DLMS_DEBUG is defined. */
    void svr_notifyTrace3(const char *str, const char *value);

    /*Server uses notify trace if DLMS_DEBUG is defined. */
    void svr_notifyTrace4(const char *str, gxByteBuffer *value);

    /*Server uses notify trace if DLMS_DEBUG is defined. */
    void svr_notifyTrace5(const char *str, const unsigned char *value, uint16_t length);

#ifdef DLMS_INVOCATION_COUNTER_VALIDATOR
    /*Some DLMS sub standard define that invocation counter must between given range. */
    /*Returns zero if the invocation counter is accepted. */
    extern unsigned char svr_validateInvocationCounter(
        dlmsSettings *settings,
        uint32_t value);

    /* Code example:
    unsigned char svr_validateInvocationCounter(dlmsSettings* settings, uint32_t value)
    {
        if (value < *settings->expectedInvocationCounter - 3 &&
            value > *settings->expectedInvocationCounter + 3) {
            // If the IC value is out of the expected range
            return 1;
        }
        *settings->expectedInvocationCounter = value + 1;
        return 0;
    }
    */
#endif /*DLMS_INVOCATION_COUNTER_VALIDATOR */

#ifdef DLMS_NOTIFY_AUTHENTICATION_ERROR
    /*Meter notifies from the authentication error. */
    extern void svr_authenticationError();
#endif /*DLMS_NOTIFY_AUTHENTICATION_ERROR */

#ifdef DLMS_WRITE_MULTIPLE_DATABLOCKS
    /*The client is writing a value that does not fit into a single PDU, so the meter
    must temporarily store it in flash or RAM before updating the corresponding COSEM object.
    DLMS_ERROR_CODE_FALSE is returned if value is already updated.
    svr_preWrite and svr_postWrite are not called when custom write is used.
    */
    extern int svr_storePartialPDU(
        dlmsSettings *settings,
        gxObject *obj,
        unsigned char index,
        gxByteBuffer *value);

    /*Partical PDU is removed when the first PDU is received.*/
    extern int svr_clearPartialPDU(
        dlmsSettings *settings,
        gxObject *obj,
        unsigned char index);

    /*Server asks the complete data after all PDUs are received. This value is updated.
    DLMS_ERROR_CODE_FALSE is returned if value is already updated.
    */
    extern int svr_getCompletePDU(
        dlmsSettings *settings,
        gxObject *obj,
        unsigned char index,
        gxByteBuffer *value);
#endif /*DLMS_WRITE_MULTIPLE_DATABLOCKS */

/*Meter is receiving custom PDU as defined e.g. Spain DLMS sub standard.*/
#ifdef DLMS_CUSTOM_PDU
    extern int svr_isCustomCommand(
        dlmsSettings *settings,
        unsigned char cmd,
        gxByteBuffer *data);

    extern int svr_handleCustomPDU(
        dlmsSettings *settings,
        unsigned char cmd,
        gxByteBuffer *data);
#endif /*DLMS_CUSTOM_PDU */

#ifdef __cplusplus
}
#endif
#endif /*!defined(DLMS_IGNORE_SERVER) && (defined(DLMS_DEBUG) || defined(DLMS_NOTIFY_AUTHENTICATION_ERROR)) */
#endif /*SERVER_EVENTS_H */
