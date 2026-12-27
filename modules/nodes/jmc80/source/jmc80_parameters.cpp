/**************************************************************************/
/* jmc80_parameters.cpp                                                   */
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
 * @file jmc80_parameters.cpp
 * @brief Implements the JMC 80's descriptor rows.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc80_parameters.hpp"

namespace SushiDSP::Jmc80Parts
{
    namespace
    {
        constexpr const char* K_INPUT_NAMES[] = {"High", "Low"};

        /// @brief Returns the row of one rotary control.
        constexpr ParameterDescriptor knob(const char* id, const char* label)
        {
            return {id, label, 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""};
        }

        /// @brief Returns the row of one level control.
        constexpr ParameterDescriptor level(const char* id, const char* label)
        {
            return {id, label, -60.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"};
        }
    } // namespace

    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors()
    {
        // Row order is a contract; rows are only appended.
        static constexpr std::array<ParameterDescriptor, Control::K_COUNT> K_ROWS{{
            knob("preamp", "Preamp"),
            level("master", "Master"),
            knob("bass", "Bass"),
            knob("middle", "Middle"),
            knob("treble", "Treble"),
            knob("presence", "Presence"),
            {"input_trim", "Input Trim", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"},
            level("output", "Output"),
            {"input", "Input", 0.0f, 1.0f, 0.0f, ParamKind::Choice, "", K_INPUT_NAMES},
        }};
        return K_ROWS;
    }
} // namespace SushiDSP::Jmc80Parts
