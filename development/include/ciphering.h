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

#ifndef CHIPPERING_H
#define CHIPPERING_H
#include "gxignore.h"
#ifdef __cplusplus
extern "C"
{
#endif

#ifndef DLMS_IGNORE_HIGH_GMAC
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
        gxByteBuffer *kek;
        /* Cryptographically secure entropy; return nonzero on failure. */
        int (*random)(void *context, unsigned char *data, unsigned int count);
        void *randomContext;
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        gxPrivateKey *agreementPrivate;
        gxPublicKey *peerAgreementPublic;
        gxPrivateKey *signingPrivate;
        gxPublicKey *peerSigningPublic;
        gxPrivateKey ephemeralPrivate;
        unsigned char ephemeralReady;
#endif
    } gxGeneralCipheringKeys;

    /**
     * Initialize general-ciphering credentials and empty ephemeral-key state.
     * @param keys Credential storage to initialize; provision trusted title/key bindings afterward.
     * @note Referenced keys/KEK are application-owned. This function allocates no pointed-to credentials.
     */
    void cip_initGeneralKeys(gxGeneralCipheringKeys *keys);
    /**
     * Erase credential descriptors and embedded ephemeral material using volatile stores.
     * @param keys Initialized credential storage.
     * @note Does not free or erase external KEK/private/public key objects referenced by the structure.
     * Application remains responsible for their lifetime and secure disposal.
     */
    void cip_clearGeneralKeys(gxGeneralCipheringKeys *keys);
    /* Prepares fresh local key information. The caller fills transaction/titles.
       mode: 1 wrapped, 2 agreed; agreement: 1 one-pass, 2 static unified.
       wrappedKey is the plaintext content key, wrapped natively with KEK.
       NULL generates a fresh key using secure entropy; fails if unavailable. */
    /**
     * Prepare outbound wrapped or agreed key information using provisioned credentials.
     * @param keys Initialized trusted credential binding, with matching local and peer system titles.
     * @param metadata Outbound metadata with originator/recipient titles already populated.
     * Key-information fields are modified and may be partial on failure.
     * @param suite Security suite; content/KEK key size is 16 bytes for suites 0/1 and 32 for suite 2.
     * @param mode One for wrapped key information, two for agreed key information.
     * @param agreement Agreement form: one for one-pass, two for static unified.
     * @param wrappedKey Plaintext content key for wrapped mode, with the exact suite key size;
     * NULL requests a fresh key from the configured secure entropy source.
     * @return Zero on success or a validation/entropy/cryptographic error.
     * @note All input credential pointers remain application-owned. Calls are synchronous;
     * serialize preparation with operations sharing the embedded ephemeral-key state.
     */
    int cip_prepareGeneralKey(gxGeneralCipheringKeys *keys,
                              gxGeneralCiphering *metadata, DLMS_SECURITY_SUITE suite,
                              unsigned char mode, unsigned char agreement, gxByteBuffer *wrappedKey);

#if !defined(USE_GENERAL_CIPHERING_KEY_RESOLVER) && !defined(DLMS_IGNORE_GENERAL_CIPHERING_KEY_RESOLVER)
    /* Optional custom resolution override. Native resolution is used when NULL. Return
       an error unless all checks succeed; keySize is 16 (suites 0/1) or 32 (2).
       The temporary effective key is erased after use. */
    typedef int (*gxGeneralCipheringKeyResolver)(void *context,
                                                 const gxGeneralCiphering *metadata, DLMS_SECURITY_SUITE suite,
                                                 unsigned char encrypt, unsigned char *key, unsigned char keySize);

