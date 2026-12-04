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

#include "../include/gxignore.h"
#include "../include/gxmem.h"
#include "../include/enums.h"
#include "../include/helpers.h"
#include "../include/apdu.h"
#include "../include/dlms.h"
#include "../include/errorcodes.h"
#include "../include/ciphering.h"
#include "../include/serverevents.h"

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) || \
    (!defined(GX_DLMS_MICROCONTROLLER) && \
     (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
typedef uint32_t apdu_buffer_size;
#else
typedef uint16_t apdu_buffer_size;
#endif

#if !defined(DLMS_IGNORE_CLIENT) || !defined(DLMS_IGNORE_SERVER)
/* The APDU parser supports definite BER lengths up to 65535 bytes. */
static int apdu_set_wrapped_tag(gxByteBuffer *data, unsigned char tag,
                                unsigned char inner_tag, uint32_t length)
{
    int ret;
    uint32_t wrapper_length;
    if (length > 0xFFFF)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    wrapper_length = 1 + hlp_getObjectCountSizeInBytes(length) + length;
    if (wrapper_length > 0xFFFF)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_setUInt8(data, tag)) != 0 ||
        (ret = hlp_setObjectCount(wrapper_length, data)) != 0 ||
        (ret = bb_setUInt8(data, inner_tag)) != 0)
    {
        return ret;
    }
    return hlp_setObjectCount(length, data);
}

/* Finish a BER value with a one-byte length placeholder before its payload.
 * Grow the buffer before moving bytes so exact-capacity attached buffers work.
 */
static int apdu_patch_length(gxByteBuffer *data, uint32_t offset)
{
    uint32_t length = data->size - offset - 1;
    unsigned char extra;
    int ret;
    if (length > 0xFFFF)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    extra = hlp_getObjectCountSizeInBytes(length) - 1;
    if (extra != 0)
    {
        if ((ret = bb_allocate(data, data->size, extra)) != 0)
        {
            return ret;
        }
        /* Capacity validation covers the destination and length conversions. */
        ret = bb_move(data, (apdu_buffer_size)(offset + 1),
                      (apdu_buffer_size)(offset + 1 + extra),
                      (apdu_buffer_size)length);
        if (ret != 0)
        {
            return ret;
        }
        data->data[offset++] = (unsigned char)(0x80 | extra);
        if (extra == 2)
        {
            data->data[offset++] = (unsigned char)(length >> 8);
        }
    }
    data->data[offset] = (unsigned char)length;
    return 0;
}
#endif /* !DLMS_IGNORE_CLIENT || !DLMS_IGNORE_SERVER */

#ifndef DLMS_IGNORE_CLIENT
/**
 * Retrieves the string that indicates the level of authentication, if any.
 */
int apdu_getAuthenticationString(dlmsSettings *settings, gxByteBuffer *data)
{
    int ret = 0;
    gxByteBuffer *callingAuthenticationValue = NULL;
    if (settings->authentication != DLMS_AUTHENTICATION_NONE
#ifndef DLMS_IGNORE_HIGH_GMAC
        || settings->cipher.security != DLMS_SECURITY_NONE
#endif /*DLMS_IGNORE_HIGH_GMAC */
    )
    {
        unsigned char p[] = {0x60, 0x85, 0x74, 0x05, 0x08, 0x02};
        /* Add sender ACSE-requirements field component. */
        if ((ret = bb_setUInt8(data,
                               (uint16_t)BER_TYPE_CONTEXT |
                                   (char)PDU_TYPE_SENDER_ACSE_REQUIREMENTS)) != 0 ||
            (ret = bb_setUInt8(data, 2)) != 0 ||
            (ret = bb_setUInt8(data,
                               BER_TYPE_BIT_STRING | BER_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(data, 0x80)) != 0 ||
            (ret = bb_setUInt8(data, (uint16_t)BER_TYPE_CONTEXT |
                                         (char)PDU_TYPE_MECHANISM_NAME)) != 0 ||
            /* Len */
            (ret = bb_setUInt8(data, 7)) != 0 ||
            /* OBJECT IDENTIFIER */
            (ret = bb_set(data, p, 6)) != 0 ||
            (ret = bb_setUInt8(data, settings->authentication)) != 0)
        {
            return ret;
        }
    }
    /* If authentication is used. */
    if (settings->authentication != DLMS_AUTHENTICATION_NONE)
    {
        /* Add Calling authentication information. */
        if (settings->authentication == DLMS_AUTHENTICATION_LOW)
        {
            if (settings->password.size != 0)
            {
                callingAuthenticationValue = &settings->password;
            }
        }
        else
        {
            callingAuthenticationValue = &settings->ctoSChallenge;
        }
        /* 0xAC */
        ret = apdu_set_wrapped_tag(
            data, BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                      (unsigned char)PDU_TYPE_CALLING_AUTHENTICATION_VALUE,
            BER_TYPE_CONTEXT, bb_size(callingAuthenticationValue));
        if (ret == 0 && callingAuthenticationValue != NULL)
        {
            ret = bb_set(data, callingAuthenticationValue->data,
                         bb_size(callingAuthenticationValue));
        }
    }
    return ret;
}
#endif /*DLMS_IGNORE_CLIENT */

/**
 * Code application context name.
 *
 * @param settings
 *            DLMS settings->
 * @param data
 *            Byte buffer where data is saved.
 * @param cipher
 *            Is ciphering settings->
 */
int apdu_generateApplicationContextName(dlmsSettings *settings,
                                        gxByteBuffer *data)
{
    int ret;
    /*ProtocolVersion */
    if (settings->protocolVersion != 0)
    {
        unsigned char unusedBits = 0, bits = settings->protocolVersion;
        while ((bits & 1) == 0 && unusedBits < 7)
        {
            ++unusedBits;
            bits >>= 1;
        }
        if ((ret = bb_setUInt8(
                 data, BER_TYPE_CONTEXT |
                           (unsigned char)PDU_TYPE_PROTOCOL_VERSION)) != 0 ||
            (ret = bb_setUInt8(data, 2)) != 0 ||
            /*Un-used bits. */
            (ret = bb_setUInt8(data, unusedBits)) != 0 ||
            (ret = bb_setUInt8(data, settings->protocolVersion)) != 0)
        {
            return ret;
        }
    }
    {
        unsigned char ciphered;
#ifndef DLMS_IGNORE_HIGH_GMAC
        ciphered = isCiphered(&settings->cipher);
#else
        ciphered = 0;
#endif /*DLMS_IGNORE_HIGH_GMAC */

        /* Application context name tag */
        if ((ret = bb_setUInt8(
                 data, (BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                        (unsigned char)PDU_TYPE_APPLICATION_CONTEXT_NAME))) != 0 ||
            /* Len */
            (ret = bb_setUInt8(data, 0x09)) != 0 ||
            (ret = bb_setUInt8(data, BER_TYPE_OBJECT_IDENTIFIER)) != 0 ||
            /* Len */
            (ret = bb_setUInt8(data, 0x07)) != 0 ||
            (ret = bb_setUInt8(data, 0x60)) != 0 ||
            (ret = bb_setUInt8(data, 0x85)) != 0 ||
            (ret = bb_setUInt8(data, 0x74)) != 0 ||
            (ret = bb_setUInt8(data, 0x05)) != 0 ||
            (ret = bb_setUInt8(data, 0x08)) != 0 ||
            (ret = bb_setUInt8(data, 0x01)) != 0)
        {
            return ret;
        }

        if (settings->useLogicalNameReferencing)
        {
            if ((ret = bb_setUInt8(data, ciphered ? 0x03 : 0x01)) != 0)
            {
                return ret;
            }
        }
        else
        {
            if ((ret = bb_setUInt8(data, ciphered ? 0x04 : 0x02)) != 0)
            {
                return ret;
            }
        }
        /* Add system title. */
#ifndef DLMS_IGNORE_HIGH_GMAC
        if (!settings->server &&
            (ciphered ||
             settings->authentication == DLMS_AUTHENTICATION_HIGH_GMAC ||
             settings->authentication == DLMS_AUTHENTICATION_HIGH_SHA256 ||
             settings->authentication == DLMS_AUTHENTICATION_HIGH_ECDSA))
        {
#ifndef DLMS_IGNORE_MALLOC
            if (settings->cipher.systemTitle.size == 0)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
#endif /*DLMS_IGNORE_MALLOC */
            /* Add calling-AP-title */
            if ((ret = bb_setUInt8(
                     data, (BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED | 6))) != 0 ||
                /* LEN */
                (ret = bb_setUInt8(data, (unsigned char)(2 + 8))) != 0 ||
                (ret = bb_setUInt8(data, BER_TYPE_OCTET_STRING)) != 0 ||
                /* LEN */
                (ret = bb_setUInt8(data, (unsigned char)8)) != 0 ||
#ifndef DLMS_IGNORE_MALLOC
                (ret = bb_set(data, settings->cipher.systemTitle.data, 8)) != 0)
#else
                (ret = bb_set(data, settings->cipher.systemTitle, 8)) != 0)
#endif /*DLMS_IGNORE_MALLOC */
            {
                return ret;
            }
        }
        /*Add CallingAEInvocationId. */
        if (!settings->server && settings->userId != -1 &&
            settings->cipher.security != DLMS_SECURITY_NONE)
        {
            if ((ret = bb_setUInt8(
                     data, (BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                            (unsigned char)PDU_TYPE_CALLING_AE_INVOCATION_ID))) !=
                    0 ||
                /*LEN */
                (ret = bb_setUInt8(data, 3)) != 0 ||
                (ret = bb_setUInt8(data, BER_TYPE_INTEGER)) != 0 ||
                /*LEN */
                (ret = bb_setUInt8(data, 1)) != 0 ||
                (ret = bb_setUInt8(data, (unsigned char)settings->userId)) != 0)
            {
                return ret;
            }
        }
#endif /*DLMS_IGNORE_HIGH_GMAC */
        return 0;
    }
}

