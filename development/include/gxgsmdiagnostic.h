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

/** @file gxgsmdiagnostic.h
 * @brief COSEM gxGsmDiagnostic declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXGSMDIAGNOSTIC_H
#define GURUX_COSEM_GXGSMDIAGNOSTIC_H

#ifndef DLMS_IGNORE_GSM_DIAGNOSTIC
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGsmDiagnostic
    */
    typedef struct
    {
        /*
        * Cell ID.
        */
        uint32_t cellId;

        /*
        * Location area code (LAC).
        */
        uint16_t locationId;

        /*
        * Signal quality.
        */
        unsigned char signalQuality;
        /*
        * Bit Error Rate.
        */
        unsigned char ber;
        /*
        * Mobile Country Code.
        */
        uint16_t mobileCountryCode;

        /*
        * Mobile Network Code.
        */
        uint16_t mobileNetworkCode;

        /*
        * Absolute radio frequency channel number.
        */
        uint32_t channelNumber;
    } gxGSMCellInfo;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGsmDiagnostic
    */
    typedef struct
    {
        /*
        * Four-byte cell ID.
        */
        uint32_t cellId;

        /*
        * Signal quality.
        */
        unsigned char signalQuality;
    } gxAdjacentCell;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSGsmDiagnostic
    */
    /**
     * @brief GSM diagnostic.
     *
     * This object reports mobile network registration, active services and radio cell information. It
     * helps explain whether a meter's modem can communicate through the cellular network.
     *
     * Source: Gurux.Documenter/pages/GSM.diagnostic.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Operator: Shows the name of the mobile network operator.
     *
     * 3. Status: Shows modem registration state, such as searching, registered at home, roaming or
     * denied.
     *
     * 4. Circuit switch status: Shows whether the circuit switched service is inactive, receiving a
     * call or active.
     *
     * 5. Packet switch status (version 0): Reports inactive service, GPRS, EDGE, UMTS or HSDPA.
     *
     * 5. Packet switch status (versions 1-2): Reports inactive service, GPRS, EDGE, UMTS, HSDPA, LTE
     * or CDMA.
     *
     * 6. Cell information (version 0): Describes the serving cell using a 16-bit cell identifier,
     * location area code, signal quality and bit error rate.
     *
     * 6. Cell information (versions 1-2): Describes the serving cell using a 32-bit cell identifier,
     * location or tracking area code, signal quality, bit error rate, mobile country code, mobile
     * network code and radio channel number.
     *
     * 7. Adjacent cells (version 0): Lists nearby cells using 16-bit cell identifiers and their signal
     * quality.
     *
     * 7. Adjacent cells (versions 1-2): Lists nearby cells using 32-bit cell identifiers and their
     * signal quality.
     *
     * 8. Capture time: Shows when the diagnostic information was last captured.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-8; version 1: attributes 1-8; version 2: attributes 1-8). Use the version-specific
     * descriptions above when an attribute's meaning or representation differs.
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
        /*
        * Name of network operator.
        */
#if defined(DLMS_IGNORE_MALLOC) || defined(DLMS_COSEM_EXACT_DATA_TYPES)
        gxByteBuffer operatorName;
#else
        char *operatorName;
#endif /*DLMS_IGNORE_MALLOC */

        /*
        * Registration status of the modem.
        */
        /**
         * Attribute 3: Shows modem registration state, such as searching, registered at home, roaming or
         * denied.
         */
        DLMS_GSM_STATUS status;

        /*
        * Registration status of the modem.
        */
        /**
         * Attribute 4: Shows whether the circuit switched service is inactive, receiving a call or active.
         */
        DLMS_GSM_CIRCUIT_SWITCH_STATUS circuitSwitchStatus;

        /*
        * Registration status of the modem.
        */
        /**
         * Attribute 5 (Packet switch status (version 0)): Reports inactive service, GPRS, EDGE, UMTS or
         * HSDPA. Attribute 5 (Packet switch status (versions 1-2)): Reports inactive service, GPRS, EDGE,
         * UMTS, HSDPA, LTE or CDMA.
         */
        DLMS_GSM_PACKET_SWITCH_STATUS packetSwitchStatus;

        /*
        * Registration status of the modem.
        */
        gxGSMCellInfo cellInfo;

        /*
        * Adjacent cells.
        */
        /**
         * Attribute 7 (Adjacent cells (version 0)): Lists nearby cells using 16-bit cell identifiers and
         * their signal quality. Attribute 7 (Adjacent cells (versions 1-2)): Lists nearby cells using
         * 32-bit cell identifiers and their signal quality.
         */
        gxArray adjacentCells; /*<GXAdjacentCell*> */

        /*
        * Date and time when the data have been last captured.
        */
        /**
         * Attribute 8: Shows when the diagnostic information was last captured.
         */
        gxtime captureTime;
    } gxGsmDiagnostic;
#endif /*DLMS_IGNORE_GSM_DIAGNOSTIC */

#endif /* GURUX_COSEM_GXGSMDIAGNOSTIC_H */
