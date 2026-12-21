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

/** @file gxaccount.h
 * @brief COSEM gxAccount declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXACCOUNT_H
#define GURUX_COSEM_GXACCOUNT_H

#ifndef DLMS_IGNORE_ACCOUNT
    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccountModeAndStatus
    */
    typedef struct
    {
        /*CREDIT_MODE = 1, PREPAYMENT_MODE = 2 */
        unsigned char paymentMode;
        /* NEW_INACTIVE_ACCOUNT = 1, ACCOUNT_ACTIVE = 2, ACCOUNT_CLOSED = 3 */
        unsigned char accountStatus;
    } gxAccountModeAndStatus;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSCreditChargeConfiguration
    */
    typedef struct
    {
        unsigned char creditReference[6];
        unsigned char chargeReference[6];
        DLMS_CREDIT_COLLECTION_CONFIGURATION collectionConfiguration;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char collectionBits;
#endif
    } gxCreditChargeConfiguration;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSTokenGatewayConfiguration
    */
    typedef struct
    {
        unsigned char creditReference[6];
        unsigned char tokenProportion;
    } gxTokenGatewayConfiguration;

#ifdef DLMS_IGNORE_MALLOC
    typedef struct
    {
        char value[MAX_CURRENCY_NAME_LENGTH];
        uint16_t size;
    } gxCurrencyName;
