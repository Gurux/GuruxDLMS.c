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

/** @file gxsecuritysetup.h
 * @brief COSEM gxSecuritySetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSECURITYSETUP_H
#define GURUX_COSEM_GXSECURITYSETUP_H

#ifndef DLMS_IGNORE_SECURITY_SETUP
    typedef struct
    {
#ifndef DLMS_IGNORE_CLIENT
        /* Used certificate entity. */
        DLMS_CERTIFICATE_ENTITY entity;

        /* Used certificate type. */
        DLMS_CERTIFICATE_TYPE type;

#ifdef DLMS_IGNORE_MALLOC
        /* Certificate serial number. */
        char serialNumber[MAX_CERTIFICATE_SERIAL_NUMBER_LENGTH];

        /* Certificate issuer. */
        char issuer[MAX_CERTIFICATE_ISSUER_LENGTH];

        /* Certificate subject. */
        char subject[MAX_CERTIFICATE_SUBJECT_LENGTH];
        /* Certificate subject alt name. */
        char subjectAltName[MAX_CERTIFICATE_SUBJECT_ALT_LENGTH];
#else
        /* Certificate serial number. */
        char *serialNumber;

        /* Certificate issuer. */
        char *issuer;

        /* Certificate subject. */
        char *subject;
        /* Certificate subject alt name. */
        char *subjectAltName;
#endif /*DLMS_IGNORE_MALLOC */
#endif /*DLMS_IGNORE_CLIENT */
#ifndef DLMS_IGNORE_SERVER
        /*Server side sertificate.  */
        gxByteBuffer cert;
#ifdef DLMS_IGNORE_MALLOC
        unsigned char CERTIFICATE_BUFFER[DLMS_X509_CETRIFICATE_MAX_SIZE];
#endif /*DLMS_IGNORE_MALLOC */
#endif /*DLMS_IGNORE_SERVER */
    } gxCertificateInfo;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSSecuritySetup
    */
    /**
     * @brief Security setup.
     *
     * This object manages application communication protection for one or more associations. It
     * identifies the required security policy, cryptographic suite and communicating systems.
     *
     * Source: Gurux.Documenter/pages/Security.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Security policy (version 0): Selects no protection, authentication of all messages,
     * encryption of all messages, or both authentication and encryption.
     *
     * 2. Security policy (version 1): Defines separate authentication, encryption and digital
     * signature requirements for requests and responses using a set of policy flags.
     *
     * 3. Security suite (version 0): Specifies suite 0: AES-GCM-128 authenticated encryption and
     * AES-128 key wrapping.
     *
     * 3. Security suite (version 1): Selects suite 0, 1 or 2. Suites 1 and 2 support digital
     * signatures and key agreement in addition to authenticated encryption, with the algorithms and
     * key sizes defined by the selected suite.
     *
     * 4. Client system title: Identifies the client system in protected communication. This identifier
     * is distinct from its network address.
     *
     * 5. Server system title: Identifies the meter's server system in protected communication.
     *
     * 6. Certificates: Lists certificate information associated with public key security, including
     * certificate role and identity details.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-5; version 1: attributes 1-6). Use the version-specific descriptions above when an
     * attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Security activate: Activates and strengthens the security policy.
     *
     * Parameter: policy: enum security policy; the handler only allows strengthening the current
     * policy.
     *
     * 2. Key transfer: Transfer symmetric keys.
     *
     * Parameter: array of structures { key_id: enum key type, key_ciphered: octet-string wrapped
     * symmetric key }; keys are unwrapped with the key-encrypting key.
     *
     * 3. Key agreement: Agrees public/private keys.
     *
     * Parameter: Key-agreement data for the selected security suite; the current generic handler
     * rejects this method.
     *
     * 4. Generate key pair: Generate public/private key pair.
     *
     * Parameter: type: enum certificate/key usage selecting the signing, key-agreement or TLS key
     * pair.
     *
     * 5. Generate certificate request: Generates certificate request
     *
     * Parameter: type: enum certificate/key usage selecting the public key for the certificate
     * request.
     *
     * 6. Import certificate: Imports certificate.
     *
     * Parameter: certificate: octet-string containing a DER-encoded X.509 certificate.
     *
     * 7. Export certificate: Exports certificate.
     *
     * Parameter: structure { identification_type: enum, identification: structure }; identify by
     * entity { entity: enum, certificate_type: enum, system_title: octet-string } or by serial {
     * serial_number: octet-string, issuer: octet-string }.
     *
     * 8. Remove certificate: Removes certificate.
     *
     * Parameter: structure { identification_type: enum, identification: structure }; identify by
     * entity { entity: enum, certificate_type: enum, system_title: octet-string } or by serial {
     * serial_number: octet-string, issuer: octet-string }.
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
         * Attribute 2 (Security policy (version 0)): Selects no protection, authentication of all
         * messages, encryption of all messages, or both authentication and encryption. Attribute 2
         * (Security policy (version 1)): Defines separate authentication, encryption and digital signature
         * requirements for requests and responses using a set of policy flags.
         */
        DLMS_SECURITY_POLICY securityPolicy;
        /**
         * Attribute 3 (Security suite (version 0)): Specifies suite 0: AES-GCM-128 authenticated
         * encryption and AES-128 key wrapping. Attribute 3 (Security suite (version 1)): Selects suite 0,
         * 1 or 2. Suites 1 and 2 support digital signatures and key agreement in addition to authenticated
         * encryption, with the algorithms and key sizes defined by the selected suite.
         */
        DLMS_SECURITY_SUITE securitySuite;
        /**
         * Attribute 5: Identifies the meter's server system in protected communication.
         */
        gxByteBuffer serverSystemTitle;
        /**
         * Attribute 4: Identifies the client system in protected communication. This identifier is
         * distinct from its network address.
         */
        gxByteBuffer clientSystemTitle;
        /**
         * Attribute 6: Lists certificate information associated with public key security, including
         * certificate role and identity details.
         */
        gxArray certificates;
        /*Minimum client invocation counter value. Server can use this. */
#ifdef DLMS_COSEM_INVOCATION_COUNTER_SIZE64
        uint64_t minimumInvocationCounter;
#else
        uint32_t minimumInvocationCounter;
#endif  /*DLMS_COSEM_INVOCATION_COUNTER_SIZE64 */
        /*Block cipher key. */
#ifdef DLMS_IGNORE_MALLOC
        unsigned char guek[32];
#else
        gxByteBuffer guek;
#endif  /*DLMS_IGNORE_MALLOC */
        /*Broadcast block cipher key. */
#ifdef DLMS_IGNORE_MALLOC
        unsigned char gbek[32];
#else
        gxByteBuffer gbek;
#endif /*DLMS_IGNORE_MALLOC */

        /*Authentication key. */
#ifdef DLMS_IGNORE_MALLOC
        unsigned char gak[32];
#else
        gxByteBuffer gak;
#endif /*DLMS_IGNORE_MALLOC */

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        /*Signing key of the server. */
        gxPrivateKey signingKey;

        /*Key agreement key of the server. */
        gxPrivateKey keyAgreementKey;

        /*TLS pair of the server. */
        gxPrivateKey tlsKey;

#endif /*defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2) */
    } gxSecuritySetup;
#endif /*DLMS_IGNORE_SECURITY_SETUP */

#endif /* GURUX_COSEM_GXSECURITYSETUP_H */
