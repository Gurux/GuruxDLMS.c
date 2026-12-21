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

/** @file gxassociationlogicalname.h
 * @brief COSEM gxAssociationLogicalName declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXASSOCIATIONLOGICALNAME_H
#define GURUX_COSEM_GXASSOCIATIONLOGICALNAME_H

#ifndef DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    typedef struct
    {
        unsigned char logicalName[6];
        unsigned char jointIsoCtt;
        unsigned char country;
        uint16_t countryName;
        unsigned char identifiedOrganization;
        unsigned char dlmsUA;
        unsigned char applicationContext;
        unsigned char contextId;
    } gxApplicationContextName;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    typedef struct
    {
        DLMS_CONFORMANCE conformance;
        uint16_t maxReceivePduSize;
        uint16_t maxSendPduSize;
        unsigned char dlmsVersionNumber;
        signed char qualityOfService;
        gxByteBuffer cypheringInfo;
    } gxXDLMSContextType;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    typedef struct
    {
        unsigned char jointIsoCtt;
        unsigned char country;
        uint16_t countryName;
        unsigned char identifiedOrganization;
        unsigned char dlmsUA;
        unsigned char authenticationMechanismName;
        DLMS_AUTHENTICATION mechanismId;
    } gxAuthenticationMechanismName;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAssociationLogicalName
    */
    /**
     * @brief Association Logical Name.
     *
     * This object describes the connection between a client and a meter when objects are addressed by
     * logical name. It defines which objects and operations the client can use, together with
     * authentication and session settings.
     *
     * Source: Gurux.Documenter/pages/Association.Logical.Name.md.
     *
     * @par COSEM attributes
     * 1. Logical name: The OBIS code that identifies this object instance in the meter. Use it to
     * distinguish this instance from other objects of the same class.
     *
     * 2. Object list (versions 0-2): Lists the objects visible through this association, including
     * their class, version, logical name and attribute and method access rights.
     *
     * 2. Object list (version 3): Lists the objects visible through this association, including their
     * class, version, logical name and access rights. Access rights specify permitted operations and
     * their authentication, encryption and digital signature requirements.
     *
     * 3. Associated partners ID: Identifies the client and server application partners for this
     * association.
     *
     * 4. Application context name: Identifies the application context, including logical name
     * referencing and whether protected communication is used.
     *
     * 5. xDLMS context information: Describes supported services, message size limits and protocol
     * settings used when establishing the session.
     *
     * The supported services are described by the conformance settings.
     *
     * 6. Authentication mechanism name: Identifies the authentication method required to establish
     * this association.
     *
     * 7. Secret: Holds the password or shared secret used by the selected authentication method. Some
     * methods manage their keys through Security setup instead.
     *
     * 8. Association status: Shows whether the association is disconnected, being established or
     * established.
     *
     * 9. Security setup reference: Identifies the Security setup object that manages protection for
     * this association.
     *
     * See Security setup for the protection settings referenced by this association.
     *
     * 10. User list: Lists the user identifiers and names allowed to use the association. An empty
     * list allows any user identifier.
     *
     * 11. Current user: Identifies the user of the current association.
     *
     * @par Versions
     * Attribute availability depends on the object version reported by the meter (version 0:
     * attributes 1-8; version 1: attributes 1-9; version 2: attributes 1-11; version 3: attributes
     * 1-11). Use the version-specific descriptions above when an attribute's meaning or representation
     * differs.
     *
     * @par COSEM actions
     * 1. Reply to HLS authentication: Verifies the client's response to the server-to-client
     * challenge and returns the server's response to the client-to-server challenge.
     *
     * Parameter: response: octet-string HLS authentication response to the server-to-client challenge;
     * its contents depend on the negotiated authentication mechanism.
     *
     * 2. Change HLS secret: This action is used to change HLS password.
     *
     * Parameter: secret: octet-string containing the new HLS secret.
     *
     * 3. Add object: Add new object to object list..
     *
     * Parameter: object: object-list entry identifying the class, version, six-octet logical name and
     * access rights of the object to add.
     *
     * 4. Remove object: Remove object from the object list..
     *
     * Parameter: object: object-list entry identifying the object to remove.
     *
     * 5. Add user: Add new user to user list..
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * 6. Remove user: Remove user from the user list..
     *
     * Parameter: structure { id: unsigned 8-bit user identifier, name: visible-string user name }.
     *
     * @note The generic handler does not add or remove objects through methods 3 and 4.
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
         * Attribute 8: Shows whether the association is disconnected, being established or established.
         */
        DLMS_ASSOCIATION_STATUS associationStatus;
        /**
         * Attribute 2 (Object list (versions 0-2)): Lists the objects visible through this association,
         * including their class, version, logical name and attribute and method access rights. Attribute 2
         * (Object list (version 3)): Lists the objects visible through this association, including their
         * class, version, logical name and access rights. Access rights specify permitted operations and
         * their authentication, encryption and digital signature requirements.
         */
        objectArray objectList;
        /**
         * Attribute 3: Identifies the client and server application partners for this association.
         */
        signed char clientSAP;
        /**
         * Attribute 3: Identifies the client and server application partners for this association.
         */
        uint16_t serverSAP;
        /**
         * Attribute 4: Identifies the application context, including logical name referencing and whether
         * protected communication is used.
         */
        gxApplicationContextName applicationContextName;
        gxXDLMSContextType xDLMSContextInfo;
        /**
         * Attribute 6: Identifies the authentication method required to establish this association.
         */
        gxAuthenticationMechanismName authenticationMechanismName;
        /**
         * Attribute 7: Holds the password or shared secret used by the selected authentication method.
         * Some methods manage their keys through Security setup instead.
         */
        gxByteBuffer secret;
#if !(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP))
        /**
         * Attribute 9: Identifies the Security setup object that manages protection for this association.
         *
         * See Security setup for the protection settings referenced by this association.
         */
        gxSecuritySetup *securitySetup;
#else
        /**
         * Attribute 9: Identifies the Security setup object that manages protection for this association.
         *
         * See Security setup for the protection settings referenced by this association.
         */
        unsigned char securitySetupReference[6];
#endif /*!(defined(DLMS_IGNORE_OBJECT_POINTERS) || defined(DLMS_IGNORE_SECURITY_SETUP)) */
        /*
        * User list.
        */
        /**
         * Attribute 10: Lists the user identifiers and names allowed to use the association. An empty list
         * allows any user identifier.
         */
        gxArray userList;
        /*
        * Current user.
        */
#ifdef DLMS_IGNORE_MALLOC
        /**
         * Attribute 11: Identifies the user of the current association.
         */
        gxUser currentUser;
#else
        /**
         * Attribute 11: Identifies the user of the current association.
         */
        gxKey2 currentUser;
#endif /*DLMS_IGNORE_MALLOC */
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char contextStructure;
        unsigned char mechanismStructure;
        /* Client view includes per-association access selectors and duplicate entries. */
        gxByteBuffer clientView;
#endif
    } gxAssociationLogicalName;

#endif /*DLMS_IGNORE_ASSOCIATION_LOGICAL_NAME */

#endif /* GURUX_COSEM_GXASSOCIATIONLOGICALNAME_H */
