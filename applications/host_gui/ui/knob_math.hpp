/**************************************************************************/
/* knob_math.hpp                                                          */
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
 * @file knob_math.hpp
 * @brief Declares the conversions between a parameter value, a knob position and an angle.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace ui
{
    /// @brief The knob's sweep, from the 7 o'clock position clockwise to 5 o'clock.
    inline constexpr float K_KNOB_SWEEP_RADIANS = 4.71238898f;

    /// @brief Where the sweep begins, measured clockwise from the positive x axis.
    inline constexpr float K_KNOB_START_RADIANS = 2.35619449f;

    /// @brief Pointer travel, in pixels, that sweeps a knob end to end.
    inline constexpr float K_KNOB_DRAG_PIXELS = 200.0f;

    /// @brief Pointer travel, in pixels, that sweeps a knob end to end while Shift is held.
    inline constexpr float K_KNOB_FINE_DRAG_PIXELS = 800.0f;

    /// @brief The least and the most pointer travel, in pixels, one step of a stepped knob takes.
    inline constexpr float K_LEAST_STEP_PIXELS = 10.0f, K_MOST_STEP_PIXELS = 24.0f;

    /// @brief Converts a parameter value to its position along the knob's sweep.
    /// @param param The parameter, whose kind selects the taper.
    /// @param value The value; clamped into the parameter's range first.
    /// @return The position, in [0, 1]; 0 for a range with no width, whose sweep means nothing.
    float value_to_normalized(const SushiDSP::ParameterDescriptor& param, float value);

    /// @brief Converts a position along the sweep back to a parameter value.
    /// @param param The parameter, whose kind selects the taper.
    /// @param normalized The position; clamped into [0, 1] first.
    /// @return The value; param.min for a range with no width, which is what
    /// value_to_normalized() maps that range's every value to.
    float normalized_to_value(const SushiDSP::ParameterDescriptor& param, float normalized);

    /// @brief Converts a sweep position to the pointer's angle.
    /// @param normalized The position; clamped into [0, 1] first.
    /// @return The angle in radians, clockwise from the positive x axis.
    float normalized_to_angle(float normalized);

    /// @brief Applies one frame of pointer travel to a sweep position.
    /// @param normalized The current position.
    /// @param pixels_dy The frame's vertical pointer travel, positive downward.
    /// @param fine True while Shift is held.
    /// @return The new position, clamped into [0, 1].
    float apply_drag(float normalized, float pixels_dy, bool fine);

    /// @brief Returns the pointer travel, in pixels, that turns a stepped knob by one step.
    /// @param fine True while Shift is held.
    /// @pre The parameter is a Choice.
    float step_travel(const SushiDSP::ParameterDescriptor& param, bool fine);

    /// @brief Applies one frame of pointer travel to a stepped knob, whose position runs between
    /// its steps while it is held.
    /// @param position The current position, in steps from 0.
    /// @param pixels_dy The frame's vertical pointer travel, positive downward.
    /// @param fine True while Shift is held.
    /// @return The new position, held between the parameter's first and last step.
    float apply_step_drag(const SushiDSP::ParameterDescriptor& param, float position,
                          float pixels_dy, bool fine);

    /// @brief Returns how many marks stand round a knob: one a step, or eleven round a sweep.
    int knob_marks(const SushiDSP::ParameterDescriptor& param);
} // namespace ui
