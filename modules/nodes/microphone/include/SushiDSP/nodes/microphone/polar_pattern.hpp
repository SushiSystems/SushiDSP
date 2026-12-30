/**************************************************************************/
/* polar_pattern.hpp                                                      */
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
 * @file polar_pattern.hpp
 * @brief Declares the first-order polar patterns a capsule can have, and what each is called.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/microphone/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace SushiDSP
{
    /// @brief Names a capsule's first-order polar pattern, in the order parameters count them.
    /// A new pattern is one more name here and one more row in polar_pattern.cpp.
    enum class PolarPattern : std::uint8_t
    {
        Omni = 0,      /**< The same from every side. */
        Cardioid,      /**< Nothing from behind. */
        Supercardioid, /**< Narrower than a cardioid, with a small lobe behind. */
        FigureEight    /**< Front and back alike, nothing from the sides. */
    };

    /// @brief Counts the patterns.
    inline constexpr std::size_t K_POLAR_PATTERN_COUNT = 4;

    /// @brief What is written about one pattern.
    struct PolarPatternFigures
    {
            const char* name;      ///< The name on screen.
            const char* key;       ///< The word a preset file writes.
            double pressure_share; ///< The share a of P(theta) = a + (1 - a) cos(theta).
    };

    /// @brief Returns the figures of a pattern; one past the last returns the first's.
    [[nodiscard]] const PolarPatternFigures& polar_pattern_figures(PolarPattern pattern) noexcept;

    /// @brief Returns the K_POLAR_PATTERN_COUNT names, in the order of the enumeration.
    [[nodiscard]] const char* const* polar_pattern_names() noexcept;

    /// @brief Returns the pattern a parameter's value stands nearest to.
    [[nodiscard]] PolarPattern polar_pattern_from(float parameter) noexcept;

    /// @brief Returns the pattern a preset file's word names, or nothing for any other word.
    [[nodiscard]] std::optional<PolarPattern> find_polar_pattern(std::string_view key) noexcept;
} // namespace SushiDSP
