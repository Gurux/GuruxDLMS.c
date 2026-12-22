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

#ifndef DLMS_H
#define DLMS_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "errorcodes.h"
#include "bytebuffer.h"
#include "message.h"
#include "helpers.h"
#include "dlmssettings.h"
#include "apdu.h"
#include "variant.h"
#include "objectarray.h"
#include "replydata.h"
#include "datainfo.h"
#include "parameters.h"

    /**
     * Check the type and length of a decoded logical name.
     * @param name Borrowed variant, or NULL.
     * @return Nonzero for a six-byte octet string, otherwise zero.
     */
    int validateLogicalName(const dlmsVARIANT *name);

    /*Makes sure that the basic settings are set. */
    int dlms_checkInit(dlmsSettings *settings);

    unsigned char dlms_useHdlc(DLMS_INTERFACE_TYPE type);
#ifndef DLMS_IGNORE_HDLC

    /**
    * Get PDU as HDLC frame.
    */
    int dlms_getHdlcFrame(dlmsSettings *settings, int frame, gxByteBuffer *data, gxByteBuffer *reply);

#endif /*DLMS_IGNORE_HDLC */

#ifndef DLMS_IGNORE_PLC
    /**
     * Build a PLC-HDLC frame including padding and its 24-bit FCS.
     * @param settings Initialized session, exclusively held during framing.
     * @param frame HDLC control byte, or zero to select the next send sequence.
     * @param creditFields PLC credit byte.
     * @param data Borrowed payload buffer, advanced as consumed, or NULL for no payload.
     * @param reply Empty caller-owned output buffer. Fixed storage must fit the
     * complete frame (one to seven 36-byte subframes).
     * @return Zero on success, otherwise a framing or buffer error. Discard
     * partial output on failure. Input and session state may have advanced.
     * @note Performs no transport I/O. The caller retains both buffers.
     */
    int dlms_getMacHdlcFrame(dlmsSettings *settings, unsigned char frame, unsigned char creditFields,
                             gxByteBuffer *data, gxByteBuffer *reply);
#endif /*DLMS_IGNORE_HDLC */

#ifndef DLMS_IGNORE_WRAPPER
    /**
         * Split DLMS PDU to wrapper frames.
         *
         * @param settings
         *            DLMS settings.
         * @param data
         *            Wrapped data.
         * @return Wrapper frames.
    */
    int dlms_getWrapperFrame(dlmsSettings *settings, DLMS_COMMAND command, gxByteBuffer *data, gxByteBuffer *reply);
#endif /*DLMS_IGNORE_WRAPPER */

#ifndef DLMS_IGNORE_HIGH_GMAC
    /**
     * Test whether the session has a dedicated key for its selected security suite.
     * @param settings Borrowed, non-NULL initialized session; no ownership is transferred.
     * @return In malloc builds, nonzero only when the dedicated-key descriptor is non-NULL
     * and its logical size is 32 bytes for suite 2 or 16 bytes for suites 0/1.
     * In static builds, nonzero when the corresponding 32- or 16-byte prefix differs from
     * the all-zero sentinel. Static all-zero key material is treated as absent.
     * @note Performs no allocation, key copying, state mutation or synchronization. Caller
     * must prevent concurrent changes to the session and its key descriptor/storage.
     */
    unsigned char dlms_useDedicatedKey(dlmsSettings *settings);
#endif /*DLMS_IGNORE_HIGH_GMAC */

    /*Set data from DLMS Varuant to DLMS byte stream. */
    int dlms_setData(gxByteBuffer *data, DLMS_DATA_TYPE type, dlmsVARIANT *value);

#if defined(GX_DLMS_BYTE_BUFFER_SIZE_32) ||                                                                            \
    (!defined(GX_DLMS_MICROCONTROLLER) && (defined(_WIN32) || defined(_WIN64) || defined(__linux__)))
    /*Set data from DLMS Varuant to DLMS byte stream. */
    int dlms_setData2(unsigned char *buff, uint32_t length, DLMS_DATA_TYPE type, dlmsVARIANT *value);
