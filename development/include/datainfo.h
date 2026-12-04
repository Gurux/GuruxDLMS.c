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

#ifndef GXDATA_INFO_H
#define GXDATA_INFO_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "gxint.h"
#include "enums.h"
#include "gxignore.h"

    /**
     * Incremental DLMS value decoding progress, initialized by di_init.
     * Index and count describe array elements; complete records whether decoding reached the end.
     * This structure owns no storage and belongs to the individual decoding operation.
     */
    typedef struct
    {
        /* Last array index. */
        uint16_t index;

        /* Items count in array. */
        uint16_t count;
        /* Object data type. */
        DLMS_DATA_TYPE type;
        /* Is data parsed to the end. */
        unsigned char complete;
    } gxDataInfo;

    /**
     * Reset incremental DLMS value parsing state.
     * @param info State to initialize: index/count become zero, type NONE and complete one.
     * @note No allocation or cleanup is required for this state.
     */
    void di_init(gxDataInfo *info);

#ifdef __cplusplus
}
#endif

#endif /*GXDATA_INFO_H */
