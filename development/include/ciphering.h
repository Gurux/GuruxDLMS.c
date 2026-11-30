//
// --------------------------------------------------------------------------
//  Gurux Ltd
//
//
//
// Filename:        $HeadURL$
//
// Version:         $Revision$,
//                  $Date$
//                  $Author$
//
// Copyright (c) Gurux Ltd
//
//---------------------------------------------------------------------------
//
//  DESCRIPTION
//
// This file is a part of Gurux Device Framework.
//
// Gurux Device Framework is Open Source software; you can redistribute it
// and/or modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; version 2 of the License.
// Gurux Device Framework is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU General Public License for more details.
//
// This code is licensed under the GNU General Public License v2.
// Full text may be retrieved at http://www.gnu.org/licenses/gpl-2.0.txt
//---------------------------------------------------------------------------

#ifndef CHIPPERING_H
#define CHIPPERING_H
#include "gxignore.h"
#ifndef DLMS_IGNORE_HIGH_GMAC
#ifdef  __cplusplus
extern "C" {
#endif

#include "bytebuffer.h"
#include "enums.h"
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
#include "privateKey.h"
#include "publicKey.h"
#endif

    /* Fixed storage keeps general ciphering usable without malloc. Lengths are
       bounded explicitly; oversized fields are rejected rather than truncated. */
    typedef struct
    {
        unsigned char transactionId[8], transactionIdSize;
        unsigned char originatorSystemTitle[8], recipientSystemTitle[8];
        unsigned char dateTime[12], dateTimeSize;
        unsigned char otherInformation[255];
        uint16_t otherInformationSize;
        /* KeyInfo OPTIONAL: present is 0/1. Choice: 0 identified, 1 wrapped,
           2 agreed. Identified keyId: 0 unicast, 1 broadcast; wrapped keyId: 0 KEK. */
        unsigned char keyInfoPresent, keyInfoChoice, keyId;
        unsigned char keyParameters[32], keyParametersSize;
        unsigned char keyCipheredData[256];
        uint16_t keyCipheredDataSize;
    } gxGeneralCiphering;

    /* Provisioned credentials are trusted by the application exactly as a .NET
       GetKey result. Bind both titles before use; an unvalidated certificate
       must never be installed here. No crypto implementation callbacks needed. */
    typedef struct
    {
        unsigned char localSystemTitle[8], peerSystemTitle[8];
        gxByteBuffer* kek;
        /* Cryptographically secure entropy; return nonzero on failure. */
        int (*random)(void* context, unsigned char* data, unsigned int count);
        void* randomContext;
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        gxPrivateKey* agreementPrivate;
        gxPublicKey* peerAgreementPublic;
        gxPrivateKey* signingPrivate;
        gxPublicKey* peerSigningPublic;
        gxPrivateKey ephemeralPrivate;
        unsigned char ephemeralReady;
#endif
    } gxGeneralCipheringKeys;

    void cip_initGeneralKeys(gxGeneralCipheringKeys* keys);
    void cip_clearGeneralKeys(gxGeneralCipheringKeys* keys);
    /* Prepares fresh local key information. The caller fills transaction/titles.
       mode: 1 wrapped, 2 agreed; agreement: 1 one-pass, 2 static unified.
       wrappedKey is the plaintext content key, wrapped natively with KEK.
       NULL generates a fresh key using secure entropy; fails if unavailable. */
    int cip_prepareGeneralKey(gxGeneralCipheringKeys* keys,
        gxGeneralCiphering* metadata, DLMS_SECURITY_SUITE suite,
        unsigned char mode, unsigned char agreement, gxByteBuffer* wrappedKey);

    /* Optional custom resolution override. Native resolution is used when NULL. Return
       an error unless all checks succeed; keySize is 16 (suites 0/1) or 32 (2).
       The temporary effective key is erased after use. */
    typedef int (*gxGeneralCipheringKeyResolver)(void* context,
        const gxGeneralCiphering* metadata, DLMS_SECURITY_SUITE suite,
        unsigned char encrypt, unsigned char* key, unsigned char keySize);

    typedef struct
    {
        /* Optional outbound general-ciphering metadata; application owned and
           valid for the whole exchange. Wrapped/agreed server replies require
           explicit outbound metadata, not the peer's request key information. */
        gxGeneralCiphering* generalCiphering;
        gxGeneralCipheringKeys* generalCipheringKeys;
        gxByteBuffer* generalCipheringKek;
        gxGeneralCipheringKeyResolver generalCipheringKeyResolver;
        void* generalCipheringKeyContext;
        /* Used security.*/
        DLMS_SECURITY security;

        /* Used security suite.*/
        DLMS_SECURITY_SUITE suite;
        /*Used security policy.*/
        DLMS_SECURITY_POLICY securityPolicy;

        /*Is data encrypted.*/
        unsigned char encrypt;

        /**
        * Block cipher key.
        */
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer blockCipherKey;
#else
        unsigned char blockCipherKey[32];
#endif //DLMS_IGNORE_MALLOC

        /**
        * Broadcast block cipher key.
        */
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer broadcastBlockCipherKey;
#else
        unsigned char broadcastBlockCipherKey[32];
#endif //DLMS_IGNORE_MALLOC

        /**
        * System title.
        */
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer systemTitle;
#else
        unsigned char systemTitle[8];
#endif //DLMS_IGNORE_MALLOC

        /**
        * Invocation (Frame) counter.
        */
        uint32_t invocationCounter;
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer authenticationKey;
#else
        unsigned char authenticationKey[32];
#endif //DLMS_IGNORE_MALLOC

        //Dedicated key.
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer* dedicatedKey;
#else
        unsigned char dedicatedKey[32];
#endif //DLMS_IGNORE_MALLOC
        //Is data send as a broadcast or unicast.
        unsigned char broadcast;

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        /*Used certificate type.*/
        DLMS_CERTIFICATE_TYPE certificateType;
        /*Transaction Id.*/
        unsigned char* TransactionId;
        /*Private key to used to encrypt the data.*/
        gxPrivateKey* privateKey;
        /*Public key to used to decrypt the data.*/
        gxPublicKey PublicKey;
#endif
    } ciphering;

    void cip_init(ciphering* target);
    void cip_clear(ciphering* target);
    /**
    * Encrypt data.
    */
#ifndef DLMS_IGNORE_MALLOC
    int cip_encrypt(
        ciphering* settings,
        DLMS_SECURITY security,
        DLMS_COUNT_TYPE type,
        uint32_t frameCounter,
        unsigned char tag,
        const unsigned char* systemTitle,
        gxByteBuffer* key,
        gxByteBuffer* input);
#else
    int cip_encrypt(
        ciphering* settings,
        DLMS_SECURITY security,
        DLMS_COUNT_TYPE type,
        uint32_t frameCounter,
        unsigned char tag,
        const unsigned char* systemTitle,
        unsigned char* key,
        gxByteBuffer* input);
#endif //DLMS_IGNORE_MALLOC

    /**
    * Decrypt data.
    */
#ifndef DLMS_IGNORE_MALLOC
    int cip_decrypt(
        ciphering* settings,
        unsigned char* title,
        gxByteBuffer* key,
        gxByteBuffer* data,
        DLMS_SECURITY* security,
        DLMS_SECURITY_SUITE* suite,
        uint64_t* invocationCounter);
#else
    int cip_decrypt(
        ciphering* settings,
        unsigned char* title,
        unsigned char* key,
        gxByteBuffer* data,
        DLMS_SECURITY* security,
        DLMS_SECURITY_SUITE* suite,
        uint64_t* invocationCounter);
#endif //DLMS_IGNORE_MALLOC

    /* General-ciphering (0xDD). Decryption publishes metadata only after tag
       verification. The caller validates recipient/originator and replay policy. */
    /* Structural preflight only: returned fields are UNAUTHENTICATED. It does
       not change the input cursor, cipher state, or invocation counter. */
    int cip_getGeneralCiphering(ciphering* settings, gxGeneralCiphering* metadata,
        gxByteBuffer* data, DLMS_SECURITY* security,
        DLMS_SECURITY_SUITE* suite, uint64_t* invocationCounter);
    int cip_encryptGeneral(ciphering* settings, const gxGeneralCiphering* metadata,
        DLMS_SECURITY security, uint32_t frameCounter,
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer* key,
#else
        unsigned char* key,
#endif
        gxByteBuffer* input);
    int cip_decryptGeneral(ciphering* settings, gxGeneralCiphering* metadata,
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer* key,
#else
        unsigned char* key,
#endif
        gxByteBuffer* data, DLMS_SECURITY* security,
        DLMS_SECURITY_SUITE* suite, uint64_t* invocationCounter);

    // Encrypt data using AES RFC3394.
    int cip_encryptKey(
        gxByteBuffer* kek,
        gxByteBuffer* data,
        gxByteBuffer* output);

    // Decrypt data using AES RFC3394.
    //Returns DLMS_ERROR_CODE_FALSE if data is not encrypted with the key.
    int cip_decryptKey(
        gxByteBuffer* kek,
        gxByteBuffer* data,
        gxByteBuffer* output);

    //Show decoded PDU. 
    // This can be used to show decoded PDU. 
    //In default this is not used.
    //It's used after DLMS_TRACE_PDU is defined.
#ifdef DLMS_TRACE_PDU
/*
* Show send or received PDU without ciphering. This can be use in debugging.
* encrypt: If true, the data is encrypt (send) and if false, it's decrypted (received).
* pdu: decrypted Pdu.
*/
    extern void cip_tracePdu(
        unsigned char encrypt,
        gxByteBuffer* pdu);
#endif //DLMS_TRACE_PDU

#ifdef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
    /*Called to encrypt the data using external AES Hardware Security Module.*/
    extern int gx_hsmAesEncrypt(const DLMS_AES aes, 
        gxByteBuffer* data,
        gxByteBuffer* secret,
        gxByteBuffer* output);

    /*Called to decrypt the data using external AES Hardware Security Module.*/
    extern int gx_hsmAesDecrypt(const DLMS_AES aes,
        gxByteBuffer* data,
        gxByteBuffer* secret,
        gxByteBuffer* output);

#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE

#ifdef DLMS_USE_CRC_HARDWARE_SECURITY_MODULE
    /*Called to encrypt or decrypt the data using external CRC Hardware Security Module.*/
    extern uint16_t gx_hsmCrc(const unsigned char* data, const uint16_t length);
#endif //DLMS_USE_CRC_HARDWARE_SECURITY_MODULE

#ifdef DLMS_SECURE_RANDOM_GENERATOR
    extern int gx_secureRandomBytes(
        unsigned char* data,
        unsigned short size);
#endif // DLMS_SECURE_RANDOM_GENERATOR

#ifdef  __cplusplus
}
#endif
#endif //DLMS_IGNORE_HIGH_GMAC
#endif //CHIPPERING_H
