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
