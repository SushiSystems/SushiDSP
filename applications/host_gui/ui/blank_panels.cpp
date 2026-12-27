/**************************************************************************/
/* blank_panels.cpp                                                       */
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
 * @file blank_panels.cpp
 * @brief Implements the fronts of the gear people write from nothing.
 * @author Mustafa Garip
 */

#include "ui/blank_panels.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>

#include <SushiDSP/nodes/blank_gear/blank_amplifier.hpp>
#include <SushiDSP/nodes/blank_gear/blank_gear.hpp>
#include <SushiDSP/nodes/blank_gear/blank_pedal.hpp>

#include "ui/head_front.hpp"
#include "ui/panel_rows.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the look of gear that is nobody's yet: bare metal and white letters.
        constexpr PanelSkin K_SKIN{rgba(52, 54, 58),    rgba(36, 38, 42), rgba(150, 154, 160),
                                   rgba(104, 108, 114), rgba(18, 20, 24), rgba(238, 240, 243)};

        /// @brief Holds a grid of knobs.
        struct KnobGrid
        {
                Rect area;           ///< Holds where the cells stand.
                std::size_t columns; ///< Counts the cells of a row.
                float radius;        ///< Holds a knob's radius.
                float caption;       ///< Holds the height of the captions.
        };

        /// @brief Returns the id of a knob, the same on the pedal and the head.
        const char* knob_id(std::size_t knob)
        {
            return SushiDSP::blank_pedal_descriptor().parameters[knob].id;
        }

        /// @brief Places a knob for each caption, each cell holding the knob over its word.
        std::vector<ControlPlacement> placed(const KnobGrid& grid,
                                             const std::vector<std::string>& captions)
        {
            // A knob's marks reach a third of its radius past it.
            constexpr float K_MARKED = 1.33f;
            const std::size_t rows =
                std::max<std::size_t>(1, (captions.size() + grid.columns - 1) / grid.columns);
            const float width = grid.area.w / static_cast<float>(grid.columns);
            const float height = grid.area.h / static_cast<float>(rows);
            std::vector<ControlPlacement> controls;
            for (std::size_t knob = 0; knob < captions.size(); ++knob)
            {
                const float column = static_cast<float>(knob % grid.columns) + 0.5f;
                const float row = static_cast<float>(knob / grid.columns) + 0.5f;
                const Vec2 centre{grid.area.x + width * column,
                                  grid.area.y + height * row - 0.5f * grid.caption};
                controls.push_back({knob_id(knob), ControlKind::Knob, centre, grid.radius,
                                    captions[knob],
                                    centre.y + K_MARKED * grid.radius + 0.55f * grid.caption});
            }
            return controls;
        }

        /// @brief Holds how a pedal lays out up to a number of knobs.
        struct PedalLayout
        {
                std::size_t most;    ///< Holds the most knobs it takes.
                std::size_t columns; ///< Counts the knobs of a row.
                float radius;        ///< Holds a knob's radius.
                float caption;       ///< Holds the height of the captions.
        };

        /// @brief Holds the pedal's layouts, from few knobs to all of them.
        constexpr PedalLayout K_PEDAL_LAYOUTS[] = {
            {2, 2, 24.0f, K_PEDAL_CAPTION}, {4, 2, 18.0f, K_PEDAL_CAPTION},
            {6, 3, 17.0f, K_PEDAL_CAPTION}, {8, 4, 15.0f, 12.0f},
            {12, 4, 10.5f, 10.0f},          {SushiDSP::BlankGear::K_KNOB_COUNT, 4, 8.0f, 9.0f}};

        /// @brief Builds the pedal.
        PanelDescriptor pedal(const std::vector<std::string>& captions)
        {
            const PedalLayout& layout =
                *std::find_if(std::begin(K_PEDAL_LAYOUTS), std::end(K_PEDAL_LAYOUTS) - 1,
                              [&captions](const PedalLayout& candidate)
                              {
                                  return captions.size() <= candidate.most;
                              });
            PanelDescriptor panel{SushiDSP::blank_pedal_descriptor().id,
                                  PanelShape::Pedal,
                                  K_PEDAL_SIZE,
                                  0.0f,
                                  K_SKIN,
                                  {}};
            panel.caption_size = layout.caption;
            panel.controls = placed(
                {{16.0f, 40.0f, 188.0f, 126.0f}, layout.columns, layout.radius, layout.caption},
                captions);
            return panel;
        }

        /// @brief Builds the head: one row of knobs, or two when there are more than eight.
        PanelDescriptor head(const std::vector<std::string>& captions)
        {
            constexpr std::size_t K_ROW = 8;
            const bool is_tall = captions.size() > K_ROW;
            const float height = is_tall ? 168.0f : 100.0f;
            const float caption = is_tall ? 13.0f : 17.0f;
            HeadFront front(SushiDSP::blank_amplifier_descriptor().id, K_SKIN, height, caption);
            front.place_power(ControlKind::Rocker, {92.0f, 0.5f * height - 6.0f}, 50.0f);
            const KnobGrid grid{{150.0f, 4.0f, 780.0f, height - 8.0f},
                                std::clamp<std::size_t>(captions.size(), 1, K_ROW),
                                is_tall ? 21.0f : 24.0f,
                                caption};
            for (const ControlPlacement& control : placed(grid, captions))
            {
                front.place(control);
            }
            return front.bare();
        }
    } // namespace

    bool is_blank_gear(const std::string& product)
    {
        return product == SushiDSP::blank_pedal_descriptor().id ||
               product == SushiDSP::blank_amplifier_descriptor().id;
    }

    PanelDescriptor blank_panel(const std::string& product,
                                const std::vector<std::string>& captions)
    {
        return product == SushiDSP::blank_pedal_descriptor().id ? pedal(captions) : head(captions);
    }

    std::vector<PanelDescriptor> blank_panels()
    {
        std::vector<std::string> numbers;
        for (std::size_t knob = 0; knob < SushiDSP::BlankGear::K_KNOB_COUNT; ++knob)
        {
            numbers.push_back(std::to_string(knob + 1));
        }
        return {blank_panel(SushiDSP::blank_pedal_descriptor().id, numbers),
                blank_panel(SushiDSP::blank_amplifier_descriptor().id, numbers)};
    }
} // namespace ui
