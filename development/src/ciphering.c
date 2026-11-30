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

#include "../include/gxignore.h"
#include "../include/gxmem.h"
#ifndef DLMS_IGNORE_HIGH_GMAC

#if defined(_WIN32) || defined(_WIN64) || defined(__linux__)
#include <assert.h>
#endif

#if defined(USE_AVR) || defined(ARDUINO_ARCH_AVR)
//If AVR is used.
#include <avr/pgmspace.h>
#endif //#if defined(USE_AVR) || defined(ARDUINO_ARCH_AVR)

#if _MSC_VER > 1400
#include <crtdbg.h>
#endif
#include <string.h>
#include "../include/enums.h"
#include "../include/errorcodes.h"
#include "../include/ciphering.h"
#include "../include/helpers.h"
#include "../include/gxaes.h"
#include "../include/gxecdsa.h"

#if defined(DLMS_DEBUG) || defined(DLMS_NOTIFY_AUTHENTICATION_ERROR)
#include "../include/serverevents.h"
#endif //defined(DLMS_DEBUG) || defined(DLMS_NOTIFY_AUTHENTICATION_ERROR)

static unsigned char AUTHENTICATION_KEY_SIZE(DLMS_AES aes)
{
    return aes == DLMS_AES_128 ? 16 : 32;
}

#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE

/*Initialize GCM.*/
static int gxgcm_init(
    const DLMS_AES aes,
    unsigned char* cipherKey,
    unsigned char* roundKeys)
{
    gxaes_keyExpansion(aes, cipherKey, roundKeys);
    return 0;
}
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE

// Increase the block counter.
static void gxgcm_increaseBlockCounter(gxByteBuffer* nonceAndCounter,
    uint32_t counter)
{
    nonceAndCounter->size = 12;
    bb_setUInt32(nonceAndCounter, counter);
}

static int gxgcm_transformBlock(
    const DLMS_AES aes,
    const unsigned char* systemTitle,
    const uint32_t counter,
    unsigned char* data,
    const uint32_t length,
    uint32_t algorithmInitialblockCounter,
    unsigned char* roundKeys)
{
    gxByteBuffer nonceAndCounter;
    unsigned char NONSE[16];
    bb_attach(&nonceAndCounter, NONSE, 0, 16);
    bb_set(&nonceAndCounter, systemTitle, 8);
    bb_setUInt32(&nonceAndCounter, counter);
    bb_setUInt32(&nonceAndCounter, algorithmInitialblockCounter);

    uint16_t inputOffset = 0;
    uint32_t pos, pos2, count;
    unsigned char counterModeBlock[16] = { 0 };
    for (pos = 0; pos < length; pos += 16)
    {
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
        gxaes_cipher(aes, 1, NONSE, roundKeys, counterModeBlock);
#else
        gxByteBuffer cbm, secret;
        BB_ATTACH(cbm, counterModeBlock, 0);
        bb_attach(&secret, roundKeys, aes == DLMS_AES_128 ? 16 : 32,
            aes == DLMS_AES_128 ? 16 : 32);
        gx_hsmAesEncrypt(aes, &nonceAndCounter, &secret, &cbm);
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
        gxgcm_increaseBlockCounter(&nonceAndCounter, ++algorithmInitialblockCounter);
        count = length - pos < 16 ? length - pos : 16;
        for (pos2 = 0; pos2 != count; ++pos2)
        {
            data[inputOffset] ^= counterModeBlock[pos2];
            ++inputOffset;
        }
    }
    return 0;
}

// Make Xor for 128 bits.
static void gxgcm_xor(unsigned char* block, unsigned char* value)
{
    unsigned char pos;
    for (pos = 0; pos != 16; ++pos)
    {
        block[pos] ^= value[pos];
    }
}

// Shift block to right.
static void gxgcm_shiftRight(unsigned char* block)
{
    uint32_t val = GETU32(block + 12);
    val >>= 1;
    if (block[11] & 0x01)
    {
        val |= 0x80000000;
    }
    PUT32(block + 12, val);

    val = GETU32(block + 8);
    val >>= 1;
    if (block[7] & 0x01)
        val |= 0x80000000;
    PUT32(block + 8, val);

    val = GETU32(block + 4);
    val >>= 1;
    if (block[3] & 0x01)
        val |= 0x80000000;
    PUT32(block + 4, val);

    val = GETU32(block);
    val >>= 1;
    PUT32(block, val);
}

static void gxgcm_multiplyH(unsigned char* y, unsigned char* h)
{
    unsigned char i, j;
    unsigned char tmp[16];
    unsigned char z[16] = { 0 };
    memcpy(tmp, h, 16);
    //Loop every byte.
    for (i = 0; i != 16; ++i)
    {
        //Loop every bit.
        for (j = 0; j != 8; j++)
        {
            if ((y[i] & (1 << (7 - j))) != 0)
            {
                gxgcm_xor(z, &tmp[0]);
            }
            //If last bit.
            if ((tmp[15] & 0x01) != 0)
            {
                gxgcm_shiftRight(&tmp[0]);
                tmp[0] ^= 0xe1;
            }
            else
            {
                gxgcm_shiftRight(&tmp[0]);
            }
        }
    }
    memcpy(y, z, 16);
}

// Count GHASH.
static void gxgcm_getGHash(
    const DLMS_SECURITY security,
    const DLMS_AES aes,
    unsigned char tag,
    unsigned char* authenticationKey,
    gxByteBuffer* value,
    uint32_t lenA,
    uint32_t lenC,
    unsigned char* Y,
    unsigned char* key)
{
    unsigned char EMPTY[16] = { 0 };
    unsigned char H[32] = { 0 };
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
    gxaes_cipher(aes, 1, EMPTY, key, H);
#else
    gxByteBuffer e, h, secret;
    BB_ATTACH(e, EMPTY, sizeof(EMPTY));
    BB_ATTACH(h, H, 0);
    bb_attach(&secret, key, (aes == DLMS_AES_128) ? 16 : 32, (aes == DLMS_AES_128) ? 16 : 32);
    gx_hsmAesEncrypt(aes, &e, &secret, &h);
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
    uint32_t cnt, pos;
    unsigned char X[16];
    //Handle tag and authentication key.
    memset(X, 0, 16);
    memset(Y, 0, 16);
    X[0] = tag;
    memcpy(X + 1, authenticationKey, 15);
    gxgcm_xor(Y, X);
    gxgcm_multiplyH(Y, H);
    uint32_t available = AUTHENTICATION_KEY_SIZE(aes);
    if (available > 15)
    {
        available -= 15;
        if (available > 16)
        {
            //If key size is 32 bytes.
            available = 16;
            memcpy(&X[0], authenticationKey + 15, available);
            gxgcm_xor(Y, X);
            gxgcm_multiplyH(Y, H);
            available = AUTHENTICATION_KEY_SIZE(aes) - 31;
            //Add the authentication key remaining.
            memcpy(&X[0], authenticationKey + 31, available);
        }
        else
        {
            //Add the authentication key remaining.
            memcpy(&X[0], authenticationKey + 15, available);
        }
    }
    //Count appended zeroes to fill data to 128 bits.
    if (security == DLMS_SECURITY_AUTHENTICATION)
    {
        //Plain text.
    }
    else
    {
        //Plain text.
        memset(X + available, 0, 16 - available);
        available = 0;
        gxgcm_xor(Y, X);
        gxgcm_multiplyH(Y, H);
    }
    for (pos = 0; pos < bb_available(value);)
    {
        memset(X + available, 0, 16 - available);
        cnt = bb_available(value) - pos;
        if (cnt > 16 - available)
        {
            cnt = 16 - available;
        }
        memcpy(X + available, value->data + value->position + pos, cnt);
        gxgcm_xor(Y, X);
        gxgcm_multiplyH(Y, H);
        pos += cnt;
        available = 0;
    }
    if (available)
    {
        memset(X + available, 0, 16 - available);
        gxgcm_xor(Y, X);
        gxgcm_multiplyH(Y, H);
    }
    PUT32(X, 0L);
    PUT32(X + 4, lenA);
    PUT32(X + 8, 0L);
    PUT32(X + 12, lenC);
    gxgcm_xor(Y, X);
    gxgcm_multiplyH(Y, H);
}

