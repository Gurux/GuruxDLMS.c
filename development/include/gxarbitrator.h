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

/** @file gxarbitrator.h
 * @brief COSEM gxArbitrator declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXARBITRATOR_H
#define GURUX_COSEM_GXARBITRATOR_H

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSArbitrator */
#ifndef DLMS_IGNORE_ARBITRATOR
    /**
     * @brief Arbitrator.
     *
     * An arbitrator resolves competing requests for a set of actions. Permissions and priorities
     * determine which requested action is selected.
     *
     * Source: Gurux.Documenter/pages/Arbitrator.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Actions: Lists the script actions that can be selected.
     *
     * 3. Permissions table: Defines which actions each requesting actor is permitted to request.
     *
     * 4. Weightings table: Assigns weights to actors and actions so competing requests can be
     * compared.
     *
     * 5. Most recent requests table: Shows the latest action requests received from the actors.
     *
     * 6. Last outcome: Identifies the action selected by the latest arbitration result.
     *
     * @par COSEM actions
     * 1. Request action: Submits an actor request to the arbitrator.
     *
     * Parameter: structure { actor: unsigned 8-bit actor identifier, actions: bit-string selecting
     * requested actions }.
     *
     * 2. Reset: Resets the arbitrator request state.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Native server invocation masks requests with permissions, sums actor
     * weights and executes the uniquely selected script through the usual action
     * callbacks. Actor and outcome indexes are one-based. Ties execute nothing.
     * Physical I/O and persistent storage remain application responsibilities.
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
        * Requested actions.
        */
        /**
         * Attribute 2: Lists the script actions that can be selected.
         */
        gxArray actions; /*List<gxActionItem>; */

        /**
         * Permissions for each actor to request actions.
         */
        /**
         * Attribute 3: Defines which actions each requesting actor is permitted to request.
         */
        gxArray permissionsTable; /*List<bitArray> */
        /**
         * Weight allocated for each actor and to each possible action of that
         * actor.
         */
        /**
         * Attribute 4: Assigns weights to actors and actions so competing requests can be compared.
         */
        gxArray weightingsTable; /*List<List<UInt16>> */
        /**
         * The most recent requests of each actor.
         */
        /**
         * Attribute 5: Shows the latest action requests received from the actors.
         */
        gxArray mostRecentRequestsTable; /*List<bitArray> */
        /**
         * The number identifies a bit in the Actions.
         */
        /**
         * Attribute 6: Identifies the action selected by the latest arbitration result.
         */
        unsigned char lastOutcome;
    } gxArbitrator;
#endif /*DLMS_IGNORE_ARBITRATOR */

#endif /* GURUX_COSEM_GXARBITRATOR_H */
