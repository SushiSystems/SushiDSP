/**************************************************************************/
/* number_entry.hpp                                                       */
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
 * @file number_entry.hpp
 * @brief Declares the small field an exact number is typed into, and the numbers that open it.
 * @author Mustafa Garip
 * @see docs/design/GUI_UX_REDESIGN/LOOK.md
 */

#pragma once

#include <functional>
#include <string>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/number_text.hpp"

namespace ui
{
    /// @brief Holds what the field asks for.
    struct NumberQuestion
    {
            std::string label; ///< Names the number.
            std::string shown; ///< Holds how it reads now; the field starts with it.
            std::string range; ///< Says what may be typed.

            /// @brief Takes a typed text; returns false for one that is no number, which keeps the
            /// field open.
            std::function<bool(const std::string& text)> take;
    };

    /// @brief Opens the field on the frame it is asked for.
    /// @param id The field's id, unique within the window.
    /// @return True while it is open; ask_number() then draws it.
    bool number_is_asked(const char* id, bool opens);

    /// @brief Draws the open field at the pointer. Enter takes the number; Escape or a click
    /// elsewhere leaves it.
    /// @return True on the frame another number was taken.
    bool ask_number(const char* id, const NumberQuestion& question);

    /// @brief Draws the open field for a parameter's value.
    /// @return True on the frame the value changed.
    bool ask_value(const char* id, const SushiDSP::ParameterDescriptor& param, float& value,
                   const NumberForm& form = K_VALUE_FORM);

    /// @brief Writes a number that a double click opens the field for.
    /// @return True on the frame it was double clicked or clicked with the right button.
    bool number_label(const Canvas& canvas, const char* id, Vec2 at, const std::string& text,
                      const TextStyle& style);

    /// @brief Writes a parameter's value and lets a double click on it type another.
    /// @param text What stands there, for a reading that says more than the value.
    /// @return True on the frame the value changed.
    bool value_reading(const Canvas& canvas, const char* id, Vec2 at, const std::string& text,
                       const TextStyle& style, const SushiDSP::ParameterDescriptor& param,
                       float& value, const NumberForm& form = K_VALUE_FORM);
} // namespace ui