#else
/*Set data from DLMS Varuant to DLMS byte stream. */
int dlms_setData2(unsigned char *buff, uint16_t length, DLMS_DATA_TYPE type, dlmsVARIANT *value);
#endif

    int dlms_receiverReady(dlmsSettings *settings, DLMS_DATA_REQUEST_TYPES type, gxByteBuffer *reply);

    /**
    * Get next logical name PDU.
    *
    * @param p
    *            LN parameters.
    * @param reply
    *            Generated message. With negotiated GBT this is the complete
    *            protected APDU, potentially larger than maxPduSize. Storage must
    *            hold that complete APDU. dlms_getLnMessages performs GBT framing;
    *            low-level users retain the APDU and call dlms_getGbtBlock.
    * @return Zero, a buffer error, or a protocol/security error.
    * @note Serializes through the session synchronously; do not share the same
    * session concurrently. The GBT path signs once before transport fragmentation.
    */
    int dlms_getLNPdu(gxLNParameters *p, gxByteBuffer *reply);

    /** Encode one GBT block from a complete, already protected APDU.
     * @param settings Session providing maximum wire PDU size and transport type.
     * @param payload Immutable APDU snapshot, or NULL for an empty acknowledgement.
     * @param offset Byte offset in payload; unchanged by this call.
     * @param number Nonzero sixteen-bit outgoing block number.
     * @param acknowledged Last peer block accepted, or zero.
     * @param reply Caller-owned output buffer, disjoint from payload; replaced on success.
     * @param consumed Receives payload bytes emitted; zero on encoding failure.
     * @return Zero, INVALID_PARAMETER for invalid bounds, a buffer error, or
     * NOT_IMPLEMENTED when DLMS_IGNORE_GENERAL_BLOCK_TRANSFER is defined.
     * The disabled stub sets consumed to zero when non-NULL and leaves buffers
     * and session state unchanged.
     * Uses window one without streaming. Does not sign, execute operations, or
     * perform I/O. Serialize session access; static output capacity is maxPduSize + 3.
     */
    int dlms_getGbtBlock(dlmsSettings *settings, const gxByteBuffer *payload, uint32_t offset, uint16_t number,
                         uint16_t acknowledged, gxByteBuffer *reply, uint16_t *consumed);

    /** Maximum active PDU parsing levels including the outermost PDU.
     * Override at compile time for the target stack budget (default 8, range 1..255).
     * This limit is independent of the value decoding depth.
     */
#ifndef DLMS_MAX_PDU_DEPTH
#define DLMS_MAX_PDU_DEPTH 8
#endif
#if (DLMS_MAX_PDU_DEPTH < 1) || (DLMS_MAX_PDU_DEPTH > 255)
#error DLMS_MAX_PDU_DEPTH must be between 1 and 255
#endif

    /** Maximum active value/compact-descriptor decoding levels. Override at
     * compile time to match the target stack budget. Default: 16; range: 1..255.
     * Deeper input returns DLMS_ERROR_CODE_INVALID_PARAMETER before descent.
     */
#ifndef DLMS_MAX_DATA_DEPTH
#define DLMS_MAX_DATA_DEPTH 16
#endif
    /** Maximum decoded variant and compact-descriptor items per decoding call.
     * Includes temporary descriptor copies. Override for the target RAM budget.
     * Default: 4096; range: 1..32767. This is an item limit, not a byte budget;
     * strings/buffers require additional storage. Exceeding it returns
     * DLMS_ERROR_CODE_INVALID_PARAMETER, not an allocation failure.
     */
#ifndef DLMS_MAX_DATA_ITEMS
#define DLMS_MAX_DATA_ITEMS 4096
#endif
#if (DLMS_MAX_DATA_DEPTH < 1) || (DLMS_MAX_DATA_DEPTH > 255)
#error DLMS_MAX_DATA_DEPTH must be between 1 and 255
#endif
#if (DLMS_MAX_DATA_ITEMS < 1) || (DLMS_MAX_DATA_ITEMS > 32767)
#error DLMS_MAX_DATA_ITEMS must be between 1 and 32767
#endif

    /*Get value from DLMS byte stream. */
    /**
     * Decode a DLMS/AXDR value from a byte buffer using incremental parsing state.
     * @param data Initialized encoded input; position advances as bytes are consumed.
     * @param info State initialized by di_init; complete reports whether decoding reached the end.
     * @param value Initialized destination variant; normal variant cleanup releases allocated decoded storage.
     * @return Zero on successful decoding (possibly incomplete input), an
     * encoding/capacity error, or DLMS_ERROR_CODE_INVALID_PARAMETER for excessive nesting/items,
     * overflowing array/compact counts or compact rows that do not consume input.
     * @note Check info->complete before using a full decoded result. Caller retains input storage ownership;
     * no transport I/O is performed. DLMS_MAX_DATA_DEPTH and DLMS_MAX_DATA_ITEMS
     * bound recursive decoding and allocation amplification per call, including
     * compact descriptors. No global decoding state is used. On failure, output
     * may be partial; release library-owned output with var_clear before retrying
     * from a restored input position and reinitialized info. Limits restart per
     * call; applications must also bound accumulated input and retained results.
     */
    int dlms_getData(gxByteBuffer *data, gxDataInfo *info, dlmsVARIANT *value);

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /**
    * Get next short name PDU.
    * @param p SN parameters.
    * @param reply  Generated message.
    */
    int dlms_getSNPdu(gxSNParameters *p, gxByteBuffer *reply);

