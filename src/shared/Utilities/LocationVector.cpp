/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Utilities/LocationVector.hpp"
#include "Utilities/MathConstants.hpp"

#include <bit>
#include <cmath>

namespace
{
    [[nodiscard]] constexpr bool floatEquals(float a, float b) noexcept
    {
        return std::bit_cast<uint32_t>(a) == std::bit_cast<uint32_t>(b);
    }

    [[nodiscard]] constexpr bool isZero(float v) noexcept
    {
        // Masks the sign bit so both +0.0f and -0.0f evaluate as zero
        return (std::bit_cast<uint32_t>(v) & 0x7FFFFFFFu) == 0;
    }
}

float LocationVector::getPositionX() const { return x; }
float LocationVector::getPositionY() const { return y; }
float LocationVector::getPositionZ() const { return z; }
float LocationVector::getOrientation() const { return o; }

void LocationVector::getPosition(float& rx, float& ry) const
{
    rx = x;
    ry = y;
}

void LocationVector::getPosition(float& rx, float& ry, float& rz) const
{
    getPosition(rx, ry); rz = z;
}

void LocationVector::getPosition(float& rx, float& ry, float& rz, float& ro) const
{
    getPosition(rx, ry, rz); ro = o;
}

float LocationVector::distanceSquare(const LocationVector& target) const
{
    auto deltaX = target.x - x;
    auto deltaY = target.y - y;
    auto deltaZ = target.z - z;

    return deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
}

bool LocationVector::isSet() const
{
    return !isZero(x) || !isZero(y) || !isZero(z) || !isZero(o);
}

void LocationVector::changeCoords(float newX, float newY, float newZ, float newO)
{
    x = newX;
    y = newY;
    z = newZ;
    o = newO;
}

void LocationVector::changeCoords(float newX, float newY, float newZ)
{
    x = newX;
    y = newY;
    z = newZ;
}

float LocationVector::getExactDist2dSq(const float _x, const float _y) const
{
    float dx = _x - getPositionX();
    float dy = _y - getPositionY();
    return dx * dx + dy * dy;
}

float LocationVector::getExactDist2dSq(LocationVector const& pos) const { return getExactDist2dSq(pos.x, pos.y); }
float LocationVector::getExactDist2dSq(LocationVector const* pos) const { return getExactDist2dSq(*pos); }

float LocationVector::getExactDist2d(const float _x, const float _y) const { return std::sqrt(getExactDist2dSq(_x, _y)); }
float LocationVector::getExactDist2d(LocationVector const& pos) const { return getExactDist2d(pos.x, pos.y); }
float LocationVector::getExactDist2d(LocationVector const* pos) const { return getExactDist2d(*pos); }

float LocationVector::getExactDistSq(float _x, float _y, float _z) const
{
    float dz = _z - getPositionZ();
    return getExactDist2dSq(_x, _y) + dz * dz;
}

float LocationVector::getExactDistSq(LocationVector const& pos) const { return getExactDistSq(pos.x, pos.y, pos.z); }
float LocationVector::getExactDistSq(LocationVector const* pos) const { return getExactDistSq(*pos); }

float LocationVector::getExactDist(float _x, float _y, float _z) const { return std::sqrt(getExactDistSq(_x, _y, _z)); }
float LocationVector::getExactDist(LocationVector const& pos) const { return getExactDist(pos.x, pos.y, pos.z); }
float LocationVector::getExactDist(LocationVector const* pos) const { return getExactDist(*pos); }

float LocationVector::getAbsoluteAngle(float _x, float _y) const
{
    float dx = _x - getPositionX();
    float dy = _y - getPositionY();
    return normalizeOrientation(std::atan2(dy, dx));
}

float LocationVector::getAbsoluteAngle(LocationVector const& pos) { return getAbsoluteAngle(pos.x, pos.y); }
float LocationVector::getAbsoluteAngle(LocationVector const* pos) const { return getAbsoluteAngle(pos->x, pos->y); }
float LocationVector::toAbsoluteAngle(float relAngle) const { return normalizeOrientation(relAngle + o); }

float LocationVector::toRelativeAngle(float absAngle) const { return normalizeOrientation(absAngle - o); }
float LocationVector::getRelativeAngle(float _x, float _y) const { return toRelativeAngle(getAbsoluteAngle(_x, _y)); }
float LocationVector::getRelativeAngle(LocationVector const* pos) const { return toRelativeAngle(getAbsoluteAngle(pos)); }

bool LocationVector::isInDist2d(float _x, float _y, float dist) const { return getExactDist2dSq(_x, _y) < dist * dist; }
bool LocationVector::isInDist2d(LocationVector const* pos, float dist) const { return getExactDist2dSq(pos) < dist * dist; }

