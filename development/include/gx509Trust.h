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

#ifndef GX509_TRUST_H
#define GX509_TRUST_H

#include "gx509Certificate.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#ifdef __cplusplus
extern "C"
{
#endif

    /** Borrowed byte range. Empty trust slots have size zero. */
    typedef struct
    {
        const unsigned char* data; /**< Immutable DER bytes. */
        unsigned int size;         /**< Number of available bytes. */
    } gx509View;

    /** Parsed DLMS profile. Views borrow the original immutable DER. No cleanup needed. */
    typedef struct
    {
        gx509View encoded;            /**< Complete certificate. */
        gx509View serial;             /**< DER serial number. */
        gx509View issuer;             /**< DER issuer name. */
        gx509View subject;            /**< DER subject name. */
        gx509View alt;                /**< Subject alternative name extension, if present. */
        unsigned char public_key[96]; /**< Big-endian X || Y, 64 or 96 bytes. */
        unsigned char title[8];       /**< System title when has_title is nonzero. */
        unsigned char usage;          /**< First octet of the X.509 KeyUsage bit string. */
        unsigned char ca;             /**< BasicConstraints cA flag. */
        unsigned char has_title;      /**< Subject contains a hexadecimal system title. */
        uint32_t valid_from;          /**< Inclusive Unix time in seconds. */
        uint32_t valid_to;            /**< Inclusive Unix time in seconds. */
        int path_limit;               /**< Maximum subordinate CAs, negative if absent. */
        ECC scheme;                   /**< Curve and corresponding signature hash. */
    } gx509Profile;

    /**
     * Parse a DLMS X.509 v3 certificate and validate its public point.
     * All functions are synchronous, use caller storage and perform no I/O.
     * Serialize calls on targets with static ECC workspaces. Do not call from an ISR.
     * @param data Borrowed DER, immutable for the lifetime of the result.
     * @param size DER length in bytes, 1..32767.
     * @param scheme Enabled curve ECC_P256 or ECC_P384.
     * @param cert Caller-owned output. Only valid on success.
     * @return Zero for a parsed profile, nonzero on invalid data or unsupported curve.
     */
    int gx509Trust_parse(const unsigned char* data, unsigned int size, ECC scheme, gx509Profile* cert);

    /**
     * Validate a self-signed CA before local provisioning. Never establishes trust by itself.
     * @param cert Successful gx509Trust_parse result.
     * @param now Current Unix seconds, zero fails closed.
     * @return Zero for a valid root with certificate signing usage, nonzero otherwise.
     */
    int gx509Trust_checkRoot(const gx509Profile* cert, uint32_t now);

    /**
     * Match a currently valid end certificate against locally provisioned DER fingerprints.
     * @param cert Successful gx509Trust_parse result.
     * @param now Current Unix seconds, zero fails closed.
     * @param pins Borrowed consecutive SHA-256 or SHA-384 digests matching the curve.
     * @param count Number of digests, at most 255.
     * @return Zero on exact match, nonzero on failure.
     */
    int gx509Trust_direct(const gx509Profile* cert, uint32_t now, const unsigned char* pins, unsigned int count);

    /**
     * Verify a DLMS path to a locally provisioned self-signed signing CA.
     * No system store, network lookups or revocation checks. Inputs are borrowed
     * until return. Names match by exact DER. Unrecognized critical extensions fail.
     * @param cert Successful gx509Trust_parse result.
     * @param now Current Unix seconds, zero fails closed.
     * @param roots Array of locally trusted CA views.
     * @param rootCount Number of root slots, 1..255.
     * @param intermediates Untrusted issuer candidates, optional for zero slots.
     * @param count Number of candidate slots, at most 16.
     * @return Zero on a valid path, nonzero on failure.
     */
    int gx509Trust_chain(const gx509Profile* cert, uint32_t now, const gx509View* roots, unsigned int rootCount,
                         const gx509View* intermediates, unsigned int count);
#ifdef __cplusplus
}
#endif
#endif
#endif
