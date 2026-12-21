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

/** @file gxpppsetup.h
 * @brief COSEM gxPppSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPPPSETUP_H
#define GURUX_COSEM_GXPPPSETUP_H

#ifndef DLMS_IGNORE_PPP_SETUP
    typedef enum
    {
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_MAX_REC_UNIT = 1,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_ASYNC_CONTROL_CHAR_MAP = 2,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_AUTH_PROTOCOL = 3,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_MAGIC_NUMBER = 5,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_PROTOCOL_FIELD_COMPRESSION = 7,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_ADDRESS_AND_CTR_COMPRESSION = 8,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_FCS_ALTERNATIVES = 9,
        DLMS_PPP_SETUP_LCP_OPTION_TYPE_CALLBACK = 13
    } DLMS_PPP_SETUP_LCP_OPTION_TYPE;

    typedef enum
    {
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_IPCOMPRESSIONPROTOCOL = 2,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_PREFLOCALIP = 3,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_PREFPEERIP = 20,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_GAO = 21,
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE_USIP = 22
    } DLMS_PPP_SETUP_IPCP_OPTION_TYPE;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPppSetup
    */
    typedef struct
    {
        DLMS_PPP_SETUP_LCP_OPTION_TYPE type;
        unsigned char length;
        dlmsVARIANT data;
    } gxpppSetupLcpOption;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPppSetup
    */
    typedef struct
    {
        DLMS_PPP_SETUP_IPCP_OPTION_TYPE type;
        unsigned char length;
        dlmsVARIANT data;
    } gxpppSetupIPCPOption;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPppSetup
    */
    /**
     * @brief PPP setup.
     *
     * This object configures a point-to-point connection that can carry IP communication. It links the
     * physical port to link negotiation, IP negotiation and authentication settings.
     *
     * Source: Gurux.Documenter/pages/PPP.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Physical layer reference: Identifies the setup object for the physical interface that carries
     * the PPP connection.
     *
     * 3. LCP options: Lists link negotiation options, such as receive size, authentication protocol
     * and compression settings.
     *
     * 4. IPCP options: Lists options negotiated for IP communication over the PPP link, such as IP
     * addressing.
     *
     * 5. PPP authentication: Holds the user name and password used when authentication is required for
     * the PPP connection.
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
         * Attribute 4: Lists options negotiated for IP communication over the PPP link, such as IP
         * addressing.
         */
        gxArray ipcpOptions; /* gxpppSetupIPCPOption */
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *phy;
#else
        unsigned char PHYReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Lists link negotiation options, such as receive size, authentication protocol and
         * compression settings.
         */
        gxArray lcpOptions; /*CGXDLMSPppSetupLcpOption */
        gxByteBuffer userName;
        gxByteBuffer password;
        DLMS_PPP_AUTHENTICATION_TYPE authentication;
    } gxPppSetup;
#endif /*DLMS_IGNORE_PPP_SETUP */

#endif /* GURUX_COSEM_GXPPPSETUP_H */