#endif

    typedef struct
    {
        /* Optional outbound general-ciphering metadata; application owned and
           valid for the whole exchange. Wrapped/agreed server replies require
           explicit outbound metadata, not the peer's request key information. */
        gxGeneralCiphering *generalCiphering;
        gxGeneralCipheringKeys *generalCipheringKeys;
        gxByteBuffer *generalCipheringKek;
#if !defined(USE_GENERAL_CIPHERING_KEY_RESOLVER) && !defined(DLMS_IGNORE_GENERAL_CIPHERING_KEY_RESOLVER)
        gxGeneralCipheringKeyResolver generalCipheringKeyResolver;
        void *generalCipheringKeyContext;
#endif
        /* Used security.*/
        DLMS_SECURITY security;

        /* Used security suite.*/
        DLMS_SECURITY_SUITE suite;
#ifdef USE_COMPRESSION
        /** Nonzero when the active association permits application compression. */
        unsigned char useCompression;
#endif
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
#endif /*DLMS_IGNORE_MALLOC */

        /**
        * Broadcast block cipher key.
        */
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer broadcastBlockCipherKey;
#else
    unsigned char broadcastBlockCipherKey[32];
#endif /*DLMS_IGNORE_MALLOC */

        /**
        * System title.
        */
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer systemTitle;
#else
    unsigned char systemTitle[8];
#endif /*DLMS_IGNORE_MALLOC */

        /**
        * Invocation (Frame) counter.
        */
        uint32_t invocationCounter;
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer authenticationKey;
#else
    unsigned char authenticationKey[32];
#endif /*DLMS_IGNORE_MALLOC */

        /*Dedicated key. */
#ifndef DLMS_IGNORE_MALLOC
        gxByteBuffer *dedicatedKey;
#else
    unsigned char dedicatedKey[32];
#endif /*DLMS_IGNORE_MALLOC */
        /*Is data send as a broadcast or unicast. */
        unsigned char broadcast;

#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
        /*Used certificate type.*/
        DLMS_CERTIFICATE_TYPE certificateType;
        /*Transaction Id.*/
        unsigned char *TransactionId;
        /*Private key to used to encrypt the data.*/
        gxPrivateKey *privateKey;
        /*Public key to used to decrypt the data.*/
        gxPublicKey PublicKey;
#endif
        /** Enable GeneralSigning on outbound LN application PDUs (default zero). */
        unsigned char generalSigning;
    } ciphering;

#ifdef USE_COMPRESSION
    /**
     * Define USE_COMPRESSION to link both application codec functions.
     * Called synchronously before service PDU protection. Agree on the codec
     * and limits with the peer. Neither function may reenter the session.
     * @param settings Borrowed session cipher, valid during this call.
     * @param data Borrowed attached view at position zero. Encode in place,
     * keep position zero and set size to the nonzero encoded length. Do not
     * reattach, free or retain storage. Leave bytes and size intact to skip.
     * @param compressed Initially zero. Set to one only for a smaller encoding.
     * @return Zero for success or skip, otherwise a DLMS error. Discard failed PDUs.
     */
    extern int dlms_compress(ciphering *settings, gxByteBuffer *data, unsigned char *compressed);

    /**
     * Expand a flagged PDU synchronously after protection checks.
     * @param settings Borrowed session cipher, valid during this call.
     * @param data Borrowed attached view at position zero. Validate untrusted
     * input, including encryption-only PDUs. Write in place within bb_getCapacity
     * and negotiated limits. Set size to the nonzero decoded length and leave
     * position zero. Do not reattach, free or retain storage.
     * @return Zero on success or a DLMS error. Discard failed PDUs.
     */
    extern int dlms_decompress(ciphering *settings, gxByteBuffer *data);
#endif

