/**************************************************************************/
/* triple_krown_parameters.cpp                                            */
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
 * @file triple_krown_parameters.cpp
 * @brief Implements the Triple Krown's descriptor rows.
 * @author Mustafa Garip & Sushi Systems
 */

#include "triple_krown_parameters.hpp"

namespace SushiDSP::TripleKrownParts
{
    namespace
    {
        constexpr const char* K_CHANNEL_NAMES[] = {"Clean", "Lo", "Hi"};

        /// @brief Returns the row of one rotary control.
        constexpr ParameterDescriptor knob(const char* id, const char* label, float at_rest)
        {
            return {id, label, 0.0f, 1.0f, at_rest, ParamKind::Linear, ""};
        }

        /// @brief Returns the row of one voicing switch, open at rest.
        constexpr ParameterDescriptor toggle(const char* id, const char* label)
        {
            return {id, label, 0.0f, 1.0f, 0.0f, ParamKind::Boolean, ""};
        }
    } // namespace

    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors()
    {
        // Row order is a contract; rows are only appended.
        static constexpr std::array<ParameterDescriptor, Control::K_COUNT> K_ROWS{{
            {"channel", "Channel", 0.0f, 2.0f, 2.0f, ParamKind::Choice, "", K_CHANNEL_NAMES},
            knob("ch1_gain", "Ch1 Gain", 0.5f),
            knob("ch1_treble", "Ch1 Treble", 0.5f),
            knob("ch1_middle", "Ch1 Middle", 0.5f),
            knob("ch1_bass", "Ch1 Bass", 0.4f),
            knob("ch1_presence", "Ch1 Presence", 0.5f),
            knob("ch1_master", "Ch1 Master", 0.5f),
            toggle("ch1_drive", "Ch1 Drive"),
            knob("ch2_gain", "Ch2 Gain", 0.5f),
            knob("ch2_treble", "Ch2 Treble", 0.5f),
            knob("ch2_middle", "Ch2 Middle", 0.5f),
            knob("ch2_bass", "Ch2 Bass", 0.4f),
            knob("ch2_presence", "Ch2 Presence", 0.5f),
            knob("ch2_master", "Ch2 Master", 0.4f),
            toggle("ch2_tight", "Ch2 Tight"),
            knob("ch3_gain", "Ch3 Gain", 0.5f),
            knob("ch3_treble", "Ch3 Treble", 0.5f),
            knob("ch3_middle", "Ch3 Middle", 0.5f),
            knob("ch3_bass", "Ch3 Bass", 0.4f),
            knob("ch3_presence", "Ch3 Presence", 0.5f),
            knob("ch3_master", "Ch3 Master", 0.4f),
            toggle("ch3_tight", "Ch3 Tight"),
            knob("amp_output", "Amp Output", 0.5f),
            {"input_trim", "Input Trim", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"},
            {"output", "Output", -60.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"},
        }};
        return K_ROWS;
    }
} // namespace SushiDSP::TripleKrownParts