static int gxgcm_getTag(
    const DLMS_SECURITY security,
    const DLMS_AES aes,
    DLMS_COUNT_TYPE type,
    const unsigned char* systemTitle,
    const uint32_t frameCounter,
    unsigned char* authenticationKey,
    const unsigned char tag,
    gxByteBuffer* value,
    gxByteBuffer* aTag,
    unsigned char* key)
{
    int ret;
    //Length of the crypted data.
    uint32_t lenC = 0;
    //Length of the authenticated data.
    uint32_t lenA = (1 + AUTHENTICATION_KEY_SIZE(aes)) * 8;
    if (security == DLMS_SECURITY_AUTHENTICATION)
    {
        //If data is not ciphered.
        lenA += 8 * bb_available(value);
    }
    else
    {
        lenC = 8 * bb_available(value);
    }
    unsigned char hash[16];
    gxgcm_getGHash(security, aes, tag, authenticationKey,
        value, lenA, lenC, &hash[0], key);
    ret = gxgcm_transformBlock(aes, systemTitle, frameCounter,
        hash, sizeof(hash), 1,
        key);
    if (ret == 0)
    {
        if (type == DLMS_COUNT_TYPE_TAG)
        {
            aTag->size = 0;
        }
        ret = bb_set(aTag, &hash[0], 12);
    }
    return ret;
}


void cip_initGeneralKeys(gxGeneralCipheringKeys* keys)
{
    memset(keys, 0, sizeof(*keys));
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
    priv_init(&keys->ephemeralPrivate);
#endif
}

void cip_clearGeneralKeys(gxGeneralCipheringKeys* keys)
{
    volatile unsigned char* p = (volatile unsigned char*)keys;
    size_t n = sizeof(*keys);
    while (n--) *p++ = 0;
}

static int cip_generalTitles(gxGeneralCipheringKeys* keys,
    const gxGeneralCiphering* m, unsigned char encrypt)
{
    if (keys == NULL ||
        memcmp(m->originatorSystemTitle, encrypt ? keys->localSystemTitle : keys->peerSystemTitle, 8) ||
        memcmp(m->recipientSystemTitle, encrypt ? keys->peerSystemTitle : keys->localSystemTitle, 8))
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    return 0;
}

int cip_prepareGeneralKey(gxGeneralCipheringKeys* keys,
    gxGeneralCiphering* m, DLMS_SECURITY_SUITE suite,
    unsigned char mode, unsigned char agreement, gxByteBuffer* wrappedKey)
{
    int ret;
    gxByteBuffer out;
    unsigned char size = suite == DLMS_SECURITY_SUITE_V2 ? 32 : 16;
    if ((ret = cip_generalTitles(keys, m, 1)) != 0) return ret;
    m->keyInfoPresent = 1;
    m->keyInfoChoice = mode;
    m->keyCipheredDataSize = 0;
    m->keyParametersSize = 0;
    if (mode == 1)
    {
        unsigned char fresh[32];
        gxByteBuffer generated;
        if (keys->kek == NULL || keys->kek->size != size ||
            (wrappedKey != NULL && wrappedKey->size != size)) return DLMS_ERROR_CODE_INVALID_PARAMETER;
        if (wrappedKey == NULL)
        {
            if (keys->random != NULL) ret = keys->random(keys->randomContext, fresh, size);
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
            else ret = gxecdsa_random(fresh, size);
#else
            else ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif
            if (ret != 0)
            {
                volatile unsigned char* p = fresh; unsigned int n = sizeof(fresh);
                while (n--) *p++ = 0;
                return ret;
            }
            bb_attach(&generated, fresh, size, size);
            wrappedKey = &generated;
        }
        m->keyId = 0;
        bb_attach(&out, m->keyCipheredData, 0, sizeof(m->keyCipheredData));
        ret = cip_encryptKey(keys->kek, wrappedKey, &out);
        { volatile unsigned char* p = fresh; unsigned int n = sizeof(fresh); while (n--) *p++ = 0; }
        if (ret == 0) m->keyCipheredDataSize = (uint16_t)out.size;
        return ret;
    }
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
    if (mode == 2 && suite != DLMS_SECURITY_SUITE_V0 && (agreement == 1 || agreement == 2))
    {
        ECC scheme = suite == DLMS_SECURITY_SUITE_V2 ? ECC_P384 : ECC_P256;
        unsigned char raw[97], signedData[97];
        gxByteBuffer pub, data;
        gxPublicKey ephemeral;
        if (keys->agreementPrivate == NULL || keys->peerAgreementPublic == NULL ||
            keys->agreementPrivate->scheme != scheme || keys->peerAgreementPublic->scheme != scheme)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        m->keyParametersSize = 1; m->keyParameters[0] = agreement;
        if (agreement == 2) return 0;
        if (keys->signingPrivate == NULL || keys->signingPrivate->scheme != scheme)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        keys->ephemeralReady = 0;
        priv_clear(&keys->ephemeralPrivate); priv_init(&keys->ephemeralPrivate);
        pub_init(&ephemeral);
        ret = gxecdsa_generateKeyPair(scheme, &ephemeral, &keys->ephemeralPrivate);
        if (ret != 0) return ret;
        bb_attach(&pub, raw, 0, sizeof(raw));
        ret = bb_set(&pub, ephemeral.rawValue.data, ephemeral.rawValue.size);
        if (ret == 0 && pub.size != (suite == DLMS_SECURITY_SUITE_V2 ? 97 : 65))
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        if (ret == 0)
        {
            memcpy(m->keyCipheredData, pub.data + 1, pub.size - 1);
            signedData[0] = agreement;
            memcpy(signedData + 1, pub.data + 1, pub.size - 1);
            bb_attach(&data, signedData, pub.size, sizeof(signedData));
            bb_attach(&out, m->keyCipheredData + pub.size - 1, 0,
                sizeof(m->keyCipheredData) - pub.size + 1);
            ret = gxecdsa_sign(keys->signingPrivate, &data, &out);
            if (ret == 0)
            {
                m->keyCipheredDataSize = (uint16_t)(pub.size - 1 + out.size);
                keys->ephemeralReady = 1;
            }
        }
        pub_clear(&ephemeral);
        return ret;
    }
#else
    (void)agreement;
#endif
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
}

