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

#ifndef MESSAGE_H
#define MESSAGE_H

#include "gxignore.h"
#include "bytebuffer.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * Initial pointer-table capacity and growth increment, measured in message buffers.
 */
#define MESSAGE_CAPACITY 2

    /**
     * List of frame-buffer pointers; size and capacity count buffers, not bytes.
     * Use mes_init for heap ownership or mes_attach for caller-owned tables, then mes_clear.
     * In malloc builds an unattached list owns each buffer structure and its data.
     * No-malloc lists require preinitialized buffers in every capacity slot.
     * Access to the same list and its buffers must be synchronized by the caller.
     */
    typedef struct
    {
        gxByteBuffer **data;
        unsigned char capacity;
        unsigned char size;
#ifndef DLMS_IGNORE_MALLOC
        unsigned char attached;
#endif /*DLMS_IGNORE_MALLOC */
    } message;

#ifndef DLMS_IGNORE_MALLOC
    /*Initialize gxByteBuffer. */
    /**
     * Initialize a heap-backed message list and allocate its initial pointer table.
     * @param mes List to initialize; clear existing owned contents before reinitializing.
     * @note This void initializer does not report allocation failure; on failure data is NULL and capacity is zero.
     */
    void mes_init(message *mes);
    /*Push new message. */
    /**
     * Append a buffer pointer without copying the buffer.
     * @param mes Initialized list.
     * @param item Buffer pointer; an unattached list frees it and its data in mes_clear.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY if storage cannot grow.
     * @note On failure the list is unchanged and the caller retains item ownership.
     * An attached list retains caller ownership of its entries.
     */
    int mes_push(
        message *mes,
        gxByteBuffer *item);
#endif /*DLMS_IGNORE_MALLOC */

    /**
     * Initialize a list over a caller-owned pointer table.
     * @param mes Destination list; release existing owned contents first.
     * @param data Table of capacity entries, valid until the list is no longer used.
     * @param capacity Number of table entries; initial logical size is zero.
     * @note In no-malloc builds every table entry must point to an initialized buffer for mes_clear.
     */
    void mes_attach(message *mes, gxByteBuffer **data, unsigned char capacity);

    /*Clear message list. */
    /**
     * Reset the list and release its owned message buffers and pointer table.
     * @param mes Initialized list.
     * @note In malloc builds attached tables and buffers are untouched. In no-malloc builds,
     * all capacity buffers retain storage but their size and position are reset to zero.
     */
    void mes_clear(
        message *mes);

#ifdef __cplusplus
}
#endif
#endif /*MESSAGE_H */
