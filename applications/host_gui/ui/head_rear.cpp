/**************************************************************************/
/* head_rear.cpp                                                          */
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
 * @file head_rear.cpp
 * @brief Implements the builder of an amplifier head's rear panel.
 * @author Mustafa Garip
 */

#include "ui/head_rear.hpp"

#include <utility>

namespace ui
{
    namespace
    {
        /// @brief Holds the plate's upper edge from the head's foot.
        constexpr float K_PLATE_FROM_FOOT = 168.0f;

        /// @brief Holds the height of a control's centre on the plate and of its caption.
        constexpr float K_CENTRE = 66.0f, K_CAPTION = 126.0f;

        /// @brief Holds the radius of the host's two knobs and their places.
        constexpr float K_LEVEL_RADIUS = 30.0f, K_TRIM_X = 120.0f, K_LEVEL_X = 880.0f;

        /// @brief Holds the height of the captions.
        constexpr float K_CAPTION_SIZE = 19.0f;
    } // namespace

    HeadRear::HeadRear(const PanelDescriptor& front)
    {
        panel_.descriptor_id = front.descriptor_id;
        panel_.shape = PanelShape::Back;
        panel_.size = front.size;
        panel_.plate_y = front.size.y - K_PLATE_FROM_FOOT;
        panel_.skin = front.skin;
        panel_.caption_size = K_CAPTION_SIZE;
    }

    void HeadRear::place(ControlPlacement control, float x)
    {
        control.centre = {x, panel_.plate_y + K_CENTRE};
        control.caption_y = panel_.plate_y + K_CAPTION;
        panel_.controls.push_back(std::move(control));
    }

    PanelDescriptor HeadRear::finish() const
    {
        HeadRear whole = *this;
        whole.place({"input_trim", ControlKind::Knob, {}, K_LEVEL_RADIUS, "Trim"}, K_TRIM_X);
        whole.place({"output", ControlKind::Knob, {}, K_LEVEL_RADIUS, "Level"}, K_LEVEL_X);
        return whole.panel_;
    }
} // namespace ui
