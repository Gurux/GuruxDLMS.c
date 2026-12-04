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

#ifndef GXSERIALIZER_H
#define GXSERIALIZER_H

#include "gxignore.h"
#ifndef DLMS_IGNORE_SERIALIZER

#include "gxobjects.h"
#include "dlmssettings.h"

#include <stdlib.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C"
{
#endif

#if !(!defined(GX_DLMS_SERIALIZER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /*Return EEPROM or Flash size.*/
    extern uint32_t SERIALIZER_SIZE();
    /*Read bytes from. */
    extern int SERIALIZER_LOAD(uint32_t index, uint32_t count, void *value);
    /*Write byte */
    extern int SERIALIZER_SAVE(uint32_t index, uint32_t count, const void *value);
#endif /*#if !defined(GX_DLMS_SERIALIZER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)) */

    /*This attribute is not serialized. */
#define IGNORE_ATTRIBUTE(OBJECT, INDEX) \
    {                                   \
        OBJECT, INDEX, 0                \
    }

/*This attribute is not serialized by object type. */
#define IGNORE_ATTRIBUTE_BY_TYPE(TYPE, INDEX) \
    {                                         \
        0, INDEX, TYPE                        \
    }

/**
 * Variadic convenience macros require C99, C++11 or the MSVC preprocessor.
 * ISO C90 callers use GET_ATTRIBUTE1 through GET_ATTRIBUTE16 and complement
 * the resulting mask explicitly instead of GET_ATTRIBUTE_EXCEPT.
 */
#if (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || \
    (defined(__cplusplus) && __cplusplus >= 201103L) || defined(_MSC_VER)
#define ___COSEM_ATTRIBUTES(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, ...) _16
/*Visual Studio reguires this. */
#define ___EXPAND(x) x
#define ___COUNT_ATTRIBUTES(...) ___EXPAND(___COSEM_ATTRIBUTES(__VA_ARGS__, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0))

#endif

#define GET_ALL_ATTRIBUTES() -1
#define GET_ATTRIBUTE1(A) ((uint32_t)1 << ((A)-1))
#define GET_ATTRIBUTE2(A, B) GET_ATTRIBUTE1(A) | GET_ATTRIBUTE1(B)
#define GET_ATTRIBUTE3(A, B, C) GET_ATTRIBUTE2(A, B) | GET_ATTRIBUTE1(C)
#define GET_ATTRIBUTE4(A, B, C, D) GET_ATTRIBUTE3(A, B, C) | GET_ATTRIBUTE1(D)
#define GET_ATTRIBUTE5(A, B, C, D, E) GET_ATTRIBUTE4(A, B, C, D) | GET_ATTRIBUTE1(E)
#define GET_ATTRIBUTE6(A, B, C, D, E, F) GET_ATTRIBUTE5(A, B, C, D, E) | GET_ATTRIBUTE1(F)
#define GET_ATTRIBUTE7(A, B, C, D, E, F, G) GET_ATTRIBUTE6(A, B, C, D, E, F) | GET_ATTRIBUTE1(G)
#define GET_ATTRIBUTE8(A, B, C, D, E, F, G, H) GET_ATTRIBUTE7(A, B, C, D, E, F, G) | GET_ATTRIBUTE1(H)
#define GET_ATTRIBUTE9(A, B, C, D, E, F, G, H, I) GET_ATTRIBUTE8(A, B, C, D, E, F, G, H) | GET_ATTRIBUTE1(I)
#define GET_ATTRIBUTE10(A, B, C, D, E, F, G, H, I, J) GET_ATTRIBUTE9(A, B, C, D, E, F, G, H, I) | GET_ATTRIBUTE1(J)
#define GET_ATTRIBUTE11(A, B, C, D, E, F, G, H, I, J, K) GET_ATTRIBUTE10(A, B, C, D, E, F, G, H, I, J) | GET_ATTRIBUTE1(K)
#define GET_ATTRIBUTE12(A, B, C, D, E, F, G, H, I, J, K, L) GET_ATTRIBUTE11(A, B, C, D, E, F, G, H, I, J, K) | GET_ATTRIBUTE1(L)
#define GET_ATTRIBUTE13(A, B, C, D, E, F, G, H, I, J, K, L, M) GET_ATTRIBUTE12(A, B, C, D, E, F, G, H, I, J, K, L) | GET_ATTRIBUTE1(M)
#define GET_ATTRIBUTE14(A, B, C, D, E, F, G, H, I, J, K, L, M, N) GET_ATTRIBUTE13(A, B, C, D, E, F, G, H, I, J, K, L, M) | GET_ATTRIBUTE1(N)
#define GET_ATTRIBUTE15(A, B, C, D, E, F, G, H, I, J, K, L, M, N, O) GET_ATTRIBUTE14(A, B, C, D, E, F, G, H, I, J, K, L, M, N) | GET_ATTRIBUTE1(O)
#define GET_ATTRIBUTE16(A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P) GET_ATTRIBUTE15(A, B, C, D, E, F, G, H, I, J, K, L, M, N, O) | GET_ATTRIBUTE1(P)
#define CONC(A, B) CONC_(A, B)
#define CONC_(A, B) A##B
#if (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || \
    (defined(__cplusplus) && __cplusplus >= 201103L) || defined(_MSC_VER)
#define GET_ATTRIBUTE(...) CONC(GET_ATTRIBUTE, ___COUNT_ATTRIBUTES(__VA_ARGS__))(__VA_ARGS__)
#define GET_ATTRIBUTE_EXCEPT(...) (uint32_t) ~(GET_ATTRIBUTE(__VA_ARGS__))
#endif
#define GET_ATTRIBUTE_ALL() 0xFFFFFFFFu

    typedef struct
    {
        /*Target to ignore*/
        gxObject *target;
        /*Bit enumerated attribute list from attributes that are not serialized.*/
        uint32_t attributes; /* GX_SERIALIZER_ATTRIBUTE_MASK32 */
        /*Object type to ignore*/
        uint16_t objectType;
    } gxSerializerIgnore;

    typedef struct
    {
        /*List of attributes that are not serialized. */
        gxSerializerIgnore *ignoredAttributes;
        /*Count of ignored objects. */
        uint16_t count;

#if !defined(GX_DLMS_SERIALIZER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__))
        FILE *stream;
#else
    /*Serialization position is used to save serialization index. */
    uint32_t position;
    /*Index of where changed data starts. This is used for debugging.  */
    uint32_t updateStart;
    /*Index of where changed data ends. This is used for debugging.  */
    uint32_t updateEnd;
#endif /*!defined(GX_DLMS_SERIALIZER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)) */
#ifdef DLMS_IGNORE_MALLOC
        /*Only this object is saved if it is set. */
        gxObject *savedObject;
        /*Only attributes saved when savedObject is used. */
        uint32_t savedAttributes;
        /*This is for internal use. */
        /*Whether to save the object. This is needed if only changed object is used.  */
        gxObject *currentObject;
        /*This is for internal use. */
        uint16_t currentIndex;
#endif /*DLMS_IGNORE_MALLOC */
        /*Serializer version number. */
        unsigned char version;
    } gxSerializerSettings;

    /**
     * Resolve exclusions once before an object is saved or loaded.
     * @param object Non-NULL object about to be processed; do not modify it here.
     * @return Bit index-1 excludes attribute index (1 through 32). Zero excludes
     *         nothing; 0xFFFFFFFFu excludes the entire object, including dispatch.
     * @note Must always return a valid mask; there is no callback error channel.
     *       Keep results stable across save, load and partial updates. Do not
     *       recursively use or modify the same serializer context from a callback.
     *       Calls are synchronous in the caller's thread, without synchronization.
     */
    typedef uint32_t (*gxSerializerFilter)(const gxObject *object);

    /**
     * Opt-in callback serializer state. No per-object mask table is allocated.
     * Initialize with ser_initContext, then configure the existing backend.
     * The legacy gxSerializerSettings layout and entrypoints remain unchanged.
     * Applications own persistence-schema migration when masks/order/capacities
     * change; no filter metadata is added to the existing serialization format.
     * Independent contexts can be used separately; shared storage and contexts
     * require caller-provided serialization and must not be used from interrupts
     * when the backend or callback can block.
     */
    typedef struct
    {
        /** Existing backend and partial-update state. */
        gxSerializerSettings settings;
        /** Sole exclusion policy for Ex operations. NULL means a zero mask. */
        gxSerializerFilter filter;
    } gxSerializerContext;

    /**
     * Initialize callback state with no exclusions and no backend ownership.
     * @param context State to zero and initialize; NULL is accepted as a no-op.
     * @note Does not allocate, open, close or release any resources. Legacy
     *       ignoredAttributes/count are not consulted by Ex operations.
     */
    void ser_initContext(gxSerializerContext *context);

    /**
     * Save one object at the current position using one callback result.
     * @param context Initialized context with a writable backend.
     * @param object Non-NULL caller-owned object to serialize.
     * @return Zero on success, INVALID_PARAMETER for NULL arguments, or the
     *         underlying object/backend error. Storage can be partial on failure.
     * @note Synchronous; does not write a collection header. Restores legacy
     *       exclusion and current-object state even on failure. No heap is used.
     */
    int ser_saveObjectEx(gxSerializerContext *context, gxObject *object);

    /**
     * Load one object at the current position using one callback result.
     * @param settings Initialized DLMS context for resolving references.
     * @param context Initialized callback context with a readable backend.
     * @param object Non-NULL caller-owned destination; can change on failure.
     * @return Zero on success or an invalid-argument, object or backend error.
     * @note Synchronous; no collection header is read. Uses the same policy as
     *       save and restores legacy exclusion/current-object state on failure.
     *       Reinitialize partially loaded contents before retrying as needed.
     */
    int ser_loadObjectEx(dlmsSettings *settings, gxSerializerContext *context, gxObject *object);

    /**
     * Save a header and ordered objects, resolving the mask before each object.
     * @param context Initialized context with a readable/writable backend.
     * @param objects Borrowed object pointer table; NULL is allowed for count zero.
     * @param count Number of objects. Processing stops on the first failure.
     * @return Zero on success or an argument, object or backend error. Storage
     *         and backend position may be partially updated on failure.
     * @note Uses constant filter working memory, including in no-malloc builds.
     *       Existing savedObject/savedAttributes select partial writes only;
     *       they do not prevent the callback being invoked for traversed objects.
     */
    int ser_saveObjectsEx(gxSerializerContext *context, gxObject **objects, uint16_t count);

    /**
     * Save a header and objectArray in order using the callback policy.
     * @param context Initialized context with a readable/writable backend.
     * @param objects Borrowed non-NULL object array; contents are not retained.
     * @return Same status and partial-write behavior as ser_saveObjectsEx.
     * @note Synchronous; invokes the callback once per traversed object.
     */
    int ser_saveObjects2Ex(gxSerializerContext *context, objectArray *objects);

    /**
     * Read a header and ordered objects using the same masks used for saving.
     * @param settings Initialized DLMS context for object references.
     * @param context Initialized context with a readable backend.
     * @param objects Borrowed destination table; NULL is allowed for count zero.
     * @param count Number of destinations in the original save order.
     * @return Zero on success or an argument, decoding, object or backend error.
     * @note Synchronous. Earlier destinations can change before failure; no
     *       ownership is transferred. Includes callbacks for all-skipped images.
     */
    int ser_loadObjectsEx(dlmsSettings *settings, gxSerializerContext *context,
                          gxObject **objects, uint16_t count);

    /**
     * Read a header and objectArray using the original save masks and order.
     * @param settings Initialized DLMS context for object references.
     * @param context Initialized context with a readable backend.
     * @param objects Borrowed non-NULL destination array.
     * @return Same status and partial-load behavior as ser_loadObjectsEx.
     * @note Synchronous; caller owns and cleans up destination contents.
     */
    int ser_loadObjects2Ex(dlmsSettings *settings, gxSerializerContext *context,
                           objectArray *objects);


    /**
     * Zero serializer state and set the current serialization-format version.
     * @param settings State to initialize; configure its stream or storage backend before I/O.
     * @note Does not open or close a stream and does not allocate storage.
     */
    void ser_init(gxSerializerSettings *settings);

    /*Serialize object to bytebuffer. */
    /**
     * Write the selected object's attributes at the current backend position.
     * @param serializeSettings Initialized serializer state and configured writable backend.
     * @param object Initialized object to serialize; ownership remains with the caller.
     * @return Zero on success or an object/serialization/backend error.
     * @note Synchronous backend calls can block; failure may leave a partially written object.
     */
    int ser_saveObject(
        gxSerializerSettings *serializeSettings,
        gxObject *object);

    /*Serialize objects to flash. */
    /**
     * Write the serialization header and an ordered table of objects.
     * @param serializeSettings Initialized serializer state and configured readable/writable backend.
     * @param objects Table containing count initialized object pointers; not retained.
     * @param count Number of entries in objects.
     * @return Zero on success or a serialization/backend error; output can be partial on failure.
     * @note Caller owns the stream/storage and objects. Backend calls are synchronous.
     */
    int ser_saveObjects(
        gxSerializerSettings *serializeSettings,
        gxObject **objects,
        uint16_t count);

    /*Serialize objects to flash. */
    /**
     * Write the serialization header and objects in array order.
     * @param serializeSettings Initialized serializer state and configured readable/writable backend.
     * @param objects Initialized object array; neither table nor objects are adopted.
     * @return Zero on success or a serialization/backend error; output can be partial on failure.
     * @note Backend calls are synchronous; serialize access to a shared backend/state.
     */
    int ser_saveObjects2(
        gxSerializerSettings *serializeSettings,
        objectArray *objects);

    /*Serialize object from flash. */
    /**
     * Restore attributes of an existing object from the current backend position.
     * @param settings DLMS settings used to resolve object references.
     * @param serializeSettings Initialized serializer state with a configured readable backend.
     * @param object Initialized destination object; its attributes may change before an error.
     * @return Zero on success or a serialization/backend/object error.
     * @note Backend reads are synchronous. Release object contents through normal object cleanup.
     */
    int ser_loadObject(
        dlmsSettings *settings,
        gxSerializerSettings *serializeSettings,
        gxObject *object);

    /*Serialize objects from the flash. */
    /**
     * Read the serialization header and restore existing objects in table order.
     * @param settings DLMS settings used to resolve object references.
     * @param serializeSettings Initialized serializer state with a configured readable backend.
     * @param object Table of count initialized destination object pointers.
     * @param count Number of destination entries.
     * @return Zero on success or a format/backend/object error; earlier objects can already be modified.
     * @note Backend reads are synchronous; no ownership of the table or object structures is transferred.
     */
    int ser_loadObjects(
        dlmsSettings *settings,
        gxSerializerSettings *serializeSettings,
        gxObject **object,
        uint16_t count);

    /*Serialize objects from the flash. */
    /**
     * Read the serialization header and restore existing objects in array order.
     * @param settings DLMS settings used to resolve object references.
     * @param serializeSettings Initialized serializer state with a configured readable backend.
     * @param object Initialized destination object array.
     * @return Zero on success or a format/backend/object error; earlier objects can already be modified.
     * @note Backend reads are synchronous; object structure ownership remains with the caller.
     */
    int ser_loadObjects2(
        dlmsSettings *settings,
        gxSerializerSettings *serializeSettings,
        objectArray *object);

    /*Get data size in bytes. */
    /**
     * Read and validate the serialization version, then read the stored data length.
     * @param serializeSettings Initialized state with readable backend; version is updated from storage.
     * @param size Writable uint32_t object receiving the serialized data length in bytes.
     * @return Zero on success, INVALID_PARAMETER for an unsupported version, or a backend read error.
     * @note Consumes the five-byte header; the platform storage branch first resets its position.
     */
    int ser_getDataSize(
        gxSerializerSettings *serializeSettings,
        void *size);

#ifdef __cplusplus
}
#endif
#endif /*DLMS_IGNORE_SERIALIZER */
#endif /*GXSERIALIZER_H */
