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

/** @file gxiec8802llctype1setup.h
 * @brief COSEM gxIec8802LlcType1Setup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIEC8802LLCTYPE1SETUP_H
#define GURUX_COSEM_GXIEC8802LLCTYPE1SETUP_H

#ifndef DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSIec8802LlcType1Setup */
    /**
     * @brief IEC 8802 LLC type 1 setup.
     *
     * Configures the maximum UI PDU size for connectionless LLC type 1 communication.
     *
     * @par COSEM attributes
     * 1. Logical name: Six-octet OBIS code identifying this object instance.
     *
     * 2. maximum Octets Ui Pdu: Maximum number of octets in a UI PDU.
     *
     * @par COSEM actions
     * No actions are described for this class in the component help.
     */
    typedef struct
    {
        /*
        * Base class where class is derived.
        */
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        /**
        * Maximum number of octets in a UI PDU.
        */
        /**
         * Attribute 2: Maximum number of octets in a UI PDU.
         */
        uint16_t maximumOctetsUiPdu;
    } gxIec8802LlcType1Setup;
#endif /*DLMS_IGNORE_IEC_8802_LLC_TYPE1_SETUP */

#endif /* GURUX_COSEM_GXIEC8802LLCTYPE1SETUP_H */
