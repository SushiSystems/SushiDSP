/**************************************************************************/
/* level_text.cpp                                                         */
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
 * @file level_text.cpp
 * @brief Implements the conversions from a peak to decibels and to a meter fill.
 * @author Mustafa Garip
 */

#include "ui/level_text.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ui
{
    float peak_to_decibels(float peak) noexcept
    {
        if (peak <= 0.0f)
        {
            return -std::numeric_limits<float>::infinity();
        }
        return 20.0f * std::log10(peak);
    }

    float decibels_to_fill(float decibels, float floor_db) noexcept
    {
        if (!std::isfinite(decibels))
        {
            return 0.0f;
        }
        if (floor_db >= 0.0f)
        {
            return decibels >= 0.0f ? 1.0f : 0.0f;
        }
        return std::clamp((decibels - floor_db) / -floor_db, 0.0f, 1.0f);
    }
} // namespace ui
