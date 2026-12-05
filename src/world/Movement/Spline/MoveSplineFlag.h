/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "MovementTypedefs.h"
#include "Server/ClientProtocol.hpp"
#include <cstdint>
#include <string>

namespace MovementMgr {
    // spline flags of the server, toClientSplineFlags() gives the bit layout of a client
    class MoveSplineFlag
    {
    public:
        enum eFlags : uint32_t
        {
            None                = 0x00000000,
            Done                = 0x00000001,
            Falling             = 0x00000002,           // affects the elevation, not together with Parabolic
            FallingSlow         = 0x00000004,
            Flying              = 0x00000008,           // flying animation, up to 3.x a smooth path as well
            OrientationFixed    = 0x00000010,
            Catmullrom          = 0x00000020,           // smooth path
            Cyclic              = 0x00000040,
            Enter_Cycle         = 0x00000080,           // the first point is dropped after the first cycle
            TransportEnter      = 0x00000100,
            TransportExit       = 0x00000200,
            OrientationInversed = 0x00000400,
            SmoothGroundPath    = 0x00000800,
            Walkmode            = 0x00001000,
            UncompressedPath    = 0x00002000,
            Animation           = 0x00004000,           // plays the animation tier after some time
            Parabolic           = 0x00008000,           // affects the elevation, not together with Falling
            Final_Point         = 0x00010000,
            Final_Target        = 0x00020000,
            Final_Angle         = 0x00040000,
            CanSwim             = 0x00080000,
            Backward            = 0x00100000,

            Mask_Final_Facing   = Final_Point | Final_Target | Final_Angle
        };

        MoveSplineFlag() = default;
        MoveSplineFlag(uint32_t flags) : m_flags(flags) { }

        bool hasFlag(uint32_t flags) const { return (m_flags & flags) != 0; }
        bool hasAllFlags(uint32_t flags) const { return (m_flags & flags) == flags; }
        void setFlag(uint32_t flags, bool enable = true) { m_flags = enable ? (m_flags | flags) : (m_flags & ~flags); }
        void removeFlag(uint32_t flags) { m_flags &= ~flags; }
        uint32_t operator&(uint32_t flags) const { return m_flags & flags; }

        // up to 3.x a flying spline is a smooth one
        bool isSmooth() const { return hasFlag(WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) ? uint32_t(Catmullrom) : uint32_t(Catmullrom | Flying)); }
        bool isLinear() const { return !isSmooth(); }
        bool isFacing() const { return hasFlag(Mask_Final_Facing); }

        uint8_t getAnimationTier() const { return m_animationTier; }
        std::string ToString() const;

        void EnableAnimation(uint8_t tier) { m_flags = (m_flags & ~uint32_t(Falling | FallingSlow | Parabolic)) | Animation; m_animationTier = tier; }
        void EnableParabolic() { m_flags = (m_flags & ~uint32_t(Falling | FallingSlow | Animation)) | Parabolic; m_animationTier = 0; }
        void EnableFalling() { m_flags = (m_flags & ~uint32_t(Parabolic | Animation | Flying)) | Falling; m_animationTier = 0; }

        // up to 3.x flying and the smooth mode replace each other
        void EnableFlying()
        {
            m_flags = (m_flags & ~uint32_t(Falling)) | Flying;
            if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
                m_flags &= ~uint32_t(Catmullrom);
        }

        void EnableCatmullRom()
        {
            m_flags = (m_flags & ~uint32_t(SmoothGroundPath)) | Catmullrom;
            if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
                m_flags &= ~uint32_t(Flying);
        }

        void EnableFacingPoint() { m_flags = (m_flags & ~uint32_t(Mask_Final_Facing)) | Final_Point; }
        void EnableFacingAngle() { m_flags = (m_flags & ~uint32_t(Mask_Final_Facing)) | Final_Angle; }
        void EnableFacingTarget() { m_flags = (m_flags & ~uint32_t(Mask_Final_Facing)) | Final_Target; }
        void EnableTransportEnter() { m_flags = (m_flags & ~uint32_t(TransportExit)) | TransportEnter; }
        void EnableTransportExit() { m_flags = (m_flags & ~uint32_t(TransportEnter)) | TransportExit; }

    private:
        uint32_t m_flags = 0;
        uint8_t m_animationTier = 0;
    };

    // flags in the bit layout of a client
    uint32_t toClientSplineFlags(MoveSplineFlag const& flags, WoW::Expansion expansion);
    // the same with the animation tier in the low bits, as the create blocks carry it
    uint32_t toClientSplineFlagsWithTier(MoveSplineFlag const& flags, WoW::Expansion expansion);
} // namespace MovementMgr
