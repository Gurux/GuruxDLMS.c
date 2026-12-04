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

#ifndef GXDEFINE_H
#define GXDEFINE_H

#ifdef __cplusplus
extern "C"
{
#endif

/*Define max user name length. */
#define MAX_USER_NAME_LENGTH 20

/*Define max destination length. */
#define MAX_DESTINATION_LENGTH 20

/*Define max SAP logical device name length. */
#define MAX_SAP_LOGICAL_DEVICE_NAME_LENGTH 20

/*Define max season profile name length. */
#define MAX_SEASON_PROFILE_NAME_LENGTH 20

/*Define max season profile name length. */
#define MAX_SEASON_PROFILE_NAME_LENGTH 20

/*Define max season profile week name length. */
#define MAX_SEASON_PROFILE_WEEK_NAME_LENGTH 20

/*Define max week profile name length. */
#define MAX_SEASON_WEEK_PROFILE_NAME_LENGTH 20

/*Define max IP4 setup IP option data length. */
#define MAX_IP4_SETUP_IP_OPTION_DATA_LENGTH 20

/*Define max SAP item name length. */
#define MAX_SAP_ITEM_NAME_LENGTH 20

/*Define max modem initialization string length. */
#define MAX_MODEM_INITIALIZATION_STRING_LENGTH 20

/*Define max modem profile string length. */
#define MAX_MODEM_PROFILE_STRING_LENGTH 20

/*Define max certificate serial number length. */
#define MAX_CERTIFICATE_SERIAL_NUMBER_LENGTH 20

/*Define max certificate issuer length. */
#define MAX_CERTIFICATE_ISSUER_LENGTH 40

/*Define max certificate subject length. */
#define MAX_CERTIFICATE_SUBJECT_LENGTH 20

/*Define max function name length. */
#define MAX_FUNCTION_NAME_LENGTH 10

/*Define max function target length. */
#define MAX_FUNCTION_TARGET_LENGTH 10

/*Define max certificate subject alt length. */
#define MAX_CERTIFICATE_SUBJECT_ALT_LENGTH 40

/*Define max certificate subject alt length. */
#define MAX_CAPTURE_DEFINITION_ELEMENT_LENGTH 100

/*Define max certificate subject alt length. */
#define MAX_CHARGE_TABLE_INDEX_LENGTH 100

/*Define max certificate subject alt length. */
#define MAX_TOKEN_GATEWAY_DESCRIPTION_LENGTH 20

/*Define max image identification length. */
#define MAX_IMAGE_IDENTIFICATION_LENGTH 128 /* GX_STATIC_IMAGE_IDENTIFIER */

/*Define image signature length. */
#define MAX_IMAGE_SIGNATURE_LENGTH 20

/*Define max push setup target length. */
#define MAX_PUSH_SETUP_TARGET_LENGTH 20

/*Define max currency name length. */
#define MAX_CURRENCY_NAME_LENGTH 20

/*Define max client PDU size. */
#define MAX_CLIENT_PDU_SIZE 200

/*Define max capture object buffer size. */
#define MAX_CAPTURE_OBJECT_BUFFER_SIZE 200

/*Define max challenge size. */
#define MAX_CHALLENGE_SIZE 64

/*Define max register activation mask name length. */
#define MAX_REGISTER_ACTIVATION_MASK_NAME_LENGTH 10

/*Define max reporting system item name length. */
#define MAX_REPORTING_SYSTEM_ITEM_LENGTH 20

/*Define max SAP item count. This is used when data is serialized. */
#define MAX_SAP_ITEM_SERIALIZE_COUNT 5

/*Define key size for G3 MAC key table. */
#define MAX_G3_MAC_KEY_TABLE_KEY_SIZE 16

/*Define neighbour table gain item size for G3 MAC Setup object. */
#define MAX_G3_MAC_NEIGHBOUR_TABLE_GAIN_ITEM_SIZE 6

/*Define neighbour table gain size for G3 MAC Setup object. */
#define MAX_G3_MAC_NEIGHBOUR_TABLE_GAIN_SIZE 5

/*Define neighbour table tone map item size in bytes for G3 MAC Setup object. */
#define MAX_G3_MAC_NEIGHBOUR_TABLE_TONE_MAP_ITEM_SIZE 3

/*Define neighbour table tone map size for G3 MAC Setup object. */
#define MAX_G3_MAC_NEIGHBOUR_TABLE_TONE_MAP_SIZE 5

/*X.509 certificate max size. */
#define DLMS_X509_CETRIFICATE_MAX_SIZE 2048

/*Define max authentication key length. */
#define MAX_AUTHENTICATION_KEY_LENGTH 20

#ifdef __cplusplus
}
#endif

#endif /*GXDEFINE_H */
