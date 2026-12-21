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

/** @file gxmbusclient.h
 * @brief COSEM gxMBusClient declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXMBUSCLIENT_H
#define GURUX_COSEM_GXMBUSCLIENT_H

#ifndef DLMS_IGNORE_MBUS_CLIENT

    typedef enum
    {
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_NO_ENCRYPTION_KEY = 0,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_SET,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_TRANSFERRED,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_SET_AND_TRANSFERRED,
        DLMS_MBUS_ENCRYPTION_KEY_STATUS_ENCRYPTION_KEY_INUSE
    } DLMS_MBUS_ENCRYPTION_KEY_STATUS;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char value[MAX_CAPTURE_DEFINITION_ELEMENT_LENGTH];
        uint16_t size;
    } gxCaptureDefinitionElement;

    typedef struct
    {
        gxCaptureDefinitionElement data;
        gxCaptureDefinitionElement value;
    } gxCaptureDefinition;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSMBusClient
    */
    /**
     * @brief M-Bus Client.
     *
     * Represents an M-Bus device read by a DLMS meter or gateway. It links the communication port,
     * selected data records and identity of the attached device.
     *
     * Source: Gurux.Documenter/pages/M-Bus.Client.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MBus Port Reference: Identifies the M-Bus port object used to communicate with the attached
     * device.
     *
     * 3. Capture Definition: Identifies the M-Bus data records to capture using their data-information
     * and value-information blocks.
     *
     * 4. Capture Period: Sets the interval between automatic data collections in seconds. A zero value
     * disables periodic collection.
     *
     * 5. Primary Address: Contains the short M-Bus address used to select the attached device.
     *
     * 6. Identification Number: Contains the identification number reported by the attached device.
     *
     * 7. Manufacturer ID: Contains the manufacturer code reported in the M-Bus device identity.
     *
     * 8. Version: Contains the M-Bus product or device revision reported by the attached device.
     *
     * 9. Device Type: Identifies the type of device or measured medium, such as water, heat or gas.
     *
     * 10. Access Number: Contains the access number from the last M-Bus response, which helps identify
     * successive telegrams.
     *
     * 11. Status: Contains status flags reported by the attached device, such as temporary or
     * permanent errors.
     *
     * 12. Alarm: Contains alarm information reported by the attached device.
     *
     * 13. Configuration: Shows the configuration field received from the M-Bus device, including its
     * encryption mode and number of encrypted bytes. Updated on each device readout.
     *
     * 14. Encryption Key Status: Reports the state of the encryption key used with the attached
     * device.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-12; version 1: attributes 1-14). Use the version-specific descriptions above when
     * an attribute's meaning or representation differs.
     *
     * @par COSEM actions
     * 1. Slave install: Installs a unconfigured slave device.
     *
     * Parameter: primary_address: unsigned 8-bit primary address of the slave to install.
     *
     * 2. Slave deinstall: De-installs the slave device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Capture: Capture values.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Reset alarm: Reset alarm state of the M-Bus slave device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 5. Synchronize clock: Synchronize the clock of the M-Bus slave device.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 6. Data send: Send data to the M-Bus slave device.
     *
     * Parameter: data: array of M-Bus data records to transmit, including data information, value
     * information and data bytes.
     *
     * 7. Set encryption key: Sets encryption key to be used with the M-Bus slave device.
     *
     * Parameter: key: octet-string containing the encryption key for communication with the slave.
     *
     * 8. Transfer key: Transfers an encryption key to the M-Bus slave.
     *
     * .
     *
     * Parameter: key: octet-string containing the encryption key to transfer to the slave.
     *
     * @note M-Bus communication is performed by the application action callback.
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
         * Attribute 4: Sets the interval between automatic data collections in seconds. A zero value
         * disables periodic collection.
         */
        uint32_t capturePeriod;
        /**
         * Attribute 5: Contains the short M-Bus address used to select the attached device.
         */
        unsigned char primaryAddress;
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *mBusPort;
#else
        /**
         * Attribute 2: Identifies the M-Bus port object used to communicate with the attached device.
         */
        unsigned char mBusPortReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        /**
         * Attribute 3: Identifies the M-Bus data records to capture using their data-information and
         * value-information blocks.
         */
        gxArray captureDefinition;
        /**
         * Attribute 6: Contains the identification number reported by the attached device.
         */
        uint32_t identificationNumber;
        /**
         * Attribute 7: Contains the manufacturer code reported in the M-Bus device identity.
         */
        uint16_t manufacturerID;
        unsigned char dataHeaderVersion;
        /**
         * Attribute 9: Identifies the type of device or measured medium, such as water, heat or gas.
         */
        unsigned char deviceType;
        /**
         * Attribute 10: Contains the access number from the last M-Bus response, which helps identify
         * successive telegrams.
         */
        unsigned char accessNumber;
        /**
         * Attribute 11: Contains status flags reported by the attached device, such as temporary or
         * permanent errors.
         */
        unsigned char status;
        /**
         * Attribute 12: Contains alarm information reported by the attached device.
         */
        unsigned char alarm;
        /**
         * Attribute 13: Shows the configuration field received from the M-Bus device, including its
         * encryption mode and number of encrypted bytes. Updated on each device readout.
         */
        uint16_t configuration;
        /**
         * Attribute 14: Reports the state of the encryption key used with the attached device.
         */
        DLMS_MBUS_ENCRYPTION_KEY_STATUS encryptionKeyStatus;
#if DLMS_MBUS_CLIENT_VERSION >= 2
        /** COSEM attribute 15, version 2 and later. */
        unsigned char configurationExtension;
        /** COSEM attribute 16, version 2 and later. The object owns the value. With DLMS_IGNORE_MALLOC attach caller storage before decoding. */
        dlmsVARIANT invocationStatus;
#endif
    } gxMBusClient;
#endif /*DLMS_IGNORE_MBUS_CLIENT */

#endif /* GURUX_COSEM_GXMBUSCLIENT_H */