/**
 * Generate User information initiate request.
 *
 * @param settings
 *            DLMS settings->
 * @param cipher
 * @param data
 */
int apdu_getInitiateRequest(dlmsSettings *settings, gxByteBuffer *data)
{
    int ret;
    settings->proposedConformance = (DLMS_CONFORMANCE)(settings->proposedConformance & GX_DLMS_CONFORMANCE_MASK);
    /* Tag for xDLMS-Initiate request */
    if ((ret = bb_setUInt8(data, DLMS_COMMAND_INITIATE_REQUEST)) != 0)
    {
        return ret;
    }
    /* Usage field for dedicated-key component. */
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (settings->cipher.security == DLMS_SECURITY_NONE ||
        !dlms_useDedicatedKey(settings))
#endif /*DLMS_IGNORE_HIGH_GMAC */
    {
        ret = bb_setUInt8(data, 0);
    }
#ifndef DLMS_IGNORE_HIGH_GMAC
    else
    {
        apdu_buffer_size key_length;
        const unsigned char *key;
#ifndef DLMS_IGNORE_MALLOC
        key_length = settings->cipher.dedicatedKey->size;
        key = settings->cipher.dedicatedKey->data;
#else
        key_length = settings->cipher.suite == DLMS_SECURITY_SUITE_V2 ? 32 : 16;
        key = settings->cipher.dedicatedKey;
#endif /*DLMS_IGNORE_MALLOC */
        if ((ret = bb_setUInt8(data, 1)) == 0 &&
            (ret = hlp_setObjectCount(key_length, data)) == 0)
        {
            ret = bb_set(data, key, key_length);
        }
    }
#endif /*DLMS_IGNORE_HIGH_GMAC */

    /* encoding of the response-allowed component (bool DEFAULT TRUE) */
    /* usage flag (FALSE, default value TRUE conveyed) */
    if (ret != 0 ||
        (ret = bb_setUInt8(data, 0)) != 0 ||
        /* Usage field of the proposed-quality-of-service component. */
        (ret = bb_setUInt8(data, settings->qualityOfService != 0)) != 0 ||
        (settings->qualityOfService != 0 &&
         (ret = bb_setUInt8(data, settings->qualityOfService)) != 0))
    {
        return ret;
    }
    if ((ret = bb_setUInt8(data, settings->dlmsVersionNumber)) != 0 ||
        /* Tag for conformance block */
        (ret = bb_setUInt8(data, 0x5F)) != 0 ||
        (ret = bb_setUInt8(data, 0x1F)) != 0 ||
        (ret = bb_setUInt8(data, DLMS_DATA_TYPE_BIT_STRING)) != 0 ||
        /* encoding the number of unused bits in the bit string */
        (ret = bb_setUInt8(data, 0x00)) != 0 ||
        (ret = bb_setUInt8(
             data, hlp_swapBits((unsigned char)settings->proposedConformance))) !=
            0 ||
        (ret = bb_setUInt8(
             data, hlp_swapBits((unsigned char)(settings->proposedConformance >>
                                                8)))) != 0 ||
        (ret = bb_setUInt8(
             data, hlp_swapBits((unsigned char)(settings->proposedConformance >>
                                                16)))) != 0 ||
        (ret = bb_setUInt16(data, settings->maxPduSize)) != 0)
    {
        return ret;
    }
    return 0;
}

#ifndef DLMS_IGNORE_CLIENT
/**
 * Generate user information.
 *
 * @param settings
 *            DLMS settings->
 * @param cipher
 * @param data
 *            Generated user information.
 */
int apdu_generateUserInformation(dlmsSettings *settings, gxByteBuffer *data)
{
    int ret;
    unsigned char tag = BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                        (unsigned char)PDU_TYPE_USER_INFORMATION;
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (!isCiphered(&settings->cipher))
#endif /*DLMS_IGNORE_HIGH_GMAC */
    {
        uint32_t offset = data->size + 1;
        if ((ret = bb_setUInt8(data, tag)) != 0 ||
            (ret = bb_setUInt8(data, 0)) != 0 ||
            (ret = bb_setUInt8(data, BER_TYPE_OCTET_STRING)) != 0 ||
            (ret = bb_setUInt8(data, 0)) != 0 ||
            (ret = apdu_getInitiateRequest(settings, data)) != 0 ||
            (ret = apdu_patch_length(data, offset + 2)) != 0)
        {
            return ret;
        }
        return apdu_patch_length(data, offset);
    }
#ifndef DLMS_IGNORE_HIGH_GMAC
    else
    {
        gxByteBuffer crypted;
#ifndef DLMS_IGNORE_MALLOC
        BYTE_BUFFER_INIT(&crypted);
#else
        unsigned char tmp[25 + 12];
        bb_attach(&crypted, tmp, 0, sizeof(tmp));
#endif /*DLMS_IGNORE_MALLOC */

        if ((ret = apdu_getInitiateRequest(settings, &crypted)) == 0)
        {
#ifndef DLMS_IGNORE_MALLOC
            ret = cip_encrypt(
                &settings->cipher, settings->cipher.security, DLMS_COUNT_TYPE_PACKET,
                settings->cipher.invocationCounter, DLMS_COMMAND_GLO_INITIATE_REQUEST,
                settings->cipher.systemTitle.data, &settings->cipher.blockCipherKey,
                &crypted);
#else
            ret = cip_encrypt(
                &settings->cipher, settings->cipher.security, DLMS_COUNT_TYPE_PACKET,
                settings->cipher.invocationCounter, DLMS_COMMAND_GLO_INITIATE_REQUEST,
                settings->cipher.systemTitle, settings->cipher.blockCipherKey,
                &crypted);
#endif /*DLMS_IGNORE_MALLOC */
        }
        if (ret == 0 &&
            (ret = apdu_set_wrapped_tag(data, tag, BER_TYPE_OCTET_STRING, crypted.size)) == 0)
        {
            ret = bb_set2(data, &crypted, 0, crypted.size);
        }
#ifndef DLMS_IGNORE_MALLOC
        bb_clear(&crypted);
#endif /*DLMS_IGNORE_MALLOC */
        return ret;
    }
#endif /*DLMS_IGNORE_HIGH_GMAC */
}
#endif /*DLMS_IGNORE_CLIENT */

/**
 * Parse User Information from PDU.
 */
/* APDU sizes are 16 bit. Reject indefinite lengths and overflowing BER lengths.
 */
static int apdu_getLength(gxByteBuffer *data, uint16_t *length)
{
    int ret;
    unsigned char ch, count;
    uint32_t value = 0;
    if ((ret = bb_getUInt8(data, &ch)) != 0)
    {
        return ret;
    }
    if (ch < 0x80)
    {
        *length = ch;
        return 0;
    }
    count = ch & 0x7F;
    if (count == 0 || count > 4)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    while (count-- != 0)
    {
        if ((ret = bb_getUInt8(data, &ch)) != 0)
        {
            return ret;
        }
        value = (value << 8) | ch;
        if (value > 0xFFFF)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
    }
    *length = (uint16_t)value;
    return 0;
}

