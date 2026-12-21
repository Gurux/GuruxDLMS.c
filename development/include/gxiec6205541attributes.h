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

/** @file gxiec6205541attributes.h
 * @brief COSEM gxIEC6205541Attributes declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIEC6205541ATTRIBUTES_H
#define GURUX_COSEM_GXIEC6205541ATTRIBUTES_H

#ifndef DLMS_IGNORE_IEC_62055_41_ATTRIBUTES
    typedef struct
    {
        uint32_t issuerId;
        uint64_t decoderReferenceNumber;
        unsigned char panCheckDigit;
    } gxMeterPrimaryAccountNumber;
    /** COSEM class 116. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2. */
        gxMeterPrimaryAccountNumber meterPan;
        /* Attribute 3. */
        gxByteBuffer commodity;
        /* Attribute 4. */
        gxByteBuffer tokenCarrierTypes;
        /* Attribute 5. */
        unsigned char encryptionAlgorithm;
        /* Attribute 6. */
        uint32_t supplyGroupCode;
        /* Attribute 7. */
        unsigned char tariffIndex;
        /* Attribute 8. */
        unsigned char keyRevisionNumber;
        /* Attribute 9. */
        unsigned char keyType;
        /* Attribute 10. */
        unsigned char keyExpiryNumber;
        /* Attribute 11. */
        unsigned char kctSupported;
        /* Attribute 12. */
        gxByteBuffer stsCertificate;
    } gxIEC6205541Attributes;
#endif /*DLMS_IGNORE_IEC_62055_41_ATTRIBUTES */

#endif /* GURUX_COSEM_GXIEC6205541ATTRIBUTES_H */
