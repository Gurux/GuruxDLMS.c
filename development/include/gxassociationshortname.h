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

/** @file gxassociationshortname.h
 * @brief COSEM gxAssociationShortName declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXASSOCIATIONSHORTNAME_H
#define GURUX_COSEM_GXASSOCIATIONSHORTNAME_H

#ifndef DLMS_IGNORE_ASSOCIATION_SHORT_NAME
    /**
     * @brief Short name association.
     *
     * This object describes a client connection that accesses meter attributes through short
     * addresses. It provides the address information needed to find objects in that connection.
     *
     * Source: Gurux.Documenter/pages/Association.Short.Name.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Object list: Lists the objects visible to the client, with each object's base short name,
     * class, version and logical name.
     *
     * 3. Access rights list: Describes which attributes can be read or written and which methods can
     * be called.
     *
     * 4. Security setup reference: Identifies the Security setup object responsible for this
     * association's communication protection.
     *
     * @par Versions
     * Attribute availability in the supplied component help depends on the object version (version 0:
     * attributes 1-2; version 1: attributes 1-2; version 2: attributes 1-4). Use the version-specific
     * descriptions above where provided.
     *
     * @par COSEM actions
     * 1. Get list by class ID: Returns the object-list entries for the requested class.
     *
     * Parameter: class_id: identifier of the COSEM class to select.
     *
     * 2. Get object by logical name: Looks up an object using its logical name.
     *
     * Parameter: logical_name: six-octet OBIS object identifier.
     *
     * 3. Read by logical name: Requests an attribute using logical-name identification.
     *
     * Parameter: Object logical name and attribute selector identifying the value to read.
     *
     * 4. Get attributes and services: Requests the attribute and method information for an object.
     *
     * Parameter: Object identification selecting the requested object.
     *
     * 5. Change LLS secret: Changes the low-level authentication secret.
     *
     * Parameter: secret: octet-string containing the new low-level authentication secret.
     *
     * 6. Change HLS secret: Changes the high-level authentication secret.
     *
     * Parameter: secret: octet-string containing the new high-level authentication secret.
     *
     * 7. Get HLS challenge: Requests the authentication challenge.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 8. Reply to HLS authentication: Verifies the client response and returns the server response.
     *
     * Parameter: response: octet-string containing the HLS authentication response.
     *
     * 9. Add user: Adds a user (version 3 and later in this C library).
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * 10. Remove user: Removes a user (version 3 and later in this C library).
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * @note The generic handler implements method 8 only. Other method parameter
     * layouts are not decoded by this C implementation.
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
         * Attribute 2: Lists the objects visible to the client, with each object's base short name, class,
         * version and logical name.
         */
        objectArray objectList;
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        /**
         * Attribute 4: Identifies the Security setup object responsible for this association's
         * communication protection.
         */
        gxSecuritySetup *securitySetup;
#else
        /**
         * Attribute 4: Identifies the Security setup object responsible for this association's
         * communication protection.
         */
        unsigned char securitySetupReference[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        gxByteBuffer secret;
        /*
        * User list.
        */
        gxArray userList;
        /*
        * Current user.
        */
#ifdef DLMS_IGNORE_MALLOC
        gxUser currentUser;
#else
        gxKey2 currentUser;
#endif /*DLMS_IGNORE_MALLOC */
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        /* Access list can precede the SN object list. */
        gxByteBuffer clientRights;
#endif
    } gxAssociationShortName;
#endif /*DLMS_IGNORE_ASSOCIATION_SHORT_NAME */

#endif /* GURUX_COSEM_GXASSOCIATIONSHORTNAME_H */