#if defined(USE_GENERAL_CIPHERING_KEY_RESOLVER) && defined(DLMS_IGNORE_GENERAL_CIPHERING_KEY_RESOLVER)
#error Conflicting general ciphering key resolver options
#endif
#if defined(USE_GENERAL_CIPHERING_KEY_RESOLVER) && !defined(DLMS_IGNORE_GENERAL_CIPHERING)
    /**
     * Define USE_GENERAL_CIPHERING_KEY_RESOLVER for this application function
     * or DLMS_IGNORE_GENERAL_CIPHERING_KEY_RESOLVER for native resolution only.
     * Both options remove the two callback fields. Rebuild all consumers with
     * identical flags. With neither flag the legacy callback remains available.
     * @param settings Borrowed cipher. Do not reenter this session.
     * @param metadata Borrowed wrapped or agreed key information. Validate
     * peer identity and key material before accepting untrusted metadata.
     * @param suite Requested security suite.
     * @param encrypt Nonzero for sending, zero for receiving.
     * @param key Write exactly keySize bytes on success. The library wipes the
     * temporary buffer. Do not retain any pointers after this synchronous call.
     * @param keySize Key length in bytes, 16 for suites 0/1 or 32 for suite 2.
     * @return Zero on success or a DLMS error. No automatic fallback on error.
     */
    extern int dlms_resolveGeneralKey(ciphering *settings, const gxGeneralCiphering *metadata,
                                      DLMS_SECURITY_SUITE suite, unsigned char encrypt,
                                      unsigned char *key, unsigned char keySize);
#endif

    /**
     * Check the configured signing suite, trusted title bindings and key shape.
     * @param settings Initialized, session-owned cipher context.
     * @param peer Expected remote system title, exactly eight bytes.
     * @param sending Nonzero to require a local private key and entropy provider.
     * @return Zero when credentials are configured, or a security error.
     */
    int cip_checkSigning(ciphering *settings, const unsigned char *peer, unsigned char sending);

    /**
     * Protect an application PDU using the configured suite, security level and signing key.
     * @param settings Session cipher. A successful call advances its transmit counter once.
     * @param peer Expected recipient system title (eight bytes).
     * @param transactionId Optional transaction identifier, borrowed until return.
     * @param transactionIdSize Transaction identifier length, zero to eight.
     * @param dedicated Use the session dedicated key for optional GCM protection.
     * @param data Input APDU starting at zero, replaced by its encoded envelope on success.
     * Modified work bytes are erased if cryptographic processing fails.
     * @return Zero on success, otherwise a validation, capacity or cryptographic error.
     */
    int cip_signGeneral(ciphering *settings, const unsigned char *peer, const unsigned char *transactionId,
                        unsigned char transactionIdSize, unsigned char dedicated, gxByteBuffer *data);

    /**
     * Verify a peer signature and open its application PDU synchronously.
     * @param settings Session cipher with a trusted peer signing key and expected GCM level.
     * @param peer Expected originator system title (eight bytes).
     * @param dedicated Whether the session permits a dedicated cipher key.
     * @param data Encoded envelope from position to size. Successful decryption uses this storage.
     * @param content Receives a borrowed view of the verified plaintext only on success.
     * @param transactionId Receives the signed transaction identifier (eight-byte storage).
     * @param transactionIdSize Receives the transaction identifier length.
     * @param counter Receives the GCM counter or zero for a signature-only PDU.
     * @return Zero on successful verification, otherwise a validation or cryptographic error.
     * No replay state is committed. The caller must enforce replay policy before dispatch.
     */
    int cip_openGeneralSigning(ciphering *settings, const unsigned char *peer, unsigned char dedicated,
                               gxByteBuffer *data, gxByteBuffer *content, unsigned char *transactionId,
                               unsigned char *transactionIdSize, uint32_t *counter);

    void cip_init(ciphering *target);
    void cip_clear(ciphering *target);
    /** Cipher key storage. Static builds borrow raw key bytes and heap builds
     * borrow a byte buffer. The security suite determines the key length. */
#ifndef DLMS_IGNORE_MALLOC
    typedef gxByteBuffer gxCipherKey;
#else
    typedef unsigned char gxCipherKey;
