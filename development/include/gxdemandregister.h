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

/** @file gxdemandregister.h
 * @brief COSEM gxDemandRegister declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXDEMANDREGISTER_H
#define GURUX_COSEM_GXDEMANDREGISTER_H

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSDemandRegister */
#ifndef DLMS_IGNORE_DEMAND_REGISTER
    /**
     * @brief Demand register.
     *
     * A demand register calculates an average measurement over a defined interval. It keeps the
     * current calculation and the result of the previous completed interval.
     *
     * Source: Gurux.Documenter/pages/Demand.register.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Current average value: Shows the average being calculated for the current interval.
     *
     * 3. Last average value: Shows the average from the last completed interval.
     *
     * 4. Scaler and unit: Defines the power-of-ten multiplier and physical unit for the values.
     *
     * 5. Status: Provides status information associated with the measurement.
     *
     * 6. Capture time: Records the capture time associated with the last completed average.
     *
     * 7. Start time current: Records when the current averaging interval began.
     *
     * 8. Period: Defines the averaging period in seconds.
     *
     * 9. Number of periods: Defines how many periods are used in the demand calculation, including
     * sliding-demand calculations.
     *
     * @par COSEM actions
     * 1. Reset: This action is used to reset value to default value.
     *
     * Parameter: No operation-specific data; use the dummy scalar parameter required by the method
     * invocation.
     *
     * 2. Next period: Closes the current measuring period.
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
         * Attribute 2: Shows the average being calculated for the current interval.
         */
        dlmsVARIANT currentAverageValue;
        /**
         * Attribute 3: Shows the average from the last completed interval.
         */
        dlmsVARIANT lastAverageValue;
        /**
         * Attribute 4: Defines the power-of-ten multiplier and physical unit for the values.
         */
        signed char scaler;
        /**
         * Attribute 4: Defines the power-of-ten multiplier and physical unit for the values.
         */
        unsigned char unit;
        unsigned char unitRead;
        /**
         * Attribute 5: Provides status information associated with the measurement.
         */
        dlmsVARIANT status;
        /**
         * Attribute 6: Records the capture time associated with the last completed average.
         */
        gxtime captureTime;
        /**
         * Attribute 7: Records when the current averaging interval began.
         */
        gxtime startTimeCurrent;
        /**
         * Attribute 9: Defines how many periods are used in the demand calculation, including
         * sliding-demand calculations.
         */
        uint16_t numberOfPeriods;
        /**
         * Attribute 8: Defines the averaging period in seconds.
         */
        uint32_t period;
    } gxDemandRegister;
#endif /* DLMS_IGNORE_DEMAND_REGISTER */

#endif /* GURUX_COSEM_GXDEMANDREGISTER_H */