#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#ifndef DLMS_IGNORE_HDLC
    /*Return DLMS_ERROR_CODE_FALSE if LLC bytes are not included. */
    int dlms_checkLLCBytes(dlmsSettings *settings, gxByteBuffer *data);

    /**
     * Scan buffered HDLC candidates iteratively without waiting for input.
     * @param server Nonzero for server address handling.
     * @param settings Initialized session, updated during frame validation.
     * @param reply Borrowed input. Preserve unread bytes when appending more data.
     * @param data Initialized reply state. Check complete on success.
     * @param frame Output control byte for a complete frame.
     * @param preEstablished Nonzero to bypass frame sequence checks.
     * @param first Nonzero for the first frame when checking the server target.
     * @return Zero for a decoded frame or incomplete input, otherwise a DLMS error code.
     * @note The caller must serialize access to the session and buffers.
     */
    int dlms_getHdlcData(unsigned char server, dlmsSettings *settings, gxByteBuffer *reply, gxReplyData *data,
                         unsigned char *frame, unsigned char preEstablished, unsigned char first);
#endif /*DLMS_IGNORE_HDLC */

#ifndef DLMS_IGNORE_WRAPPER
    int dlms_getTcpData(dlmsSettings *settings, gxByteBuffer *buff, gxReplyData *data, gxReplyData *notify,
                        unsigned char *isNotify);
#endif /*DLMS_IGNORE_WRAPPER */

    /**
     * Convert the byte array in a variant using dlms_changeType.
     * @param value Source variant. A missing byte array is treated as empty.
     * @param type Requested DLMS type.
     * @param newValue Initialized destination. Release with var_clear.
     * @return The status from dlms_changeType.
     */
    int dlms_changeType2(dlmsVARIANT *value, DLMS_DATA_TYPE type, dlmsVARIANT *newValue);

    /**
     * Convert an untagged value from the current buffer position.
     * @param value Caller-owned buffer. Date-time, date and time require
     *              12, 5 and 4 available bytes respectively.
     * @param type Requested DLMS type.
     * @param newValue Initialized destination. Release with var_clear.
     * @return Zero on success, DLMS_ERROR_CODE_OUTOFMEMORY for incomplete
     *         temporal data (including empty input), or another DLMS error.
     */
    int dlms_changeType(gxByteBuffer *value, DLMS_DATA_TYPE type, dlmsVARIANT *newValue);

#ifndef DLMS_IGNORE_HIGH_GMAC
    /**
     * Check credentials for a signed response to the current association peer.
     * @param settings Initialized session, with local signing credentials and peer title.
     * @return Zero for configured credentials, otherwise a suite, key or identity error.
     */
    int dlms_checkResponseSigning(dlmsSettings *settings);
    /**
     * Return a conservative GeneralSigning envelope overhead for PDU budgeting.
     * @param settings Initialized session containing suite, security level and transaction length.
     * @return Additional wire bytes, including the signature and optional inner GCM service.
     */
    uint16_t dlms_signingHeaderSize(dlmsSettings *settings);
#endif

    /**
     * Parse the APDU in an initialized reply buffer for the session role.
     * @param settings Initialized session; server selects request handling.
     * @param data Initialized reply state; input runs from data.position to
     * data.size in its data buffer. Decoded values belong to the reply; attached
     * buffers remain caller-owned. Preserve state across fragments and release
     * decoded values with reply_clear.
     * @param first Parser mode; pass zero for ordinary continuation.
     * @return Zero for successful or incomplete parsing, otherwise a protocol,
     * security or allocation error. Server sessions reject response APDUs with
     * DLMS_ERROR_CODE_INVALID_COMMAND before decoding their payloads.
     * Exceeding DLMS_MAX_PDU_DEPTH returns DLMS_ERROR_CODE_INVALID_PARAMETER
     * before entering the next PDU parser level.
     * @note Performs no transport I/O or waiting. Inspect complete/moreData for
     * progress. Parsing can change session and reply state even on failure;
     * callers must serialize access to both and clear failed replies before reuse.
     */
    int dlms_getPdu(dlmsSettings *settings, gxReplyData *data, unsigned char first);

    int dlms_getData2(dlmsSettings *settings, gxByteBuffer *reply, gxReplyData *data, unsigned char first);

    /**
     * Parse a framed message and optionally separate unsolicited notifications.
     * @param settings Initialized session used for framing, block state and cryptographic validation.
     * @param reply Initialized input buffer; parsing consumes bytes by updating position.
     * @param data Initialized solicited-reply state, preserved while accumulating fragments/blocks.
     * @param notify Separate initialized notification state, or NULL.
     * @param first PDU-parser mode forwarded to dlms_getPdu (zero for ordinary client continuation).
     * @param isNotify Non-NULL in/out notification flag; initialize to zero for a new receive operation.
     * @return Zero on successful parsing, including incomplete input, or a framing/PDU/security error.
     * @note Inspect complete/moreData on the selected reply state. Notification data and variant ownership
     * can move from data to notify. Callers must serialize use of the session and perform all transport I/O.
     */
    int dlms_getData3(dlmsSettings *settings, gxByteBuffer *reply, gxReplyData *data, gxReplyData *notify,
                      unsigned char first, unsigned char *isNotify);

    /**
         * Get all Logical name messages. Client uses this to generate messages.
         *
         * @param p
         *            LN settings.
         * @param reply
         *            Generated messages.
         * @return    Status code.
         */
    int dlms_getLnMessages(gxLNParameters *p, message *reply);