#endif

    /**
     * Encrypt data. With USE_COMPRESSION the configured handler may shrink a
     * service PDU before protection. Initiate packets and raw GMAC bypass it.
     * @param settings Initialized session cipher and application codec, if enabled.
     * @param security Protection level.
     * @param type Packet, data or tag output mode.
     * @param frameCounter Invocation counter for this operation.
     * @param tag Outer command for packets or security control for GMAC.
     * @param systemTitle Eight-byte sender title.
     * @param key Borrowed cipher key for the configured suite.
     * @param input In-place PDU starting at zero. Reserve room for protection.
     * @return Zero on success or a DLMS or codec error. Discard input on failure.
    */
    int cip_encrypt(
        ciphering *settings,
        DLMS_SECURITY security,
        DLMS_COUNT_TYPE type,
        uint32_t frameCounter,
        unsigned char tag,
        const unsigned char *systemTitle,
        gxCipherKey *key,
        gxByteBuffer *input);

    /**
     * Decrypt data and expand compressed service PDUs after protection checks.
     * @param settings Initialized session cipher and application codec, if enabled.
     * @param title Expected eight-byte sender title.
     * @param key Borrowed cipher key for the configured suite.
     * @param data In-place packet. Reserve capacity for the expanded PDU.
     * @param security Receives the security level.
     * @param suite Optional received suite.
     * @param invocationCounter Optional received invocation counter.
     * @return Zero on success or a DLMS or codec error. Discard all outputs
     * on failure. Compressed input requires USE_COMPRESSION.
    */
    int cip_decrypt(
        ciphering *settings,
        unsigned char *title,
        gxCipherKey *key,
        gxByteBuffer *data,
        DLMS_SECURITY *security,
        DLMS_SECURITY_SUITE *suite,
        uint64_t *invocationCounter);

    /* General-ciphering (0xDD). Decryption publishes metadata only after tag
       verification. The caller validates recipient/originator and replay policy. */
    /* Structural preflight only: returned fields are UNAUTHENTICATED. It does
       not change the input cursor, cipher state, or invocation counter. */
    /**
     * Perform structural preflight on an untrusted general-ciphering envelope.
     * @param settings Initialized cipher context used to check the selected suite when security is active.
     * @param metadata Optional output receiving bounded envelope fields on successful preflight.
     * @param data Initialized encoded input; its cursor and bytes remain unchanged.
     * @param security Required output receiving the claimed protection level.
     * @param suite Optional output receiving the claimed security suite.
     * @param invocationCounter Optional output receiving the claimed counter.
     * @return Zero on successful structural preflight, an input/deciphering error, or
     * DLMS_SECURITY_NOT_IMPLEMENTED when general ciphering is disabled.
     * @warning Returned fields are unauthenticated. Preflight does not validate the authentication
     * tag, bind titles, enforce replay policy, or modify live cipher/counter state.
     */
    int cip_getGeneralCiphering(ciphering *settings, gxGeneralCiphering *metadata,
                                gxByteBuffer *data, DLMS_SECURITY *security,
                                DLMS_SECURITY_SUITE *suite, uint64_t *invocationCounter);
    int cip_encryptGeneral(ciphering *settings, const gxGeneralCiphering *metadata,
                           DLMS_SECURITY security, uint32_t frameCounter,
                           gxCipherKey *key,
                           gxByteBuffer *input);
    int cip_decryptGeneral(ciphering *settings, gxGeneralCiphering *metadata,
                           gxCipherKey *key,
                           gxByteBuffer *data, DLMS_SECURITY *security,
                           DLMS_SECURITY_SUITE *suite, uint64_t *invocationCounter);

    /* Encrypt data using AES RFC3394. */
    int cip_encryptKey(
        gxByteBuffer *kek,
        gxByteBuffer *data,
        gxByteBuffer *output);

    /* Decrypt data using AES RFC3394. */
    /*Returns DLMS_ERROR_CODE_FALSE if data is not encrypted with the key. */
    int cip_decryptKey(
        gxByteBuffer *kek,
        gxByteBuffer *data,
        gxByteBuffer *output);

    /*Show decoded PDU.  */
    /* This can be used to show decoded PDU.  */
    /*In default this is not used. */
    /*It's used after DLMS_TRACE_PDU is defined. */