static int cip_resolveGeneralKey(gxGeneralCipheringKeys* keys,
    const gxGeneralCiphering* m, DLMS_SECURITY_SUITE suite,
    unsigned char encrypt, unsigned char* key, unsigned char keySize)
{
    int ret;
    gxByteBuffer in, out;
    if ((ret = cip_generalTitles(keys, m, encrypt)) != 0) return ret;
    if (m->keyInfoChoice == 1)
    {
        if (m->keyId != 0 || m->keyParametersSize != 0 || keys->kek == NULL ||
            keys->kek->size != keySize || m->keyCipheredDataSize != keySize + 8)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        bb_attach(&in, (unsigned char*)m->keyCipheredData, m->keyCipheredDataSize, m->keyCipheredDataSize);
        bb_attach(&out, key, 0, keySize);
        ret = cip_decryptKey(keys->kek, &in, &out);
        if (ret == 0 && out.size != keySize) ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        return ret;
    }
#if defined(DLMS_SECURITY_SUITE_1) || defined(DLMS_SECURITY_SUITE_2)
    if (m->keyInfoChoice == 2 && suite != DLMS_SECURITY_SUITE_V0 &&
        m->keyParametersSize == 1 && (m->keyParameters[0] == 1 || m->keyParameters[0] == 2))
    {
        unsigned char secret[48], info[32], raw[97], signedData[97];
        unsigned char width = suite == DLMS_SECURITY_SUITE_V2 ? 48 : 32;
        ECC scheme = suite == DLMS_SECURITY_SUITE_V2 ? ECC_P384 : ECC_P256;
        gxByteBuffer z, other, data, signature;
        gxPrivateKey* privateKey = keys->agreementPrivate;
        gxPublicKey ephemeral, *publicKey = keys->peerAgreementPublic;
        pub_init(&ephemeral);
        if (privateKey == NULL || privateKey->scheme != scheme)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        if (m->keyParameters[0] == 1)
        {
            if (m->keyCipheredDataSize != 4 * width)
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            if (encrypt)
            {
                if (!keys->ephemeralReady || publicKey == NULL)
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                privateKey = &keys->ephemeralPrivate;
                /* Bind the prepared metadata to this exact private ephemeral. */
                if (privateKey->publicKey.rawValue.size != 1 + 2 * width ||
                    memcmp(privateKey->publicKey.rawValue.data + 1, m->keyCipheredData, 2 * width))
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else
            {
                if (keys->peerSigningPublic == NULL || keys->peerSigningPublic->scheme != scheme)
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                signedData[0] = 1;
                memcpy(signedData + 1, m->keyCipheredData, 2 * width);
                bb_attach(&data, signedData, 1 + 2 * width, sizeof(signedData));
                bb_attach(&signature, (unsigned char*)m->keyCipheredData + 2 * width, 2 * width, 2 * width);
                if ((ret = gxecdsa_verify(keys->peerSigningPublic, &signature, &data)) != 0) return ret;
                raw[0] = 4; memcpy(raw + 1, m->keyCipheredData, 2 * width);
                bb_attach(&in, raw, 1 + 2 * width, sizeof(raw));
                if ((ret = pub_fromRawBytes(&ephemeral, &in)) != 0) return ret;
                publicKey = &ephemeral;
            }
        }
        else if (m->keyCipheredDataSize != 0 || m->transactionIdSize > 8)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        if (publicKey == NULL || publicKey->scheme != scheme)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        bb_attach(&z, secret, 0, sizeof(secret));
        ret = gxecdsa_generateSecret(privateKey, publicKey, &z);
        bb_attach(&other, info, 0, sizeof(info));
        if (ret == 0)
        {
            const unsigned char oid[] = {0x60,0x85,0x74,0x05,0x08,0x03};
            bb_set(&other, oid, sizeof(oid));
            bb_setUInt8(&other, suite == DLMS_SECURITY_SUITE_V2 ? 1 : 0);
            bb_set(&other, m->originatorSystemTitle, 8);
            if (m->keyParameters[0] == 2)
            {
                bb_setUInt8(&other, m->transactionIdSize);
                bb_set(&other, m->transactionId, m->transactionIdSize);
            }
            bb_set(&other, m->recipientSystemTitle, 8);
            bb_attach(&out, key, 0, keySize);
            ret = gxecdsa_deriveKey(scheme, &z, &other, &out);
        }
        { volatile unsigned char* p = secret; unsigned int n = sizeof(secret); while (n--) *p++ = 0; }
        pub_clear(&ephemeral);
        return ret;
    }
#endif
    return DLMS_ERROR_CODE_INVALID_PARAMETER;
}

#ifndef DLMS_IGNORE_GENERAL_CIPHERING
/* General-ciphering uses Table 46 AAD, including the five A-XDR OCTET
   STRING lengths and values, but excluding key-info and ciphered-content. */
static int cip_generalWriteField(gxByteBuffer* out, const unsigned char* value, uint16_t size)
{
    int ret = hlp_setObjectCount(size, out);
    return ret == 0 ? bb_set(out, value, size) : ret;
}

/* Decode a bounded, definite A-XDR length without the truncation permitted
   by the legacy 16-bit object-count helper. */
static int cip_generalCount(gxByteBuffer* in, uint16_t* size)
{
    unsigned char first, octet, count, pos;
    uint32_t value = 0;
    if (bb_getUInt8(in, &first) != 0)
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    if (first < 0x80) { *size = first; return 0; }
    count = first & 0x7F;
    if (count == 0 || count > 2)
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    for (pos = 0; pos != count; ++pos)
    {
        if (bb_getUInt8(in, &octet) != 0 || (pos == 0 && octet == 0))
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        value = (value << 8) | octet;
    }
    if (value < 0x80 || (count == 2 && value < 0x100))
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    *size = (uint16_t)value;
    return 0;
}

static int cip_generalReadField(gxByteBuffer* in, unsigned char* value,
    uint16_t capacity, uint16_t* size)
{
    int ret = cip_generalCount(in, size);
    if (ret != 0 || *size > capacity || *size > bb_available(in))
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    return bb_get(in, value, *size);
}

static int cip_generalHeader(gxByteBuffer* header, const gxGeneralCiphering* m,
    uint32_t* aadSize)
{
    int ret;
    if (m == NULL || m->transactionIdSize > 8 || m->dateTimeSize > 12 ||
        m->otherInformationSize > sizeof(m->otherInformation) ||
        m->keyParametersSize > sizeof(m->keyParameters) ||
        m->keyCipheredDataSize > sizeof(m->keyCipheredData) || m->keyInfoPresent > 1)
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    if ((ret = bb_setUInt8(header, DLMS_COMMAND_GENERAL_CIPHERING)) != 0 ||
        (ret = cip_generalWriteField(header, m->transactionId, m->transactionIdSize)) != 0 ||
        (ret = cip_generalWriteField(header, m->originatorSystemTitle, 8)) != 0 ||
        (ret = cip_generalWriteField(header, m->recipientSystemTitle, 8)) != 0 ||
        (ret = cip_generalWriteField(header, m->dateTime, m->dateTimeSize)) != 0 ||
        (ret = cip_generalWriteField(header, m->otherInformation, m->otherInformationSize)) != 0)
        return ret;
    *aadSize = header->size - 1;
    if ((ret = bb_setUInt8(header, m->keyInfoPresent)) != 0 || !m->keyInfoPresent)
        return ret;
    if (m->keyInfoChoice > 2 ||
        ((m->keyInfoChoice == 0 || m->keyInfoChoice == 1) && m->keyId > (m->keyInfoChoice == 0 ? 1 : 0)))
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    if ((ret = bb_setUInt8(header, m->keyInfoChoice)) != 0)
        return ret;
    if (m->keyInfoChoice != 2)
        ret = bb_setUInt8(header, m->keyId);
    else
        ret = cip_generalWriteField(header, m->keyParameters, m->keyParametersSize);
    if (ret == 0 && m->keyInfoChoice != 0)
        ret = cip_generalWriteField(header, m->keyCipheredData, m->keyCipheredDataSize);
    return ret;
}

static int cip_generalParse(gxByteBuffer* in, gxGeneralCiphering* m,
    uint32_t* aadStart, uint32_t* aadSize, uint16_t* contentSize)
{
    int ret;
    uint16_t size;
    unsigned char command;
    memset(m, 0, sizeof(*m));
    if ((ret = bb_getUInt8(in, &command)) != 0 || command != DLMS_COMMAND_GENERAL_CIPHERING)
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    *aadStart = in->position;
    if ((ret = cip_generalReadField(in, m->transactionId, 8, &size)) != 0)
        return ret;
    m->transactionIdSize = (unsigned char)size;
    if ((ret = cip_generalReadField(in, m->originatorSystemTitle, 8, &size)) != 0 || size != 8 ||
        (ret = cip_generalReadField(in, m->recipientSystemTitle, 8, &size)) != 0 || size != 8)
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    if ((ret = cip_generalReadField(in, m->dateTime, 12, &size)) != 0)
        return ret;
    m->dateTimeSize = (unsigned char)size;
    if ((ret = cip_generalReadField(in, m->otherInformation, sizeof(m->otherInformation), &m->otherInformationSize)) != 0)
        return ret;
    *aadSize = in->position - *aadStart;
    if ((ret = bb_getUInt8(in, &m->keyInfoPresent)) != 0 || m->keyInfoPresent > 1)
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    if (m->keyInfoPresent)
    {
        if ((ret = bb_getUInt8(in, &m->keyInfoChoice)) != 0 || m->keyInfoChoice > 2)
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        if (m->keyInfoChoice != 2)
        {
            if ((ret = bb_getUInt8(in, &m->keyId)) != 0 || m->keyId > (m->keyInfoChoice == 0 ? 1 : 0))
                return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
        else
        {
            if ((ret = cip_generalReadField(in, m->keyParameters, sizeof(m->keyParameters), &size)) != 0)
                return ret;
            m->keyParametersSize = (unsigned char)size;
        }
        if (m->keyInfoChoice != 0 &&
            (ret = cip_generalReadField(in, m->keyCipheredData, sizeof(m->keyCipheredData), &m->keyCipheredDataSize)) != 0)
            return ret;
    }
    if ((ret = cip_generalCount(in, contentSize)) != 0 || *contentSize != bb_available(in))
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    return 0;
}

/* Volatile stores prevent the compiler from removing sensitive-key cleanup. */
static void cip_generalWipe(unsigned char* p, uint16_t size)
{
    volatile unsigned char* v = p;
    while (size-- != 0) *v++ = 0;
}

static int cip_generalKey(ciphering* settings, const gxGeneralCiphering* m,
    DLMS_SECURITY_SUITE suite, unsigned char encrypt,
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer* supplied,
#else
    unsigned char* supplied,
#endif
    unsigned char* effective)
{
    unsigned char size = suite == DLMS_SECURITY_SUITE_V2 ? 32 : 16;
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer* selected = supplied;
#else
    unsigned char* selected = supplied;
#endif
    if (m->keyInfoPresent && m->keyInfoChoice != 0)
    {
        if (settings->generalCipheringKeyResolver == NULL)
        {
            if (m->keyInfoChoice == 1 && settings->generalCipheringKek != NULL &&
                (settings->generalCipheringKeys == NULL || settings->generalCipheringKeys->kek == NULL))
            {
                gxGeneralCipheringKeys temporary;
                cip_initGeneralKeys(&temporary);
                memcpy(temporary.localSystemTitle, encrypt ? m->originatorSystemTitle : m->recipientSystemTitle, 8);
                memcpy(temporary.peerSystemTitle, encrypt ? m->recipientSystemTitle : m->originatorSystemTitle, 8);
                temporary.kek = settings->generalCipheringKek;
                return cip_resolveGeneralKey(&temporary, m, suite, encrypt, effective, size);
            }
            return cip_resolveGeneralKey(settings->generalCipheringKeys, m, suite, encrypt, effective, size);
        }
        return settings->generalCipheringKeyResolver(settings->generalCipheringKeyContext,
            m, suite, encrypt, effective, size);
    }
    if (m->keyInfoPresent)
    {
#ifndef DLMS_IGNORE_MALLOC
        selected = m->keyId == 0 ? &settings->blockCipherKey : &settings->broadcastBlockCipherKey;
#else
        selected = m->keyId == 0 ? settings->blockCipherKey : settings->broadcastBlockCipherKey;
#endif
    }
#ifndef DLMS_IGNORE_MALLOC
    if (selected == NULL || selected->size != size || settings->authenticationKey.size != size)
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    memcpy(effective, selected->data, size);
#else
    if (selected == NULL) return DLMS_ERROR_CODE_INVALID_PARAMETER;
    memcpy(effective, selected, size);
#endif
    return 0;
}

static int cip_generalAes(DLMS_AES aes, unsigned char* key,
    unsigned char* in, unsigned char* out)
{
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
    gxaes_cipher(aes, 1, in, key, out);
    return 0;
#else
    gxByteBuffer input, output, secret;
    bb_attach(&input, in, 16, 16);
    bb_attach(&output, out, 0, 16);
    bb_attach(&secret, key, aes == DLMS_AES_128 ? 16 : 32, aes == DLMS_AES_128 ? 16 : 32);
    return gx_hsmAesEncrypt(aes, &input, &secret, &output);
#endif
}

static void cip_generalHash(unsigned char* y, unsigned char* h,
    unsigned char* block, unsigned char* used, const unsigned char* p, uint32_t size)
{
    while (size-- != 0)
    {
        block[(*used)++] = *p++;
        if (*used == 16)
        {
            gxgcm_xor(y, block);
            gxgcm_multiplyH(y, h);
            *used = 0;
            memset(block, 0, 16);
        }
    }
}

static int cip_generalTag(ciphering* settings, DLMS_AES aes, unsigned char* key,
    unsigned char sc, uint32_t counter, const unsigned char* title,
    const unsigned char* header, uint32_t headerSize,
    const unsigned char* payload, uint32_t payloadSize, unsigned char* tag)
{
    unsigned char h[16], zero[16] = { 0 }, y[16] = { 0 }, block[16] = { 0 };
    unsigned char used = 0, mask[16];
    uint32_t aadSize = 1 + AUTHENTICATION_KEY_SIZE(aes) + headerSize;
    uint32_t cipherSize = (sc & 0x30) == DLMS_SECURITY_AUTHENTICATION ? 0 : payloadSize;
    int ret = cip_generalAes(aes, key, zero, h);
    if (ret != 0) return ret;
    cip_generalHash(y, h, block, &used, &sc, 1);
    cip_generalHash(y, h, block, &used,
#ifndef DLMS_IGNORE_MALLOC
        settings->authenticationKey.data,
#else
        settings->authenticationKey,
#endif
        AUTHENTICATION_KEY_SIZE(aes));
    cip_generalHash(y, h, block, &used, header, headerSize);
    if ((sc & 0x30) == DLMS_SECURITY_AUTHENTICATION)
    {
        cip_generalHash(y, h, block, &used, payload, payloadSize);
        aadSize += payloadSize;
    }
    if (used != 0) { gxgcm_xor(y, block); gxgcm_multiplyH(y, h); }
    memset(block, 0, 16); used = 0;
    if (cipherSize != 0) cip_generalHash(y, h, block, &used, payload, cipherSize);
    if (used != 0) { gxgcm_xor(y, block); gxgcm_multiplyH(y, h); }
    memset(block, 0, 16);
    PUT32(block, aadSize >> 29); PUT32(block + 4, aadSize << 3);
    PUT32(block + 8, cipherSize >> 29); PUT32(block + 12, cipherSize << 3);
    gxgcm_xor(y, block); gxgcm_multiplyH(y, h);
    memcpy(block, title, 8); PUT32(block + 8, counter); PUT32(block + 12, 1);
    if ((ret = cip_generalAes(aes, key, block, mask)) == 0)
    {
        unsigned char pos;
        for (pos = 0; pos != 12; ++pos) tag[pos] = y[pos] ^ mask[pos];
    }
    return ret;
}

static int cip_generalCtr(DLMS_AES aes, unsigned char* key,
    const unsigned char* title, uint32_t counter, unsigned char* data, uint32_t size)
{
    unsigned char nonce[16], block[16];
    uint32_t pos, count, i, ctr = 2;
    int ret;
    memcpy(nonce, title, 8); PUT32(nonce + 8, counter);
    for (pos = 0; pos < size; pos += count)
    {
        PUT32(nonce + 12, ctr); ++ctr;
        if ((ret = cip_generalAes(aes, key, nonce, block)) != 0)
        {
            /* A failing HSM must not leave any partially decrypted plaintext. */
            cip_generalWipe(data, (uint16_t)size);
            return ret;
        }
        count = size - pos < 16 ? size - pos : 16;
        for (i = 0; i != count; ++i) data[pos + i] ^= block[i];
    }
    return 0;
}

int cip_encryptGeneral(ciphering* settings, const gxGeneralCiphering* m,
    DLMS_SECURITY security, uint32_t frameCounter,
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer* key,
#else
    unsigned char* key,
#endif
    gxByteBuffer* input)
{
    unsigned char headerData[640], effective[32] = { 0 }, roundKeys[240], tag[12];
    gxByteBuffer header;
    uint32_t aadSize;
    int ret;
    uint32_t requiredSize;
    unsigned char sc, keySize;
    unsigned char* aesKey;
    DLMS_AES aes;
    if (settings == NULL || input == NULL || input->position != 0 ||
        input->size > bb_getCapacity(input) || (input->size != 0 && input->data == NULL) ||
        settings->invocationCounter == 0xFFFFFFFFUL ||
        settings->suite > DLMS_SECURITY_SUITE_V2 ||
        (security != DLMS_SECURITY_AUTHENTICATION && security != DLMS_SECURITY_ENCRYPTION &&
         security != DLMS_SECURITY_AUTHENTICATION_ENCRYPTION) || frameCounter == 0xFFFFFFFFUL)
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    bb_attach(&header, headerData, 0, sizeof(headerData));
    ret = cip_generalHeader(&header, m, &aadSize);
    if (ret != 0) return ret;
    /* The public parser uses the library's 16-bit A-XDR count API. */
    if (input->size > 65535UL - 5 - (security == DLMS_SECURITY_ENCRYPTION ? 0 : 12))
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    sc = (unsigned char)(security | settings->suite);
    keySize = settings->suite == DLMS_SECURITY_SUITE_V2 ? 32 : 16;
    aes = keySize == 32 ? DLMS_AES_256 : DLMS_AES_128;
#ifndef DLMS_IGNORE_MALLOC
    if (settings->authenticationKey.size != keySize) return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif
    ret = cip_generalKey(settings, m, settings->suite, 1, key, effective);
    if (ret == 0) ret = hlp_setObjectCount(5 + input->size + (security == DLMS_SECURITY_ENCRYPTION ? 0 : 12), &header);
    if (ret == 0) ret = bb_setUInt8(&header, sc);
    if (ret == 0) ret = bb_setUInt32(&header, frameCounter);
    requiredSize = input->size + header.size + (security == DLMS_SECURITY_ENCRYPTION ? 0 : 12);
#if !defined(GX_DLMS_BYTE_BUFFER_SIZE_32) && (defined(GX_DLMS_MICROCONTROLLER) || (!defined(_WIN32) && !defined(_WIN64) && !defined(__linux__)))
    /* The high capacity bit denotes attached storage in 16-bit buffers. */
    if (ret == 0 && requiredSize > 0x7FFF) ret = DLMS_ERROR_CODE_OUTOFMEMORY;
#endif
    if (ret == 0) ret = bb_capacity(input, requiredSize);
    if (ret == 0)
    {
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
        gxgcm_init(aes, effective, roundKeys); aesKey = roundKeys;
#else
        aesKey = effective;
#endif
        if (security != DLMS_SECURITY_AUTHENTICATION)
            ret = cip_generalCtr(aes, aesKey, m->originatorSystemTitle, frameCounter, input->data, input->size);
        if (ret == 0 && security != DLMS_SECURITY_ENCRYPTION)
            ret = cip_generalTag(settings, aes, aesKey, sc, frameCounter, m->originatorSystemTitle,
                header.data + 1, aadSize, input->data, input->size, tag);
        if (ret == 0 && security != DLMS_SECURITY_ENCRYPTION) ret = bb_set(input, tag, 12);
        if (ret == 0) ret = bb_insert(header.data, header.size, input, 0);
        if (ret == 0) ++settings->invocationCounter;
    }
    cip_generalWipe(effective, sizeof(effective)); cip_generalWipe(roundKeys, sizeof(roundKeys));
    return ret;
}

int cip_getGeneralCiphering(ciphering* settings, gxGeneralCiphering* metadata,
    gxByteBuffer* data, DLMS_SECURITY* security,
    DLMS_SECURITY_SUITE* suite, uint64_t* invocationCounter)
{
    gxGeneralCiphering parsed;
    gxByteBuffer view;
    uint32_t aadStart, aadSize, counter;
    uint16_t contentSize;
    unsigned char sc;
    DLMS_SECURITY level;
    DLMS_SECURITY_SUITE receivedSuite;
    int ret;
    if (settings == NULL || data == NULL || security == NULL ||
        data->position > data->size || data->size > bb_getCapacity(data) ||
        (data->size != 0 && data->data == NULL))
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    view = *data;
    ret = cip_generalParse(&view, &parsed, &aadStart, &aadSize, &contentSize);
    if (ret != 0 || contentSize < 5 || bb_getUInt8(&view, &sc) != 0 ||
        bb_getUInt32(&view, &counter) != 0)
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    level = (DLMS_SECURITY)(sc & 0x30);
    receivedSuite = (DLMS_SECURITY_SUITE)(sc & 0x0F);
    if ((sc & 0xC0) != 0 || receivedSuite > DLMS_SECURITY_SUITE_V2 ||
        level == DLMS_SECURITY_NONE ||
        (level != DLMS_SECURITY_ENCRYPTION && contentSize < 17) ||
        (settings->security != DLMS_SECURITY_NONE && receivedSuite != settings->suite))
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    if (metadata != NULL) *metadata = parsed;
    *security = level;
    if (suite != NULL) *suite = receivedSuite;
    if (invocationCounter != NULL) *invocationCounter = counter;
    return 0;
}

int cip_decryptGeneral(ciphering* settings, gxGeneralCiphering* metadata,
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer* key,
#else
    unsigned char* key,
#endif
    gxByteBuffer* data, DLMS_SECURITY* security,
    DLMS_SECURITY_SUITE* suite, uint64_t* invocationCounter)
{
    gxGeneralCiphering m;
    gxByteBuffer view;
    unsigned char effective[32] = { 0 }, roundKeys[240], expected[12], sc, diff = 0, pos;
    unsigned char* aesKey;
    uint16_t contentSize;
    uint32_t aadStart, aadSize, counter, index, payloadSize;
    DLMS_SECURITY level;
    DLMS_SECURITY_SUITE receivedSuite;
    DLMS_AES aes;
    int ret;
    ret = cip_getGeneralCiphering(settings, NULL, data, &level, &receivedSuite, NULL);
    if (ret != 0 || security == NULL)
        return ret != 0 ? ret : DLMS_ERROR_CODE_INVALID_PARAMETER;
    view = *data; index = data->position;
    ret = cip_generalParse(&view, &m, &aadStart, &aadSize, &contentSize);
    if (ret != 0 || contentSize < 5) return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    if ((ret = bb_getUInt8(&view, &sc)) != 0 || (ret = bb_getUInt32(&view, &counter)) != 0)
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    level = (DLMS_SECURITY)(sc & 0x30); receivedSuite = (DLMS_SECURITY_SUITE)(sc & 0x0F);
    if ((sc & 0xC0) != 0 || receivedSuite > DLMS_SECURITY_SUITE_V2 || level == DLMS_SECURITY_NONE ||
        (settings->security != DLMS_SECURITY_NONE && receivedSuite != settings->suite))
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    payloadSize = contentSize - 5;
    if (level != DLMS_SECURITY_ENCRYPTION)
    {
        if (payloadSize < 12) return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        payloadSize -= 12;
    }
    aes = receivedSuite == DLMS_SECURITY_SUITE_V2 ? DLMS_AES_256 : DLMS_AES_128;
#ifndef DLMS_IGNORE_MALLOC
    if (settings->authenticationKey.size != AUTHENTICATION_KEY_SIZE(aes))
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
#endif
    ret = cip_generalKey(settings, &m, receivedSuite, 0, key, effective);
    if (ret == 0)
    {
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
        gxgcm_init(aes, effective, roundKeys); aesKey = roundKeys;
#else
        aesKey = effective;
#endif
        if (level != DLMS_SECURITY_ENCRYPTION)
        {
            ret = cip_generalTag(settings, aes, aesKey, sc, counter, m.originatorSystemTitle,
                data->data + aadStart, aadSize, data->data + view.position, payloadSize, expected);
            if (ret == 0)
            {
                for (pos = 0; pos != 12; ++pos) diff |= expected[pos] ^ data->data[view.position + payloadSize + pos];
                if (diff != 0) ret = DLMS_ERROR_CODE_INVALID_TAG;
            }
        }
        if (ret == 0 && level != DLMS_SECURITY_AUTHENTICATION)
            ret = cip_generalCtr(aes, aesKey, m.originatorSystemTitle, counter,
                data->data + view.position, payloadSize);
        if (ret == 0)
        {
            memmove(data->data + index, data->data + view.position, payloadSize);
            data->size = index + payloadSize; data->position = index;
            if (metadata != NULL) *metadata = m;
            *security = level;
            if (suite != NULL) *suite = receivedSuite;
            if (invocationCounter != NULL) *invocationCounter = counter;
        }
    }
    cip_generalWipe(effective, sizeof(effective)); cip_generalWipe(roundKeys, sizeof(roundKeys));
    return ret;
}

#else /* DLMS_IGNORE_GENERAL_CIPHERING */
int cip_getGeneralCiphering(ciphering* settings, gxGeneralCiphering* metadata,
    gxByteBuffer* data, DLMS_SECURITY* security,
    DLMS_SECURITY_SUITE* suite, uint64_t* invocationCounter)
{
    (void)settings; (void)metadata; (void)data; (void)security;
    (void)suite; (void)invocationCounter;
    return DLMS_ERROR_CODE_DLMS_SECURITY_NOT_IMPLEMENTED;
}

int cip_encryptGeneral(ciphering* settings, const gxGeneralCiphering* metadata,
    DLMS_SECURITY security, uint32_t frameCounter,
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer* key,
#else
    unsigned char* key,
#endif
    gxByteBuffer* input)
{
    (void)settings; (void)metadata; (void)security; (void)frameCounter;
    (void)key; (void)input;
    return DLMS_ERROR_CODE_DLMS_SECURITY_NOT_IMPLEMENTED;
}

int cip_decryptGeneral(ciphering* settings, gxGeneralCiphering* metadata,
#ifndef DLMS_IGNORE_MALLOC
    gxByteBuffer* key,
#else
    unsigned char* key,
#endif
    gxByteBuffer* data, DLMS_SECURITY* security,
    DLMS_SECURITY_SUITE* suite, uint64_t* invocationCounter)
{
    (void)settings; (void)metadata; (void)key; (void)data; (void)security;
    (void)suite; (void)invocationCounter;
    return DLMS_ERROR_CODE_DLMS_SECURITY_NOT_IMPLEMENTED;
}
#endif /* DLMS_IGNORE_GENERAL_CIPHERING */

void cip_init(ciphering* target)
{
    target->generalCiphering = NULL;
    target->generalCipheringKeys = NULL;
    target->generalCipheringKek = NULL;
    target->generalCipheringKeyResolver = NULL;
    target->generalCipheringKeyContext = NULL;
    target->invocationCounter = 0;
    target->suite = DLMS_SECURITY_SUITE_V0;
    target->security = DLMS_SECURITY_NONE;
    target->securityPolicy = DLMS_SECURITY_POLICY_NOTHING;
    target->encrypt = 0;
#ifndef DLMS_IGNORE_MALLOC
    BYTE_BUFFER_INIT(&target->blockCipherKey);
    bb_set(&target->blockCipherKey, DEFAULT_BLOCK_CIPHER_KEY, sizeof(DEFAULT_BLOCK_CIPHER_KEY));
    BYTE_BUFFER_INIT(&target->broadcastBlockCipherKey);
    bb_set(&target->broadcastBlockCipherKey, DEFAULT_BROADCAST_BLOCK_CIPHER_KEY, sizeof(DEFAULT_BROADCAST_BLOCK_CIPHER_KEY));
    BYTE_BUFFER_INIT(&target->systemTitle);
    bb_set(&target->systemTitle, DEFAULT_SYSTEM_TITLE, sizeof(DEFAULT_SYSTEM_TITLE));
    BYTE_BUFFER_INIT(&target->authenticationKey);
    bb_set(&target->authenticationKey, DEFAULT_AUTHENTICATION_KEY, sizeof(DEFAULT_AUTHENTICATION_KEY));
    target->dedicatedKey = NULL;
#else
    memcpy(target->blockCipherKey, DEFAULT_BLOCK_CIPHER_KEY, sizeof(DEFAULT_BLOCK_CIPHER_KEY));
    memcpy(target->broadcastBlockCipherKey, DEFAULT_BROADCAST_BLOCK_CIPHER_KEY, sizeof(DEFAULT_BROADCAST_BLOCK_CIPHER_KEY));
    memcpy(target->systemTitle, DEFAULT_SYSTEM_TITLE, sizeof(DEFAULT_SYSTEM_TITLE));
    memcpy(target->authenticationKey, DEFAULT_AUTHENTICATION_KEY, sizeof(DEFAULT_AUTHENTICATION_KEY));
    memset(target->dedicatedKey, 0, 16);
#endif //DLMS_IGNORE_MALLOC
    target->broadcast = 0;
}

void cip_clear(ciphering* target)
{
    target->generalCiphering = NULL;
    target->generalCipheringKeys = NULL;
    target->generalCipheringKek = NULL;
    target->generalCipheringKeyResolver = NULL;
    target->generalCipheringKeyContext = NULL;
    target->invocationCounter = 1;
    target->security = DLMS_SECURITY_NONE;
    target->encrypt = 0;
#ifndef DLMS_IGNORE_MALLOC
    bb_clear(&target->blockCipherKey);
    bb_clear(&target->broadcastBlockCipherKey);
    bb_clear(&target->systemTitle);
    bb_clear(&target->authenticationKey);
    if (target->dedicatedKey != NULL)
    {
        bb_clear(target->dedicatedKey);
        gxfree(target->dedicatedKey);
        target->dedicatedKey = NULL;
    }
#else
    memset(target->blockCipherKey, 0, sizeof(DEFAULT_BLOCK_CIPHER_KEY));
    memset(target->broadcastBlockCipherKey, 0, sizeof(DEFAULT_BROADCAST_BLOCK_CIPHER_KEY));
    memset(target->systemTitle, 0, 8);
    memset(target->authenticationKey, 0, sizeof(DEFAULT_AUTHENTICATION_KEY));
    memset(target->dedicatedKey, 0, sizeof(DEFAULT_BLOCK_CIPHER_KEY));
#endif //DLMS_IGNORE_MALLOC
}

#define GET_TAG(s)(s->broadcast ? 0x40 : 0) | s->security | s->suite

//Validate authentication tag.
static int cip_validateTag(
    ciphering* settings,
    const DLMS_AES aes,
    unsigned char tag,
    const unsigned char* systemTitle,
    uint32_t frameCounter,
    gxByteBuffer* input,
    unsigned char* key)
{
    int ret;
    unsigned char TAG[12];
    gxByteBuffer ATag;
    BB_ATTACH(ATag, TAG, 0);
    if (bb_available(input) < 13)
    {
        ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    else
    {
        input->size -= 12;
        //Tag is converted to security.
        if ((ret = gxgcm_getTag(tag & 0x30, aes, DLMS_COUNT_TYPE_TAG,
            systemTitle, frameCounter,
#ifdef DLMS_IGNORE_MALLOC
            settings->authenticationKey,
#else
            settings->authenticationKey.data,
#endif //DLMS_IGNORE_MALLOC
            tag, input, &ATag, key)) == 0)
        {
            if (memcmp(input->data + input->size, ATag.data, 12) != 0)
            {
#ifdef DLMS_NOTIFY_AUTHENTICATION_ERROR
                svr_authenticationError();
#endif //DLMS_NOTIFY_AUTHENTICATION_ERROR
                ret = DLMS_ERROR_CODE_INVALID_TAG;
            }
        }
    }
    return ret;
}

#ifndef DLMS_IGNORE_MALLOC
int cip_crypt(
    ciphering* settings,
    const DLMS_SECURITY security,
    DLMS_COUNT_TYPE type,
    uint32_t frameCounter,
    unsigned char tag,
    const unsigned char* systemTitle,
    gxByteBuffer* key,
    gxByteBuffer* input,
    unsigned char encrypt)
#else
int cip_crypt(
    ciphering* settings,
    const DLMS_SECURITY security,
    DLMS_COUNT_TYPE type,
    uint32_t frameCounter,
    unsigned char tag,
    const unsigned char* systemTitle,
    unsigned char* key,
    gxByteBuffer* input,
    unsigned char encrypt)
#endif //DLMS_IGNORE_MALLOC
{
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
    //AES 128 uses 176 round key(11 * 16) and 256 uses 240 (15 * 16).
#ifndef GX_DLMS_MICROCONTROLLER
    unsigned char gx_roundKeys[240];
#else
    static unsigned char gx_roundKeys[240];
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
#endif //GX_DLMS_MICROCONTROLLER
    int ret = 0;
    DLMS_AES aes = settings->suite == DLMS_SECURITY_SUITE_V2 ? DLMS_AES_256 : DLMS_AES_128;
    if (ret == 0)
    {
        switch (security)
        {
        case DLMS_SECURITY_AUTHENTICATION:
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
#ifndef DLMS_IGNORE_MALLOC
            gxgcm_init(aes, key->data, gx_roundKeys);
#else
            gxgcm_init(aes, key, gx_roundKeys);
#endif //DLMS_IGNORE_MALLOC
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
            if (encrypt)
            {
                //The authentication tag is validated in a prior step.
                ret = gxgcm_getTag(security, aes, type, systemTitle,
                    frameCounter,
#ifdef DLMS_IGNORE_MALLOC
                    settings->authenticationKey,
#else
                    settings->authenticationKey.data,
#endif //DLMS_IGNORE_MALLOC
                    tag, input, input,
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                    gx_roundKeys
#else
#ifndef DLMS_IGNORE_MALLOC
                    key->data
#else
                    key
#endif //DLMS_IGNORE_MALLOC
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                );
            }
            else
            {
                //Validate authentication tag.
                ret = cip_validateTag(
                    settings,
                    aes,
                    tag,
                    systemTitle,
                    frameCounter,
                    input,
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                    gx_roundKeys
#else
#ifndef DLMS_IGNORE_MALLOC
                    key->data
#else
                    key
#endif //DLMS_IGNORE_MALLOC
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                );
            }
            break;
        case DLMS_SECURITY_ENCRYPTION:
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
#ifndef DLMS_IGNORE_MALLOC
            gxgcm_init(aes, key->data, gx_roundKeys);
#else
            gxgcm_init(aes, key, gx_roundKeys);
#endif //DLMS_IGNORE_MALLOC
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
            ret = gxgcm_transformBlock(aes, systemTitle, frameCounter,
                input->data + input->position, bb_available(input), 2,
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                gx_roundKeys
#else
#ifndef DLMS_IGNORE_MALLOC
                key->data
#else
                key
#endif //DLMS_IGNORE_MALLOC
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
            );
            break;
        case DLMS_SECURITY_AUTHENTICATION_ENCRYPTION:
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
#ifndef DLMS_IGNORE_MALLOC
            gxgcm_init(aes, key->data, gx_roundKeys);
#else
            gxgcm_init(aes, key, gx_roundKeys);
#endif //DLMS_IGNORE_MALLOC  
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
            //Validate authentication tag.
            if (encrypt == 0)
            {
                ret = cip_validateTag(
                    settings,
                    aes,
                    tag,
                    systemTitle,
                    frameCounter,
                    input,
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                    gx_roundKeys
#else
#ifndef DLMS_IGNORE_MALLOC
                    key->data
#else
                    key
#endif //DLMS_IGNORE_MALLOC
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                );
            }
            if (ret == 0 &&
                (ret = gxgcm_transformBlock(aes, systemTitle, frameCounter,
                    input->data + input->position, bb_available(input), 2,
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                    gx_roundKeys
#else
#ifndef DLMS_IGNORE_MALLOC
                    key->data
#else
                    key
#endif //DLMS_IGNORE_MALLOC  
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                )) == 0)
            {
                if (encrypt)
                {
                    //The authentication tag is validated in a prior step.
                    ret = gxgcm_getTag(
                        security, aes, type, systemTitle, frameCounter,
#ifdef DLMS_IGNORE_MALLOC
                        settings->authenticationKey,
#else
                        settings->authenticationKey.data,
#endif //DLMS_IGNORE_MALLOC
                        GET_TAG(settings), input, input,
#ifndef DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                        gx_roundKeys
#else
#ifndef DLMS_IGNORE_MALLOC
                        key->data
#else
                        key
#endif //DLMS_IGNORE_MALLOC
#endif //DLMS_USE_AES_HARDWARE_SECURITY_MODULE
                    );
                }
            }
            break;
        default:
            ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if (ret == 0 && encrypt)
        {
            ++settings->invocationCounter;
        }
        if (ret == 0 && encrypt && type == DLMS_COUNT_TYPE_PACKET)
        {
            //Nonse must be 20 bytes because it's used later.
#ifdef GX_DLMS_MICROCONTROLLER
            static unsigned char NONSE[20] = { 0 };
#else
            unsigned char NONSE[20] = { 0 };
#endif //GX_DLMS_MICROCONTROLLER
            gxByteBuffer nonse;
            bb_attach(&nonse, NONSE, 0, sizeof(NONSE));
            if ((ret = bb_setUInt8(&nonse, tag)) == 0)
            {
                if (tag == DLMS_COMMAND_GENERAL_GLO_CIPHERING ||
                    tag == DLMS_COMMAND_GENERAL_DED_CIPHERING)
                {
                    hlp_setObjectCount(8, &nonse);
                    bb_set(&nonse, systemTitle, 8);
                }
                tag = (settings->broadcast ? 0x40 : 0) | settings->security | settings->suite;
                if ((ret = hlp_setObjectCount(5 + input->size, &nonse)) == 0 &&
                    (ret = bb_setUInt8(&nonse, tag)) == 0 &&
                    (ret = bb_setUInt32(&nonse, frameCounter)) == 0 &&
                    (ret = bb_insert(nonse.data, nonse.size, input, 0)) == 0)
                {
                }
            }
        }
    }
    return ret;
}

#ifndef DLMS_IGNORE_MALLOC
int cip_encrypt(
    ciphering* settings,
    DLMS_SECURITY security,
    DLMS_COUNT_TYPE type,
    uint32_t frameCounter,
    unsigned char tag,
    const unsigned char* systemTitle,
    gxByteBuffer* key,
    gxByteBuffer* input)
#else
int cip_encrypt(
    ciphering* settings,
    DLMS_SECURITY security,
    DLMS_COUNT_TYPE type,
    uint32_t frameCounter,
    unsigned char tag,
    const unsigned char* systemTitle,
    unsigned char* key,
    gxByteBuffer* input)
#endif //DLMS_IGNORE_MALLOC
{
    if (tag == DLMS_COMMAND_GENERAL_CIPHERING)
    {
#ifdef DLMS_IGNORE_GENERAL_CIPHERING
        return DLMS_ERROR_CODE_DLMS_SECURITY_NOT_IMPLEMENTED;
#else
        if (settings->generalCiphering == NULL || systemTitle == NULL ||
            memcmp(settings->generalCiphering->originatorSystemTitle, systemTitle, 8) != 0)
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        return cip_encryptGeneral(settings, settings->generalCiphering,
            security, frameCounter, key, input);
#endif
    }
#ifdef DLMS_DEBUG
    svr_notifyTrace5(GET_STR_FROM_EEPROM("System title: "), systemTitle, 8);
#ifndef DLMS_IGNORE_MALLOC
    svr_notifyTrace5(GET_STR_FROM_EEPROM("Block cipher key: "), key->data, key->size);
    svr_notifyTrace5(GET_STR_FROM_EEPROM("Authentication key: "), settings->authenticationKey.data, settings->authenticationKey.size);
#else
    svr_notifyTrace5(GET_STR_FROM_EEPROM("Block cipher key: "), key, 16);
    svr_notifyTrace5(GET_STR_FROM_EEPROM("Authentication key: "), settings->authenticationKey, 16);
#endif //DLMS_IGNORE_MALLOC

#endif //DLMS_DEBUG
#ifndef DLMS_IGNORE_MALLOC
    unsigned char keySize = settings->suite == DLMS_SECURITY_SUITE_V2 ? 32 : 16;
    if (settings->security == DLMS_SECURITY_NONE ||
        bb_available(&settings->authenticationKey) != keySize)
    {
        //Invalid system title.
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#endif //DLMS_IGNORE_MALLOC
    return cip_crypt(
        settings,
        security,
        type,
        frameCounter,
        tag,
        systemTitle,
        key,
        input,
        1);
}

#ifndef DLMS_IGNORE_MALLOC
int cip_decrypt(
    ciphering* settings,
    unsigned char* title,
    gxByteBuffer* key,
    gxByteBuffer* data,
    DLMS_SECURITY* security,
    DLMS_SECURITY_SUITE* suite,
    uint64_t* invocationCounter)
#else
int cip_decrypt(
    ciphering* settings,
    unsigned char* title,
    unsigned char* key,
    gxByteBuffer* data,
    DLMS_SECURITY* security,
    DLMS_SECURITY_SUITE* suite,
    uint64_t* invocationCounter)
#endif //DLMS_IGNORE_MALLOC
{
#ifdef GX_DLMS_MICROCONTROLLER
    static unsigned char systemTitle[8];
#else
    unsigned char systemTitle[8];
#endif //GX_DLMS_MICROCONTROLLER
    uint16_t length;
    int ret;
    unsigned char ch;
    uint32_t frameCounter, index = data->position;
    DLMS_COMMAND cmd;
    if (data == NULL || bb_available(data) < 2)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if (data->data[data->position] == DLMS_COMMAND_GENERAL_CIPHERING)
    {
#ifdef DLMS_IGNORE_GENERAL_CIPHERING
        return DLMS_ERROR_CODE_DLMS_SECURITY_NOT_IMPLEMENTED;
#else
        gxGeneralCiphering metadata;
        DLMS_SECURITY level;
        if (cip_getGeneralCiphering(settings, &metadata, data, &level, NULL, NULL) != 0 ||
            (settings->security != DLMS_SECURITY_NONE && level != settings->security) ||
            (title != NULL && memcmp(title, metadata.originatorSystemTitle, 8) != 0))
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
#ifndef DLMS_IGNORE_MALLOC
        if (settings->systemTitle.size == 8 &&
            memcmp(settings->systemTitle.data, metadata.recipientSystemTitle, 8) != 0)
#else
        if (memcmp(settings->systemTitle, metadata.recipientSystemTitle, 8) != 0)
#endif
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        return cip_decryptGeneral(settings, &metadata, key, data,
            security, suite, invocationCounter);
#endif
    }
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
    cmd = (DLMS_COMMAND)ch;
    switch (cmd)
    {
    case DLMS_COMMAND_GENERAL_GLO_CIPHERING:
    case DLMS_COMMAND_GENERAL_DED_CIPHERING:
        if ((ret = hlp_getObjectCount2(data, &length)) != 0)
        {
            return ret;
        }
        if (length != 0)
        {
            if (length != 8)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            bb_get(data, systemTitle, length);
            title = systemTitle;
        }
        break;
    case DLMS_COMMAND_GLO_INITIATE_REQUEST:
    case DLMS_COMMAND_GLO_INITIATE_RESPONSE:
    case DLMS_COMMAND_GLO_READ_REQUEST:
    case DLMS_COMMAND_GLO_READ_RESPONSE:
    case DLMS_COMMAND_GLO_WRITE_REQUEST:
    case DLMS_COMMAND_GLO_WRITE_RESPONSE:
    case DLMS_COMMAND_GLO_GET_REQUEST:
    case DLMS_COMMAND_GLO_GET_RESPONSE:
    case DLMS_COMMAND_GLO_SET_REQUEST:
    case DLMS_COMMAND_GLO_SET_RESPONSE:
    case DLMS_COMMAND_GLO_METHOD_REQUEST:
    case DLMS_COMMAND_GLO_METHOD_RESPONSE:
    case DLMS_COMMAND_GLO_EVENT_NOTIFICATION_REQUEST:
    case DLMS_COMMAND_DED_INITIATE_REQUEST:
    case DLMS_COMMAND_DED_INITIATE_RESPONSE:
    case DLMS_COMMAND_DED_GET_REQUEST:
    case DLMS_COMMAND_DED_GET_RESPONSE:
    case DLMS_COMMAND_DED_SET_REQUEST:
    case DLMS_COMMAND_DED_SET_RESPONSE:
    case DLMS_COMMAND_DED_METHOD_REQUEST:
    case DLMS_COMMAND_DED_METHOD_RESPONSE:
    case DLMS_COMMAND_DED_EVENT_NOTIFICATION:
        break;
    default:
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    }
    if ((ret = hlp_getObjectCount2(data, &length)) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    }
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    }
    *security = (DLMS_SECURITY)(ch & 0x30);
    if (suite != NULL)
    {
        *suite = (DLMS_SECURITY_SUITE)(ch & 0x3);
        if (settings->security != DLMS_SECURITY_NONE &&
            *suite != settings->suite)
        {
            return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
        }
    }
    //If Key_Set or authentication or encryption is not used.
    if ((settings->broadcast && (ch & 0x40) == 0) ||
        (!settings->broadcast && (ch & 0x40) != 0) ||
        *security == DLMS_SECURITY_NONE ||
        //If security level is set.
        (settings->security != DLMS_SECURITY_NONE &&
            *security != settings->security))
    {
        return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
    }
    if ((ret = bb_getUInt32(data, &frameCounter)) != 0)
    {
        return ret;
    }
    if (invocationCounter != NULL)
    {
        *invocationCounter = frameCounter;
    }
    ret = cip_crypt(
        settings,
        *security,
        DLMS_COUNT_TYPE_DATA,
        frameCounter,
        ch,
        title,
        key,
        data,
        0);
    if (ret == 0)
    {
        //Remove ciphering part from the data.
        ret = bb_move(data, data->position, index, bb_available(data));
        data->position = index;
    }
    return ret;
}

static const unsigned char WRAP_IV[] = { 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6 };

int cip_encryptKey(
    gxByteBuffer* kek,
    gxByteBuffer* data,
    gxByteBuffer* output)
{
    int ret;
    unsigned char BUF[16] = { 0 };
    unsigned char BLOCK[32 + 8] = { 0 };
    unsigned char n, j, i;
    gxByteBuffer bb, block;
    BB_ATTACH(bb, BUF, 16);
    BB_ATTACH(block, BLOCK, 0);

    if (kek == NULL || (kek->size != 16 && kek->size != 32) ||
        data == NULL || (data->size != 16 && data->size != 32) ||
        output == NULL)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_capacity(output, output->size + data->size + sizeof(WRAP_IV))) != 0)
    {
        return ret;
    }
    DLMS_AES aes = kek->size == 16 ? DLMS_AES_128 : DLMS_AES_256;
    // Amount of 64-bit blocks.
    n = (unsigned char)(data->size >> 3);
    memcpy(BLOCK, WRAP_IV, sizeof(WRAP_IV));
    memcpy(BLOCK + sizeof(WRAP_IV), data->data, data->size);
    for (j = 0; j != 6; j++)
    {
        for (i = 1; i <= n; i++)
        {
            memcpy(BUF, BLOCK, 8);
            memcpy(BUF + sizeof(WRAP_IV), BLOCK + 8 * i, 8);
            if ((ret = gxaes_encrypt(aes, &bb, kek, &bb)) != 0)
            {
                volatile unsigned char* p = BLOCK; unsigned int left = sizeof(BLOCK);
                while (left--) *p++ = 0;
                return ret;
            }
            unsigned int t = n * j + i;
            for (int k = 1; t != 0; k++)
            {
                unsigned char v = (unsigned char)t;
                BUF[sizeof(WRAP_IV) - k] ^= v;
                t = (int)((unsigned int)t >> 8);
            }
            memcpy(BLOCK, BUF, 8);
            memcpy(BLOCK + (8 * i), BUF + 8, 8);
        }
    }
    return bb_set(output, BLOCK, 8 + data->size);
}

int cip_decryptKey(
    gxByteBuffer* kek,
    gxByteBuffer* data,
    gxByteBuffer* output)
{
    int ret;
    unsigned char A[8];
    unsigned char BUF[16];
    signed char j, i;
    unsigned char k, v, n;
    gxByteBuffer a, buf;
    BB_ATTACH(a, A, 0);
    BB_ATTACH(buf, BUF, 16);
    uint16_t t;
    DLMS_AES aes;
    if (kek == NULL || data == NULL || output == NULL)
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    if (bb_size(kek) == 16)
    {
        aes = DLMS_AES_128;
    }
    else if (bb_size(kek) == 32)
    {
        aes = DLMS_AES_256;
    }
    else
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    // Amount of 64-bit blocks.
    n = (unsigned char)(bb_size(data) >> 3);
    if (bb_size(data) < 24 || bb_size(data) > 256 || bb_size(data) != n * 8 ||
        data->position != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_capacity(output, bb_size(data) > sizeof(WRAP_IV) ?
        bb_size(data) - sizeof(WRAP_IV) : sizeof(WRAP_IV))) != 0)
    {
        return ret;
    }
    output->size = data->size - sizeof(WRAP_IV);
    output->position = 0;
    memcpy(A, data->data, sizeof(WRAP_IV));
    memcpy(output->data, data->data + sizeof(WRAP_IV), data->size - sizeof(WRAP_IV));
    if (--n == 0)
    {
        n = 1;
    }
    for (j = 5; j >= 0; --j)
    {
        for (i = n; i >= 1; --i)
        {
            memcpy(BUF, A, sizeof(WRAP_IV));
            memcpy(BUF + sizeof(WRAP_IV), output->data + 8 * (i - 1), 8);
            t = n * j + i;
            for (k = 1; t != 0; k++)
            {
                v = (unsigned char)t;
                BUF[sizeof(WRAP_IV) - k] ^= v;
                t = (uint16_t)(t >> 8);
            }
            if ((ret = gxaes_decrypt(aes, &buf, kek, &buf)) != 0)
            {
                memset(output->data, 0, output->size);
                output->size = 0;
                return ret;
            }
            memcpy(A, BUF, 8);
            memcpy(output->data + 8 * (i - 1), BUF + 8, 8);
        }
    }
    if (memcmp(A, WRAP_IV, sizeof(WRAP_IV)) != 0)
    {
        memset(output->data, 0, output->size);
        output->size = 0;
        return DLMS_ERROR_CODE_FALSE;
    }
    return 0;
}

#endif //DLMS_IGNORE_HIGH_GMAC