#endif /*DLMS_IGNORE_MALLOC */

    /*
    Used currency.
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
    */
    typedef struct
    {
        /* Currency name. */
#ifdef DLMS_IGNORE_MALLOC
        gxCurrencyName name;
#else
        gxByteBuffer name;
#endif /*DLMS_IGNORE_MALLOC */
        /* Currency scale. */
        signed char scale;
        /* Currency unit. */
        DLMS_CURRENCY unit;
    } gxCurrency;

    /*
    * Online help:<br/>
    * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
    */
    /**
     * @brief Account.
     *
     * An account brings together the credit balances, charges and payment settings used to manage a
     * supply contract. It provides an overall view of the money available and the debts linked to that
     * account.
     *
     * Source: Gurux.Documenter/pages/Account.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Payment mode: Contains both the payment mode and the account status, such as active or
     * closed.
     *
     * 3. Current credit in use: Gives the index in Credit references of the credit currently being
     * used.
     *
     * 4. Current credit status: Reports flags describing the current credit situation, including
     * conditions that affect whether supply can continue.
     *
     * 5. Available credit: Shows the combined credit currently available to the account.
     *
     * 6. Amount to clear: Shows the credit needed to clear negative balances and restore repayable
     * credit, including the clearance threshold. This amount is represented as a negative value.
     *
     * 7. Clearance threshold: Sets the available credit level needed after clearing negative balances
     * before repayable credits become enabled again.
     *
     * 8. Aggregated debt: Shows the sum still to collect from this account's fixed-total charges.
     * Continuous charges are excluded.
     *
     * 9. Credit references: Lists the logical names of the Credit objects belonging to this account.
     *
     * 10. Charge references: Lists the logical names of the Charge objects belonging to this account.
     *
     * 11. Credit charge configurations: Links credits to charges and specifies the conditions under
     * which charges may be collected from each credit.
     *
     * 12. Token gateway configurations: Defines how incoming token credit is allocated among the
     * referenced credits.
     *
     * 13. Account activation time: Records or schedules when the account becomes active.
     *
     * 14. Account closure time: Records or schedules when the account closes.
     *
     * 15. Currency: Defines the currency name, monetary scale and currency unit used for account
     * amounts.
     *
     * 16. Low credit threshold: Shows the warning level associated with the credit currently in use.
     *
     * 17. Next credit available threshold: Shows the availability threshold for the next credit that
     * may become usable.
     *
     * 18. Max provision: Limits the total amount that payment-event charges can collect from top-ups
     * during the provision period.
     *
     * 19. Max provision period: Defines the period, in seconds, over which the maximum provision limit
     * applies.
     *
     * @par COSEM actions
     * 1. Activate account: Activates the account.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Close account: Closes the account.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 3. Reset account: Resets the account.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * @note Activation and closure require the server default clock. Meter-specific reset
     * is supplied through the application action callback.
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

        /*
        * Payment mode.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 2: Contains both the payment mode and the account status, such as active or closed.
         */
        DLMS_ACCOUNT_PAYMENT_MODE paymentMode;

        /*
        * Account status.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 2: Contains both the payment mode and the account status, such as active or closed.
         */
        DLMS_ACCOUNT_STATUS accountStatus;

        /*
        * Credit In Use.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 3: Gives the index in Credit references of the credit currently being used.
         */
        unsigned char currentCreditInUse;

        /*
        * Credit status.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 4: Reports flags describing the current credit situation, including conditions that
         * affect whether supply can continue.
         */
        DLMS_ACCOUNT_CREDIT_STATUS currentCreditStatus;

        /*
        * The available_credit attribute is the sum of the positive current credit
        * amount values in the instances of the Credit class. <br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 5: Shows the combined credit currently available to the account.
         */
        int32_t availableCredit;

        /*
        * Amount to clear.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 6: Shows the credit needed to clear negative balances and restore repayable credit,
         * including the clearance threshold. This amount is represented as a negative value.
         */
        int32_t amountToClear;

        /*
        * Conjunction with the amount to clear, and is included in the description
        * of that attribute.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 7: Sets the available credit level needed after clearing negative balances before
         * repayable credits become enabled again.
         */
        int32_t clearanceThreshold;

        /*
        * Aggregated debt.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 8: Shows the sum still to collect from this account's fixed-total charges. Continuous
         * charges are excluded.
         */
        int32_t aggregatedDebt;

        /*
        * Credit references.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 9: Lists the logical names of the Credit objects belonging to this account.
         */
        gxArray creditReferences; /*List<String> */

        /*
        * Charge references.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 10: Lists the logical names of the Charge objects belonging to this account.
         */
        gxArray chargeReferences; /*List<String> */
        /*
        * Credit charge configurations.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 11: Links credits to charges and specifies the conditions under which charges may be
         * collected from each credit.
         */
        gxArray creditChargeConfigurations; /*List<GXCreditChargeConfiguration> */

        /*
        * Token gateway configurations.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 12: Defines how incoming token credit is allocated among the referenced credits.
         */
        gxArray tokenGatewayConfigurations; /*List<GXTokenGatewayConfiguration> */
        /*
        * Account activation time.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 13: Records or schedules when the account becomes active.
         */
        gxtime accountActivationTime;

        /*
        * Account closure time.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 14: Records or schedules when the account closes.
         */
        gxtime accountClosureTime;

        /*
        * Currency.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 15: Defines the currency name, monetary scale and currency unit used for account
         * amounts.
         */
        gxCurrency currency;
        /*
        * Low credit threshold.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 16: Shows the warning level associated with the credit currently in use.
         */
        int32_t lowCreditThreshold;
        /*
        * Next credit available threshold.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 17: Shows the availability threshold for the next credit that may become usable.
         */
        int32_t nextCreditAvailableThreshold;
        /*
        * Max Provision.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 18: Limits the total amount that payment-event charges can collect from top-ups during
         * the provision period.
         */
        uint16_t maxProvision;

        /*
        * Max provision period.<br/>
        * Online help:<br/>
        * http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSAccount
        */
        /**
         * Attribute 19: Defines the period, in seconds, over which the maximum provision limit applies.
         */
        int32_t maxProvisionPeriod;
#if !defined(DLMS_IGNORE_MALLOC) && !defined(DLMS_COSEM_EXACT_DATA_TYPES)
        unsigned char statusBits;
#endif
    } gxAccount;
#endif /*DLMS_IGNORE_ACCOUNT */

#endif /* GURUX_COSEM_GXACCOUNT_H */