#ifdef DLMS_TRACE_PDU
    /*
* Show send or received PDU without ciphering. This can be use in debugging.
* encrypt: If true, the data is encrypt (send) and if false, it's decrypted (received).
* pdu: decrypted Pdu.
*/
    extern void cip_tracePdu(
        unsigned char encrypt,
        gxByteBuffer *pdu);
#endif /*DLMS_TRACE_PDU */

#ifdef DLMS_USE_GMAC_HARDWARE_SECURITY_MODULE
    /**
     * Compute a DLMS GCM authentication tag synchronously. All buffers are
     * borrowed for this call only. Serialize access to shared hardware.
     * The nonce is title followed by the big-endian counter. AAD consists of
     * sc, authenticationKey and header, in order. For authentication only,
     * append payload to AAD and use empty ciphertext. Otherwise authenticate
     * payload as ciphertext. Do not encrypt or decrypt the payload here.
     * @param aes AES key size (128 or 256 bits).
     * @param key Raw AES key of the selected size.
     * @param security Authentication or authenticated encryption.
     * @param title Eight-byte originator system title.
     * @param counter Invocation counter.
     * @param sc Security control byte.
     * @param authenticationKey Authentication key of the selected AES size.
     * @param header Optional general ciphering header.
     * @param headerSize Header length in bytes.
     * @param payload Plaintext or ciphertext, optional when empty.
     * @param payloadSize Payload length in bytes.
     * @param tag Write the first 12 bytes of the computed tag.
     * @return Zero on success or a DLMS error. No software retry.
     */
    extern int gx_hsmGmac(DLMS_AES aes, const unsigned char* key, DLMS_SECURITY security, const unsigned char* title,
                          uint32_t counter, unsigned char sc, const unsigned char* authenticationKey,
                          const unsigned char* header, uint32_t headerSize, const unsigned char* payload,
                          uint32_t payloadSize, unsigned char* tag);
#endif

#ifdef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
    /*Called to encrypt the data using external AES Hardware Security Module.*/
    extern int gx_hsmAesEncrypt(const DLMS_AES aes,
                                gxByteBuffer *data,
                                gxByteBuffer *secret,
                                gxByteBuffer *output);

    /*Called to decrypt the data using external AES Hardware Security Module.*/
    extern int gx_hsmAesDecrypt(const DLMS_AES aes,
                                gxByteBuffer *data,
                                gxByteBuffer *secret,
                                gxByteBuffer *output);

#endif /*DLMS_USE_AES_HARDWARE_SECURITY_MODULE */

#ifdef DLMS_USE_CRC_HARDWARE_SECURITY_MODULE
    /*Called to encrypt or decrypt the data using external CRC Hardware Security Module.*/
    extern uint16_t gx_hsmCrc(const unsigned char *data, const uint16_t length);
#endif /*DLMS_USE_CRC_HARDWARE_SECURITY_MODULE */

#endif /*DLMS_IGNORE_HIGH_GMAC */

#ifdef DLMS_SECURE_RANDOM_GENERATOR
    /**
     * Fill the entire buffer using a cryptographically secure platform source.
     * @param data Borrowed writable storage for at least size bytes. Do not retain
     * or free this pointer.
     * @param size Number of random bytes required; HLS requests 16 or 32 bytes.
     * @return Zero only if every byte was generated; otherwise a nonzero Gurux
     * error code. Partial output is discarded by the challenge generator.
     * @note Implemented by the application when DLMS_SECURE_RANDOM_GENERATOR is
     * defined. The application defines blocking, timeouts and thread safety.
     * Never substitute deterministic output when the random source fails.
     */
    extern int gx_secureRandomBytes(
        unsigned char *data,
        unsigned short size);
#endif /* DLMS_SECURE_RANDOM_GENERATOR */

#ifdef __cplusplus
}
#endif
#endif /*CHIPPERING_H */
