/**************************************************************************/
/* theme.hpp                                                              */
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
 * @file theme.hpp
 * @brief Declares the two looks of the GUI and the colors each draws with.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/LOOK.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <imgui.h>

#include "ui/gear_lighting.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Names the looks a person can choose.
    enum class ThemeKind : std::uint8_t
    {
        Dark,  /**< Slate dark surfaces with the #f0a500 brand accent. */
        Light  /**< Slate light surfaces with the #f0a500 brand accent. */
    };

    /// @brief Counts the looks.
    inline constexpr std::size_t K_THEME_COUNT = 2;

    /// @brief Holds every color the GUI draws with, by role.
    struct Palette
    {
            const char* name;     ///< Holds the look's name on screen.
            Color background;     ///< Holds the window behind everything.
            Color bar;            ///< Holds the top, bottom and gear bars.
            Color panel;          ///< Holds side panes and popups.
            Color well;           ///< Holds sunken fields: text, lists, meters.
            Color edge;           ///< Holds hairlines and frames.
            Color button;         ///< Holds a button at rest.
            Color ink;            ///< Holds text and icons.
            Color dim;            ///< Holds secondary text.
            Color accent;         ///< Holds selection and whatever is switched on.
            Color first_cable;    ///< Holds the first path's cable.
            Color other_cable;    ///< Holds a second or third path's cable.
            Color direct_cable;   ///< Holds the direct path's cable.
            Color stage_light;    ///< Holds the floor the gear stands on, near the light.
            Color stage_dark;     ///< Holds the floor away from it.
            Color meter;          ///< Holds a level in range.
            Color meter_hot;      ///< Holds a level at full scale.
            Color notice;         ///< Holds a line that says something needs attention.
            Color refusal;        ///< Holds a line that says something was refused.
    };

    /// @brief Reads the active look.
    ThemeKind theme() noexcept;

    /// @brief Reads one look's colors.
    const Palette& palette_of(ThemeKind kind) noexcept;

    /// @brief Reads the active look's colors.
    const Palette& palette() noexcept;

    /// @brief Returns the light and shadow casts derived from the active look.
    ThemeLight theme_light() noexcept;

    /// @brief Makes a look the active one; apply_theme() carries it into ImGui.
    void set_theme(ThemeKind kind) noexcept;

    /// @brief Writes the active look and its spacing into ImGui's style.
    /// @param scale How many pixels one design unit takes.
    void apply_theme(float scale);

    /// @brief Converts a color to the packed form ImDrawList takes.
    ImU32 to_imu32(Color color) noexcept;

    /// @brief Converts a color to an ImVec4, for ImGui style slots.
    ImVec4 to_imvec4(Color color) noexcept;
} // namespace ui
