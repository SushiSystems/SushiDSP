/**************************************************************************/
/* polar_pattern.cpp                                                      */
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
 * @file polar_pattern.cpp
 * @brief Holds the table of the polar patterns.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/microphone/polar_pattern.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the patterns, in the order of PolarPattern.
        constexpr std::array<PolarPatternFigures, K_POLAR_PATTERN_COUNT> K_PATTERNS{
            {{"Omni", "omni", 1.0},
             {"Cardioid", "cardioid", 0.5},
             {"Supercardioid", "supercardioid", 0.366},
             {"Figure eight", "figure_eight", 0.0}}};

        /// @brief Returns the names in one row, as a parameter's descriptor takes them.
        template <std::size_t... K_INDICES>
        constexpr std::array<const char*, K_POLAR_PATTERN_COUNT>
        names_of(std::index_sequence<K_INDICES...>)
        {
            return {K_PATTERNS[K_INDICES].name...};
        }

        /// @brief Holds the names, in the order of PolarPattern.
        constexpr std::array<const char*, K_POLAR_PATTERN_COUNT> K_NAMES =
            names_of(std::make_index_sequence<K_POLAR_PATTERN_COUNT>{});
    } // namespace

    const PolarPatternFigures& polar_pattern_figures(PolarPattern pattern) noexcept
    {
        const auto index = static_cast<std::size_t>(pattern);
        return K_PATTERNS[index < K_POLAR_PATTERN_COUNT ? index : 0u];
    }

    const char* const* polar_pattern_names() noexcept
    {
        return K_NAMES.data();
    }

    PolarPattern polar_pattern_from(float parameter) noexcept
    {
        constexpr float K_LAST = static_cast<float>(K_POLAR_PATTERN_COUNT - 1);
        return static_cast<PolarPattern>(
            static_cast<std::uint8_t>(std::clamp(std::round(parameter), 0.0f, K_LAST)));
    }

    std::optional<PolarPattern> find_polar_pattern(std::string_view key) noexcept
    {
        for (std::size_t index = 0; index < K_POLAR_PATTERN_COUNT; ++index)
        {
            if (key == K_PATTERNS[index].key)
            {
                return static_cast<PolarPattern>(index);
            }
        }
        return std::nullopt;
    }
} // namespace SushiDSP
