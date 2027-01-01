/**************************************************************************/
/* panel_library.cpp                                                      */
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
 * @file panel_library.cpp
 * @brief Implements the table of product panels and the panel built from a node's parameters.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/panel_library.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>

#include "ui/amplifier_panels.hpp"
#include "ui/blank_panels.hpp"
#include "ui/effect_panels.hpp"
#include "ui/enum_table.hpp"
#include "ui/panel_rows.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the height a rack unit gives one row of controls.
        constexpr float K_RACK_ROW = 130.0f;

        /// @brief Counts the controls in one row of a rack unit.
        constexpr std::size_t K_RACK_COLUMNS = 10;

        /// @brief Counts the most parameters a pedal shows.
        constexpr std::size_t K_PEDAL_CONTROLS = 6;

        /// @brief Returns the kind of control a parameter gets on a panel built for it.
        ControlKind control_for(SushiDSP::ParamKind kind)
        {
            switch (kind)
            {
            case SushiDSP::ParamKind::Boolean:
                return ControlKind::Rocker;
            case SushiDSP::ParamKind::Choice:
                return ControlKind::Selector;
            default:
                return ControlKind::Knob;
            }
        }

        /// @brief Returns the extent of a round control, whose size is its radius.
        Vec2 round_extent(const ControlPlacement& control) noexcept
        {
            return {2.0f * control.size, 2.0f * control.size};
        }

        /// @brief Returns how far a control reaches with a little air under it.
        float plain_reach(const ControlPlacement& control) noexcept
        {
            return 0.5f * control_extent(control).y + 3.0f;
        }

        /// @brief Returns how far a knob's marks reach: a third of its radius past it.
        float knob_reach(const ControlPlacement& control) noexcept
        {
            return 1.33f * control.size;
        }

        /// @brief Holds the measures of one kind of control.
        struct ControlMeasure
        {
                ControlKind kind;                                         ///< Names the kind.
                Vec2 (*extent)(const ControlPlacement& control) noexcept; ///< Gives its size.
                float (*reach)(const ControlPlacement& control) noexcept; ///< Gives its reach.
        };

        /// @brief Lists the measures in ControlKind order.
        constexpr ControlMeasure K_MEASURES[] = {
            {ControlKind::Knob, round_extent, knob_reach},
            {ControlKind::Selector, round_extent, knob_reach},
            {ControlKind::Rocker,
             [](const ControlPlacement& control) noexcept
             {
                 return Vec2{0.64f * control.size, control.size};
             },
             plain_reach},
            {ControlKind::Fader,
             [](const ControlPlacement& control) noexcept
             {
                 return Vec2{26.0f, control.size};
             },
             plain_reach},
            {ControlKind::Toggle,
             [](const ControlPlacement& control) noexcept
             {
                 constexpr float K_LEVER_WIDTH = 16.0f;
                 return control.way == StepWay::Left ? Vec2{control.size, K_LEVER_WIDTH}
                                                     : Vec2{K_LEVER_WIDTH, control.size};
             },
             plain_reach},
            {ControlKind::Button,
             [](const ControlPlacement& control) noexcept
             {
                 return Vec2{control.size, control.size};
             },
             plain_reach},
            {ControlKind::Jack, round_extent, plain_reach},
            {ControlKind::Lamp, round_extent, plain_reach},
            {ControlKind::Pull,
             [](const ControlPlacement& control) noexcept
             {
                 return Vec2{66.0f, control.size};
             },
             plain_reach},
        };

        static_assert(is_in_enum_order(K_MEASURES, &ControlMeasure::kind) &&
                          std::size(K_MEASURES) == K_CONTROL_KIND_COUNT,
                      "every kind of control has one row, in the enum's order");

        /// @brief Returns both sides of every amplifier, built once.
        const std::vector<HeadPanels>& heads()
        {
            static const std::vector<HeadPanels> K_HEADS = amplifier_panels();
            return K_HEADS;
        }
    } // namespace

    Vec2 control_extent(const ControlPlacement& control) noexcept
    {
        return K_MEASURES[static_cast<std::size_t>(control.kind)].extent(control);
    }

    float control_reach(const ControlPlacement& control) noexcept
    {
        return K_MEASURES[static_cast<std::size_t>(control.kind)].reach(control);
    }

    const std::vector<PanelDescriptor>& panel_table()
    {
        static const std::vector<PanelDescriptor> K_TABLE = []
        {
            std::vector<PanelDescriptor> table;
            for (const HeadPanels& head : heads())
            {
                table.push_back(head.front);
            }
            const std::vector<PanelDescriptor> effects = effect_panels();
            table.insert(table.end(), effects.begin(), effects.end());
            const std::vector<PanelDescriptor> blanks = blank_panels();
            table.insert(table.end(), blanks.begin(), blanks.end());
            return table;
        }();
        return K_TABLE;
    }

    const PanelDescriptor* panel_for(const std::string& descriptor_id)
    {
        for (const PanelDescriptor& panel : panel_table())
        {
            if (descriptor_id == panel.descriptor_id)
            {
                return &panel;
            }
        }
        return nullptr;
    }

    const PanelDescriptor* rear_panel_for(const std::string& descriptor_id)
    {
        for (const HeadPanels& head : heads())
        {
            if (descriptor_id == head.rear.descriptor_id)
            {
                return &head.rear;
            }
        }
        return nullptr;
    }

    PanelDescriptor auto_panel(const SushiDSP::NodeDescriptor& node)
    {
        const std::size_t count = node.parameter_count;
        const bool is_pedal = count <= K_PEDAL_CONTROLS;
        const std::size_t columns = !is_pedal ? K_RACK_COLUMNS : count <= 4 ? 2 : 3;
        const std::size_t rows = std::max<std::size_t>(1, (count + columns - 1) / columns);
        PanelDescriptor panel;
        panel.descriptor_id = node.id;
        panel.shape = is_pedal ? PanelShape::Pedal : PanelShape::Rack;
        panel.size = is_pedal ? K_PEDAL_SIZE
                              : Vec2{K_WIDE_FRONT, K_RACK_ROW * static_cast<float>(rows) + 20.0f};
        panel.caption_size = is_pedal ? K_PEDAL_CAPTION : panel.caption_size;
        panel.skin = {rgba(66, 66, 70), rgba(66, 66, 70),    rgba(98, 98, 104),
                      rgba(52, 52, 56), rgba(240, 240, 242), rgba(240, 240, 242)};
        const float step = (is_pedal ? 188.0f : 860.0f) / static_cast<float>(columns);
        const float left = is_pedal ? 16.0f : 110.0f;
        const float radius = !is_pedal ? 26.0f : columns == 2 ? 21.0f : 17.0f;
        for (std::size_t index = 0; index < count; ++index)
        {
            const SushiDSP::ParameterDescriptor& param = node.parameters[index];
            const ControlKind kind = control_for(param.kind);
            const float x = left + step * (static_cast<float>(index % columns) + 0.5f);
            const float row = static_cast<float>(index / columns);
            const float y = is_pedal ? 52.0f + 69.0f * row : 62.0f + K_RACK_ROW * row;
            const float below = is_pedal ? 33.0f : 52.0f;
            panel.controls.push_back({param.id,
                                      kind,
                                      {x, y},
                                      kind == ControlKind::Rocker ? 1.6f * radius : radius,
                                      param.label,
                                      y + below});
        }
        return panel;
    }
} // namespace ui