int apdu_parseUserInformation(dlmsSettings *settings, gxByteBuffer *data,
                              unsigned char ciphered, unsigned char *command)
{
    int ret;
    unsigned char response;
    uint16_t pduSize;
    unsigned char ch, tag;
    uint16_t len;
    uint32_t end;
    uint32_t v;
    if ((ret = apdu_getLength(data, &len)) != 0)
    {
        return ret;
    }
    if (data->size - data->position < len)
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    end = data->position + len;
    /* Encoding the choice for user information */
    if ((ret = bb_getUInt8(data, &tag)) != 0)
    {
        return ret;
    }
    if (tag != 0x4)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = apdu_getLength(data, &len)) != 0)
    {
        return ret;
    }
    if (data->position > end || len != end - data->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* Tag for xDLMS-Initate.response */
    if ((ret = bb_getUInt8(data, &tag)) != 0)
    {
        return ret;
    }
    {
#ifndef DLMS_IGNORE_HIGH_GMAC
        DLMS_SECURITY security;
        DLMS_SECURITY_SUITE suite;
        uint64_t invocationCounter;
        if (tag == DLMS_COMMAND_GLO_INITIATE_RESPONSE ||
            tag == DLMS_COMMAND_GLO_INITIATE_REQUEST ||
            tag == DLMS_COMMAND_DED_INITIATE_RESPONSE ||
            tag == DLMS_COMMAND_DED_INITIATE_REQUEST ||
            tag == DLMS_COMMAND_GENERAL_GLO_CIPHERING ||
            tag == DLMS_COMMAND_GENERAL_DED_CIPHERING)
        {
            *command = (unsigned char)tag;
            --data->position;
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = cip_decrypt(&settings->cipher, settings->sourceSystemTitle,
                                   &settings->cipher.blockCipherKey, data, &security,
                                   &suite, &invocationCounter)) != 0)
            {
                return ret;
            }
#else
            if ((ret = cip_decrypt(&settings->cipher, settings->sourceSystemTitle,
                                   settings->cipher.blockCipherKey, data, &security,
                                   &suite, &invocationCounter)) != 0)
            {
                return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
            }
#endif /*DLMS_IGNORE_MALLOC */

            if (!settings_isRequestSecuritySatisfied(settings, security))
            {
                return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
            }
            if (settings->expectedSecuritySuite != 0xFF &&
                suite != settings->expectedSecuritySuite)
            {
                return DLMS_ERROR_CODE_INVALID_SECURITY_SUITE;
            }
#ifdef DLMS_INVOCATION_COUNTER_VALIDATOR
            if (svr_validateInvocationCounter(settings, invocationCounter) != 0)
            {
                return DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL;
            }
#else
            if (settings->expectedInvocationCounter != NULL)
            {
                if (invocationCounter < *settings->expectedInvocationCounter
#ifndef DLMS_COSEM_INVOCATION_COUNTER_SIZE64
                    || invocationCounter == UINT32_MAX
#endif
                )
                {
                    return DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL;
                }
            }
#endif /*DLMS_INVOCATION_COUNTER_VALIDATOR */
            /*If client system title doesn't match. */
            if (settings->expectedClientSystemTitle != NULL &&
                memcmp(settings->expectedClientSystemTitle, EMPTY_SYSTEM_TITLE, 8) !=
                    0 &&
                memcmp(settings->sourceSystemTitle,
                       settings->expectedClientSystemTitle, 8) != 0)
            {
                return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
            }

#ifndef DLMS_INVOCATION_COUNTER_VALIDATOR
            /* Consume an authenticated counter only after the peer title is accepted.
             */
            if (settings->expectedInvocationCounter != NULL)
            {
#ifdef DLMS_COSEM_INVOCATION_COUNTER_SIZE64
                *settings->expectedInvocationCounter = invocationCounter + 1;
#else
                *settings->expectedInvocationCounter =
                    (uint32_t)(invocationCounter + 1);
#endif
            }
#endif
            settings->cipher.security = security;
            settings->cipher.suite = suite;
            if ((ret = bb_getUInt8(data, &tag)) != 0)
            {
                return ret;
            }
        }
