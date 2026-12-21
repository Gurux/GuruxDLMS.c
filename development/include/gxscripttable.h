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

/** @file gxscripttable.h
 * @brief COSEM gxScriptTable declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXSCRIPTTABLE_H
#define GURUX_COSEM_GXSCRIPTTABLE_H

#ifndef DLMS_IGNORE_SCRIPT_TABLE
    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSScriptTable */
    typedef struct
    {
#ifndef DLMS_IGNORE_OBJECT_POINTERS
        gxObject *target;
#else
        uint16_t objectType;
        unsigned char logicalName[6];
#endif /*DLMS_IGNORE_OBJECT_POINTERS */
        DLMS_SCRIPT_ACTION_TYPE type;
        dlmsVARIANT parameter;
        signed char index;
    } gxScriptAction;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSScriptTable */
    typedef struct
    {
        /*Script ID. */
        uint16_t id;
        /*Script actions. */
        gxArray actions;
    } gxScript;

    /*--------------------------------------------------------------------------- */
    /* Online help: */
    /*  http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSScriptTable */
    /**
     * @brief Script table.
     *
     * A script table stores named sequences of operations on other objects. Schedules, monitors and
     * other controls can refer to a script by its selector.
     *
     * Source: Gurux.Documenter/pages/Script.table.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance using its six-part OBIS code. Use it to
     * distinguish this object from other instances of the same class.
     *
     * 2. Scripts: Lists the script selectors and their ordered actions. Each action identifies the
     * target object, attribute or method, and the parameter to use.
     *
     * @par COSEM actions
     * 1. Execute: Executes given script.
     *
     * Parameter: script_identifier: unsigned 16-bit script selector from the scripts list.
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
         * Attribute 2: Lists the script selectors and their ordered actions. Each action identifies the
         * target object, attribute or method, and the parameter to use.
         */
        gxArray scripts;
    } gxScriptTable;
#endif /*DLMS_IGNORE_SCRIPT_TABLE */

#endif /* GURUX_COSEM_GXSCRIPTTABLE_H */
