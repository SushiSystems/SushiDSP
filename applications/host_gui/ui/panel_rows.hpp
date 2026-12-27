/**************************************************************************/
/* panel_rows.hpp                                                         */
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
 * @file panel_rows.hpp
 * @brief Declares how a front panel is laid out in rows of controls.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <initializer_list>
#include <vector>

#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Holds the size of a pedal's front.
    inline constexpr Vec2 K_PEDAL_SIZE{220.0f, 360.0f};

    /// @brief Holds the height of a pedal's captions.
    inline constexpr float K_PEDAL_CAPTION = 14.5f;

    /// @brief Holds the width every head and rack unit is drawn at.
    inline constexpr float K_WIDE_FRONT = 1000.0f;

    /// @brief Names one control of a row.
    struct RowControl
    {
            const char* param_id;                 ///< Holds the parameter.
            const char* caption;                  ///< Holds the word under it.
            float size;                           ///< Holds its size, as its kind reads it.
            ControlKind kind = ControlKind::Knob; ///< Holds what it is drawn as.
    };

    /// @brief Holds a row's place: equal steps between two ends, one height, one caption line.
    struct Row
    {
            float from;      ///< Holds the first control's centre.
            float to;        ///< Holds the last control's centre.
            float y;         ///< Holds every control's centre.
            float caption_y; ///< Holds every caption's height.
    };

    /// @brief Places controls at equal steps along a row.
    void place_row(std::vector<ControlPlacement>& controls, const Row& row,
                   std::initializer_list<RowControl> entries);
} // namespace ui