bool LocationVector::isInDist(float _x, float _y, float _z, float dist) const { return getExactDistSq(_x, _y, _z) < dist * dist; }
bool LocationVector::isInDist(LocationVector const& pos, float dist) const { return getExactDistSq(pos) < dist * dist; }
bool LocationVector::isInDist(LocationVector const* pos, float dist) const { return getExactDistSq(pos) < dist * dist; }

bool LocationVector::isWithinBox(LocationVector const& center, float xRadius, float yRadius, float zRadius) const
{
    // Check Z first to skip trigonometric calculations if outside vertical bounds
    if (std::abs(z - center.z) > zRadius)
        return false;

    // Rotate the point into the box's local space using -center.o (inverse of counter-clockwise orientation).
    // Because sin and cos are 2*pi-periodic, sin(2*pi - o) == sin(-o) and cos(2*pi - o) == cos(-o),
    // which avoids unnecessary double promotion and Pi constants.
    const float rotation = -center.o;
    const float sinVal = std::sin(rotation);
    const float cosVal = std::cos(rotation);

    const float boxDistX = x - center.x;
    const float boxDistY = y - center.y;

    const float deltaX = boxDistX * cosVal - boxDistY * sinVal;
    const float deltaY = boxDistY * cosVal + boxDistX * sinVal;

    return std::abs(deltaX) <= xRadius && std::abs(deltaY) <= yRadius;
}

float LocationVector::normalizeOrientation(float orientation) noexcept
{
    constexpr float twoPi = 2.0f * AscEmu::Math::PiF;

    float mod = std::fmod(orientation, twoPi);
    if (mod < 0.0f)
        mod += twoPi;

    // Tiny negative values (e.g. -1e-10f) can round to twoPi after addition
    if (mod >= twoPi)
        mod = 0.0f;

    return mod;
}

float LocationVector::distance(const LocationVector& comp) const noexcept
{
    float deltaX = comp.x - x;
    float deltaY = comp.y - y;
    float deltaZ = comp.z - z;

    return std::sqrt(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
}

float LocationVector::distance2DSq(const LocationVector& comp) const noexcept
{
    float deltaX = comp.x - x;
    float deltaY = comp.y - y;

    return deltaX * deltaX + deltaY * deltaY;
}

float LocationVector::distance2D(const LocationVector& comp) const noexcept
{
    return std::sqrt(distance2DSq(comp));
}

float LocationVector::calcAngTo(const LocationVector& dest) const noexcept
{
    const float deltaX = dest.x - x;
    const float deltaY = dest.y - y;

    return std::atan2(deltaY, deltaX);
}

float LocationVector::calcAngFrom(const LocationVector& src) const noexcept
{
    return src.calcAngTo(*this);
}

void LocationVector::changeCoords(const LocationVector& src)
{
    x = src.x;
    y = src.y;
    z = src.z;
    o = src.o;
}

void LocationVector::changeCoordsOffset(const LocationVector& offset)
{
    x = getPositionX() + (offset.getPositionX() * std::cos(getOrientation()) + offset.getPositionY() * std::sin(getOrientation() + AscEmu::Math::PiF));
    y = getPositionY() + (offset.getPositionY() * std::cos(getOrientation()) + offset.getPositionX() * std::sin(getOrientation()));
    z = getPositionZ() + offset.getPositionZ();
    o = getOrientation() + offset.o;
}

// add/subtract/equality vectors
LocationVector& LocationVector::operator +=(const LocationVector& add)
{
    x += add.x;
    y += add.y;
    z += add.z;
    o += add.o;
    return *this;
}

LocationVector& LocationVector::operator -=(const LocationVector& sub)
{
    x -= sub.x;
    y -= sub.y;
    z -= sub.z;
    o -= sub.o;

    return *this;
}

LocationVector& LocationVector::operator=(const LocationVector& eq) = default;

bool LocationVector::operator!=(const LocationVector& a) const noexcept
{
    return !(*this == a);
}

bool LocationVector::operator==(const LocationVector& eq) const noexcept
{
    return floatEquals(eq.x, x) && floatEquals(eq.y, y) && floatEquals(eq.z, z);
}

bool LocationVector::isSameTransform(const LocationVector& other) const noexcept
{
    return floatEquals(x, other.x) && floatEquals(y, other.y) &&
        floatEquals(z, other.z) && floatEquals(o, other.o);
}

bool LocationVector::isSame2D(const LocationVector& other) const noexcept
{
    return floatEquals(x, other.x) && floatEquals(y, other.y);
}
