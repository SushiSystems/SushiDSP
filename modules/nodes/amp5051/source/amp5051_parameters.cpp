/**************************************************************************/
/* amp5051_parameters.cpp                                                 */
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
 * @file amp5051_parameters.cpp
 * @brief Implements the 5051's descriptor rows.
 * @author Mustafa Garip & Sushi Systems
 */

#include "amp5051_parameters.hpp"

#include <algorithm>

#include <SushiDSP/foundation/core/calibration.hpp>

namespace SushiDSP::Amp5051Parts
{
    namespace
    {
        constexpr const char* K_CHANNEL_NAMES[] = {"Rhythm", "Lead"};

        /// @brief The electrical position of an audio pot at noon.
        constexpr double K_POST_GAIN_REST = 0.15;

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
            knob("pre_gain", "Pre Gain"),
            knob("low", "Low"),
            knob("mid", "Mid"),
            knob("high", "High"),
            level("post_gain", "Post Gain"),
            knob("resonance", "Resonance"),
            knob("presence", "Presence"),
            {"input_trim", "Input Trim", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"},
            level("output", "Output"),
            {"channel", "Channel", 0.0f, 1.0f, 1.0f, ParamKind::Choice, "", K_CHANNEL_NAMES},
            knob("rhythm_pre_gain", "Rhythm Pre"),
            level("rhythm_post_gain", "Rhythm Post"),
            rocker("bright", "Bright"),
            rocker("crunch", "Crunch"),
        }};
        return K_ROWS;
    }

    double post_gain_position(float decibels)
    {
        return std::min(1.0, K_POST_GAIN_REST * decibels_to_gain(decibels));
    }
} // namespace SushiDSP::Amp5051Parts
