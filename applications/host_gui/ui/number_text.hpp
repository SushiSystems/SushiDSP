/**************************************************************************/
/* number_text.hpp                                                        */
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
 * @file number_text.hpp
 * @brief Declares how a value is written on screen and read back from what a person types.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>
#include <string>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace ui
{
    /// @brief Reads a number as a person types it: "4.7k", "4k7", "1,5", "47 nF", "-3 dB".
    /// @param unit The unit the number may carry; it is not asked for.
    /// @return The number in that unit, or nullopt when the text holds something else.
    std::optional<double> number_in(const std::string& text, const std::string& unit);

    /// @brief Writes a value the way its control reads: from 0 to 10 for a plain sweep, else with
    /// its unit. A length in metres reads to the centimetre.
    std::string value_text(const SushiDSP::ParameterDescriptor& param, float value);

    /// @brief Reads a value typed the way value_text() writes it.
    /// @return The value, held inside the parameter's range; nullopt when the text is no number or
    /// the parameter is a switch or a choice.
    std::optional<float> typed_value(const SushiDSP::ParameterDescriptor& param,
                                     const std::string& text);

    /// @brief Writes a balance from -1 to 1 as it is read from the listener's side: "30 L", "C".
    std::string pan_text(const SushiDSP::ParameterDescriptor& param, float value);

    /// @brief Reads a balance typed the way pan_text() writes it; a bare number is a percentage,
    /// negative to the left.
    std::optional<float> typed_pan(const SushiDSP::ParameterDescriptor& param,
                                   const std::string& text);

    /// @brief Ties the writing of a value to the reading of it.
    struct NumberForm
    {
            /// @brief Writes a value.
            std::string (*write)(const SushiDSP::ParameterDescriptor& param, float value);

            /// @brief Reads a typed value, or nullopt when it is none.
            std::optional<float> (*read)(const SushiDSP::ParameterDescriptor& param,
                                         const std::string& text);
    };

    /// @brief Holds the form of every value but a balance.
    inline constexpr NumberForm K_VALUE_FORM{value_text, typed_value};

    /// @brief Holds the form of a balance.
    inline constexpr NumberForm K_PAN_FORM{pan_text, typed_pan};
} // namespace ui
