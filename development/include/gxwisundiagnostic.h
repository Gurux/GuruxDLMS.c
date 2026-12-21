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

/** @file gxwisundiagnostic.h
 * @brief COSEM gxWiSunDiagnostic declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXWISUNDIAGNOSTIC_H
#define GURUX_COSEM_GXWISUNDIAGNOSTIC_H

#ifndef DLMS_IGNORE_WI_SUN_DIAGNOSTIC
    typedef struct
    {
        gxObject base;
        gxByteBuffer systemDescription;
        signed char interfaceNumber;
        gxArray interfaceTable;
        gxArray neighbourTableInformation;
        gxArray transmissionInformation;
    } gxWiSunDiagnostic;
    void gxnet_initWiSunDiagnostic(gxWiSunDiagnostic *object);
    void gxnet_clearWiSunDiagnostic(gxWiSunDiagnostic *object);
#endif

#endif /* GURUX_COSEM_GXWISUNDIAGNOSTIC_H */
