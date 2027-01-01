/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Server/ClientProtocol.hpp"

#include <cstdint>

static inline constexpr int32_t PET_HAPPINESS_UPDATE_VALUE = 333000;
static inline constexpr uint16_t PET_HAPPINESS_UPDATE_TIMER = 7500;

static inline constexpr uint8_t PET_MAX_ACTION_BAR_SLOT = 10;

// Hunter pets of 1.x and 2.x: loyalty and training points
static inline constexpr uint8_t PET_LOYALTY_REBELLIOUS = 1;
static inline constexpr uint8_t PET_LOYALTY_BEST_FRIEND = 6;
// A pet has this many abilities that are not passive
static inline constexpr uint8_t PET_MAX_ACTIVE_ABILITIES = 4;
// Loyalty won or lost with each happiness update, the amount by happiness state
static inline constexpr int32_t PET_LOYALTY_CHANGE_UNHAPPY = -2;
static inline constexpr int32_t PET_LOYALTY_CHANGE_CONTENT = 1;
static inline constexpr int32_t PET_LOYALTY_CHANGE_HAPPY = 2;
// Loyalty won with a kill that gives experience
static inline constexpr int32_t PET_LOYALTY_CHANGE_KILL = 10;
// Loyalty needed for the next level, times the current level: a happy pet needs 35 minutes at level 1, 70 at level 2
static inline constexpr int32_t PET_LOYALTY_LEVEL_UP = 560;
// Loyalty lost until the level drops: an unhappy pet needs 20 minutes at level 1 and 25 more with each level
static inline constexpr int32_t PET_LOYALTY_LEVEL_DOWN = 320;
static inline constexpr int32_t PET_LOYALTY_LEVEL_DOWN_PER_LEVEL = 400;
// Chance in percent that a hunter learns to teach an ability when the pet uses it
static inline constexpr float PET_ABILITY_LEARN_CHANCE = 10.0f;

union PetActionButtonData
{
    struct Parts
    {
        uint32_t spellId : 24;
        uint32_t state : 8;
    } parts;

    uint32_t raw;
};

enum PetEntries : uint32_t
{
    PET_WATER_ELEMENTAL                 = 510,
    PET_WATER_ELEMENTAL_NEW             = 37994,
    PET_IMP                             = 416,
    PET_VOIDWALKER                      = 1860,
    PET_SUCCUBUS                        = 1863,
    PET_FELHUNTER                       = 417,
    PET_INFERNAL                        = 89,
    PET_DOOMGUARD                       = 11859,
    PET_FELGUARD                        = 17252,
    PET_SHADOWFIEND                     = 19668,
    PET_GHOUL                           = 26125,
    PET_DANCING_RUNEWEAPON              = 27893,
    PET_SPIRITWOLF                      = 29264
};

/* Taken from ItemPetFood.dbc
 * Each value is equal to a flag
 * so 1 << PET_FOOD_BREAD for example
 * will result in a usable value.
 */
enum PetFoodDiets : uint8_t
{
    PET_FOOD_NONE,
    PET_FOOD_MEAT,
    PET_FOOD_FISH,
    PET_FOOD_CHEESE,
    PET_FOOD_BREAD,
    PET_FOOD_FUNGUS,
    PET_FOOD_FRUIT,
    PET_FOOD_RAW_MEAT,                  /// not used in pet diet
    PET_FOOD_RAW_FISH                   /// not used in pet diet
};

// Used with PET_SPELL_STATE_SET_REACT
enum PetReactStates : uint8_t
{
    PET_STATE_PASSIVE                   = 0,
    PET_STATE_DEFENSIVE                 = 1,
    PET_STATE_AGGRESSIVE                = 2
};

// Used with PET_SPELL_STATE_SET_ACTION
enum PetCommands : uint8_t
{
    PET_ACTION_STAY                     = 0,
    PET_ACTION_FOLLOW                   = 1,
    PET_ACTION_ATTACK                   = 2,
    PET_ACTION_DISMISS                  = 3,
    PET_ACTION_CASTING                  = 4
};

enum PetActionFeedback : uint8_t
{
    PET_FEEDBACK_NONE,
    PET_FEEDBACK_PET_DEAD,
    PET_FEEDBACK_NOTHING_TO_ATTACK,
    PET_FEEDBACK_CANT_ATTACK_TARGET
};

enum PetSpellState : uint8_t
{
    PET_SPELL_STATE_PASSIVE             = 0x01, // passive spell
    PET_SPELL_STATE_SET_REACT           = 0x06,
    PET_SPELL_STATE_SET_ACTION          = 0x07,

    PET_SPELL_STATE_DEFAULT             = 0x81, // castable spell
    PET_SPELL_STATE_AUTOCAST            = 0xC1, // enabled autocast
    PET_SPELL_STATE_NOT_SPELL           = 0x04  // react or action
};

// pet slot count per client generation, reads as the count of the running server version
struct PetSlotCount
{
    uint8_t classic;    // 1.x and 2.x
    uint8_t wotlk;
    uint8_t cata;
    uint8_t mop;        // 5.x+

    operator uint8_t() const noexcept
    {
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
            return mop;

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            return cata;

        return WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) ? wotlk : classic;
    }
};

enum PetSlots : uint8_t
{
    PET_SLOT_FIRST_ACTIVE_SLOT          = 0,
    PET_SLOT_FIRST_STABLE_SLOT          = 5, // Reserve 0-4 slots for active pets in all versions
};

//                                                               1.x-2.x 3.x 4.x 5.x+
inline constexpr PetSlotCount PET_SLOT_MAX_ACTIVE_SLOT          { 1,     1,  5,  5 };
inline constexpr PetSlotCount PET_SLOT_MAX_STABLE_SLOT          { 2,     4,  20, 50 };
inline constexpr PetSlotCount PET_SLOT_LAST_STABLE_SLOT         { 7,     9,  25, 55 }; // first stable slot + stable slots, zero indexed so actual value is -1
inline constexpr PetSlotCount PET_SLOT_MAX_TOTAL_PET_COUNT      { 3,     5,  25, 55 }; // active + stable slots

enum HappinessStates : uint8_t
{
    HAPPINESS_STATE_UNHAPPY             = 1,
    HAPPINESS_STATE_CONTENT             = 2,
    HAPPINESS_STATE_HAPPY               = 3
};

enum AutoCastEvents : uint8_t
{
    AUTOCAST_EVENT_NONE                 = 0,
    AUTOCAST_EVENT_ATTACK               = 1,
    AUTOCAST_EVENT_ON_SPAWN             = 2,
    AUTOCAST_EVENT_OWNER_ATTACKED       = 3,
    AUTOCAST_EVENT_LEAVE_COMBAT         = 4,
    AUTOCAST_EVENT_COUNT                = 5
};

enum PetTypes : uint8_t
{
    PET_TYPE_NONE                       = 0,
    PET_TYPE_HUNTER                     = 1, // Hunter pet
    PET_TYPE_SUMMON                     = 2, // All summoned pets (warlock minions, water elemental etc)
};

namespace PetStableResult
{
    enum Messages : uint8_t
    {
        NotEnoughMoney                  = 1,
        SlotLocked                      = 3,    // 4.x+
        Error                           = 6, // todo: confirm if exists in cata or replaced by 12
        StableSuccess                   = 8,
        UnstableSuccess                 = 9,
        BuySuccess                      = 10,
        ExoticNotAvailable              = 11,   // 3.x+, the 3.x client knows it as 12
        InternalError                   = 12,   // 4.x+
    };
}
