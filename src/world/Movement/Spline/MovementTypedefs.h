/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Platform/SymbolVisibility.hpp"

#include <atomic>
#include <cstdint>
#include <vector>
#include <G3D/Vector3.h>

namespace G3D
{
    class Vector3;
    class Vector4;
}

namespace MovementMgr {

using G3D::Vector3;
using G3D::Vector4;

inline uint32_t SecToMS(float sec)
{
    return static_cast<uint32_t>(sec * 1000.f);
}

inline float MSToSec(uint32_t ms)
{
    return ms / 1000.f;
}

float computeFallTime(float path_length, bool isSafeFall);
float computeFallElevation(float t_passed, bool isSafeFall, float start_velocity = 0.0f);

template<class T, T limit>
class counter
{
public:
    counter() { init(); }

    void Increase() { NewId(); }

    // the ids are handed out to all map threads
    T NewId()
    {
        T current = m_counter.load(std::memory_order_relaxed);
        T next;
        do
        {
            next = current == limit ? T(0) : static_cast<T>(current + 1);
        } while (!m_counter.compare_exchange_weak(current, next, std::memory_order_relaxed));

        return next;
    }

    T getCurrent() const { return m_counter.load(std::memory_order_relaxed); }

private:
    void init() { m_counter.store(0, std::memory_order_relaxed); }
    std::atomic<T> m_counter;
};

typedef counter<uint32_t, 0xFFFFFFFF> UInt32Counter;

SERVER_DECL extern float gravity;
SERVER_DECL extern UInt32Counter splineIdGen;

} // namespace MovementMgr
