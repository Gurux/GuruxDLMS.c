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

/** @file gxschclpwansetup.h
 * @brief COSEM gxSchcLpwanSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSCHCLPWANSETUP_H
#define GURUX_COSEM_GXSCHCLPWANSETUP_H

#ifndef DLMS_IGNORE_SCHC_LPWAN_SETUP
    typedef struct
    {
        gxObject base;
        unsigned char lpwanReference[6];
        gxArray compressionDecompressionRules;
        gxSchcFragmentationParameters fragmentationReassemblyParameters;
    } gxSchcLpwanSetup;
    void gxnet_initSchcLpwanSetup(gxSchcLpwanSetup *object);
    void gxnet_clearSchcLpwanSetup(gxSchcLpwanSetup *object);
#endif

#endif /* GURUX_COSEM_GXSCHCLPWANSETUP_H */
