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

/** @file gxsfskmacsynchronizationtimeouts.h
 * @brief COSEM gxSFSKMacSynchronizationTimeouts declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSFSKMACSYNCHRONIZATIONTIMEOUTS_H
#define GURUX_COSEM_GXSFSKMACSYNCHRONIZATIONTIMEOUTS_H

#ifndef DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSFSKMacSynchronizationTimeouts */
    /**
     * @brief S-FSK synchronisation timeouts.
     *
     * Configures when an S-FSK device selects an initiator or abandons an inactive or invalid
     * connection.
     *
     * Source: Gurux.Documenter/pages/S-FSK.synchronisation.timeouts.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. SearchInitiatorTimeout: Sets how many seconds the device searches before selecting the
     * initiator with the strongest signal. Zero disables this timed search feature.
     *
     * 3. SynchronizationConfirmationTimeout: Sets how many seconds a newly detected physical frame may
     * remain unconfirmed by a valid MAC frame before synchronisation is lost.
     *
     * 4. TimeOutNotAddressed: Sets how many minutes the device may remain without an individually
     * addressed message before returning to its unconfigured state.
     *
     * 5. TimeOutFrameNotOK: Sets how many seconds the device may remain without a correctly formed MAC
     * frame before losing frame synchronisation.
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
        * Search initiator timeout.
        */
        /**
         * Attribute 2: Sets how many seconds the device searches before selecting the initiator with the
         * strongest signal. Zero disables this timed search feature.
         */
        uint16_t searchInitiatorTimeout;
        /**
        * Synchronization confirmation timeout.
        */
        /**
         * Attribute 3: Sets how many seconds a newly detected physical frame may remain unconfirmed by a
         * valid MAC frame before synchronisation is lost.
         */
        uint16_t synchronizationConfirmationTimeout;
        /**
        * Time out not addressed.
        */
        /**
         * Attribute 4: Sets how many minutes the device may remain without an individually addressed
         * message before returning to its unconfigured state.
         */
        uint16_t timeOutNotAddressed;
        /**
        * Time out frame not OK.
        */
        /**
         * Attribute 5: Sets how many seconds the device may remain without a correctly formed MAC frame
         * before losing frame synchronisation.
         */
        uint16_t timeOutFrameNotOK;
    } gxSFSKMacSynchronizationTimeouts;
#endif /*DLMS_IGNORE_SFSK_MAC_SYNCHRONIZATION_TIMEOUTS */

#endif /* GURUX_COSEM_GXSFSKMACSYNCHRONIZATIONTIMEOUTS_H */
