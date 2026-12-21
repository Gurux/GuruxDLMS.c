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

/** @file gxcommunicationportprotection.h
 * @brief COSEM gxCommunicationPortProtection declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXCOMMUNICATIONPORTPROTECTION_H
#define GURUX_COSEM_GXCOMMUNICATIONPORTPROTECTION_H

#ifndef DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION
    typedef enum
    {
        DLMS_PROTECTION_MODE_LOCKED = 0,
        DLMS_PROTECTION_MODE_LOCKED_ON_FAILED_ATTEMPTS = 1,
        DLMS_PROTECTION_MODE_UNLOCKED = 2
    } DLMS_PROTECTION_MODE;

    typedef enum
    {
        DLMS_PROTECTION_STATUS_UNLOCKED = 0,
        DLMS_PROTECTION_STATUS_TEMPORARILY_LOCKED = 1,
        DLMS_PROTECTION_STATUS_LOCKED = 2
    } DLMS_PROTECTION_STATUS;

    /** Communication-port protection, class 124. Action 1 resets failed attempts. */
    typedef struct
    {
        gxObject base;
        /** Attribute 2: protectionMode. */
        unsigned char protectionMode;
        /** Attribute 3: allowedFailedAttempts. */
        uint16_t allowedFailedAttempts;
        /** Attribute 4: initialLockoutTime. */
        uint32_t initialLockoutTime;
        /** Attribute 5: steepnessFactor. */
        unsigned char steepnessFactor;
        /** Attribute 6: maxLockoutTime. */
        uint32_t maxLockoutTime;
        /** Attribute 7: port. */
        gxByteBuffer port;
        /** Attribute 8: protectionStatus. */
        unsigned char protectionStatus;
        /** Attribute 9: failedAttempts. */
        uint32_t failedAttempts;
        /** Attribute 10: cumulativeFailedAttempts. */
        uint32_t cumulativeFailedAttempts;
        /* Backing storage for the optional zero- or six-octet port reference. */
        unsigned char portStorage[6];
    } gxCommunicationPortProtection;

#endif /*DLMS_IGNORE_COMMUNICATION_PORT_PROTECTION */

#endif /* GURUX_COSEM_GXCOMMUNICATIONPORTPROTECTION_H */
