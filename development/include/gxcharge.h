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

/** @file gxcharge.h
 * @brief COSEM gxCharge declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXCHARGE_H
#define GURUX_COSEM_GXCHARGE_H

#ifndef DLMS_IGNORE_CHARGE
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
        signed char commodityScale;
        signed char priceScale;
    } gxChargePerUnitScaling;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        DLMS_OBJECT_TYPE type;
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        signed char attributeIndex;
    } gxCommodity;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        unsigned char data[MAX_CHARGE_TABLE_INDEX_LENGTH];
        uint16_t size;
    } gxChargeTableIndex;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
#ifdef DLMS_IGNORE_MALLOC
        gxChargeTableIndex index;
#else
        gxByteBuffer index;
#endif /*DLMS_IGNORE_MALLOC */
        int16_t chargePerUnit;
    } gxChargeTable;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge
    */
    typedef struct
    {
        gxChargePerUnitScaling chargePerUnitScaling;
        gxCommodity commodity;
        gxArray chargeTables;
    } gxUnitCharge;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCharge */
    /**
     * @brief Charge.
     *
     * A charge defines how money is collected for consumption, elapsed time or a payment event. It
     * holds the pricing settings and tracks the amounts collected.
     *
     * Source: Gurux.Documenter/pages/Charge.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Total amount paid: Shows the total amount collected by this charge.
     *
     * 3. Charge type: Selects whether collection is based on consumption, time or payment events.
     *
     * 4. Priority: Sets the collection priority relative to other charges.
     *
     * 5. Unit charge active: Contains the active commodity reference, scaling and price table.
     *
     * 6. Unit charge passive: Contains a replacement unit charge prepared for later activation.
     *
     * 7. Unit charge activation time: Sets when the passive unit charge becomes active.
     *
     * 8. Period: Defines the collection period in seconds for periodic charging.
     *
     * 9. Charge configuration: Sets options such as percentage-based collection and continuous
     * collection.
     *
     * 10. Last collection time: Records when the most recent collection occurred.
     *
     * 11. Last collection amount: Shows the amount taken in the most recent collection.
     *
     * 12. Total amount remaining: Shows how much is still to be collected when collection has a fixed
     * total.
     *
     * 13. Proportion: Sets the share of a top-up collected by a percentage-based payment-event charge.
     * Values from 0 to 10,000 represent 0 to 100 percent.
     *
     * @par COSEM actions
     * 1. Update unit charge: Updates the passive charge per unit.
     *
     * Parameter: value: integer charge per unit; the current handler applies it to every passive
     * charge table entry.
     *
     * 2. Activate passive unit charge: Copies the passive unit charge to the active unit charge.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Collect: Requests collection of the charge.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 4. Update total amount remaining: Adds an adjustment to the total amount remaining.
     *
     * Parameter: amount: integer adjustment in the charge monetary scale.
     *
     * 5. Set total amount remaining: Sets the remaining amount.
     *
     * Parameter: amount: integer replacement amount in the charge monetary scale.
     *
     * @note The generic handler implements methods 1, 2 and 4; methods 3 and 5 are rejected.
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
         * Attribute 2: Shows the total amount collected by this charge.
         */
        int32_t totalAmountPaid;

        /**
         * Attribute 3: Selects whether collection is based on consumption, time or payment events.
         */
        DLMS_CHARGE_TYPE chargeType;
        /**
         * Attribute 4: Sets the collection priority relative to other charges.
         */
        unsigned char priority;
        /**
         * Attribute 5: Contains the active commodity reference, scaling and price table.
         */
        gxUnitCharge unitChargeActive;
        /**
         * Attribute 6: Contains a replacement unit charge prepared for later activation.
         */
        gxUnitCharge unitChargePassive;
        /**
         * Attribute 7: Sets when the passive unit charge becomes active.
         */
        gxtime unitChargeActivationTime;
        /**
         * Attribute 8: Defines the collection period in seconds for periodic charging.
         */
        uint32_t period;
        /**
         * Attribute 9: Sets options such as percentage-based collection and continuous collection.
         */
        DLMS_CHARGE_CONFIGURATION chargeConfiguration;
        /**
         * Attribute 10: Records when the most recent collection occurred.
         */
        gxtime lastCollectionTime;
        /**
         * Attribute 11: Shows the amount taken in the most recent collection.
         */
        int32_t lastCollectionAmount;
        /**
         * Attribute 12: Shows how much is still to be collected when collection has a fixed total.
         */
        int32_t totalAmountRemaining;
        /**
         * Attribute 13: Sets the share of a top-up collected by a percentage-based payment-event charge.
         * Values from 0 to 10,000 represent 0 to 100 percent.
         */
        uint16_t proportion;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char chargeBits;
#endif
    } gxCharge;
#endif /*DLMS_IGNORE_CHARGE */

#endif /* GURUX_COSEM_GXCHARGE_H */