#endif /*DLMS_IGNORE_HIGH_GMAC */
        response = tag == DLMS_COMMAND_INITIATE_RESPONSE;
        if (response)
        {
            /* Optional usage field of the negotiated quality of service */
            /* component */
            if ((ret = bb_getUInt8(data, &tag)) != 0)
            {
                return ret;
            }
            if (tag != 0)
            {
                if ((ret = bb_getUInt8(data, &settings->qualityOfService)) != 0)
                {
                    return ret;
                }
            }
        }
        else if (tag == DLMS_COMMAND_INITIATE_REQUEST)
        {
            /* Optional usage field of the negotiated quality of service */
            /* component */
            if ((ret = bb_getUInt8(data, &tag)) != 0)
            {
                return ret;
            }
            /* Dedicated key. */
#ifdef DLMS_IGNORE_HIGH_GMAC

#else
            if (tag != 0)
            {
                /*Return error if ciphering is not used. */
                if (!ciphered || settings->cipher.security !=
                                     DLMS_SECURITY_AUTHENTICATION_ENCRYPTION)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                if ((ret = apdu_getLength(data, &len)) != 0)
                {
                    return ret;
                }
                if (len !=
                        (settings->cipher.suite == DLMS_SECURITY_SUITE_V2 ? 32 : 16) ||
                    bb_available(data) < len)
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
#ifndef DLMS_IGNORE_MALLOC
                if (settings->cipher.dedicatedKey == NULL)
                {
                    settings->cipher.dedicatedKey = gxmalloc(sizeof(gxByteBuffer));
                    if (settings->cipher.dedicatedKey == NULL)
                    {
                        return DLMS_ERROR_CODE_OUTOFMEMORY;
                    }
                    BYTE_BUFFER_INIT(settings->cipher.dedicatedKey);
                }
                else
                {
                    bb_clear(settings->cipher.dedicatedKey);
                }
                if ((ret = bb_set2(settings->cipher.dedicatedKey, data, data->position,
                                   len)) != 0)
                {
                    return ret;
                }
#else
                memset(settings->cipher.dedicatedKey, 0,
                       sizeof(settings->cipher.dedicatedKey));
                if ((ret = bb_get(data, settings->cipher.dedicatedKey, len)) != 0)
                {
                    return ret;
                }
#endif /*DLMS_IGNORE_MALLOC */
            }
            else
            {
#ifndef DLMS_IGNORE_MALLOC
                if (settings->cipher.dedicatedKey != NULL)
                {
                    bb_clear(settings->cipher.dedicatedKey);
                    gxfree(settings->cipher.dedicatedKey);
                    settings->cipher.dedicatedKey = NULL;
                }
#else
                memset(settings->cipher.dedicatedKey, 0,
                       sizeof(settings->cipher.dedicatedKey));
#endif /*DLMS_IGNORE_MALLOC */
            }
#endif /*DLMS_IGNORE_HIGH_GMAC */
            /* Optional usage field of the negotiated quality of service */
            /* component */
            if ((ret = bb_getUInt8(data, &tag)) != 0)
            {
                return ret;
            }
            /* Skip if used. */
            if (tag != 0)
            {
                if ((ret = bb_getUInt8(data, &tag)) != 0)
                {
                    return ret;
                }
            }
            /* Optional usage field of the proposed quality of service component */
            if ((ret = bb_getUInt8(data, &tag)) != 0)
            {
                return ret;
            }
            if (tag != 0)
            {
                if ((ret = bb_getUInt8(data, &settings->qualityOfService)) != 0)
                {
                    return ret;
                }
            }
        }
        else
        {
            return DLMS_ERROR_CODE_INVALID_TAG;
        }
        /* Get DLMS version number. */
        if (settings->server)
        {
            if ((ret = bb_getUInt8(data, &ch)) != 0)
            {
                return ret;
            }
            settings->dlmsVersionNumber = ch;
        }
        else
        {
            if ((ret = bb_getUInt8(data, &ch)) != 0)
            {
                return ret;
            }
            if (ch != 6)
            {
                /*Invalid DLMS version number. */
                return DLMS_ERROR_CODE_INVALID_VERSION_NUMBER;
            }
        }

        /* Tag for conformance block */
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
        if (tag != 0x5F)
        {
            return DLMS_ERROR_CODE_INVALID_TAG;
        }
        /* Old Way... */
        if ((ret = bb_getUInt8ByIndex(data, data->position, &tag)) != 0)
        {
            return ret;
        }
        if (tag == 0x1F)
        {
            data->position = (data->position + 1);
        }
        if ((ret = apdu_getLength(data, &len)) != 0)
        {
            return ret;
        }
        if (len != 4 || bb_available(data) < len)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        /* The number of unused bits in the bit string. */
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
        if (tag != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        {
            bitArray ba;
            ba_attach(&ba, data->data + data->position, 24, 24);
            data->position += 3;
            if ((ret = ba_toInteger(&ba, &v)) != 0)
            {
                return ret;
            }
            if (settings->server)
            {
                settings->clientProposedConformance = (DLMS_CONFORMANCE)v;
                settings->negotiatedConformance =
                    (DLMS_CONFORMANCE)(v & settings->proposedConformance);
                /*Remove general protection if ciphered connection is not used. */
                if (!ciphered && (settings->negotiatedConformance &
                                  DLMS_CONFORMANCE_GENERAL_PROTECTION) != 0)
                {
                    settings->negotiatedConformance &=
                        ~DLMS_CONFORMANCE_GENERAL_PROTECTION;
                }
            }
            else
            {
                settings->negotiatedConformance = (DLMS_CONFORMANCE)v;
            }
            settings->negotiatedConformance =
                (DLMS_CONFORMANCE)(settings->negotiatedConformance & GX_DLMS_CONFORMANCE_MASK);
            if (settings->server)
            {
                if ((ret = bb_getUInt16(data, &pduSize)) != 0)
                {
                    return ret;
                }
                settings->clientPduSize = pduSize;
                /*If client asks too high PDU. */
                if (pduSize > settings->maxServerPDUSize)
                {
                    pduSize = settings->maxServerPDUSize;
                }
                settings->maxPduSize = pduSize;
            }
            else
            {
                if ((ret = bb_getUInt16(data, &pduSize)) != 0)
                {
                    return ret;
                }
                settings->maxPduSize = pduSize;
            }
            if (response)
            {
                /* VAA Name */
                uint16_t vaa;
                if ((ret = bb_getUInt16(data, &vaa)) != 0)
                {
                    return ret;
                }
                if (vaa == 0x0007)
                {
                    /* If LN */
                    if (!settings->useLogicalNameReferencing)
                    {
                        /*Invalid VAA. */
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                }
                else if (vaa == 0xFA00)
                {
                    /* If SN */
                    if (settings->useLogicalNameReferencing)
                    {
                        /*Invalid VAA. */
                        return DLMS_ERROR_CODE_INVALID_PARAMETER;
                    }
                }
                else
                {
                    /* Unknown VAA. */
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
            }
            return 0;
        }
    }
}

/**
 * Verify User Information from PDU.
 */
int apdu_verifyUserInformation(dlmsSettings *settings, gxByteBuffer *data)
{
    int ret;
    uint16_t pduSize;
    unsigned char ch, tag;
    uint16_t len;
    uint32_t end;
    uint32_t v;
    if ((ret = apdu_getLength(data, &len)) != 0)
    {
        return ret;
    }
    if (len != bb_available(data))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    end = data->position + len;
    /* Encoding the choice for user information */
    if ((ret = bb_getUInt8(data, &tag)) != 0)
    {
        return ret;
    }
    if (tag != 0x4)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = apdu_getLength(data, &len)) != 0)
    {
        return ret;
    }
    if (data->position > end || len != end - data->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* Tag for xDLMS-Initate.response */
    if ((ret = bb_getUInt8(data, &tag)) != 0)
    {
        return ret;
    }
    {
#ifndef DLMS_IGNORE_HIGH_GMAC
        DLMS_SECURITY security;
        DLMS_SECURITY_SUITE suite;
        uint64_t invocationCounter;
        if (tag == DLMS_COMMAND_GLO_INITIATE_RESPONSE ||
            tag == DLMS_COMMAND_GLO_INITIATE_REQUEST ||
            tag == DLMS_COMMAND_DED_INITIATE_RESPONSE ||
            tag == DLMS_COMMAND_DED_INITIATE_REQUEST ||
            tag == DLMS_COMMAND_GENERAL_GLO_CIPHERING ||
            tag == DLMS_COMMAND_GENERAL_DED_CIPHERING)
        {
            data->position = (data->position - 1);
#ifndef DLMS_IGNORE_MALLOC
            if ((ret = cip_decrypt(&settings->cipher, settings->sourceSystemTitle,
                                   &settings->cipher.blockCipherKey, data, &security,
                                   &suite, &invocationCounter)) != 0)
            {
                return ret;
            }
#else
            if ((ret = cip_decrypt(&settings->cipher, settings->sourceSystemTitle,
                                   settings->cipher.blockCipherKey, data, &security,
                                   &suite, &invocationCounter)) != 0)
            {
                return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
            }
#endif /*DLMS_IGNORE_MALLOC */

            if (settings->cipher.security != security)
            {
                return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
            }
            if (settings->cipher.suite != suite)
            {
                return DLMS_ERROR_CODE_INVALID_SECURITY_SUITE;
            }
#ifdef DLMS_INVOCATION_COUNTER_VALIDATOR
            if (svr_validateInvocationCounter(settings, invocationCounter) != 0)
            {
                return DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL;
            }
#else
            if (settings->expectedInvocationCounter != NULL)
            {
                if (invocationCounter < *settings->expectedInvocationCounter)
                {
                    return DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL;
                }
            }
#endif /*DLMS_INVOCATION_COUNTER_VALIDATOR */
            /* Tag for xDLMS-Initate.response */
            if ((ret = bb_getUInt8(data, &tag)) != 0)
            {
                return ret;
            }
        }
#endif /*DLMS_IGNORE_HIGH_GMAC */
        if (tag != DLMS_COMMAND_INITIATE_REQUEST)
        {
            return DLMS_ERROR_CODE_INVALID_TAG;
        }
        /*Usage field for dedicated-key component. */
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
#ifdef DLMS_IGNORE_HIGH_GMAC
        /* GX_PRUNED_CIPHERING: dedicated keys require ciphering support. */
        if (tag != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#else
        if (tag != 0)
        {
            if ((ret = apdu_getLength(data, &len)) != 0)
            {
                return ret;
            }
            if (len != (settings->cipher.suite == DLMS_SECURITY_SUITE_V2 ? 32 : 16) ||
                bb_available(data) < len)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
#ifndef DLMS_IGNORE_MALLOC
            if (settings->cipher.dedicatedKey == NULL)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            else if (settings->cipher.dedicatedKey->size != len ||
                     memcmp(settings->cipher.dedicatedKey->data,
                            data->data + data->position, len) != 0)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            data->position += len;
#else
            if (memcmp(settings->cipher.dedicatedKey, data->data + data->position,
                       len) != 0)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            data->position += len;
#endif /*DLMS_IGNORE_MALLOC */
        }
        else
        {
#ifndef DLMS_IGNORE_MALLOC
            if (settings->cipher.dedicatedKey != NULL)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
#else
            if (dlms_useDedicatedKey(settings))
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
#endif /*DLMS_IGNORE_MALLOC */
        }
#endif
        /* Optional response-allowed component. */
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
        /* Skip if used. */
        if (tag != 0)
        {
            if ((ret = bb_getUInt8(data, &tag)) != 0)
            {
                return ret;
            }
        }
        /* Optional usage field of the proposed quality of service component */
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
        if (tag != 0)
        {
            if ((ret = bb_getUInt8(data, &settings->qualityOfService)) != 0)
            {
                return ret;
            }
        }
        /* Get DLMS version number. */
        if ((ret = bb_getUInt8(data, &ch)) != 0)
        {
            return ret;
        }
        if (ch != 6)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        /* Tag for conformance block */
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
        if (tag != 0x5F)
        {
            return DLMS_ERROR_CODE_INVALID_TAG;
        }
        /* Old Way... */
        if ((ret = bb_getUInt8ByIndex(data, data->position, &tag)) != 0)
        {
            return ret;
        }
        if (tag == 0x1F)
        {
            data->position = (data->position + 1);
        }
        if ((ret = apdu_getLength(data, &len)) != 0)
        {
            return ret;
        }
        if (len != 4 || bb_available(data) < len)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        /* The number of unused bits in the bit string. */
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
        if (tag != 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        {
            bitArray ba;
            ba_attach(&ba, data->data + data->position, 24, 24);
            data->position += 3;
            if ((ret = ba_toInteger(&ba, &v)) != 0)
            {
                return ret;
            }
            if (settings->clientProposedConformance != v)
            {
                return DLMS_ERROR_CODE_INVALID_VERSION_NUMBER;
            }
            if ((ret = bb_getUInt16(data, &pduSize)) != 0)
            {
                return ret;
            }
            if (settings->clientPduSize != pduSize)
            {
                return DLMS_ERROR_CODE_INVALID_VERSION_NUMBER;
            }
            settings->maxPduSize = settings->clientPduSize;
            return 0;
        }
    }
}

/**
 * Parse application context name.
 *
 * @param settings
 *            DLMS settings->
 * @param buff
 *            Received data->
 */
int apdu_parseApplicationContextName(dlmsSettings *settings, gxByteBuffer *buff,
                                     unsigned char *ciphered)
{
    int ret;
    unsigned char ch;
    uint16_t len;
    uint32_t end;
    /* Get length. */
    if ((ret = apdu_getLength(buff, &len)) != 0)
    {
        return ret;
    }
    if (buff->size - buff->position < len)
    {
        /*Encoding failed. Not enough data-> */
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    end = buff->position + len;
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x6)
    {
        /*Encoding failed. Not an Object ID. */
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (settings->server)
    {
        settings->cipher.security = DLMS_SECURITY_NONE;
    }
#endif /*DLMS_IGNORE_HIGH_GMAC */
    /* Object ID length. */
    if ((ret = apdu_getLength(buff, &len)) != 0)
    {
        return ret;
    }
    if (len != 7 || buff->position > end || len != end - buff->position)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x60)
    {
        /*Encoding failed. Not an Object ID. */
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x85)
    {
        /*Encoding failed. Not an Object ID. */
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x74)
    {
        /*Encoding failed. Not an Object ID. */
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }

    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x05)
    {
        /*Encoding failed. Not an Object ID. */
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x08)
    {
        /*Encoding failed. Not an Object ID. */
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x01)
    {
        /*Encoding failed. Not an Object ID. */
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (settings->useLogicalNameReferencing)
    {
        *ciphered = ch == 3;
        if (ch == 1 || *ciphered)
        {
            return 0;
        }
        return DLMS_ERROR_CODE_FALSE;
    }
    *ciphered = ch == 4;
    if (ch == 2 || *ciphered)
    {
        return 0;
    }
    return DLMS_ERROR_CODE_FALSE;
}

int apdu_validateAare(dlmsSettings *settings, gxByteBuffer *buff)
{
    int ret;
    unsigned char tag;
    if ((ret = bb_getUInt8(buff, &tag)) != 0)
    {
        return ret;
    }
    if (settings->server)
    {
        if (tag != (BER_TYPE_APPLICATION | BER_TYPE_CONSTRUCTED |
                    (unsigned char)PDU_TYPE_PROTOCOL_VERSION))
        {
            ret = DLMS_ERROR_CODE_INVALID_TAG;
        }
    }
    else
    {
        if (tag != (BER_TYPE_APPLICATION | BER_TYPE_CONSTRUCTED |
                    (unsigned char)PDU_TYPE_APPLICATION_CONTEXT_NAME))
        {
            ret = DLMS_ERROR_CODE_INVALID_TAG;
        }
    }
    return ret;
}

int apdu_updatePassword(dlmsSettings *settings, gxByteBuffer *buff)
{
    int ret;
    unsigned char ch;
    uint16_t len;
    uint32_t end;
    if ((ret = apdu_getLength(buff, &len)) != 0)
    {
        return ret;
    }
    if (len > bb_available(buff))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    end = buff->position + len;
    if (
        /* Get authentication information. */
        (ret = bb_getUInt8(buff, &ch)) == 0)
    {
        if (ch != 0x80)
        {
            ret = DLMS_ERROR_CODE_INVALID_TAG;
        }
        else if ((ret = apdu_getLength(buff, &len)) == 0)
        {
            if (buff->position > end || len != end - buff->position)
            {
                return DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
            if (settings->authentication == DLMS_AUTHENTICATION_LOW)
            {
                if ((ret = bb_clear(&settings->password)) != 0 ||
                    (ret = bb_set2(&settings->password, buff, buff->position, len)) !=
                        0)
                {
                    /*Error code is returned at the end of the function. */
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("updating password failed. "),
                                    ret);
#endif /*DLMS_DEBUG */
                }
            }
            else
            {
                if (len < (settings->authentication == DLMS_AUTHENTICATION_HIGH_ECDSA
                               ? 32
                               : 8) ||
                    len > 64)
                {
                    ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                else
                {
                    if ((ret = bb_clear(&settings->ctoSChallenge)) != 0 ||
                        (ret = bb_set2(&settings->ctoSChallenge, buff, buff->position,
                                       len)) != 0)
                    {
                        /*Error code is returned at the end of the function. */
                    }
                }
            }
        }
    }
    return ret;
}

int apdu_updateAuthentication(dlmsSettings *settings, gxByteBuffer *buff)
{
    int ret;
    unsigned char ch;
    uint16_t len;
    if ((ret = apdu_getLength(buff, &len)) != 0)
    {
        return ret;
    }
    if (len != 7 || len > bb_available(buff))
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }

    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x60)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x85)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x74)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x05)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x08)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    if (ch != 0x02)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    if ((ret = bb_getUInt8(buff, &ch)) != 0)
    {
        return ret;
    }
    switch (ch)
    {
    case DLMS_AUTHENTICATION_NONE:
    case DLMS_AUTHENTICATION_LOW:
    case DLMS_AUTHENTICATION_HIGH:
#ifndef DLMS_IGNORE_HIGH_MD5
    case DLMS_AUTHENTICATION_HIGH_MD5:
#endif /*DLMS_IGNORE_HIGH_MD5 */
#ifndef DLMS_IGNORE_HIGH_SHA1
    case DLMS_AUTHENTICATION_HIGH_SHA1:
#endif /*DLMS_IGNORE_HIGH_SHA1 */
#ifndef DLMS_IGNORE_HIGH_SHA256
    case DLMS_AUTHENTICATION_HIGH_SHA256:
#endif /*DLMS_IGNORE_HIGH_SHA256 */
#ifndef DLMS_IGNORE_HIGH_GMAC
    case DLMS_AUTHENTICATION_HIGH_GMAC:
#endif /*DLMS_IGNORE_HIGH_GMAC */
#ifndef DLMS_IGNORE_HIGH_ECDSA
    case DLMS_AUTHENTICATION_HIGH_ECDSA:
#endif /*DLMS_IGNORE_HIGH_GMAC */
        break;
    default:
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    settings->authentication = (DLMS_AUTHENTICATION)ch;
    return 0;
}

