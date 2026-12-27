/**************************************************************************/
/* rektifier_parameters.cpp                                               */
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
 * @file rektifier_parameters.cpp
 * @brief Implements the Rektifier's descriptor rows.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rektifier_parameters.hpp"

namespace SushiDSP::Rektifiers
{
    namespace
    {
        constexpr const char* K_CHANNEL_NAMES[] = {"Channel 1", "Channel 2", "Channel 3"};
        constexpr const char* K_CLEAN_MODES[] = {"Clean", "Pushed"};
        constexpr const char* K_LEAD_MODES[] = {"Raw", "Vintage", "Modern"};
        constexpr const char* K_RECTIFIERS[] = {"Silicon", "Tube"};
        constexpr const char* K_WATTAGES[] = {"Full", "50 W"};
        constexpr const char* K_POWER_MODES[] = {"Bold", "Spongy"};

        /// @brief Returns the row of one rotary control.
        constexpr ParameterDescriptor knob(const char* id, const char* label, float at_rest)
        {
            return {id, label, 0.0f, 1.0f, at_rest, ParamKind::Linear, ""};
        }

        /// @brief Returns the row of one switch.
        constexpr ParameterDescriptor choice(const char* id, const char* label, float last,
                                             float at_rest, const char* const* names)
        {
            return {id, label, 0.0f, last, at_rest, ParamKind::Choice, "", names};
        }
    } // namespace

    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors()
    {
        // Row order is a contract; rows are only appended.
        static constexpr std::array<ParameterDescriptor, Control::K_COUNT> K_ROWS{{
            choice("channel", "Channel", 2.0f, 2.0f, K_CHANNEL_NAMES),
            knob("ch1_gain", "Ch1 Gain", 0.5f),
            knob("ch1_treble", "Ch1 Treble", 0.5f),
            knob("ch1_middle", "Ch1 Middle", 0.5f),
            knob("ch1_bass", "Ch1 Bass", 0.4f),
            knob("ch1_presence", "Ch1 Presence", 0.5f),
            knob("ch1_master", "Ch1 Master", 0.5f),
            choice("ch1_mode", "Ch1 Mode", 1.0f, 0.0f, K_CLEAN_MODES),
            choice("ch1_rectifier", "Ch1 Rectifier", 1.0f, 0.0f, K_RECTIFIERS),
            choice("ch1_power", "Ch1 Power", 1.0f, 0.0f, K_WATTAGES),
            knob("ch2_gain", "Ch2 Gain", 0.5f),
            knob("ch2_treble", "Ch2 Treble", 0.5f),
            knob("ch2_middle", "Ch2 Middle", 0.5f),
            knob("ch2_bass", "Ch2 Bass", 0.4f),
            knob("ch2_presence", "Ch2 Presence", 0.5f),
            knob("ch2_master", "Ch2 Master", 0.4f),
            choice("ch2_mode", "Ch2 Mode", 2.0f, 1.0f, K_LEAD_MODES),
            choice("ch2_rectifier", "Ch2 Rectifier", 1.0f, 0.0f, K_RECTIFIERS),
            choice("ch2_power", "Ch2 Power", 1.0f, 0.0f, K_WATTAGES),
            knob("ch3_gain", "Ch3 Gain", 0.5f),
            knob("ch3_treble", "Ch3 Treble", 0.5f),
            knob("ch3_middle", "Ch3 Middle", 0.5f),
            knob("ch3_bass", "Ch3 Bass", 0.4f),
            knob("ch3_presence", "Ch3 Presence", 0.5f),
            knob("ch3_master", "Ch3 Master", 0.4f),
            choice("ch3_mode", "Ch3 Mode", 2.0f, 2.0f, K_LEAD_MODES),
            choice("ch3_rectifier", "Ch3 Rectifier", 1.0f, 0.0f, K_RECTIFIERS),
            choice("ch3_power", "Ch3 Power", 1.0f, 0.0f, K_WATTAGES),
            choice("power", "Main Power", 1.0f, 0.0f, K_POWER_MODES),
            {"input_trim", "Input Trim", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"},
            {"output", "Output", -60.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"},
        }};
        return K_ROWS;
    }
} // namespace SushiDSP::Rektifiers
