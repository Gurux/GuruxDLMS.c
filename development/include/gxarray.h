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

#ifndef GXARRAY_H
#define GXARRAY_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <string.h> /* memset */
#include "gxint.h"

/**
 * Pointer-table growth increment in elements for malloc-backed arrays.
 */
#define GXARRAY_CAPACITY 10

    /**
     * Element collection using a pointer table with malloc and inline elements without malloc.
     * Size and capacity count elements. The high bit of capacity marks attached storage.
     * Initialize with arr_init or arr_attach. Choose cleanup according to element ownership:
     * arr_clear frees pointers in malloc builds; arr_empty retains pointed-to objects.
     * Concurrent access to one instance requires external synchronization.
     */
    typedef struct
    {
#ifndef DLMS_IGNORE_MALLOC
        void **data;
#else
    void *data;
#endif /*DLMS_IGNORE_MALLOC */

        uint16_t capacity;
        uint16_t size;
#ifndef DLMS_IGNORE_MALLOC
        int position;
#endif /*DLMS_IGNORE_MALLOC */
    } gxArray;

    /*Initialize gxArray. */
    /**
     * Initialize an empty array without allocating storage.
     * @param arr Array to initialize; release existing owned storage first.
     */
    void arr_init(gxArray *arr);

    /**
     * Attach caller-owned storage without copying it.
     * @param arr Destination array; release existing owned storage first.
     * @param value Pointer table in malloc builds, contiguous element storage in no-malloc builds.
     * @param count Initial number of valid elements, at most capacity.
     * @param capacity Element capacity, below 0x8000; storage must remain valid while attached.
     */
    void arr_attach(
        gxArray *arr,
        void *value,
        uint16_t count,
        uint16_t capacity);
    /*
       * Is static buffer used.
       */
    /**
     * Test whether the array uses caller-owned storage.
     * @param arr Initialized array.
     * @return Nonzero when attached.
     */
    char arr_isAttached(
        gxArray *arr);

    /*Get maximum buffer size.*/
    /**
     * Read capacity with the attachment flag removed.
     * @param arr Initialized array.
     * @return Number of element slots, not bytes.
     */
    uint16_t arr_getCapacity(
        gxArray *arr);

    /*Allocate new size for the array in bytes. */
    /**
     * Set owned pointer-table capacity without changing logical size.
     * @param arr Initialized array; do not shrink below its valid element count.
     * @param capacity Nonnegative requested element count, below 0x8000.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY.
     * @note Attached and no-malloc arrays cannot grow. A zero request releases an owned table.
     */
    int arr_capacity(gxArray *arr, int capacity);

#ifndef DLMS_IGNORE_MALLOC
    /*Push new data to the gxArray. */
    /**
     * Append a pointer without copying the pointed-to object.
     * @param arr Initialized array.
     * @param item Pointer to append; arr_clear later frees it in malloc builds.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY if capacity cannot grow.
     */
    int arr_push(gxArray *arr, void *item);
#endif /*DLMS_IGNORE_MALLOC */

    /*Clear array. All items are automatically free. */
    /**
     * Release each stored pointer in malloc builds, then release an owned pointer table.
     * @param arr Initialized array whose entries may be passed to gxfree in malloc builds.
     * @note Attached pointer tables are retained, and their size is retained in malloc builds
     * although the entries have been freed. No-malloc builds only reset size.
     */
    void arr_clear(gxArray *arr);

    /*Empty array but is not free items. */
    /**
     * Discard the pointer table without releasing its pointed-to elements.
     * @param arr Initialized, heap-owned array in malloc builds; do not pass an attached table.
     * @note Malloc builds free the table and reset capacity, size and position.
     * No-malloc builds only reset size.
     */
    void arr_empty(
        gxArray *arr);

    /*Clear key value pair array. All items are automatically free. */
    /**
     * Release an array of heap-owned gxKey pairs, including each key and value.
     * @param arr Initialized array with an owned pointer table in malloc builds.
     * @note Do not use for gxKey2/gxKey3 or borrowed keys/values. No-malloc builds only reset size.
     */
    void arr_clearKeyValuePair(gxArray *arr);

    /*Clear string array. */
    /**
     * Release an array of heap-owned gxByteBuffer objects and their data.
     * @param arr Initialized array with an owned pointer table in malloc builds.
     * @note Entries must own their data; attached buffers must not be passed. No-malloc builds reset size.
     */
    void arr_clearStrings(gxArray *arr);