#ifndef DLMS_IGNORE_HDLC
    /**
    * Add LLC bytes to generated message.
    *
    * @param settings
    *            DLMS settings.
    * @param data
    *            Data where bytes are added.
    */
    int dlms_addLLCBytes(dlmsSettings *settings, gxByteBuffer *data);
#endif /*DLMS_IGNORE_HDLC */

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME

    /**
    * Get all Short Name messages. Client uses this to generate messages.
    *
    * @param p
    *            DLMS SN parameters.
    * @param reply
    *            Initialized list. On error, discard partial messages with mes_clear.
    * @return    DLMS_ERROR_CODE_OUTOFMEMORY if a frame cannot be allocated or
    *            the list cannot grow, otherwise the generation status.
    */
    int dlms_getSnMessages(gxSNParameters *p, message *reply);

    int dlms_getActionInfo(DLMS_OBJECT_TYPE objectType, unsigned char *value, unsigned char *count);
#endif /* DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

    /**
     * Replace the challenge with 32 bytes for HIGH_ECDSA, otherwise 16 bytes.
     * @param auth Authentication mechanism selecting the challenge length.
     * @param challenge Non-NULL initialized caller-owned buffer. Attached and
     * no-malloc buffers must have capacity for the entire challenge. Existing
     * contents are cleared; release library-owned storage using bb_clear.
     * @return Zero on success; buffer allocation/capacity errors, the configured
     * gx_secureRandomBytes error, or DLMS_ERROR_CODE_HARDWARE_FAULT if the OS
     * random source fails. Source failures
     * leave size and position zero;
     * backing bytes may have changed and must not be used as a challenge.
     * @note DLMS_SECURE_RANDOM_GENERATOR selects the application callback;
     * otherwise non-MCU Windows and Linux use their OS random sources. MCU and
     * other unsupported builds use the deterministic hlp_rand LFSR fallback.
     * Callback and OS source failures never select the fallback.
     * Blocking and timeouts depend on the source; no timeout is imposed here.
     * Use separate buffers for concurrent calls and a thread-safe callback.
     * The shared LFSR fallback requires external serialization of calls.
     * Not suitable for interrupt handlers.
     * @warning LFSR output is predictable and not cryptographically secure.
     * Secure MCU authentication requires DLMS_SECURE_RANDOM_GENERATOR and a
     * gx_secureRandomBytes implementation using a cryptographically secure source.
     */
    int dlms_generateChallenge(DLMS_AUTHENTICATION auth, gxByteBuffer *challenge);

    /**
        * Chipher text.
        *
        * @param auth
        *            Authentication level.
        * @param data
        *            Text to chipher.
        * @param secret
        *            Secret.
        * @return Chiphered text.
        */
    int dlms_secure(dlmsSettings *settings, int32_t ic, gxByteBuffer *data, gxByteBuffer *secret, gxByteBuffer *reply);

    int dlms_parseSnrmUaResponse(dlmsSettings *settings, gxByteBuffer *data);

    /* Add HDLC parameter. */
    int dlms_appendHdlcParameter(gxByteBuffer *data, uint16_t value);

    /*Is it possible to add more data to the PDU before it's full. */
    int dlms_isPduFull(dlmsSettings *settings, gxByteBuffer *data, uint16_t *size);

    /*This method returns the amount of availabe bytes in PDU. */
    int dlms_pduAvailable(dlmsSettings *settings, gxByteBuffer *data, uint16_t *size);

    int dlms_getMacFrame(dlmsSettings *settings, unsigned char frame, unsigned char creditFields, gxByteBuffer *data,
                         gxByteBuffer *reply);

    /**
    * This function returns true, if pre-established connection is used.
    */
    unsigned char dlms_usePreEstablishedConnection(dlmsSettings *settings);

#ifdef __cplusplus
}
#endif

#endif /*DLMS_H */
