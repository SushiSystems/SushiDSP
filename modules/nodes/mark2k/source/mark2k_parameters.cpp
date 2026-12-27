/**************************************************************************/
/* mark2k_parameters.cpp                                                  */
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
 * @file mark2k_parameters.cpp
 * @brief Implements the Mark IIK's descriptor rows.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark2k_parameters.hpp"

namespace SushiDSP::Mark2kParts
{
    namespace
    {
        constexpr const char* K_EQUALIZER_NAMES[] = {"Out", "In", "Auto"};
        constexpr const char* K_CHANNEL_NAMES[] = {"Rhythm", "Lead"};
        constexpr const char* K_POWER_NAMES[] = {"75 W", "15 W"};

        /// @brief Returns the row of one rotary control.
        constexpr ParameterDescriptor knob(const char* id, const char* label)
        {
            return {id, label, 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""};
        }

        /// @brief Returns the row of one equalizer slider.
        constexpr ParameterDescriptor slider(const char* id, const char* label)
        {
            return {id, label, -1.0f, 1.0f, 0.0f, ParamKind::Linear, ""};
        }

        /// @brief Returns the row of one switch on a pot's shaft, pushed in at rest.
        constexpr ParameterDescriptor rocker(const char* id, const char* label)
        {
            return {id, label, 0.0f, 1.0f, 0.0f, ParamKind::Boolean, ""};
        }
    } // namespace

    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors()
    {
        // Row order is a contract; rows are only appended.
        static constexpr std::array<ParameterDescriptor, Control::K_COUNT> K_ROWS{{
            knob("volume_1", "Volume 1"),
            knob("treble", "Treble"),
            knob("bass", "Bass"),
            knob("middle", "Middle"),
            knob("lead_drive", "Lead Drive"),
            knob("lead_master", "Lead Master"),
            {"master_1", "Master 1", -60.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"},
            knob("presence", "Presence"),
            slider("eq_80", "EQ 80"),
            slider("eq_240", "EQ 240"),
            slider("eq_750", "EQ 750"),
            slider("eq_2200", "EQ 2200"),
            slider("eq_6600", "EQ 6600"),
            {"input_trim", "Input Trim", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"},
            {"output", "Output", -60.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"},
            rocker("bright", "Pull Bright"),
            rocker("deep", "Pull Deep"),
            {"eq_mode", "EQ Switch", 0.0f, 2.0f, 1.0f, ParamKind::Choice, "", K_EQUALIZER_NAMES},
            {"channel", "Channel", 0.0f, 1.0f, 1.0f, ParamKind::Choice, "", K_CHANNEL_NAMES},
            rocker("treble_shift", "Treble Shift"),
            rocker("bass_shift", "Bass Shift"),
            rocker("lead_bright", "Lead Bright"),
            {"power", "Power", 0.0f, 1.0f, 0.0f, ParamKind::Choice, "", K_POWER_NAMES},
        }};
        return K_ROWS;
    }
} // namespace SushiDSP::Mark2kParts
