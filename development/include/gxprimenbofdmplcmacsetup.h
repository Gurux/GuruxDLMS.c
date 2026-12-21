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

/** @file gxprimenbofdmplcmacsetup.h
 * @brief COSEM gxPrimeNbOfdmPlcMacSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXPRIMENBOFDMPLCMACSETUP_H
#define GURUX_COSEM_GXPRIMENBOFDMPLCMACSETUP_H

#ifndef DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSPrimeNbOfdmPlcMacSetup
    */
    /**
     * @brief PRIME MAC setup.
     *
     * Configures how a PRIME node discovers switches, advertises beacons and retries link control
     * messages.
     *
     * Source: Gurux.Documenter/pages/PRIME.MAC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MacMinSwitchSearchTime: Sets how many seconds a disconnected service node scans for beacons
     * before requesting switch promotion.
     *
     * 3. MacMaxPromotionPdu: Limits the number of promotion request packets that a service node may
     * send within the configured period.
     *
     * 4. MacPromotionPduTxPeriod: Sets the period, in seconds, over which the promotion request packet
     * limit applies.
     *
     * 5. MacBeaconsPerFrame: Limits the number of beacon slots that a base node may allocate in each
     * frame.
     *
     * 6. MacScpMaxTxAttempts: Limits channel access attempts when earlier attempts found the channel
     * busy.
     *
     * 7. MacCtlReTxTimer: Sets how many seconds to wait for acknowledgement of a link control packet
     * before retrying.
     *
     * 8. MacMaxCtlReTx: Limits retransmissions of a link control packet that has not been
     * acknowledged.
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

        /*PIB attribute 0x0010.*/
        /**
         * Attribute 2: Sets how many seconds a disconnected service node scans for beacons before
         * requesting switch promotion.
         */
        unsigned char macMinSwitchSearchTime;

        /*PIB attribute 0x0011.*/
        /**
         * Attribute 3: Limits the number of promotion request packets that a service node may send within
         * the configured period.
         */
        unsigned char macMaxPromotionPdu;

        /*PIB attribute 0x0012.*/
        /**
         * Attribute 4: Sets the period, in seconds, over which the promotion request packet limit applies.
         */
        unsigned char macPromotionPduTxPeriod;

        /*PIB attribute 0x0013.*/
        /**
         * Attribute 5: Limits the number of beacon slots that a base node may allocate in each frame.
         */
        unsigned char macBeaconsPerFrame;

        /*PIB attribute 0x0014.*/
        /**
         * Attribute 6: Limits channel access attempts when earlier attempts found the channel busy.
         */
        unsigned char macScpMaxTxAttempts;

        /*PIB attribute 0x0015.*/
        /**
         * Attribute 7: Sets how many seconds to wait for acknowledgement of a link control packet before
         * retrying.
         */
        unsigned char macCtlReTxTimer;

        /*PIB attribute 0x0018.*/
        /**
         * Attribute 8: Limits retransmissions of a link control packet that has not been acknowledged.
         */
        unsigned char macMaxCtlReTx;
    } gxPrimeNbOfdmPlcMacSetup;
#endif /*DLMS_IGNORE_PRIME_NB_OFDM_PLC_MAC_SETUP */

#endif /* GURUX_COSEM_GXPRIMENBOFDMPLCMACSETUP_H */
