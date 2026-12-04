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

#ifndef CONVERTERRS_H
#define CONVERTERRS_H
#include "gxignore.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef DLMS_IGNORE_MALLOC
#include "errorcodes.h"
#include "variant.h"
#include "gxarray.h"
#include "gxobjects.h"
#endif /*DLMS_IGNORE_MALLOC */
#include "enums.h"

    /*Get object type as string. */
    int obj_typeToString(
        DLMS_OBJECT_TYPE type,
        char *buff);

    /*Get object type as string. */
    const char *obj_typeToString2(
        DLMS_OBJECT_TYPE type);

    /*Get object type as string. */
    const char *obj_typeToString2(
        DLMS_OBJECT_TYPE type);

#ifndef DLMS_IGNORE_MALLOC
#ifndef DLMS_IGNORE_STRING_CONVERTER

    const char *obj_getUnitAsString(
        unsigned char unit);

    int obj_rowsToString(
        gxByteBuffer *ba,
        gxArray *buffer);

    /*Convert object's attributes to string. */
    /*This can be used in debugging purposes. */
    int obj_toString(
        gxObject *object,
        char **buff);
#endif /*DLMS_IGNORE_STRING_CONVERTER */
    const char *err_toString(int err);

#endif /*DLMS_IGNORE_MALLOC */
#ifdef __cplusplus
}
#endif
#endif /*CONVERTERRS_H */
