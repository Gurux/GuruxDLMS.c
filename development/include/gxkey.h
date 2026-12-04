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

#ifndef GXKEY_H
#define GXKEY_H
#include "gxignore.h"
#include "gxint.h"
#ifdef __cplusplus
extern "C"
{
#endif
#ifndef DLMS_IGNORE_MALLOC

    /**
     * Pointer-key pair; both pointers are stored by reference without copying.
     * key_init allocates only this pair. Ownership of key/value is determined by the container's cleanup.
     */
    typedef struct
    {
        void *key;
        void *value;
    } gxKey;

    /**
     * Byte key stored by value with a referenced value object; allocated by key_init2.
     */
    typedef struct
    {
        unsigned char key;
        void *value;
    } gxKey2;

    /**
     * 32-bit key stored by value with a referenced value object; allocated by key_init3.
     */
    typedef struct
    {
        uint32_t key;
        void *value;
    } gxKey3;

    /*Make key. */
    /**
     * Allocate a pointer-key pair without copying either pointed-to object.
     * @param key Key pointer to store.
     * @param value Value pointer to store.
     * @return Allocated pair, or NULL on allocation failure; release the pair with gxfree.
     * @note arr_clearKeyValuePair also frees both pointers when used to own these pairs.
     */
    gxKey *key_init(void *key, void *value);

    /**
     * Allocate a byte-key pair without copying the pointed-to value.
     * @param key Byte key stored by value.
     * @param value Value pointer to store.
     * @return Allocated pair, or NULL on allocation failure. Caller releases the pair with gxfree
     * and manages the lifetime of the pointed-to value separately.
     */
    gxKey2 *key_init2(unsigned char key, void *value);

    /**
     * Allocate a 32-bit-key pair without copying the pointed-to value.
     * @param key Integer key stored by value.
     * @param value Value pointer to store.
     * @return Allocated pair, or NULL on allocation failure. Caller releases the pair with gxfree
     * and manages the lifetime of the pointed-to value separately.
     */
    gxKey3 *key_init3(uint32_t key, void *value);

#endif /*DLMS_IGNORE_MALLOC */
#ifdef __cplusplus
}
#endif
#endif /*GXKEY_H */
