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

/** @file gxiec61334432llcsetup.h
 * @brief COSEM gxIec61334432LlcSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIEC61334432LLCSETUP_H
#define GURUX_COSEM_GXIEC61334432LLCSETUP_H

#ifndef DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP
    /**
     * IEC 61334-4-32 LLC Setup, COSEM class 55, version 0 or 1.
     * Initialize with cosem_init2/INIT_OBJECT; maxFrameLength defaults to 134.
     * Attribute 1 is the logical name. Attribute 2 is the maximum LLC frame
     * length in octets. Reads accept UINT8 in version 0 and UINT16 in both
     * versions. The getter retains UINT16 for compatibility. Version 1 owns the
     * reply status list when DLMS_IEC_61334_REPLY_STATUS_LIST is enabled. No methods.
     * Access is nonblocking and requires caller synchronization. obj_clear
     * releases common object/access state; no transport is opened or closed.
     */
    typedef struct
    {
        /** Common class, logical name, version and access metadata. */
        gxObject base;
        /** Attribute 2: maximum frame length in octets; default 134. */
        uint16_t maxFrameLength;
#if defined(DLMS_IEC_61334_REPLY_STATUS_LIST)
        /** Attribute 3: pairs of LSAP selector and waiting LSDU length. */
        dlmsVARIANT replyStatusList;
#endif
    } gxIec61334432LlcSetup;
#endif /*DLMS_IGNORE_IEC_61334_4_32_LLC_SETUP */

#endif /* GURUX_COSEM_GXIEC61334432LLCSETUP_H */