int apdu_getUserInformation(dlmsSettings *settings, gxByteBuffer *data,
                            unsigned char command)
{
    int ret = 0;
    /* Tag for xDLMS-Initiate */
    settings->negotiatedConformance = (DLMS_CONFORMANCE)(settings->negotiatedConformance & GX_DLMS_CONFORMANCE_MASK);
    if ((ret = bb_setUInt8(data, DLMS_COMMAND_INITIATE_RESPONSE)) != 0)
    {
        return ret;
    }
    /*NegotiatedQualityOfService */
    if (settings->qualityOfService == 0)
    {
        /* Not used. */
        if ((ret = bb_setUInt8(data, 0x00)) != 0)
        {
            return ret;
        }
    }
    else
    {
        if ((ret = bb_setUInt8(data, 0x01)) != 0 ||
            (ret = bb_setUInt8(data, settings->qualityOfService)) != 0)
        {
            return ret;
        }
    }
    /* DLMS Version Number */
    if ((ret = bb_setUInt8(data, 06)) != 0 ||
        (ret = bb_setUInt8(data, 0x5F)) != 0 ||
        (ret = bb_setUInt8(data, 0x1F)) != 0 ||
        /* length of the conformance block */
        (ret = bb_setUInt8(data, 0x04)) != 0 ||
        /* encoding the number of unused bits in the bit string */
        (ret = bb_setUInt8(data, 0x00)) != 0 ||
        (ret = bb_setUInt8(
             data, hlp_swapBits(
                       (unsigned char)settings->negotiatedConformance))) != 0 ||
        (ret = bb_setUInt8(
             data, hlp_swapBits((unsigned char)(settings->negotiatedConformance >>
                                                8)))) != 0 ||
        (ret = bb_setUInt8(
             data, hlp_swapBits((unsigned char)(settings->negotiatedConformance >>
                                                16)))) != 0 ||
        (ret = bb_setUInt16(data, settings->maxPduSize)) != 0)
    {
        return ret;
    }
    /* VAA Name VAA name (0x0007 for LN referencing and 0xFA00 for SN) */
    if ((ret = bb_setUInt16(
             data, settings->useLogicalNameReferencing ? 0x0007 : 0xFA00)) != 0)
    {
        return ret;
    }
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (isCiphered(&settings->cipher))
    {
        unsigned char cmd;
        if (command == DLMS_COMMAND_GENERAL_DED_CIPHERING)
        {
            cmd = DLMS_COMMAND_GENERAL_DED_CIPHERING;
        }
        else if (command == DLMS_COMMAND_GENERAL_GLO_CIPHERING)
        {
            cmd = DLMS_COMMAND_GENERAL_GLO_CIPHERING;
        }
        else
        {
            cmd = DLMS_COMMAND_GLO_INITIATE_RESPONSE;
        }
#ifndef DLMS_IGNORE_MALLOC
        ret =
            cip_encrypt(&settings->cipher, settings->cipher.security,
                        DLMS_COUNT_TYPE_PACKET, settings->cipher.invocationCounter,
                        cmd, settings->cipher.systemTitle.data,
                        &settings->cipher.blockCipherKey, data);
#else
        ret = cip_encrypt(
            &settings->cipher, settings->cipher.security, DLMS_COUNT_TYPE_PACKET,
            settings->cipher.invocationCounter, cmd, settings->cipher.systemTitle,
            settings->cipher.blockCipherKey, data);
#endif /*DLMS_IGNORE_MALLOC */
    }
#endif /*DLMS_IGNORE_HIGH_GMAC */
    return ret;
}
#ifndef DLMS_IGNORE_CLIENT
int apdu_generateAarq(dlmsSettings *settings, gxByteBuffer *data)
{
    int ret;
    /* Length is updated later. */
    uint32_t offset = data->size + 1;
    /* AARQ APDU Tag */
    if ((ret = bb_setUInt8(data, BER_TYPE_APPLICATION | BER_TYPE_CONSTRUCTED)) ==
            0 &&
        (ret = bb_setUInt8(data, 0)) == 0 &&
        /*///////////////////////////////////////// */
        /* Add Application context name. */
        (ret = apdu_generateApplicationContextName(settings, data)) == 0 &&
        (ret = apdu_getAuthenticationString(settings, data)) == 0 &&
        (ret = apdu_generateUserInformation(settings, data)) == 0)
    {
        return apdu_patch_length(data, offset);
    }
    return ret;
}
#endif /*DLMS_IGNORE_CLIENT */

int apdu_handleResultComponent(unsigned char value)
{
    int ret;
    switch (value)
    {
    case DLMS_SOURCE_DIAGNOSTIC_NO_REASON_GIVEN:
        ret = DLMS_ERROR_CODE_NO_REASON_GIVEN;
        break;
    case DLMS_SOURCE_DIAGNOSTIC_APPLICATION_CONTEXT_NAME_NOT_SUPPORTED:
        ret = DLMS_ERROR_CODE_APPLICATION_CONTEXT_NAME_NOT_SUPPORTED;
        break;
    case DLMS_SOURCE_DIAGNOSTIC_AUTHENTICATION_MECHANISM_NAME_NOT_RECOGNISED:
        ret = DLMS_ERROR_CODE_AUTHENTICATION_MECHANISM_NAME_NOT_RECOGNISED;
        break;
    case DLMS_SOURCE_DIAGNOSTIC_AUTHENTICATION_MECHANISM_NAME_REQUIRED:
        ret = DLMS_ERROR_CODE_AUTHENTICATION_MECHANISM_NAME_REQUIRED;
        break;
    case DLMS_SOURCE_DIAGNOSTIC_AUTHENTICATION_FAILURE:
        ret = DLMS_ERROR_CODE_AUTHENTICATION_FAILURE;
        break;
    default:
        /*OK. */
        ret = 0;
        break;
    }
    return ret;
}

