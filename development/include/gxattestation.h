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

/** @file gxattestation.h
 * @brief COSEM gxAttestation declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXATTESTATION_H
#define GURUX_COSEM_GXATTESTATION_H

#ifndef DLMS_IGNORE_ATTESTATION
    typedef struct
    {
        unsigned char certificateEntity;
        gxByteBuffer serialNumber;
        gxByteBuffer issuer;
        gxByteBuffer subject;
    } gxAttestationCertificate;
    /** COSEM class 170. Attribute 1 is the logical name. */
    typedef struct
    {
        gxObject base;
        /* Attribute 2. */
        gxByteBuffer attestationToken;
        /* Attribute 3. */
        gxArray certificates;
        /* Attribute 4. */
        gxByteBuffer qualificationDeclaration;
    } gxAttestation;
#endif /*DLMS_IGNORE_ATTESTATION */

#endif /* GURUX_COSEM_GXATTESTATION_H */