#ifndef DLMS_IGNORE_MALLOC
    /**
     * Read the next pointer and advance position only on success.
     * @param arr Initialized array.
     * @param value Receives the borrowed pointer.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY at end of data.
     */
    int arr_get(gxArray *arr, void **value);

    /**
     * Read an element without changing position.
     * @param arr Initialized array.
     * @param index Zero-based index below size.
     * @param value Receives a borrowed element pointer.
     * @return Zero on success, INVALID_PARAMETER for NULL array/output, or OUTOFMEMORY for invalid index.
     */
    int arr_getByIndex(
        gxArray *arr,
        uint16_t index,
        void **value);

    /**
     * Read an element with optional checking against logical size.
     * @param arr Initialized array.
     * @param index Zero-based index into initialized storage.
     * @param value Receives a borrowed element pointer.
     * @param checkSize Nonzero requires index below size; zero permits access up to capacity.
     * @return Zero on success, INVALID_PARAMETER for NULL array/output, or OUTOFMEMORY for invalid index.
     */
    int arr_getByIndex3(
        gxArray *arr,
        uint16_t index,
        void **value,
        unsigned char checkSize);

    /**
     * Remove one element and shift following elements toward the beginning.
     * @param arr Initialized array.
     * @param index Zero-based index below size.
     * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for invalid index.
     * @note Malloc builds do not free the removed object. No-malloc builds copy inline elements.
     * @param value Optional output for the removed pointer; ownership remains with the caller.
     */
    int arr_removeByIndex(
        gxArray *arr,
        uint16_t index,
        void **value);

    /*Swap two array items. */
    /**
     * Exchange two existing elements without changing size.
     * @param arr Initialized array.
     * @param index1 Valid zero-based index below size.
     * @param index2 Valid zero-based index below size.
     * @return Zero on success; callers must supply valid indices.
     */
    int arr_swap(gxArray *arr, uint16_t index1, uint16_t index2);
#else
/**
 * Read an element without changing position.
 * @param arr Initialized array.
 * @param index Zero-based index below size.
 * @param value Receives a borrowed element pointer.
 * @return Zero on success, INVALID_PARAMETER for NULL array/output, or OUTOFMEMORY for invalid index.
 * @param itemSize Inline element size in bytes.
 */
int arr_getByIndex(
    gxArray *arr,
    uint16_t index,
    void **value,
    uint16_t itemSize);

/**
 * Read an element with optional checking against logical size.
 * @param arr Initialized array.
 * @param index Zero-based index into initialized storage.
 * @param value Receives a borrowed element pointer.
 * @param checkSize Nonzero requires index below size; zero permits access up to capacity.
 * @return Zero on success, INVALID_PARAMETER for NULL array/output, or OUTOFMEMORY for invalid index.
 * @param itemSize Inline element size in bytes.
 */
int arr_getByIndex3(
    gxArray *arr,
    uint16_t index,
    void **value,
    uint16_t itemSize,
    unsigned char checkSize);

/**
 * Remove one element and shift following elements toward the beginning.
 * @param arr Initialized array.
 * @param index Zero-based index below size.
 * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY for invalid index.
 * @note Malloc builds do not free the removed object. No-malloc builds copy inline elements.
 * @param itemSize Inline element size in bytes.
 */
int arr_removeByIndex(
    gxArray *arr,
    uint16_t index,
    uint16_t itemSize);

/*Swap two array items. */
/**
 * Exchange two existing elements without changing size.
 * @param arr Initialized array.
 * @param index1 Valid zero-based index below size.
 * @param index2 Valid zero-based index below size.
 * @return Zero on success; callers must supply valid indices.
 * @param itemSize Inline element size in bytes.
 * @param tmp Scratch storage of at least itemSize bytes, separate from both elements.
 */
int arr_swap(
    gxArray *arr,
    uint16_t index1,
    uint16_t index2,
    uint16_t itemSize,
    void *tmp);

/*This method is used to access array where items are saved with pointer. */
/*Example: registerAssignment. */
/**
 * Read a pointer from a pointer table in no-malloc builds.
 * @param arr Initialized array containing pointer entries rather than inline objects.
 * @param index Zero-based index below size.
 * @param value Receives the borrowed pointer.
 * @return Zero, INVALID_PARAMETER for NULL array/output, or OUTOFMEMORY for invalid index.
 */
int arr_getByIndexRef(gxArray *arr, uint16_t index, void **value);

/**
 * Append a borrowed pointer to an attached pointer table in no-malloc builds.
 * @param arr Initialized array of pointer entries.
 * @param value Pointer stored without copying the object.
 * @return Zero on success or DLMS_ERROR_CODE_OUTOFMEMORY if full.
 */
int arr_setByIndexRef(gxArray *arr, void *value);

#endif /*DLMS_IGNORE_MALLOC */

    /**
     * Read an element through the build-independent array interface.
     * @param arr Initialized array.
     * @param index Zero-based index below size.
     * @param value Receives a borrowed element pointer.
     * @param itemSize Inline element size in bytes for no-malloc builds; ignored in malloc builds.
     * @return Zero on success or the underlying arr_getByIndex error.
     */
    int arr_getByIndex2(gxArray *arr, uint16_t index, void **value, uint16_t itemSize);
    /**
     * Read an element with build-independent optional size checking.
     * @param arr Initialized array.
     * @param index Zero-based index into initialized storage.
     * @param value Receives a borrowed element pointer.
     * @param itemSize Inline element size in bytes for no-malloc builds; ignored in malloc builds.
     * @param checkSize Nonzero checks size; zero allows indices below capacity.
     * @return Zero on success or the underlying arr_getByIndex3 error.
     */
    int arr_getByIndex4(gxArray *arr, uint16_t index, void **value, uint16_t itemSize, unsigned char checkSize);

/**
 * Attach actual array V to X with S valid elements; capacity is derived from sizeof.
 * V must not be a pointer. Its representation must match the configured gxArray storage mode.
 */
#define ARR_ATTACH(X, V, S) arr_attach(&X, V, S, sizeof(V) / sizeof(V[0]))

#ifdef __cplusplus
}
#endif

#endif /*GXARRAY_H */
