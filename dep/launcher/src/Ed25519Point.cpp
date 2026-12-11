/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Ed25519Point.hpp"

#include <array>

namespace AscEmu::Launcher
{
    namespace
    {
        // number below 2^256 in 32 bit limbs, lowest limb first; values are only reduced modulo 2^255 - 19 by normalize()
        using Field = std::array<uint32_t, 8>;

        constexpr Field Prime = { 0xFFFFFFED, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x7FFFFFFF };
        constexpr Field PrimeMinusOne = { 0xFFFFFFEC, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x7FFFFFFF };
        // (prime - 1) / 2
        constexpr Field HalfPrime = { 0xFFFFFFF6, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x3FFFFFFF };
        // curve constant d
        constexpr Field CurveD = { 0x135978A3, 0x75EB4DCA, 0x4141D8AB, 0x00700A4D, 0x7779E898, 0x8CC74079, 0x2B6FFE73, 0x52036CEE };
        constexpr Field One = { 1, 0, 0, 0, 0, 0, 0, 0 };

        // 2^256 is 38 modulo the prime
        constexpr uint64_t Overflow = 38;

        // adds a small value and folds what runs over 2^256 back in
        void addSmall(Field& value, uint64_t small)
        {
            while (small != 0)
            {
                uint64_t carry = small;
                for (uint32_t& limb : value)
                {
                    carry += limb;
                    limb = static_cast<uint32_t>(carry);
                    carry >>= 32;
                }
                small = carry * Overflow;
            }
        }

        Field add(const Field& left, const Field& right)
        {
            Field result{};
            uint64_t carry = 0;
            for (size_t index = 0; index < result.size(); ++index)
            {
                carry += static_cast<uint64_t>(left[index]) + right[index];
                result[index] = static_cast<uint32_t>(carry);
                carry >>= 32;
            }

            addSmall(result, carry * Overflow);
            return result;
        }

        Field multiply(const Field& left, const Field& right)
        {
            std::array<uint32_t, 16> product{};
            for (size_t i = 0; i < left.size(); ++i)
            {
                uint64_t carry = 0;
                for (size_t j = 0; j < right.size(); ++j)
                {
                    carry += static_cast<uint64_t>(left[i]) * right[j] + product[i + j];
                    product[i + j] = static_cast<uint32_t>(carry);
                    carry >>= 32;
                }
                product[i + right.size()] = static_cast<uint32_t>(carry);
            }

            // the upper half counts 38 times
            Field result{};
            uint64_t carry = 0;
            for (size_t index = 0; index < result.size(); ++index)
            {
                carry += product[index] + Overflow * product[index + result.size()];
                result[index] = static_cast<uint32_t>(carry);
                carry >>= 32;
            }

            addSmall(result, carry * Overflow);
            return result;
        }

        bool isBelow(const Field& left, const Field& right)
        {
            for (size_t index = left.size(); index-- > 0;)
            {
                if (left[index] != right[index])
                    return left[index] < right[index];
            }
            return false;
        }

        // the one value below the prime
        void normalize(Field& value)
        {
            while (!isBelow(value, Prime))
            {
                uint64_t borrow = 0;
                for (size_t index = 0; index < value.size(); ++index)
                {
                    const uint64_t difference = static_cast<uint64_t>(value[index]) - Prime[index] - borrow;
                    value[index] = static_cast<uint32_t>(difference);
                    borrow = (difference >> 32) & 1;
                }
            }
        }

        Field power(const Field& base, const Field& exponent)
        {
            Field result = One;
            for (size_t bit = 256; bit-- > 0;)
            {
                result = multiply(result, result);
                if ((exponent[bit / 32] >> (bit % 32)) & 1)
                    result = multiply(result, base);
            }
            return result;
        }
    }

    bool isEd25519Point(std::span<const uint8_t, Ed25519KeySize> encoded)
    {
        // y without the sign bit of x
        Field y{};
        for (size_t index = 0; index < encoded.size(); ++index)
            y[index / 4] |= static_cast<uint32_t>(encoded[index]) << (8 * (index % 4));
        y[7] &= 0x7FFFFFFF;

        if (!isBelow(y, Prime))
            return false;

        // x^2 = (y^2 - 1) / (d y^2 + 1) needs a root
        const Field ySquared = multiply(y, y);
        const Field numerator = add(ySquared, PrimeMinusOne);
        const Field denominator = add(multiply(CurveD, ySquared), One);

        Field residue = power(multiply(numerator, denominator), HalfPrime);
        normalize(residue);

        return residue == Field{} || residue == One;
    }
}
