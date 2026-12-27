/**************************************************************************/
/* knob_math.cpp                                                          */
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
 * @file knob_math.cpp
 * @brief Implements the conversions between a parameter value, a knob position and an angle.
 * @author Mustafa Garip
 */

#include "ui/knob_math.hpp"

#include <algorithm>
#include <cmath>

namespace ui
{
    namespace
    {
        /// @brief Reports whether a parameter's range admits a logarithmic taper.
        bool uses_log_taper(const SushiDSP::ParameterDescriptor& param)
        {
            return param.kind == SushiDSP::ParamKind::Logarithmic && param.min > 0.0f &&
                   param.max > param.min;
        }
    } // namespace

    float value_to_normalized(const SushiDSP::ParameterDescriptor& param, float value)
    {
        const float clamped = std::clamp(value, param.min, param.max);
        if (uses_log_taper(param))
        {
            return std::log(clamped / param.min) / std::log(param.max / param.min);
        }
        if (param.max <= param.min)
        {
            return 0.0f;
        }
        return (clamped - param.min) / (param.max - param.min);
    }

    float normalized_to_value(const SushiDSP::ParameterDescriptor& param, float normalized)
    {
        const float position = std::clamp(normalized, 0.0f, 1.0f);
        if (uses_log_taper(param))
        {
            return param.min * std::pow(param.max / param.min, position);
        }
        if (param.max <= param.min)
        {
            return param.min;
        }
        return param.min + position * (param.max - param.min);
    }

    float normalized_to_angle(float normalized)
    {
        return K_KNOB_START_RADIANS + std::clamp(normalized, 0.0f, 1.0f) * K_KNOB_SWEEP_RADIANS;
    }

    float apply_drag(float normalized, float pixels_dy, bool fine)
    {
        const float travel = fine ? K_KNOB_FINE_DRAG_PIXELS : K_KNOB_DRAG_PIXELS;
        return std::clamp(normalized - pixels_dy / travel, 0.0f, 1.0f);
    }

    float step_travel(const SushiDSP::ParameterDescriptor& param, bool fine)
    {
        const float steps = std::max(1.0f, param.max - param.min);
        const float coarse =
            std::clamp(K_KNOB_DRAG_PIXELS / steps, K_LEAST_STEP_PIXELS, K_MOST_STEP_PIXELS);
        return fine ? coarse * K_KNOB_FINE_DRAG_PIXELS / K_KNOB_DRAG_PIXELS : coarse;
    }

    float apply_step_drag(const SushiDSP::ParameterDescriptor& param, float position,
                          float pixels_dy, bool fine)
    {
        return std::clamp(position - pixels_dy / step_travel(param, fine), param.min, param.max);
    }

    int knob_marks(const SushiDSP::ParameterDescriptor& param)
    {
        constexpr int K_SWEEP_MARKS = 11;
        return param.kind == SushiDSP::ParamKind::Choice
                   ? static_cast<int>(param.max - param.min + 0.5f) + 1
                   : K_SWEEP_MARKS;
    }
} // namespace ui
