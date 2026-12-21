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

/** @file gxmodemconfiguration.h
 * @brief COSEM gxModemConfiguration declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMODEMCONFIGURATION_H
#define GURUX_COSEM_GXMODEMCONFIGURATION_H

#ifndef DLMS_IGNORE_MODEM_CONFIGURATION

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_MODEM_INITIALIZATION_STRING_LENGTH];
        uint16_t size;
    } gxModemInitialisationString;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSModemConfiguration
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxModemInitialisationString request;
        gxModemInitialisationString response;
#else
        gxByteBuffer request;
        gxByteBuffer response;
#endif /*DLMS_IGNORE_MALLOC */
        uint16_t delay;
    } gxModemInitialisation;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_MODEM_PROFILE_STRING_LENGTH];
        uint16_t size;
    } gxModemProfile;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSModemConfiguration
    */
    /**
     * @brief Modem configuration.
     *
     * This object configures communication between a meter and its modem. It supplies the serial rate,
     * startup commands and modem-specific response strings.
     *
     * Source: Gurux.Documenter/pages/Modem.configuration.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Communication speed: Sets the rate between the meter and modem. This may differ from the
     * speed of the external network connection.
     *
     * 3. Initialization strings: Lists startup commands and their expected responses, in execution
     * order. Each entry includes the wait in milliseconds after its matching response before the next
     * command is sent.
     *
     * 4. Modem profile: Maps familiar modem responses such as connect, busy or no carrier to the text
     * used by the installed modem.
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
        gxArray initialisationStrings; /*gxModemInitialisation */
        /**
         * Attribute 4: Maps familiar modem responses such as connect, busy or no carrier to the text used
         * by the installed modem.
         */
        gxArray modemProfile; /* gxByteBuffer */
        /**
         * Attribute 2: Sets the rate between the meter and modem. This may differ from the speed of the
         * external network connection.
         */
        DLMS_BAUD_RATE communicationSpeed;
    } gxModemConfiguration;

#endif /*DLMS_IGNORE_MODEM_CONFIGURATION */

#endif /* GURUX_COSEM_GXMODEMCONFIGURATION_H */