int apdu_parseProtocolVersion(dlmsSettings *settings, gxByteBuffer *buff)
{
    uint16_t cnt, pos;
    unsigned char unusedBits, value, last;
    int ret;
    if ((ret = apdu_getLength(buff, &cnt)) != 0)
    {
        return ret;
    }
    if (cnt < 2 || bb_available(buff) < cnt)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    if ((ret = bb_getUInt8(buff, &unusedBits)) != 0 ||
        (ret = bb_getUInt8(buff, &value)) != 0)
    {
        return ret;
    }
    if (unusedBits > 7)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    last = value;
    for (pos = 2; pos < cnt; ++pos)
    {
        if ((ret = bb_getUInt8(buff, &last)) != 0)
        {
            return ret;
        }
    }
    if ((last & ((1u << unusedBits) - 1u)) != 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    /* ACSE version1 is the first bit, not the specific historical 100001 offer.
     */
    if (settings->server && (value & 0x80) == 0)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    settings->protocolVersion = settings->server ? 0x80 : value;
    return 0;
}

/* Check constructed BER boundaries before component handlers copy or skip data.
 */
static int apdu_validateComponents(gxByteBuffer *data, unsigned char depth)
{
    int ret;
    unsigned char tag;
    uint16_t length;
    gxByteBuffer child;
    if (depth > 8)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    while (bb_available(data) != 0)
    {
        if ((ret = bb_getUInt8(data, &tag)) != 0)
        {
            return ret;
        }
        if (bb_available(data) == 0 || data->data[data->position] == 0x80)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        if ((ret = apdu_getLength(data, &length)) != 0)
        {
            return ret;
        }
        if (length > bb_available(data))
        {
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        if ((tag & BER_TYPE_CONSTRUCTED) != 0 && tag != 0xBE)
        {
            child = *data;
            child.size = child.position + length;
            if ((ret = apdu_validateComponents(&child, depth + 1)) != 0)
            {
                return ret;
            }
        }
        data->position += length;
    }
    return 0;
}

/* A constructed association field contains exactly one tagged value. */
static int apdu_getField(gxByteBuffer *data, unsigned char *tag,
                         uint16_t *length)
{
    int ret;
    uint16_t outerLength;
    uint32_t end;
    if ((ret = apdu_getLength(data, &outerLength)) != 0)
    {
        return ret;
    }
    if (outerLength > bb_available(data))
    {
        return DLMS_ERROR_CODE_OUTOFMEMORY;
    }
    end = data->position + outerLength;
    if ((ret = bb_getUInt8(data, tag)) != 0 ||
        (ret = apdu_getLength(data, length)) != 0)
    {
        return ret;
    }
    if (data->position + *length != end)
    {
        return DLMS_ERROR_CODE_INVALID_PARAMETER;
    }
    return 0;
}

static int apdu_getIntegerField(gxByteBuffer *data, unsigned char *value)
{
    int ret;
    unsigned char tag;
    uint16_t length;
    if ((ret = apdu_getField(data, &tag, &length)) != 0)
    {
        return ret;
    }
    if (tag != BER_TYPE_INTEGER || length != 1)
    {
        return DLMS_ERROR_CODE_INVALID_TAG;
    }
    return bb_getUInt8(data, value);
}

int apdu_parsePDU(dlmsSettings *settings, gxByteBuffer *buff,
                  DLMS_ASSOCIATION_RESULT *result, unsigned char *diagnostic,
                  unsigned char *command)
{
    unsigned char ciphered = 0;
    uint16_t size;
    unsigned char tag;
    int ret;
    uint32_t fieldEnd;
    settings->userId = -1;
    *result = DLMS_ASSOCIATION_RESULT_ACCEPTED;
    *diagnostic = DLMS_SOURCE_DIAGNOSTIC_NONE;
    {
#ifndef DLMS_IGNORE_SERVER
        typedef enum
        {
            DLMS_AFU_MISSING_NONE = 0x0,
            DLMS_AFU_MISSING_SENDER_ACSE_REQUIREMENTS = 0x1,
            DLMS_AFU_MISSING_MECHANISM_NAME = 0x2,
            DLMS_AFU_MISSING_CALLING_AUTHENTICATION_VALUE = 0x4
        } DLMS_AFU_MISSING;
        DLMS_AFU_MISSING afu = DLMS_AFU_MISSING_NONE;
        unsigned char authenticationFields = 0;
        unsigned char callingTitleReceived = 0;
#endif /*DLMS_IGNORE_SERVER */
        /* Get AARE tag and length */
        if ((ret = apdu_validateAare(settings, buff)) != 0)
        {
            return ret;
        }
        if ((ret = apdu_getLength(buff, &size)) != 0)
        {
            return ret;
        }
        /* Callers supply exactly one APDU, also when the initial position is
         * nonzero. */
        if (size != bb_available(buff))
        {
            /*Encoding failed. Not enough data. */
            return DLMS_ERROR_CODE_OUTOFMEMORY;
        }
        {
            gxByteBuffer components = *buff;
            if ((ret = apdu_validateComponents(&components, 0)) != 0)
            {
                return ret;
            }
        }
        while (ret == 0 && buff->position < buff->size)
        {
            if ((ret = bb_getUInt8(buff, &tag)) != 0)
            {
                break;
            }
            {
                gxByteBuffer field = *buff;
                if ((ret = apdu_getLength(&field, &size)) != 0)
                {
                    break;
                }
                fieldEnd = field.position + size;
            }
            switch (tag)
            {
                /*0xA1 */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_APPLICATION_CONTEXT_NAME: {
                if ((ret = apdu_parseApplicationContextName(settings, buff,
                                                            &ciphered)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("apdu_parseApplicationContextName "), ret);
#endif /*DLMS_DEBUG */
                    *diagnostic =
                        DLMS_SOURCE_DIAGNOSTIC_APPLICATION_CONTEXT_NAME_NOT_SUPPORTED;
                    *result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
                    return 0;
                }
            }
            break;
            /* 0xA2: called AP title in AARQ, result in AARE. */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLED_AP_TITLE:
                if (settings->server)
                {
                    if ((ret = apdu_getField(buff, &tag, &size)) != 0)
                    {
                        break;
                    }
                    if (tag != BER_TYPE_OCTET_STRING)
                    {
                        return DLMS_ERROR_CODE_INVALID_TAG;
                    }
                    buff->position += size;
                }
                else
                {
                    if ((ret = apdu_getIntegerField(buff, &tag)) != 0)
                    {
                        break;
                    }
                    *result = (DLMS_ASSOCIATION_RESULT)tag;
                }
                break;
                /* 0xA3: called AE qualifier in AARQ, source diagnostic in AARE. */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLED_AE_QUALIFIER:
                if ((ret = apdu_getField(buff, &tag, &size)) != 0)
                {
                    break;
                }
                if (settings->server)
                {
                    if (tag != BER_TYPE_INTEGER)
                    {
                        return DLMS_ERROR_CODE_INVALID_TAG;
                    }
                    buff->position += size;
                }
                else
                {
                    unsigned char provider = tag == 0xA2 ? 0x80 : 0;
                    uint32_t end = buff->position + size;
                    if (tag != 0xA1 && tag != 0xA2)
                    {
                        return DLMS_ERROR_CODE_INVALID_TAG;
                    }
                    if ((ret = bb_getUInt8(buff, &tag)) != 0 ||
                        (ret = apdu_getLength(buff, &size)) != 0)
                    {
                        break;
                    }
                    if (tag != BER_TYPE_INTEGER || size != 1 ||
                        buff->position + size != end)
                    {
                        return DLMS_ERROR_CODE_INVALID_TAG;
                    }
                    if ((ret = bb_getUInt8(buff, &tag)) != 0)
                    {
                        break;
                    }
                    *diagnostic = provider | tag;
                }
                break;
                /* 0xA4: called AP invocation ID in AARQ, responding title in AARE. */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLED_AP_INVOCATION_ID:
                if (settings->server)
                {
                    ret = apdu_getIntegerField(buff, &tag);
                }
                else
                {
                    if ((ret = apdu_getField(buff, &tag, &size)) != 0)
                    {
                        break;
                    }
                    if (tag != BER_TYPE_OCTET_STRING ||
                        size != sizeof(settings->sourceSystemTitle))
                    {
                        return DLMS_ERROR_CODE_INVALID_TAG;
                    }
                    ret = bb_get(buff, settings->sourceSystemTitle, size);
                }
                break;
                /* 0xA6: calling AP title. */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLING_AP_TITLE:
                if ((ret = apdu_getField(buff, &tag, &size)) != 0)
                {
                    break;
                }
                if (tag != BER_TYPE_OCTET_STRING)
                {
                    return DLMS_ERROR_CODE_INVALID_TAG;
                }
                if (size != sizeof(settings->sourceSystemTitle))
                {
#ifndef DLMS_IGNORE_HIGH_GMAC
                    settings->cipher.security = DLMS_SECURITY_AUTHENTICATION_ENCRYPTION;
#endif
                    *diagnostic =
                        size > sizeof(settings->sourceSystemTitle)
                            ? DLMS_SOURCE_DIAGNOSTIC_NO_REASON_GIVEN
                            : DLMS_SOURCE_DIAGNOSTIC_CALLING_AP_TITLE_NOT_RECOGNIZED;
                    *result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
                    return 0;
                }
                if ((ret = bb_get(buff, settings->sourceSystemTitle, size)) != 0)
                {
                    break;
                }
#ifndef DLMS_IGNORE_SERVER
                callingTitleReceived = 1;
#endif
                break;
                /* 0xAA: responding authentication value. */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_SENDER_ACSE_REQUIREMENTS:
                if ((ret = apdu_getField(buff, &tag, &size)) != 0)
                {
                    break;
                }
                if (tag != BER_TYPE_CONTEXT)
                {
                    return DLMS_ERROR_CODE_INVALID_TAG;
                }
                if (settings->authentication > DLMS_AUTHENTICATION_LOW &&
                    (size < (settings->authentication == DLMS_AUTHENTICATION_HIGH_ECDSA
                                 ? 32
                                 : 8) ||
                     size > 64))
                {
                    return DLMS_ERROR_CODE_INVALID_PARAMETER;
                }
                if ((ret = bb_clear(&settings->stoCChallenge)) == 0)
                {
                    ret = bb_set2(&settings->stoCChallenge, buff, buff->position, size);
                }
                break;
                /* 0xA9: calling AE invocation ID. */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLING_AE_INVOCATION_ID:
                if ((ret = apdu_getIntegerField(buff, &tag)) == 0)
                {
                    settings->userId = tag;
                }
                break;
                /* 0xA5: called AE invocation ID in AARQ, responding qualifier in AARE.
                 */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLED_AE_INVOCATION_ID:
                if ((ret = apdu_getIntegerField(buff, &tag)) == 0 &&
                    !settings->server)
                {
                    settings->userId = tag;
                }
                break;
                /* 0xA7: calling qualifier in AARQ, responding AE invocation ID in AARE.
                 */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLING_AE_QUALIFIER:
                if ((ret = apdu_getIntegerField(buff, &tag)) == 0)
                {
                    settings->userId = tag;
                }
                break;
                /* 0xA8: calling AP invocation ID. */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLING_AP_INVOCATION_ID:
                ret = apdu_getIntegerField(buff, &tag);
                break;
                /*  0x8A or 0x88 */
            case (uint16_t)BER_TYPE_CONTEXT |
                (unsigned char)PDU_TYPE_SENDER_ACSE_REQUIREMENTS:
            case (uint16_t)BER_TYPE_CONTEXT |
                (unsigned char)PDU_TYPE_CALLING_AP_INVOCATION_ID:
                /* Get sender ACSE-requirements field component. */
                if ((ret = apdu_getLength(buff, &size)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("Invalid sender ACSE-requirements field. "),
                        -1);
#endif /*DLMS_DEBUG */
                    break;
                }
                if (size != 2)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("Invalid sender ACSE-requirements field. "),
                        -1);
#endif /*DLMS_DEBUG */
                    ret = DLMS_ERROR_CODE_INVALID_TAG;
                    break;
                }
                if ((ret = bb_getUInt8(buff, &tag)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("Invalid sender ACSE-requirements field. "),
                        -1);
#endif /*DLMS_DEBUG */
                    break;
                }
                if (tag != BER_TYPE_OBJECT_DESCRIPTOR)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("Invalid sender ACSE-requirements field. "),
                        -1);
#endif /*DLMS_DEBUG */
                    ret = DLMS_ERROR_CODE_INVALID_TAG;
                    break;
                }
                /*Get only value because client app is sending system title with LOW
                 * authentication. */
                if ((ret = bb_getUInt8(buff, &tag)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("Invalid sender ACSE-requirements field. "),
                        -1);
#endif /*DLMS_DEBUG */
                    break;
                }
#ifndef DLMS_IGNORE_SERVER
                if (tag == 0x80)
                {
                    authenticationFields |= DLMS_AFU_MISSING_SENDER_ACSE_REQUIREMENTS;
                }
#endif /*DLMS_IGNORE_SERVER */
                break;
                /*  0x8B or 0x89 */
            case (uint16_t)BER_TYPE_CONTEXT | (unsigned char)PDU_TYPE_MECHANISM_NAME:
            case (uint16_t)BER_TYPE_CONTEXT |
                (unsigned char)PDU_TYPE_CALLING_AE_INVOCATION_ID:
                if ((ret = apdu_updateAuthentication(settings, buff)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid mechanism name. "), ret);
#endif /*DLMS_DEBUG */
                    break;
                }
#ifndef DLMS_IGNORE_SERVER
                authenticationFields |= DLMS_AFU_MISSING_MECHANISM_NAME;
#endif /*DLMS_IGNORE_SERVER */
                break;
                /* 0xAC */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_CALLING_AUTHENTICATION_VALUE:
                if ((ret = apdu_updatePassword(settings, buff)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid password. "), ret);
#endif /*DLMS_DEBUG */
                    break;
                }
#ifndef DLMS_IGNORE_SERVER
                authenticationFields |= DLMS_AFU_MISSING_CALLING_AUTHENTICATION_VALUE;
#endif /*DLMS_IGNORE_SERVER */
                break;
                /* 0xBE */
            case BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                (unsigned char)PDU_TYPE_USER_INFORMATION:
                /*Check result component. Some meters are returning invalid
                 * user-information if connection failed. */
                if (*result != DLMS_ASSOCIATION_RESULT_ACCEPTED &&
                    *diagnostic != DLMS_SOURCE_DIAGNOSTIC_NONE)
                {
                    if ((ret = apdu_handleResultComponent(*diagnostic)) != 0)
                    {
#ifdef DLMS_DEBUG
                        svr_notifyTrace(GET_STR_FROM_EEPROM("Invalid result component. "),
                                        ret);
#endif /*DLMS_DEBUG */
                    }
                    return ret;
                }
                {
                    gxByteBuffer information;
                    uint32_t count = fieldEnd - buff->position;
                    bb_attach(&information, buff->data + buff->position, count, count);
                    ret = apdu_parseUserInformation(settings, &information, ciphered,
                                                    command);
                    buff->position = fieldEnd;
                }
                if (ret != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("parseUserInformation. "), ret);
#endif /*DLMS_DEBUG */
                    if (ret == DLMS_ERROR_CODE_INVOCATION_COUNTER_TOO_SMALL ||
                        ret == DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR ||
                        ret == DLMS_ERROR_CODE_INVALID_SECURITY_SUITE)
                    {
                        return ret;
                    }
                    if (ciphered)
                    {
                        ret = DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
                    }
                    else
                    {
                        /*Return confirmed service error. */
                        ret = DLMS_ERROR_CODE_INVALID_TAG;
                    }
                    break;
                }
                break;
            case BER_TYPE_CONTEXT: /*0x80 */
                if ((ret = apdu_parseProtocolVersion(settings, buff)) != 0)
                {
#ifdef DLMS_DEBUG
                    svr_notifyTrace(GET_STR_FROM_EEPROM("parseProtocolVersion. "), ret);
#endif /*DLMS_DEBUG */
                    *diagnostic =
                        0x80 | DLMS_ACSE_SERVICE_PROVIDER_NO_COMMON_ACSE_VERSION;
                    *result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
                    return 0;
                }
                break;
            default:
                /* Unknown tags. */
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("Unknown tag. "), -1);
#endif /*DLMS_DEBUG */
                if (buff->position < buff->size)
                {
                    if ((ret = apdu_getLength(buff, &size)) != 0)
                    {
                        break;
                    }
                    buff->position += size;
                }
                break;
            }
            if (ret == 0 && buff->position != fieldEnd)
            {
                ret = DLMS_ERROR_CODE_INVALID_PARAMETER;
            }
        }
        if (ret == 0)
        {
#ifndef DLMS_IGNORE_SERVER
            /* Check the completed association, independently of component order. */
            afu =
                (DLMS_AFU_MISSING)((ciphered
                                        ? DLMS_AFU_MISSING_SENDER_ACSE_REQUIREMENTS |
                                              DLMS_AFU_MISSING_MECHANISM_NAME |
                                              (settings->authentication !=
                                                       DLMS_AUTHENTICATION_NONE
                                                   ? DLMS_AFU_MISSING_CALLING_AUTHENTICATION_VALUE
                                                   : 0)
                                        : ((authenticationFields &
                                            DLMS_AFU_MISSING_MECHANISM_NAME) != 0 &&
                                                   settings->authentication >
                                                       DLMS_AUTHENTICATION_LOW
                                               ? DLMS_AFU_MISSING_CALLING_AUTHENTICATION_VALUE
                                               : 0)) &
                                   ~authenticationFields);
#ifndef DLMS_IGNORE_HIGH_GMAC
            if (settings->server &&
                (authenticationFields & DLMS_AFU_MISSING_MECHANISM_NAME) != 0 &&
                settings->authentication == DLMS_AUTHENTICATION_HIGH_GMAC &&
                (!callingTitleReceived ||
                 memcmp(settings->sourceSystemTitle, EMPTY_SYSTEM_TITLE, 8) == 0))
            {
                *diagnostic = DLMS_SOURCE_DIAGNOSTIC_CALLING_AP_TITLE_NOT_RECOGNIZED;
                *result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
                return 0;
            }
#endif
            if (settings->server && afu != 0 &&
                *result == DLMS_ASSOCIATION_RESULT_ACCEPTED)
            {
#ifdef DLMS_DEBUG
                switch (afu)
                {
                case DLMS_AFU_MISSING_SENDER_ACSE_REQUIREMENTS:
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("Sender ACSE requirements is missing."), -1);
                    break;
                case DLMS_AFU_MISSING_MECHANISM_NAME:
                    svr_notifyTrace(GET_STR_FROM_EEPROM("Mechanism name is missing."),
                                    -1);
                    break;
                case DLMS_AFU_MISSING_CALLING_AUTHENTICATION_VALUE:
                    svr_notifyTrace(
                        GET_STR_FROM_EEPROM("Calling authentication value is missing."),
                        -1);
                    break;
                case DLMS_AFU_MISSING_NONE:
                    break;
                }
#endif /*DLMS_DEBUG */
                *result = DLMS_ASSOCIATION_RESULT_PERMANENT_REJECTED;
                *diagnostic = DLMS_SOURCE_DIAGNOSTIC_AUTHENTICATION_FAILURE;
                return 0;
            }
