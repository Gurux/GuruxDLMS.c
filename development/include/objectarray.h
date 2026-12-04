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

#ifndef OBJECTARRAY_H
#define OBJECTARRAY_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxignore.h"
#include "gxobjects.h"

/**
 * Owned object-pointer-table growth increment in elements.
 */
#define OBJECT_ARRAY_CAPACITY 10

    /*Initialize variantArray. */
    /**
     * Initialize empty object-array metadata without allocating.
     * @param arr Array to initialize; release existing owned storage first.
     */
    void oa_init(
        objectArray *arr);

    /*Attach objects to objectArray. */
    /**
     * Attach a caller-owned table of object pointers.
     * @param arr Destination metadata; release existing owned storage first.
     * @param item Pointer table that remains valid while attached.
     * @param count Both initial size and capacity in elements, below 0x8000.
     */
    void oa_attach(
        objectArray *arr,
        gxObject **item,
        uint16_t count);

    /*Verify that all objects are called init2. This is used for developing purposes. */
    /**
     * Check that each referenced object has a nonzero object type.
     * @param arr Initialized array containing non-NULL object pointers.
     * @return Zero if all entries are initialized, or INVALID_PARAMETER for a zero object type.
     * @note Desktop builds can print the preceding object's logical name on failure.
     */
    int oa_verify(
        objectArray *arr);

    /**
     * Test the caller-owned pointer-table flag.
     * @param arr Initialized array.
     * @return Nonzero when attached.
     */
    char oa_isAttached(objectArray *arr);

    /**
     * Read capacity with the attachment flag removed.
     * @param arr Initialized array.
     * @return Capacity in object pointers.
     */
    uint16_t oa_getCapacity(objectArray *arr);

    /*Allocate new size for the array in bytes. */
    /**
     * Request pointer-table capacity without changing logical size.
     * @param arr Initialized array; requested capacity must retain space for all valid entries.
     * @param capacity Requested number of object pointers, below 0x8000.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY.
     * @note Attached and no-malloc arrays cannot grow.
     */
    int oa_capacity(
        objectArray *arr,
        const uint16_t capacity);

#ifndef DLMS_IGNORE_MALLOC
    /*Push new data to the variantArray. */
    /**
     * Append an object pointer without copying the object.
     * @param arr Initialized array.
     * @param item Object pointer, retained until removed or cleared.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY if capacity cannot grow.
     */
    int oa_push(
        objectArray *arr,
        gxObject *item);
#endif /*DLMS_IGNORE_MALLOC */

    /*Copy content of object array. */
    void oa_copy(
        objectArray *target,
        objectArray *source);

    /*Move content of object array. */
    void oa_move(
        objectArray *target,
        objectArray *source);

    /*Clear object array. Clear will free objects as well. */
    /**
     * Clear and release a selected range of objects, truncating size to index.
     * @param arr Initialized array whose selected objects can be cleared and, in malloc builds, freed.
     * @param index First element to clear, at most size.
     * @param count Number of elements; index plus count must not exceed size.
     * @note The pointer table is retained. In no-malloc builds object contents are cleared without freeing objects.
     */
    void oa_clear2(
        objectArray *arr,
        uint16_t index,
        uint16_t count);

    /*Clear object array. Clear will free objects as well. */
    /**
     * Reset the array, clearing each object's contents in malloc builds.
     * @param arr Initialized array containing non-NULL objects.
     * @param releaseObjects Nonzero also frees each object structure in malloc builds.
     * @note An owned pointer table is freed; an attached table is retained. No-malloc builds
     * only reset array size and do not clear objects. Use oa_empty for a borrowed view.
     */
    void oa_clear(
        objectArray *arr,
        unsigned char releaseObjects);

    /*Empty object array. Empty do not free objects. */
    /**
     * Discard the object list without clearing or freeing referenced objects.
     * @param arr Initialized array.
     * @note Frees an owned pointer table in malloc builds; attached tables are retained.
     * Logical size and any sequential position are reset to zero.
     */
    void oa_empty(
        objectArray *arr);

    /*Get item from object array by index. */
    /**
     * Read an object pointer without transferring ownership or changing position.
     * @param arr Initialized array.
     * @param index Zero-based index below size.
     * @param item Receives the borrowed pointer.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for invalid index.
     */
    int oa_getByIndex(
        const objectArray *arr,
        uint16_t index,
        gxObject **item);

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /*Find object using Short Name. */
    /**
     * Find the first object with an exact short-name match.
     * @param objects Initialized array.
     * @param sn Short name to find.
     * @param object Receives a borrowed pointer, or NULL if no match exists.
     * @return Zero even when absent; otherwise an array-access error.
     */
    int oa_findBySN(
        objectArray *objects,
        uint16_t sn,
        gxObject **object);
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

    /*Find object using Logical Name. */
    /**
     * Find the first object matching a six-byte logical name and optional type.
     * @param objects Initialized array.
     * @param type Required object type, or DLMS_OBJECT_TYPE_NONE for any type.
     * @param ln Readable six-byte logical name.
     * @param object Receives a borrowed pointer, or NULL when absent or ln is NULL.
     * @return Zero even when absent, INVALID_PARAMETER for NULL ln, or an array-access error.
     */
    int oa_findByLN(
        objectArray *objects,
        DLMS_OBJECT_TYPE type,
        const unsigned char *ln,
        gxObject **object);

    /*Get object by object type. */
    int oa_getObjects(
        objectArray *src,
        DLMS_OBJECT_TYPE type,
        objectArray *objects);

    /*Get object by array of object type. */
    int oa_getObjects2(
        objectArray *src,
        DLMS_OBJECT_TYPE *types,
        unsigned char typeCount,
        objectArray *objects);

/**
 * Attach the complete actual object-pointer array V to X, using all entries as valid.
 * V must be an array rather than a pointer and must outlive the attached array view.
 */
#define OA_ATTACH(X, V) oa_attach(&X, (gxObject **)V, sizeof(V) / sizeof(V[0]))
#ifdef __cplusplus
}
#endif

#endif /*OBJECTARRAY_H */
