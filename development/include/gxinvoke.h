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

/**
 * @file gxinvoke.h
 * @brief Public entry points for COSEM action invocation and compact-data capture.
 */

#ifndef COSEM_INVOKE_H
#define COSEM_INVOKE_H

#ifdef __cplusplus
extern "C"
{
#endif
#include "gxignore.h"
#ifndef DLMS_IGNORE_SERVER

#include "gxobjects.h"
#include "dlmssettings.h"

    /**
     * @brief Dispatches a COSEM action using the target object class and method index.
     * @param settings Server context supplying object lookup, buffers and security settings.
     * @param e Action event containing target, one-based method index and parameters;
     *          value receives the action result when one is returned.
     *          Normal malloc builds use decoded variants; static and exact builds
     *          receive AXDR parameters in parameters.byteArr. Application I/O is
     *          supplied by the existing pre-action callback when required.
     * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
     * @see gxObject and the target COSEM class for action argument descriptions.
     */
    int cosem_invoke(
        dlmsServerSettings *settings,
        gxValueEventArg *e);

#ifndef DLMS_IGNORE_DISCONNECT_CONTROL
    /**
     * @brief Origin and operation of a disconnect-controller state transition.
     * @note These are local API values, not COSEM method or attribute identifiers.
     */
    typedef enum
    {
        /** Remote method 1; transitions b/c. */
        GX_DISCONNECT_CONTROL_REMOTE_DISCONNECT = 0,
        /** Remote method 2; transitions a/d/i, depending on control mode. */
        GX_DISCONNECT_CONTROL_REMOTE_RECONNECT,
        /** Physical manual disconnection; transition f. */
        GX_DISCONNECT_CONTROL_MANUAL_DISCONNECT,
        /** Physical manual reconnection; transition e. */
        GX_DISCONNECT_CONTROL_MANUAL_RECONNECT,
        /** Local automation disconnection; transition g. */
        GX_DISCONNECT_CONTROL_LOCAL_DISCONNECT,
        /** Local automation reconnection; transition h. */
        GX_DISCONNECT_CONTROL_LOCAL_RECONNECT
    } GX_DISCONNECT_CONTROL_TRIGGER;

    /**
     * @brief Calculates the next logical disconnect-controller state without I/O.
     * @param object Controller with version 0/mode 0-6 or version 1/mode 0-7.
     * @param trigger Remote, manual or local operation to evaluate.
     * @param nextControlState Receives the resulting logical state on success.
     * @param nextOutputState Receives 1 only for the connected state, otherwise 0.
     * @return Zero on success, including an ignored transition disabled by the
     * control mode; INVALID_PARAMETER for null pointers, invalid trigger, state,
     * mode or version. Output arguments are unchanged on error.
     * @note No allocation, callbacks, locking or blocking. The object is not changed;
     * output arguments must not alias its fields. The caller synchronizes access.
     * Mode 0 always selects connected. Manual/local reconnection is permitted only
     * from ready-for-reconnection; it never overrides remote disconnection.
     * Applications can calculate the desired state in svr_preAction, ask the
     * hardware/storage provider to accept it, then publish the state and set the
     * action handled. A successful calculation does not establish physical output
     * or durable storage. Authorization remains the caller's responsibility.
     */
    int cosem_getNextDisconnectControlState(
        const gxDisconnectControl *object,
        GX_DISCONNECT_CONTROL_TRIGGER trigger,
        DLMS_CONTROL_STATE *nextControlState,
        unsigned char *nextOutputState);

    /** @copydoc cosem_getNextDisconnectControlState
     * @deprecated Use cosem_getNextDisconnectControlState.
     */
    int cosem_getDisconnectControlState(
        const gxDisconnectControl *object,
        GX_DISCONNECT_CONTROL_TRIGGER trigger,
        DLMS_CONTROL_STATE *nextControlState,
        unsigned char *nextOutputState);
#endif /*DLMS_IGNORE_DISCONNECT_CONTROL */


#ifndef DLMS_IGNORE_ARBITRATOR
    /**
     * @brief Applies an Arbitrator request/reset and executes its selected script.
     * @param settings Server object lookup and execution context.
     * @param event Target Arbitrator, method 1/request or 2/reset and arguments.
     * Static/exact builds use AXDR arguments; ordinary malloc builds use variants.
     * @return Zero on success (including a tie or no positive request), otherwise
     * a DLMS_ERROR_CODE. Invalid arguments/configuration do not change state.
     * @note Request actors and lastOutcome are one-based. Only permitted request
     * bits are stored. Weights are summed in 32 bits for at most 255 actors and
     * 255 actions; tied or zero totals leave lastOutcome unchanged. Reset preserves
     * bit-string lengths and clears permissions, requests, weights and outcome.
     * The selected script inherits event.internal; this function never grants
     * internal trust to a client. WELMEC execution scope is restored on return.
     * Script failure retains the new requests and prior lastOutcome, allowing a
     * repeated request to retry. Earlier script effects are not rolled back.
     * Selector zero is an inhibiting null action. Callbacks run synchronously;
     * they supply physical I/O/persistence and may block according to application
     * policy. No allocation is used for arbitration or its callback collection.
     * Caller serializes access and performs ordinary client authorization.
     */
    int cosem_invokeArbitrator(dlmsServerSettings *settings, gxValueEventArg *event);

    /**
     * @brief Applies Arbitrator operations to the logical reference model only.
     * @param object Configured Arbitrator instance.
     * @param index Method 1/request or 2/reset.
     * @param value Method arguments, encoded as for cosem_invokeArbitrator.
     * @return Zero on success or a DLMS_ERROR_CODE. No script or I/O is executed;
     * a unique result updates the logical lastOutcome only.
     * @deprecated Use cosem_invokeArbitrator for server actions so the selected
     * script is executed before lastOutcome is published.
     * @note This compatibility entry point is synchronous, does not allocate,
     * and requires caller synchronization. It does not establish physical output.
     */
    int invoke_Arbitrator(gxArbitrator *object, unsigned char index, dlmsVARIANT *value);
#endif /*DLMS_IGNORE_ARBITRATOR */

#ifndef DLMS_IGNORE_COMPACT_DATA
    /*
    * Copies the values of the objects to capture into the buffer by reading
    * capture objects.
    */
    /**
     * @brief Reads the configured capture objects into a compact-data buffer.
     * @param settings DLMS context used to read the selected object attributes.
     * @param object Compact-data instance containing the capture list and output buffer.
     * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
     * @note Calls preGet first; an application can set handled and supply its
     * own complete capture in both allocation modes. Unhandled captures sample
     * each source through preRead/postRead. postGet runs only after success,
     * including application-handled capture. Events are borrowed and temporary.
     * Errors abort capture; default capture discards partial compact output.
     * This is synchronous and performs no transport I/O. The caller serializes
     * access with the meter lock; callbacks must not retain event pointers.
     * @see gxCompactData
     */
    int cosem_captureCompactData(
        dlmsSettings *settings,
        gxCompactData *object);
#endif /*DLMS_IGNORE_COMPACT_DATA */

#ifndef DLMS_IGNORE_SCRIPT_TABLE
    /**
     * @brief Executes a script selected from a Script table object.
     * @param settings Server context used to resolve and execute the script actions.
     * @param e Action event: target is the Script table, index is 1, and parameters
     *          contains the unsigned 16-bit script selector.
     * @return Zero on success, or a DLMS_ERROR_CODE value on failure.
     * @note Each action receives its own copied arguments and starts unhandled. The internal
     * origin flag is inherited, so a client-started script does not acquire scheduler trust.
     * In WELMEC builds the script domain is entered before execution, nested write/action
     * targets are checked before application callbacks, and the previous scope is restored.
     * Application callbacks execute synchronously; do not retain their temporary event objects.
     * Earlier actions are not rolled back if a later action fails.
     * @see gxScriptTable
     */
    int invoke_ScriptTable(
        dlmsServerSettings *settings,
        gxValueEventArg *e);
#endif /*DLMS_IGNORE_SCRIPT_TABLE */

#ifdef __cplusplus
}
#endif
#endif /*DLMS_IGNORE_SERVER */

#endif /*COSEM_INVOKE_H */