#endif /*DLMS_IGNORE_SERVER */
            /*All meters don't send user-information if connection is failed. */
            /*For this reason result component is check again. */
            if ((ret = apdu_handleResultComponent(*diagnostic)) != 0)
            {
#ifdef DLMS_DEBUG
                svr_notifyTrace(GET_STR_FROM_EEPROM("handleResultComponent."), ret);
#endif /*DLMS_DEBUG */
            }
#ifndef DLMS_IGNORE_HIGH_GMAC
            /*Check that user is not trying to connect without ciphered connection. */
            if (ret == 0 && settings->expectedSecurityPolicy != 0xFF)
            {
                if (!settings_isRequestSecuritySatisfied(settings,
                                                         settings->cipher.security))
                {
                    return DLMS_ERROR_CODE_INVALID_DECIPHERING_ERROR;
                }
            }
#endif /*DLMS_IGNORE_HIGH_GMAC */
        }
        return ret;
    }
}

#ifndef DLMS_IGNORE_SERVER
int apdu_generateAARE(dlmsSettings *settings, gxByteBuffer *data,
                      DLMS_ASSOCIATION_RESULT result, unsigned char diagnostic,
                      gxByteBuffer *errorData, gxByteBuffer *encryptedData,
                      unsigned char command)
{
    int ret;
    uint32_t offset = data->size + 1;
    unsigned char diagnostic_tag = (diagnostic & 0x80) == 0 ? 0xA1 : 0xA2;
    diagnostic &= 0x7F;
    /* Set AARE tag and length 0x61 */
    if ((ret = bb_setUInt8(data, BER_TYPE_APPLICATION | BER_TYPE_CONSTRUCTED |
                                (unsigned char)PDU_TYPE_APPLICATION_CONTEXT_NAME)) != 0 ||
        (ret = bb_setUInt8(data, 0)) != 0 ||
        (ret = apdu_generateApplicationContextName(settings, data)) != 0)
    {
        return ret;
    }

    /* Association result and source diagnostic. */
    if ((ret = bb_setUInt8(data, 0xA2)) != 0 ||
        (ret = bb_setUInt8(data, 3)) != 0 ||
        (ret = bb_setUInt8(data, BER_TYPE_INTEGER)) != 0 ||
        (ret = bb_setUInt8(data, 1)) != 0 ||
        (ret = bb_setUInt8(data, result)) != 0 ||
        (ret = bb_setUInt8(data, 0xA3)) != 0 ||
        (ret = bb_setUInt8(data, 5)) != 0 ||
        (ret = bb_setUInt8(data, diagnostic_tag)) != 0 ||
        (ret = bb_setUInt8(data, 3)) != 0 ||
        (ret = bb_setUInt8(data, BER_TYPE_INTEGER)) != 0 ||
        (ret = bb_setUInt8(data, 1)) != 0 ||
        (ret = bb_setUInt8(data, diagnostic)) != 0)
    {
        return ret;
    }
    /* Responding AP title. */
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (diagnostic != DLMS_SOURCE_DIAGNOSTIC_CALLING_AP_TITLE_NOT_RECOGNIZED &&
        (settings->authentication == DLMS_AUTHENTICATION_HIGH_GMAC ||
#ifndef DLMS_IGNORE_HIGH_SHA256
         settings->authentication == DLMS_AUTHENTICATION_HIGH_SHA256 ||
#endif /*DLMS_IGNORE_HIGH_SHA256 */
#ifndef DLMS_IGNORE_HIGH_ECDSA
         settings->authentication == DLMS_AUTHENTICATION_HIGH_ECDSA ||
#endif /*DLMS_IGNORE_HIGH_ECDSA */
         isCiphered(&settings->cipher)))
    {
#ifndef DLMS_IGNORE_MALLOC
        if (settings->cipher.systemTitle.size < 8)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
#endif /*DLMS_IGNORE_MALLOC */
        if ((ret = apdu_set_wrapped_tag(
                 data, BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                           (unsigned char)PDU_TYPE_CALLED_AP_INVOCATION_ID,
                 BER_TYPE_OCTET_STRING, 8)) != 0 ||
#ifndef DLMS_IGNORE_MALLOC
            (ret = bb_set(data, settings->cipher.systemTitle.data, 8)) != 0)
#else
            (ret = bb_set(data, settings->cipher.systemTitle, 8)) != 0)
#endif /*DLMS_IGNORE_MALLOC */
        {
            return ret;
        }
    }
