/**************************************************************************/
/* hv4_parameters.cpp                                                     */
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
 * @file hv4_parameters.cpp
 * @brief Implements the HV-4's descriptor rows.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_parameters.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        constexpr const char* K_CHANNEL_NAMES[] = {"Ch 1", "Ch 2", "Ch 3", "Ch 4"};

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

        /// @brief Returns the row of one two-position switch, off at rest.
        constexpr ParameterDescriptor rocker(const char* id, const char* label)
        {
            return {id, label, 0.0f, 1.0f, 0.0f, ParamKind::Boolean, ""};
        }
    } // namespace

    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors()
    {
        // Row order is a contract; rows are only appended.
        static constexpr std::array<ParameterDescriptor, Control::K_COUNT> K_ROWS{{
            knob("gain", "Gain"),
            knob("bass", "Bass"),
            knob("middle", "Middle"),
            knob("treble", "Treble"),
            knob("volume", "Volume"),
            knob("deep", "Deep"),
            knob("presence", "Presence"),
            level("master", "Master"),
            {"input_trim", "Input Trim", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"},
            level("output", "Output"),
            {"channel", "Channel", 0.0f, 3.0f, 2.0f, ParamKind::Choice, "", K_CHANNEL_NAMES},
            knob("ch1_gain", "Ch 1 Gain"),
            knob("ch1_bass", "Ch 1 Bass"),
            knob("ch1_middle", "Ch 1 Middle"),
            knob("ch1_treble", "Ch 1 Treble"),
            knob("ch1_volume", "Ch 1 Volume"),
            rocker("ch1_bright", "Ch 1 Bright"),
            knob("ch2_gain", "Ch 2 Gain"),
            knob("ch2_bass", "Ch 2 Bass"),
            knob("ch2_middle", "Ch 2 Middle"),
            knob("ch2_treble", "Ch 2 Treble"),
            knob("ch2_volume", "Ch 2 Volume"),
            rocker("ch2_bright", "Ch 2 Bright"),
            knob("ch4_gain", "Ch 4 Gain"),
            knob("ch4_bass", "Ch 4 Bass"),
            knob("ch4_middle", "Ch 4 Middle"),
            knob("ch4_treble", "Ch 4 Treble"),
            knob("ch4_volume", "Ch 4 Volume"),
        }};
        return K_ROWS;
    }
} // namespace SushiDSP::Hv4Parts
