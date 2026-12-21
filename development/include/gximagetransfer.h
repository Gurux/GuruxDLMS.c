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

/** @file gximagetransfer.h
 * @brief COSEM gxImageTransfer declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXIMAGETRANSFER_H
#define GURUX_COSEM_GXIMAGETRANSFER_H

#ifndef DLMS_IGNORE_IMAGE_TRANSFER

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char data[MAX_IMAGE_IDENTIFICATION_LENGTH];
        uint16_t size;
    } gxImageIdentification;

    typedef struct
    {
        unsigned char data[MAX_IMAGE_SIGNATURE_LENGTH];
        uint16_t size;
    } gxImageSignature;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSImageTransfer
    */
    typedef struct
    {
        uint32_t size;

#ifdef DLMS_IGNORE_MALLOC
        gxImageIdentification identification;
        gxImageSignature signature;
#else
        gxByteBuffer identification;
        gxByteBuffer signature;
#endif /*DLMS_IGNORE_MALLOC */
    } gxImageActivateInfo;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSImageTransfer
    */
    /**
     * @brief Image transfer.
     *
     * This object manages downloading and activating a software or firmware image in a meter. It
     * exposes block transfer progress separately from image verification and activation.
     *
     * Source: Gurux.Documenter/pages/Image.transfer.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Image block size: Reports the size in bytes of the blocks used to transfer the image. The
     * final block may be shorter.
     *
     * The meter determines the supported block size; do not assume this attribute is writable.
     * Transfer blocks must also fit within the negotiated PDU limits.
     *
     * 3. Transferred blocks status: Shows which image blocks have been received, with one bit for each
     * block.
     *
     * A zero bit marks a missing block. The first block is represented by the leftmost bit of the bit
     * string.
     *
     * 4. First not transferred block number: Identifies the first block still missing, helping a
     * client resume an interrupted transfer.
     *
     * Block numbering starts at zero.
     *
     * 5. Image transfer enabled: Controls whether image transfer operations are allowed.
     *
     * 6. Image transfer status: Reports the current stage or result of transfer, verification and
     * activation.
     *
     * 7. Image activation information: Lists images available for activation, with their size,
     * identifier and signature information.
     *
     * @par COSEM actions
     * 1. Image transfer initiate: Initiate image transfer. This method initiates a new image update.
     * Some meters expect the image identifier to be the exact name the meter manufacturer has given.
     * Some meters accept any name as an image identifier.
     *
     * Parameter: structure { image_identifier: octet-string manufacturer-defined image identifier,
     * image_size: unsigned 32-bit total image size in bytes }.
     *
     * 2. Image blocktransfer: Move image blocks to the device. The image must be verified and
     * activated after the image blocks are transferred.
     *
     * Parameter: structure { image_block_number: unsigned 32-bit zero-based block index,
     * image_block_value: octet-string containing this block }; the final block may be shorter than
     * imageBlockSize.
     *
     * 3. Image verify.: Verify image.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Image activate: Activates the verified image. The meter may reboot before replying;
     * activation time depends on the device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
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
         * Attribute 2: Reports the size in bytes of the blocks used to transfer the image. The final block
         * may be shorter.
         *
         * The meter determines the supported block size; do not assume this attribute is writable.
         * Transfer blocks must also fit within the negotiated PDU limits.
         */
        uint32_t imageBlockSize;
        /**
         * Attribute 3: Shows which image blocks have been received, with one bit for each block.
         *
         * A zero bit marks a missing block. The first block is represented by the leftmost bit of the bit
         * string.
         */
        bitArray imageTransferredBlocksStatus;
        /**
         * Attribute 4: Identifies the first block still missing, helping a client resume an interrupted
         * transfer.
         *
         * Block numbering starts at zero.
         */
        uint32_t imageFirstNotTransferredBlockNumber;
        /**
         * Attribute 5: Controls whether image transfer operations are allowed.
         */
        unsigned char imageTransferEnabled;
        /**
         * Attribute 6: Reports the current stage or result of transfer, verification and activation.
         */
        DLMS_IMAGE_TRANSFER_STATUS imageTransferStatus;
        /**
         * Attribute 7: Lists images available for activation, with their size, identifier and signature
         * information.
         */
        gxArray imageActivateInfo; /* gxImageActivateInfo */
    } gxImageTransfer;
#endif /*DLMS_IGNORE_IMAGE_TRANSFER */

#endif /* GURUX_COSEM_GXIMAGETRANSFER_H */
