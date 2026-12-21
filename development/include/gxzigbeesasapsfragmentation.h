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

/** @file gxzigbeesasapsfragmentation.h
 * @brief COSEM gxZigBeeSasApsFragmentation declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXZIGBEESASAPSFRAGMENTATION_H
#define GURUX_COSEM_GXZIGBEESASAPSFRAGMENTATION_H

#ifndef DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSZigBeeSasApsFragmentation
    */
    /**
     * @brief ZigBee SAS APS fragmentation.
     *
     * Stores the ZigBee SAS configuration attributes defined by this interface class.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        gxObject base;
        uint16_t apsInterframeDelay;
        uint16_t apsMaxWindowSize;
    } gxZigBeeSasApsFragmentation;
#endif /*DLMS_IGNORE_ZIG_BEE_SAS_APS_FRAGMENTATION */

#endif /* GURUX_COSEM_GXZIGBEESASAPSFRAGMENTATION_H */
