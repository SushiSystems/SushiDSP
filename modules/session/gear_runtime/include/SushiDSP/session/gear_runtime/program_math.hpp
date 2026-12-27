/**************************************************************************/
/* program_math.hpp                                                       */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file program_math.hpp
 * @brief Declares the mathematics of a program, which has no C library to call.
 * @author Mustafa Garip
 */

#pragma once

namespace SushiDSP::Programs
{
    /// @brief Holds the circle's constant.
    inline constexpr double K_PI = 3.14159265358979323846;

    /// @brief Returns the size of a number.
    inline double absolute(double value) noexcept
    {
        return __builtin_fabs(value);
    }

    /// @brief Returns the square root.
    inline double square_root(double value) noexcept
    {
        return __builtin_sqrt(value);
    }

    /// @brief Returns a value held inside a range.
    inline double held_between(double value, double lowest, double highest) noexcept
    {
        return value < lowest ? lowest : value > highest ? highest : value;
    }

    /// @brief Returns e to a power. Exponents past 700 either way are held there.
    inline double exponential(double value) noexcept
    {
        constexpr double K_LN2_HIGH = 6.93147180369123816490e-01;
        constexpr double K_LN2_LOW = 1.90821492927058770002e-10;
        const double held = held_between(value, -700.0, 700.0);
        const double doublings = __builtin_floor(held / (K_LN2_HIGH + K_LN2_LOW) + 0.5);
        const double rest = held - doublings * K_LN2_HIGH - doublings * K_LN2_LOW;
        double sum = 1.0;
        for (int term = 13; term > 0; --term)
        {
            sum = 1.0 + sum * rest / term;
        }
        const long long exponent = (static_cast<long long>(doublings) + 1023) << 52;
        double scale = 0.0;
        __builtin_memcpy(&scale, &exponent, sizeof(scale));
        return sum * scale;
    }

    /// @brief Returns the natural logarithm; -700 for zero and for a negative number.
    inline double logarithm(double value) noexcept
    {
        if (!(value > 1.0e-304))
        {
            return -700.0;
        }
        unsigned long long bits = 0;
        __builtin_memcpy(&bits, &value, sizeof(bits));
        int doublings = static_cast<int>(bits >> 52) - 1023;
        bits = (bits & 0xFFFFFFFFFFFFFull) | 0x3FF0000000000000ull;
        double mantissa = 0.0;
        __builtin_memcpy(&mantissa, &bits, sizeof(mantissa));
        if (mantissa > 1.41421356237309504880)
        {
            mantissa *= 0.5;
            ++doublings;
        }
        const double ratio = (mantissa - 1.0) / (mantissa + 1.0);
        const double square = ratio * ratio;
        double sum = 0.0;
        for (int power = 19; power > 0; power -= 2)
        {
            sum = sum * square + 1.0 / power;
        }
        return 2.0 * ratio * sum + doublings * 0.69314718055994530942;
    }

    /// @brief Returns a positive number to a power; 0 for a base of 0 or below.
    inline double power(double base, double exponent) noexcept
    {
        return base > 0.0 ? exponential(exponent * logarithm(base)) : 0.0;
    }

    /// @brief Returns the gain of a level in decibels.
    inline double gain_of_decibels(double decibels) noexcept
    {
        return exponential(decibels * 0.11512925464970228420);
    }

    /// @brief Returns the sine of an angle in radians, below 100000 either way.
    inline double sine(double angle) noexcept
    {
        constexpr double K_HALF_PI_HIGH = 1.57079632673412561417;
        constexpr double K_HALF_PI_LOW = 6.07710050650619224932e-11;
        const double quarters = __builtin_floor(angle * (2.0 / K_PI) + 0.5);
        const double rest = angle - quarters * K_HALF_PI_HIGH - quarters * K_HALF_PI_LOW;
        const double square = rest * rest;
        const int quadrant = static_cast<int>(static_cast<long long>(quarters) & 3);
        const bool is_cosine = (quadrant & 1) != 0;
        double sum = 1.0;
        for (int factor = is_cosine ? 14 : 15; factor > 1; factor -= 2)
        {
            sum = 1.0 - sum * square / (factor * (factor - 1.0));
        }
        const double folded = is_cosine ? sum : rest * sum;
        return quadrant < 2 ? folded : -folded;
    }

    /// @brief Returns the cosine of an angle in radians, below 100000 either way.
    inline double cosine(double angle) noexcept
    {
        return sine(angle + 0.5 * K_PI);
    }

    /// @brief Returns the hyperbolic tangent, the softest of the usual clippers.
    inline double hyperbolic_tangent(double value) noexcept
    {
        if (absolute(value) < 0.05)
        {
            const double square = value * value;
            return value *
                   (1.0 - square * (1.0 / 3.0 - square * (2.0 / 15.0 - square * 17.0 / 315.0)));
        }
        const double grown = exponential(2.0 * held_between(value, -20.0, 20.0));
        return (grown - 1.0) / (grown + 1.0);
    }

    /// @brief Returns the angle whose tangent a value is, in radians.
    inline double arc_tangent(double value) noexcept
    {
        constexpr double K_ROOT_OF_THREE = 1.73205080756887729353;
        const double size = absolute(value);
        const bool is_inverted = size > 1.0;
        double folded = is_inverted ? 1.0 / size : size;
        const bool is_shifted = folded > 0.26794919243112270647;
        folded =
            is_shifted ? (K_ROOT_OF_THREE * folded - 1.0) / (K_ROOT_OF_THREE + folded) : folded;
        const double square = folded * folded;
        double sum = 0.0;
        for (int power_of = 21; power_of > 0; power_of -= 2)
        {
            sum = 1.0 / power_of - sum * square;
        }
        double angle = folded * sum + (is_shifted ? K_PI / 6.0 : 0.0);
        angle = is_inverted ? 0.5 * K_PI - angle : angle;
        return value < 0.0 ? -angle : angle;
    }
} // namespace SushiDSP::Programs