#endif /*DLMS_IGNORE_HIGH_GMAC */

    /*Add CalledAEInvocationId. */
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (settings->userId != -1 && settings->cipher.security != DLMS_SECURITY_NONE)
#else
    if (settings->userId != -1)
#endif
    {
        if ((ret = apdu_set_wrapped_tag(
                 data, BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                           (unsigned char)PDU_TYPE_CALLING_AE_QUALIFIER,
                 BER_TYPE_INTEGER, 1)) != 0 ||
            (ret = bb_setUInt8(data, (unsigned char)settings->userId)) != 0)
        {
            return ret;
        }
    }
    if (settings->authentication > DLMS_AUTHENTICATION_LOW &&
        result == DLMS_ASSOCIATION_RESULT_ACCEPTED)
    {
        if (settings->stoCChallenge.size == 0)
        {
            return DLMS_ERROR_CODE_INVALID_PARAMETER;
        }
        /* Add server ACSE-requirenents field component. */
        if ((ret = bb_setUInt8(data, 0x88)) != 0 ||
            (ret = bb_setUInt8(data, 0x02)) != 0 || /* Len. */
            (ret = bb_setUInt16(data, 0x0780)) != 0 ||
            /* Add tag. */
            (ret = bb_setUInt8(data, 0x89)) != 0 ||
            (ret = bb_setUInt8(data, 0x07)) != 0 || /* Len */
            (ret = bb_setUInt8(data, 0x60)) != 0 ||
            (ret = bb_setUInt8(data, 0x85)) != 0 ||
            (ret = bb_setUInt8(data, 0x74)) != 0 ||
            (ret = bb_setUInt8(data, 0x05)) != 0 ||
            (ret = bb_setUInt8(data, 0x08)) != 0 ||
            (ret = bb_setUInt8(data, 0x02)) != 0 ||
            (ret = bb_setUInt8(data, settings->authentication)) != 0 ||
            (ret = apdu_set_wrapped_tag(data, 0xAA, BER_TYPE_CONTEXT,
                                        settings->stoCChallenge.size)) != 0 ||
            (ret = bb_set(data, settings->stoCChallenge.data,
                          settings->stoCChallenge.size)) != 0)
        {
            return ret;
        }
    }
#ifndef DLMS_IGNORE_HIGH_GMAC
    if (result == DLMS_ASSOCIATION_RESULT_ACCEPTED ||
        !isCiphered(&settings->cipher))
#endif /*DLMS_IGNORE_HIGH_GMAC */
    {
        gxByteBuffer tmp;
        unsigned char buff[200];
        bb_attach(&tmp, buff, 0, sizeof(buff));
#ifndef DLMS_IGNORE_HIGH_GMAC
        if (encryptedData != NULL && encryptedData->size != 0)
        {
            if ((ret = bb_setUInt8(&tmp, DLMS_COMMAND_GLO_INITIATE_RESPONSE)) != 0 ||
                (ret = hlp_setObjectCount(encryptedData->size, &tmp)) != 0 ||
                (ret = bb_set2(&tmp, encryptedData, 0, encryptedData->size)) != 0)
            {
                return ret;
            }
        }
        else
#endif /*DLMS_IGNORE_HIGH_GMAC */
        {
            if (errorData != NULL && errorData->size != 0)
            {
                if ((ret = bb_set2(&tmp, errorData, 0, errorData->size)) != 0)
                {
                    return ret;
                }
            }
            else
            {
                if ((ret = apdu_getUserInformation(settings, &tmp, command)) != 0)
                {
                    bb_clear(&tmp);
                    return ret;
                }
            }
        }

        if ((ret = apdu_set_wrapped_tag(
                 data, BER_TYPE_CONTEXT | BER_TYPE_CONSTRUCTED |
                           (unsigned char)PDU_TYPE_USER_INFORMATION,
                 BER_TYPE_OCTET_STRING, tmp.size)) != 0 ||
            (ret = bb_set2(data, &tmp, 0, tmp.size)) != 0)
        {
            return ret;
        }
    }
    return apdu_patch_length(data, offset);
}
#endif /*DLMS_IGNORE_SERVER */
