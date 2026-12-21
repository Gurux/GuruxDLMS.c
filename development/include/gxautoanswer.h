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

/** @file gxautoanswer.h
 * @brief COSEM gxAutoAnswer declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXAUTOANSWER_H
#define GURUX_COSEM_GXAUTOANSWER_H

#ifndef DLMS_IGNORE_AUTO_ANSWER
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAutoAnswer
    */
    /**
     * @brief Auto answer.
     *
     * This object controls how a meter answers incoming modem calls. It can share a telephone line by
     * limiting answering times, accepted calls and ring counts.
     *
     * Source: Gurux.Documenter/pages/Auto.answer.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Mode: Selects how incoming calls are handled, including dedicated or shared line operation
     * and limits based on calls or successful sessions.
     *
     * 3. Listening window: Lists the start and end times of periods in which the meter can answer.
     * Date patterns can make the periods repeat.
     *
     * 4. Status: Shows whether answering is active, inactive or locked for the current window. The
     * next listening window can enable answering again.
     *
     * 5. Number of calls: Sets the call limit used by shared line modes. Zero means there is no limit.
     *
     * 6. Number of rings: Sets separate ring counts for answering inside and outside the listening
     * window. A zero count disables answering for that case.
     *
     * 7. Allowed callers: Lists caller numbers accepted for normal calls or wake-up requests. Caller
     * identification support is required.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-6; version 1: attributes 1-6; version 2: attributes 1-7). Use the version-specific
     * descriptions above when an attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
         * Attribute 6: Sets separate ring counts for answering inside and outside the listening window. A
         * zero count disables answering for that case.
         */
        unsigned char numberOfRingsInListeningWindow;
        /**
         * Attribute 6: Sets separate ring counts for answering inside and outside the listening window. A
         * zero count disables answering for that case.
         */
        unsigned char numberOfRingsOutListeningWindow;
        /**
         * Attribute 2: Selects how incoming calls are handled, including dedicated or shared line
         * operation and limits based on calls or successful sessions.
         */
        DLMS_AUTO_ANSWER_MODE mode;
        /**
         * Attribute 3: Lists the start and end times of periods in which the meter can answer. Date
         * patterns can make the periods repeat.
         */
        gxArray listeningWindow;
        /**
         * Attribute 4: Shows whether answering is active, inactive or locked for the current window. The
         * next listening window can enable answering again.
         */
        DLMS_AUTO_ANSWER_STATUS status;
        /**
         * Attribute 5: Sets the call limit used by shared line modes. Zero means there is no limit.
         */
        unsigned char numberOfCalls;
#if DLMS_AUTO_ANSWER_VERSION >= 2
        /** COSEM attribute 7, version 2 and later. The object owns the value. With DLMS_IGNORE_MALLOC attach caller storage before decoding. */
        dlmsVARIANT allowedCallers;
#endif
    } gxAutoAnswer;

#endif /*DLMS_IGNORE_AUTO_ANSWER */

#endif /* GURUX_COSEM_GXAUTOANSWER_H */
