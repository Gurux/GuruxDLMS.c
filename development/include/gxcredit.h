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

/** @file gxcredit.h
 * @brief COSEM gxCredit declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXCREDIT_H
#define GURUX_COSEM_GXCREDIT_H

#ifndef DLMS_IGNORE_CREDIT
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCredit
    */
    /**
     * @brief Credit.
     *
     * A credit object represents one source of spendable credit, such as purchased credit, emergency
     * credit or an allowance. Its settings control when that credit can be selected and used.
     *
     * Source: Gurux.Documenter/pages/Credit.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Current credit amount: Shows the present credit balance.
     *
     * 3. Type: Identifies the kind of credit, such as token credit or emergency credit.
     *
     * 4. Priority: Sets the order in which this credit is considered relative to other credits.
     *
     * 5. Warning threshold: Sets the balance at which a low-credit warning is raised.
     *
     * 6. Limit: Defines the lower limit to which this credit may be consumed.
     *
     * 7. Credit configuration: Controls credit behavior, including whether confirmation or other
     * selection conditions apply.
     *
     * 8. Status: Shows the current credit state, such as available, selected or exhausted.
     *
     * 9. Preset credit amount: Defines the amount used when this credit is preset or restored under
     * its configured rules.
     *
     * 10. Credit available threshold: Sets the level used to determine whether this credit can become
     * available.
     *
     * 11. Period: Defines when time-based or consumption-based credit is automatically reset to the
     * preset amount. Wildcard date and time fields allow a repeating reset; an entirely unspecified
     * time disables this reset.
     *
     * @par COSEM actions
     * 1. Update amount: Adds an amount to the current credit.
     *
     * Parameter: amount: integer credit adjustment in the account currency scale.
     *
     * 2. Set amount to value: Replaces the current credit amount.
     *
     * Parameter: amount: integer new credit amount in the account currency scale.
     *
     * 3. Invoke credit: Requests credit selection using the device-specific mechanism.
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
         * Attribute 2: Shows the present credit balance.
         */
        int32_t currentCreditAmount;
        /**
         * Attribute 3: Identifies the kind of credit, such as token credit or emergency credit.
         */
        DLMS_CREDIT_TYPE type;
        /**
         * Attribute 4: Sets the order in which this credit is considered relative to other credits.
         */
        unsigned char priority;
        /**
         * Attribute 5: Sets the balance at which a low-credit warning is raised.
         */
        int32_t warningThreshold;
        /**
         * Attribute 6: Defines the lower limit to which this credit may be consumed.
         */
        int32_t limit;
        /**
         * Attribute 7: Controls credit behavior, including whether confirmation or other selection
         * conditions apply.
         */
        DLMS_CREDIT_CONFIGURATION creditConfiguration;
        /**
         * Attribute 8: Shows the current credit state, such as available, selected or exhausted.
         */
        unsigned char status;
        /**
         * Attribute 9: Defines the amount used when this credit is preset or restored under its configured
         * rules.
         */
        int32_t presetCreditAmount;
        /**
         * Attribute 10: Sets the level used to determine whether this credit can become available.
         */
        int32_t creditAvailableThreshold;
        /**
         * Attribute 11: Defines when time-based or consumption-based credit is automatically reset to the
         * preset amount. Wildcard date and time fields allow a repeating reset; an entirely unspecified
         * time disables this reset.
         */
        gxtime period;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char creditBits;
#endif
    } gxCredit;

#endif /*DLMS_IGNORE_CREDIT */

#endif /* GURUX_COSEM_GXCREDIT_H */
