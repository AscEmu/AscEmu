/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include <cmath>

#include "MoveSplineFlag.h"

namespace MovementMgr {

float gravity = static_cast<float>(19.29110527038574);
UInt32Counter splineIdGen;

// Velocity bounds that makes fall speed limited
float terminalVelocity = 60.148003f;
float terminalSafefallVelocity = 7.0f;

const float terminal_length = float(terminalVelocity * terminalVelocity) / (2.0f * gravity);
const float terminal_safeFall_length = (terminalSafefallVelocity * terminalSafefallVelocity) / (2.0f * gravity);
const float terminal_fallTime = float(terminalVelocity / gravity); // the time that needed to reach terminalVelocity
const float terminal_safeFall_fallTime = float(terminalSafefallVelocity / gravity); // the time that needed to reach terminalVelocity with safefall

float computeFallTime(float path_length, bool isSafeFall)
{
    if (path_length < 0.0f)
        return 0.0f;

    float time;
    if (isSafeFall)
    {
        if (path_length >= terminal_safeFall_length)
            time = (path_length - terminal_safeFall_length) / terminalSafefallVelocity + terminal_safeFall_fallTime;
        else
            time = std::sqrt(2.0f * path_length / gravity);
    }
    else
    {
        if (path_length >= terminal_length)
            time = (path_length - terminal_length) / terminalVelocity + terminal_fallTime;
        else
            time = std::sqrt(2.0f * path_length / gravity);
    }

    return time;
}

float computeFallElevation(float t_passed, bool isSafeFall, float start_velocity /*= 0.0f*/)
{
    float termVel;
    float result;

    if (isSafeFall)
        termVel = terminalSafefallVelocity;
    else
        termVel = terminalVelocity;

    if (start_velocity > termVel)
        start_velocity = termVel;

    float terminal_time = (isSafeFall ? terminal_safeFall_fallTime : terminal_fallTime) - start_velocity / gravity; // the time that needed to reach terminalVelocity

    if (t_passed > terminal_time)
    {
        result = termVel * (t_passed - terminal_time) +
            start_velocity * terminal_time +
            gravity * terminal_time * terminal_time * 0.5f;
    }
    else
        result = t_passed * (start_velocity + t_passed * gravity * 0.5f);

    return result;
}

//\todo: Zyres: this is new to me and it is highly weird since we are working on multiversion. Beside that "Hover" is represented as a enum value -.- it is unused...
#define STR(x) #x

char const* g_MovementFlag_names[] =
{
    STR(Forward            ), // 0x00000001,
    STR(Backward           ), // 0x00000002,
    STR(Strafe_Left        ), // 0x00000004,
    STR(Strafe_Right       ), // 0x00000008,
    STR(Turn_Left          ), // 0x00000010,
    STR(Turn_Right         ), // 0x00000020,
    STR(Pitch_Up           ), // 0x00000040,
    STR(Pitch_Down         ), // 0x00000080,

    STR(Walk               ), // 0x00000100,               // Walking
    STR(Ontransport        ), // 0x00000200,
    STR(Levitation         ), // 0x00000400,
    STR(Root               ), // 0x00000800,
    STR(Falling            ), // 0x00001000,
    STR(Fallingfar         ), // 0x00002000,
    STR(Pendingstop        ), // 0x00004000,
    STR(PendingSTRafestop  ), // 0x00008000,
    STR(Pendingforward     ), // 0x00010000,
    STR(Pendingbackward    ), // 0x00020000,
    STR(PendingSTRafeleft  ), // 0x00040000,
    STR(PendingSTRaferight ), // 0x00080000,
    STR(Pendingroot        ), // 0x00100000,
    STR(Swimming           ), // 0x00200000,               // Appears With Fly Flag Also
    STR(Ascending          ), // 0x00400000,               // Swim Up Also
    STR(Descending         ), // 0x00800000,               // Swim Down Also
    STR(Can_Fly            ), // 0x01000000,               // Can Fly In 3.3?
    STR(Flying             ), // 0x02000000,               // Actual Flying Mode
    STR(Spline_Elevation   ), // 0x04000000,               // Used For Flight Paths
    STR(Spline_Enabled     ), // 0x08000000,               // Used For Flight Paths
    STR(Waterwalking       ), // 0x10000000,               // Prevent Unit From Falling Through Water
    STR(Safe_Fall          ), // 0x20000000,               // Active Rogue Safe Fall Spell (Passive)
    STR(Hover              ), // 0x40000000
    STR(Unknown13          ), // 0x80000000
    STR(Unk1               ),
    STR(Unk2               ),
    STR(Unk3               ),
    STR(Fullspeedturning   ),
    STR(Fullspeedpitching  ),
    STR(Allow_Pitching     ),
    STR(Unk4               ),
    STR(Unk5               ),
    STR(Unk6               ),
    STR(Unk7               ),
    STR(Interp_Move        ),
    STR(Interp_Turning     ),
    STR(Interp_Pitching    ),
    STR(Unk8               ),
    STR(Unk9               ),
    STR(Unk10              ),
};

namespace
{
    // bit of a server flag in the 2.x, 3.x and 4.x+ layouts, 0 where a client lacks the flag
    struct SplineFlagEntry
    {
        uint32_t flag;
        char const* name;
        uint32_t tbc;
        uint32_t wotlk;
        uint32_t cata;
    };

