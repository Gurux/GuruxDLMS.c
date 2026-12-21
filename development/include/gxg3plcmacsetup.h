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

/** @file gxg3plcmacsetup.h
 * @brief COSEM gxG3PlcMacSetup declaration.
 */
#ifndef GXOBJECTS_H
#include "gxobjects.h"
#endif

#ifndef GURUX_COSEM_GXG3PLCMACSETUP_H
#define GURUX_COSEM_GXG3PLCMACSETUP_H

#ifndef DLMS_IGNORE_G3_PLC_MAC_SETUP

    typedef struct
    {
        /*Transmitter gain size. */
        unsigned char size;
        /*Gain */
        unsigned char value[MAX_G3_MAC_NEIGHBOUR_TABLE_GAIN_ITEM_SIZE];
    } gxNeighbourTableTransmitterGain;

    typedef struct
    {
        /*Transmitter tone map. */
        unsigned char size;
        /*Tone map */
        unsigned char value[MAX_G3_MAC_NEIGHBOUR_TABLE_TONE_MAP_ITEM_SIZE];
    } gxNeighbourTableToneMap;

    typedef struct
    {
        /*
        MAC Short Address of the node.
        */
        uint16_t shortAddress;
        /*
        Is Payload Modulation scheme used.
        */
        unsigned char payloadModulationScheme;

        /*Frequency sub-band can be used for communication with the device.*/
#ifdef DLMS_IGNORE_MALLOC
        gxNeighbourTableToneMap toneMap[MAX_G3_MAC_NEIGHBOUR_TABLE_TONE_MAP_SIZE];
#else
        bitArray toneMap;
#endif /*DLMS_IGNORE_MALLOC */
        /*Modulation type.*/
        DLMS_G3_PLC_MODULATION modulation;
        /*Tx Gain.*/
        signed char txGain;
        /*Tx Gain resolution.*/
        DLMS_G3_PLC_GAIN_RESOLUTION txRes;
        /*Transmitter gain for each group of tones represented by one valid bit of the tone map.*/
#ifdef DLMS_IGNORE_MALLOC
        gxNeighbourTableTransmitterGain txCoeff[MAX_G3_MAC_NEIGHBOUR_TABLE_GAIN_SIZE];
#else
        bitArray txCoeff;
#endif /*DLMS_IGNORE_MALLOC */

        /*Link Quality Indicator.*/
        unsigned char lqi;
        /*Phase difference in multiples of 60 degrees between the mains phase of the local node
        and the neighbour node. */
        signed char phaseDifferential;
        /*Remaining time in minutes until which the tone map response parameters in the neighbour table are considered valid.*/
        unsigned char tmrValidTime;
        /*Optinal data.*/
        unsigned char noData;
    } gxNeighbourTable;

    typedef struct
    {
        /* The 16-bit address the device is using to communicate through the PAN. */
        uint16_t shortAddress;
        /* Link Quality Indicator. */
        unsigned char lqi;
        /* Valid time. */
        unsigned char validTime;
    } gxMacPosTable;

    typedef struct
    {
        /*Key ID. */
        unsigned char id;
        /*Key */
        unsigned char key[MAX_G3_MAC_KEY_TABLE_KEY_SIZE];
    } gxG3MacKeyTable;

    /*
    ---------------------------------------------------------------------------
    Online help:
    http://www.gurux.fi/Gurux.DLMS.Objects.GXDLMSG3PlcMacSetup
    */
    /**
     * @brief G3-PLC MAC setup.
     *
     * Configures addressing, security and access to the shared power line channel for a G3 modem.
     * Neighbour information helps the modem choose suitable transmission settings.
     *
     * Source: Gurux.Documenter/pages/G3-PLC.MAC.setup.md.
     *
     * @par COSEM attributes
     * 1. Logical name: Identifies this object instance by its six-part OBIS code. Use it to
     * distinguish this object from other objects of the same class.
     *
     * 2. MacShortAddress: Contains the short address used by this device on the local network.
     *
     * 3. MacRcCoord: Shows the route cost to the coordinator for use in beacon announcements.
     *
     * 4. MacPANId: Identifies the personal area network to which the device belongs.
     *
     * 5. MacKeyTable: Stores indexed encryption keys used to protect link layer frames.
     *
     * 6. MacFrameCounter: Tracks the security frame number used to distinguish new protected frames
     * from replayed frames.
     *
     * 7. MacToneMask: Selects which carrier frequencies the modem may use for communication.
     *
     * 8. MacTmrTtl: Sets how long learned tone map settings remain usable before they need refreshing,
     * in minutes.
     *
     * 9. MacMaxFrameRetries: Limits how often a frame is sent again after an unsuccessful
     * transmission.
     *
     * 10. MacNeighbourTableEntryTtl (versions 0-2): Sets how long a neighbour table entry remains
     * valid, in minutes.
     *
     * 10. MacPosTableEntryTtl (version 3): Sets how long direct-neighbour reachability entries in the
     * POS table remain valid, in minutes.
     *
     * 11. MacNeighbourTable: Lists nearby devices and learned settings such as usable tones,
     * modulation, gain and link quality.
     *
     * 12. MacHighPriorityWindowSize: Sets the number of channel access slots reserved for high
     * priority traffic.
     *
     * 13. MacCscmFairnessLimit: Sets the number of failed backoffs used by the fairness mechanism
     * before resetting its waiting range.
     *
     * 14. MacBeaconRandomizationWindowLength: Sets the time range over which beacon transmission is
     * randomly delayed to reduce collisions.
     *
     * 15. MacA: Controls how quickly the adaptive contention window is reduced after channel access
     * conditions improve.
     *
     * 16. MacK: Adjusts the rate at which the channel access fairness limit adapts.
     *
     * 17. MacMinCwAttempts: Sets the number of consecutive transmission attempts made with the minimum
     * contention window.
     *
     * 18. MacCenelecLegacyMode: Reports whether the modem uses older or newer interleaving behaviour
     * in the CENELEC frequency band.
     *
     * 19. MacFCCLegacyMode: Reports whether the modem uses older or newer modulation and interleaving
     * behaviour in the FCC frequency band.
     *
     * 20. MacMaxBe: Sets the upper limit of the exponent that determines the random channel access
     * waiting range.
     *
     * 21. MacMaxCsmaBackoffs: Limits the number of times channel access may be deferred before an
     * attempt fails.
     *
     * 22. MacMinBe: Sets the lower limit of the exponent that determines the random channel access
     * waiting range.
     *
     * 23. MacBroadcastMaxCwEnabled: Controls whether broadcast transmissions use the maximum
     * contention window to reduce collisions.
     *
     * 24. MacTransmitAtten: Reduces the modem output level by the configured attenuation in decibels.
     *
     * 25. MacPosTable: Lists devices within direct communication range, with information used to track
     * their reachability.
     *
     * 26. MacDuplicateDetectionTtl: Sets how long received frame identifiers are retained to recognise
     * and reject duplicate frames.
     *
     * @par Versions
     * The installed component exposes attributes 1-22 for versions 0 and 1, attributes 1-25 for
     * version 2, and attributes 1-26 for version 3. Version 3 changes attribute 10 to the POS table
     * entry lifetime.
     *
     * The component uses the version 1 field meanings for version 0 as well. It does not implement the
     * original version 0 layout with 11 attributes and its different addressing, security and timer
     * definitions.
     *
     * @par COSEM actions
     * 1. Get neighbour table entry: Returns neighbour table entries for the supplied short address.
     *
     * Parameter: address: unsigned 16-bit neighbour short address.
     *
     * 2. Get MAC POS table entry: Returns MAC POS table entries for the supplied short address
     * (version 3 and later).
     *
     * Parameter: address: unsigned 16-bit neighbour short address.
     */
    typedef struct
    {
        /*Base class where class is derived.*/
        /**
         * Common COSEM object information, including attribute 1 (logical name), class identifier, version
         * and access rights.
         */
        gxObject base;
        uint16_t shortAddress;
        uint16_t rcCoord;
        uint16_t panId;
        gxArray keyTable;
        uint32_t frameCounter;
        bitArray toneMask;
        uint8_t tmrTtl;
        uint8_t maxFrameRetries;
        uint8_t neighbourTableEntryTtl;
        gxArray neighbourTable;
        uint8_t highPriorityWindowSize;
        uint8_t cscmFairnessLimit;
        uint8_t beaconRandomizationWindowLength;
        /**
         * Attribute 15: Controls how quickly the adaptive contention window is reduced after channel
         * access conditions improve.
         */
        uint8_t macA;
        /**
         * Attribute 16: Adjusts the rate at which the channel access fairness limit adapts.
         */
        uint8_t macK;
        uint8_t minCwAttempts;
        uint8_t cenelecLegacyMode;
        uint8_t fccLegacyMode;
        uint8_t maxBe;
        uint8_t maxCsmaBackoffs;
        uint8_t minBe;
        /*If true, MAC uses maximum contention window.*/
        /**
         * Attribute 23: Controls whether broadcast transmissions use the maximum contention window to
         * reduce collisions.
         */
        unsigned char macBroadcastMaxCwEnabled;
        /*Attenuation of the output level in dB.*/
        /**
         * Attribute 24: Reduces the modem output level by the configured attenuation in decibels.
         */
        unsigned char macTransmitAtten;
        /*The neighbour table contains some information
          about all the devices within the POS of the device.
        */
        /**
         * Attribute 25: Lists devices within direct communication range, with information used to track
         * their reachability.
         */
        gxArray macPosTable;
        /*Duplicate frame detection time in seconds.*/
        /**
         * Attribute 26: Sets how long received frame identifiers are retained to recognise and reject
         * duplicate frames.
         */
        unsigned char macDuplicateDetectionTTL;
#if DLMS_G3_PLC_MAC_SETUP_VERSION >= 4
        /** COSEM attribute 27, version 4 and later. */
        unsigned char macPosRecentEntryThreshold;
        /** COSEM attribute 28, version 4 and later. */
        uint16_t macPosRecentEntries;
        /** COSEM attribute 29, version 4 and later. */
        unsigned char macPreambleLength;
#endif
    } gxG3PlcMacSetup;
#endif /*DLMS_IGNORE_G3_PLC_MAC_SETUP */

#endif /* GURUX_COSEM_GXG3PLCMACSETUP_H */
