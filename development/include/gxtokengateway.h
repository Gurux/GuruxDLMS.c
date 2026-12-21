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

/** @file gxtokengateway.h
 * @brief COSEM gxTokenGateway declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXTOKENGATEWAY_H
#define GURUX_COSEM_GXTOKENGATEWAY_H

#ifndef DLMS_IGNORE_TOKEN_GATEWAY
#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_TOKEN_GATEWAY_DESCRIPTION_LENGTH];
        uint16_t size;
    } gxTokenGatewayDescription;
#endif /*DLMS_IGNORE_MALLOC */

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
    /**
     * @brief Token gateway.
     *
     * A token gateway receives and processes tokens for a payment application. It reports the received
     * token, its origin and the processing result.
     *
     * Source: Gurux.Documenter/pages/Token.gateway.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Token: Contains the token submitted to the gateway.
     *
     * 3. Time: Records the date and time associated with receiving the token.
     *
     * 4. Description: Contains descriptive information associated with the token.
     *
     * 5. Delivery method: Identifies how the token was delivered, such as remote or local entry.
     *
     * 6. Status: Reports the processing result and associated result data.
     *
     * @par COSEM actions
     * 1. Enter: Submits a payment token.
     *
     * Parameter: token: octet-string containing the token bytes.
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
        /* Token. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 2: Contains the token submitted to the gateway.
         */
        gxByteBuffer token;

        /* Time. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 3: Records the date and time associated with receiving the token.
         */
        gxtime time;

        /* Descriptions. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        gxArray descriptions;

        /* Token Delivery method. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 5: Identifies how the token was delivered, such as remote or local entry.
         */
        DLMS_TOKEN_DELIVERY deliveryMethod;

        /*  Token status code. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        /**
         * Attribute 6: Reports the processing result and associated result data.
         */
        DLMS_TOKEN_STATUS_CODE status;

        /* Token data value. */
        /*  Online help:<br/> */
        /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGateway */
        bitArray dataValue;
    } gxTokenGateway;
#endif /*DLMS_IGNORE_TOKEN_GATEWAY */

#endif /* GURUX_COSEM_GXTOKENGATEWAY_H */
