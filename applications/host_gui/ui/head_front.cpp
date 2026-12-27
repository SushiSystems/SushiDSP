/**************************************************************************/
/* head_front.cpp                                                         */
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
 * @file head_front.cpp
 * @brief Implements the builder of an amplifier head's front.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/head_front.hpp"

#include <algorithm>
#include <utility>

#include "ui/panel_rows.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the band's height, its distance from the front above it, and the plate's
        /// rim under it.
        constexpr float K_BAND_HEIGHT = 62.0f, K_BAND_GAP = 6.0f, K_BAND_FOOT = 6.0f;

        /// @brief Holds the box's edge under the plate.
        constexpr float K_BOX_FOOT = 12.0f;

        /// @brief Holds the least room for the cloth with the name, and the least height of a head.
        constexpr float K_LEAST_PLATE_Y = 150.0f, K_LEAST_HEIGHT = 430.0f;

        /// @brief Holds the height of a control's centre on the band and of its caption.
        constexpr float K_BAND_CENTRE = 23.0f, K_BAND_CAPTION = 51.0f;

        /// @brief Holds the radius of the host's two knobs and their places.
        constexpr float K_LEVEL_RADIUS = 13.0f, K_TRIM_X = 88.0f, K_OUTPUT_X = 912.0f;

        /// @brief Returns the height of a head with a front panel of a height.
        float head_height(float front_height)
        {
            const float plate = front_height + K_BAND_GAP + K_BAND_HEIGHT + K_BAND_FOOT;
            return std::max(K_LEAST_HEIGHT, K_LEAST_PLATE_Y + plate + K_BOX_FOOT);
        }
    } // namespace

    HeadFront::HeadFront(const char* descriptor_id, const PanelSkin& skin, float front_height,
                         float caption_size)
    {
        const float height = head_height(front_height);
        band_y_ = height - K_BOX_FOOT - K_BAND_FOOT - K_BAND_HEIGHT;
        panel_.descriptor_id = descriptor_id;
        panel_.shape = PanelShape::Head;
        panel_.size = {K_WIDE_FRONT, height};
        panel_.plate_y = band_y_ - K_BAND_GAP - front_height;
        panel_.skin = skin;
        panel_.caption_size = caption_size;
        panel_.marks.push_back(
            {MarkKind::Band, {46.0f, band_y_, K_WIDE_FRONT - 92.0f, K_BAND_HEIGHT}, ""});
    }

    void HeadFront::place(ControlPlacement control)
    {
        control.centre.y += panel_.plate_y;
        control.caption_y =
            control.caption_y == 0.0f ? caption_under(control) : control.caption_y + panel_.plate_y;
        panel_.controls.push_back(std::move(control));
    }

    void HeadFront::place_power(ControlKind kind, Vec2 centre, float size)
    {
        panel_.power.kind = kind;
        panel_.power.centre = {centre.x, centre.y + panel_.plate_y};
        panel_.power.size = size;
        panel_.power.caption = "Power";
        panel_.power.caption_y = caption_under(panel_.power);
    }

    void HeadFront::place_rear(ControlPlacement control, float x)
    {
        control.centre = {x, band_y_ + K_BAND_CENTRE};
        control.caption_y = band_y_ + K_BAND_CAPTION;
        panel_.controls.push_back(std::move(control));
        has_rear_ = true;
    }

    void HeadFront::mark(MarkKind kind, Rect area, const std::string& word)
    {
        area.y += panel_.plate_y;
        panel_.marks.push_back({kind, area, word});
    }

    void HeadFront::write(Vec2 centre, const std::string& word)
    {
        mark(MarkKind::Word, {centre.x, centre.y, 0.0f, 0.0f}, word);
    }

    PanelDescriptor HeadFront::finish() const
    {
        PanelDescriptor panel = panel_;
        const float y = band_y_ + K_BAND_CENTRE, caption_y = band_y_ + K_BAND_CAPTION;
        panel.controls.push_back(
            {"input_trim", ControlKind::Knob, {K_TRIM_X, y}, K_LEVEL_RADIUS, "Trim", caption_y});
        panel.controls.push_back(
            {"output", ControlKind::Knob, {K_OUTPUT_X, y}, K_LEVEL_RADIUS, "Level", caption_y});
        if (has_rear_)
        {
            panel.marks.push_back({MarkKind::Bar,
                                   {146.0f, band_y_ + 0.5f * K_BAND_HEIGHT - 9.0f, 52.0f, 18.0f},
                                   "Rear"});
        }
        return panel;
    }

    const PanelDescriptor& HeadFront::bare() const noexcept
    {
        return panel_;
    }

    float HeadFront::caption_under(const ControlPlacement& control) const
    {
        // A knob's marks reach a third of its radius past it.
        const bool marked =
            control.kind == ControlKind::Knob || control.kind == ControlKind::Selector;
        const float below = marked ? 1.33f * control.size : 0.5f * control_extent(control).y + 3.0f;
        return control.centre.y + below + 0.62f * panel_.caption_size;
    }
} // namespace ui
