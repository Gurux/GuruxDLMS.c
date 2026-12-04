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

#ifndef VALUE_EVENT_ARG_H
#define VALUE_EVENT_ARG_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#include "gxobjects.h"
#include "errorcodes.h"

/* Capability marker: gxValueEventArg exposes trusted server invocation origin. */
#define GX_DLMS_INTERNAL_INVOCATION 1

    /**
     * One synchronous attribute or method event, initialized with ve_init and cleared with ve_clear.
     * Target is a borrowed COSEM object. value and parameters follow variant ownership rules;
     * application callbacks must not retain temporary event pointers. The internal member records
     * trusted autonomous origin and is inherited by script descendants, independently of action and
     * authentication; it does not authorize bypassing application policy.
     */
    typedef struct
    {
        /**
        * CGXDLMSVariant value.
        */
        dlmsVARIANT value;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /**
        * Data type of the value.
        */
        DLMS_DATA_TYPE dataType;
#endif /*!defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES) */
        /**
        * Is request handled.
        */
        unsigned char handled;
        /**
        * Target DLMS object
        */
        gxObject *target;

        /**
        * Attribute index.
        */
        unsigned char index;
        /**
        * Data index.
        */
        uint16_t dataIndex;
        /**
        * Optional selector.
        */
        unsigned char selector;
        /**
        * Optional parameters. In no-malloc GET callbacks, selective access is
        * supplied as an encoded OCTET_STRING byte-buffer view. This borrowed
        * view is valid only for the synchronous callback/getter dispatch;
        * applications must not retain or free the view or its backing bytes.
        */
        dlmsVARIANT parameters;
        /**
         * Occurred error.
         */
        DLMS_ERROR_CODE error;
        /**
        * Is action. This is reserved for internal use.
        */
        unsigned char action;

        /**
        * Nonzero only for server-initiated work (for example svr_run) and its
        * nested script actions/writes. Client requests initialize this to zero.
        * This is invocation origin, not permission to skip application policy
        * such as image verification. Do not infer this from action or session
        * authentication. All library/application units must use the same header.
        */
        unsigned char internal;

        /**
        * Is value added as byte array.
        */
        unsigned char byteArray;

        /**
        * Is value max PDU size skipped.
        */
        unsigned char skipMaxPduSize;

        /**
        *  Transaction begin index.
        */
        uint32_t transactionStartIndex;
        /**
        *  Transaction end index.
        */
        uint32_t transactionEndIndex;
        /*It this transaction. */
        uint16_t transaction;
    } gxValueEventArg;

    /**
    * Initialize value event arg.
    */
    void ve_init(
        gxValueEventArg *ve);

    /**
    * Clear an initialized value event argument for reuse.
    * @param ve Caller-owned argument previously initialized with ve_init.
    * Releases owned value and parameter storage. Borrowed BYREF storage is
    * neither freed nor modified; both references are detached and their types
    * become DLMS_DATA_TYPE_NONE. The argument itself remains caller-owned.
    * Does not perform transport I/O. Serialize access to the same argument;
    * allocation cleanup is not intended for interrupt context.
    */
    void ve_clear(
        gxValueEventArg *ve);

    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxValueEventArg *data;
#else
    gxValueEventArg **data;
#endif /*DLMS_IGNORE_MALLOC */
        unsigned char capacity;
        unsigned char size;
        unsigned char position;
    } gxValueEventCollection;

    /*Initialize value event collection. */
    void vec_init(
        gxValueEventCollection *arr);

#ifdef DLMS_IGNORE_MALLOC
    /*Attach value event collection. */
    void vec_attach(
        gxValueEventCollection *arr,
        gxValueEventArg *value,
        unsigned char count,
        unsigned char capacity);
#endif /*DLMS_IGNORE_MALLOC */
    /*
    * Is static buffer used.
    */
    char vec_isAttached(
        gxValueEventCollection *arr);

    /*Value event collection capacity. */
    unsigned char vec_getCapacity(
        gxValueEventCollection *arr);

    /*Allocate new size for the value event collection. */
    int vec_capacity(gxValueEventCollection *arr, unsigned char capacity);

#ifndef DLMS_IGNORE_MALLOC
    /*Push new data to the value event collection. */
    int vec_push(
        gxValueEventCollection *arr,
        gxValueEventArg *item);
#endif /*DLMS_IGNORE_MALLOC */

    /*empty array, but items are not free. */
    void vec_empty(
        gxValueEventCollection *arr);

    /*Clear array. All items are automatically free. */
    void vec_clear(
        gxValueEventCollection *arr);

    int vec_getByIndex(
        gxValueEventCollection *arr,
        int index,
        gxValueEventArg **value);

#ifdef __cplusplus
}
#endif

#endif /*VALUE_EVENT_ARG_H */
