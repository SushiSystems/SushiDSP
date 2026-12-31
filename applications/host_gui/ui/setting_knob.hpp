/**************************************************************************/
/* setting_knob.hpp                                                       */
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
 * @file setting_knob.hpp
 * @brief Defines the knob that turns one number of a recipe.
 * @author Mustafa Garip
 */

#pragma once

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/number_entry.hpp"
#include "ui/number_text.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    /// @brief Holds the radius of a recipe's knob, in design units.
    inline constexpr float K_SETTING_KNOB_RADIUS = 12.0f;

    /// @brief Holds how far under a knob's middle its value is written.
    inline constexpr float K_SETTING_VALUE_DROP = 21.0f;

    /// @brief Ties a knob to a setting of its owner.
    template <typename Owner> struct SettingKnob
    {
            SushiDSP::ParameterDescriptor param; ///< Describes the knob.
            float Owner::* setting;              ///< Holds what it turns.
            bool cuts; ///< Marks a setting that is 0, shown as "off", while the knob is at rest.
    };

    /// @brief Draws a knob with its value under it and turns the setting it is tied to.
    /// @return True on the frames the setting changed.
    template <typename Owner>
    bool turn_setting(const Canvas& canvas, Vec2 centre, const SettingKnob<Owner>& tied,
                      Owner& owner)
    {
        float& setting = owner.*tied.setting;
        float value = tied.cuts && setting <= 0.0f ? tied.param.default_value : setting;
        const bool open = tied.cuts && value == tied.param.default_value;
        ImGui::PushID(tied.param.id);
        bool changed = value_reading(canvas, "number", {centre.x, centre.y + K_SETTING_VALUE_DROP},
                                     open ? "off" : value_text(tied.param, value),
                                     {FontFace::Condensed, 12.0f, palette().dim, Align::Centre},
                                     tied.param, value);
        // The knob comes last, for the caller asks whether the last item is hovered.
        changed = knob(canvas, "knob", centre, K_SETTING_KNOB_RADIUS, panel_knob_skin(), tied.param,
                       value) ||
                  changed;
        ImGui::PopID();
        if (changed)
        {
            setting = tied.cuts && value == tied.param.default_value ? 0.0f : value;
        }
        return changed;
    }
} // namespace ui