    constexpr SplineFlagEntry splineFlagEntries[] =
    {
        { MoveSplineFlag::Done,                "Done",                0x00000001, 0x00000100, 0x00000020 },
        { MoveSplineFlag::Falling,             "Falling",             0x00000002, 0x00000200, 0x00000040 },
        { MoveSplineFlag::FallingSlow,         "FallingSlow",         0x00000000, 0x00000000, 0x00000010 },
        { MoveSplineFlag::Flying,              "Flying",              0x00000200, 0x00002000, 0x00000200 },
        { MoveSplineFlag::OrientationFixed,    "OrientationFixed",    0x00000000, 0x00004000, 0x00000400 },
        { MoveSplineFlag::Catmullrom,          "Catmullrom",          0x00000000, 0x00040000, 0x00000800 },
        { MoveSplineFlag::Cyclic,              "Cyclic",              0x00100000, 0x00080000, 0x00001000 },
        { MoveSplineFlag::Enter_Cycle,         "Enter_Cycle",         0x00200000, 0x00100000, 0x00002000 },
        { MoveSplineFlag::TransportEnter,      "TransportEnter",      0x00000000, 0x00800000, 0x00008000 },
        { MoveSplineFlag::TransportExit,       "TransportExit",       0x00000000, 0x01000000, 0x00010000 },
        { MoveSplineFlag::OrientationInversed, "OrientationInversed", 0x00000000, 0x00000000, 0x00080000 },
        { MoveSplineFlag::SmoothGroundPath,    "SmoothGroundPath",    0x00000000, 0x00000000, 0x00100000 },
        { MoveSplineFlag::Walkmode,            "Walkmode",            0x00000000, 0x00000000, 0x00200000 },
        { MoveSplineFlag::UncompressedPath,    "UncompressedPath",    0x00000000, 0x00000000, 0x00400000 },
        { MoveSplineFlag::Animation,           "Animation",           0x00000000, 0x00200000, 0x01000000 },
        { MoveSplineFlag::Parabolic,           "Parabolic",           0x00000000, 0x00000800, 0x02000000 },
        { MoveSplineFlag::Final_Point,         "Final_Point",         0x00010000, 0x00008000, 0x04000000 },
        { MoveSplineFlag::Final_Target,        "Final_Target",        0x00020000, 0x00010000, 0x08000000 },
        { MoveSplineFlag::Final_Angle,         "Final_Angle",         0x00040000, 0x00020000, 0x10000000 },
        { MoveSplineFlag::CanSwim,             "CanSwim",             0x00000000, 0x00001000, 0x00000000 },
        { MoveSplineFlag::Backward,            "Backward",            0x00000000, 0x08000000, 0x00000000 },
    };

    bool hasTbcSplineFlags(WoW::Expansion expansion)
    {
        return expansion == WoW::Expansion::_Vanilla || expansion == WoW::Expansion::_TBC;
    }
}

uint32_t toClientSplineFlags(MoveSplineFlag const& flags, WoW::Expansion expansion)
{
    const bool tbcLayout = hasTbcSplineFlags(expansion);
    const bool wotlkLayout = expansion == WoW::Expansion::_WotLK;

    uint32_t result = 0;
    for (auto const& entry : splineFlagEntries)
    {
        if (flags.hasFlag(entry.flag))
            result |= tbcLayout ? entry.tbc : (wotlkLayout ? entry.wotlk : entry.cata);
    }

    return result;
}

uint32_t toClientSplineFlagsWithTier(MoveSplineFlag const& flags, WoW::Expansion expansion)
{
    const uint32_t result = toClientSplineFlags(flags, expansion);

    // 2.x has no tier, 3.x keeps it in the low byte, later clients in the low three bits
    if (hasTbcSplineFlags(expansion))
        return result;

    if (expansion == WoW::Expansion::_WotLK)
        return result | flags.getAnimationTier();

    return result | (flags.getAnimationTier() & 0x7U);
}

std::string MoveSplineFlag::ToString() const
{
    std::string str;
    for (auto const& entry : splineFlagEntries)
    {
        if (hasFlag(entry.flag))
            str.append(" ").append(entry.name);
    }
    return str;
}
} // namespace MovementMgr
