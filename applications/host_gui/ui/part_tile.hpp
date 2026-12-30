/**************************************************************************/
/* part_tile.hpp                                                          */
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
 * @file part_tile.hpp
 * @brief Declares the control of one part inside a piece of gear.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>
#include <string>

#include <SushiDSP/foundation/core/gear_modification.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Holds the size of a part's tile, in design units.
    inline constexpr Vec2 K_PART_TILE{190.0f, 46.0f};

    /// @brief Writes a part's value the way a drawing does: "100k", "4.7 nF", "360 V".
    /// @param value The value over the drawing's, or the place of a choice.
    std::string part_text(const SushiDSP::Part& part, float value);

    /// @brief Reads a value typed the way part_text() writes it: "47k", "4n7", "22 uF".
    /// @return The value over the drawing's, held inside the part's range; nullopt when the text is
    /// no number or the part is a choice.
    std::optional<float> typed_part(const SushiDSP::Part& part, const std::string& text);

    /// @brief Draws a part with its name and value, from the canvas's origin, and lets the pointer
    /// change it: a knob for a value, a menu for a choice. A double click on the knob puts the
    /// drawing's back; one on the number types another.
    /// @param values Holds the parts that differ; a part back at the drawing's value leaves it.
    /// @return True on the frames the value changed.
    bool part_tile(const Canvas& canvas, const SushiDSP::Part& part, SushiDSP::PartValues& values);
} // namespace ui
