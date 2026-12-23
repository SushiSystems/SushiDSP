/**************************************************************************/
/* mixer_view.hpp                                                         */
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
 * @file mixer_view.hpp
 * @brief Declares the mixer of the whole slots.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <map>

#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "mixer_desk.hpp"
#include "slot_settings.hpp"
#include "ui/canvas.hpp"
#include "ui/falling_level.hpp"
#include "ui/geometry.hpp"
#include "ui/page.hpp"

namespace ui
{
    /// @brief Draws a strip for every cabinet, microphone and room, the direct path and the
    /// master, each with its fader, its meter, its place in the picture, its power, mute, solo and
    /// polarity.
    class MixerView
    {
        public:
            /// @brief Builds the view.
            /// @param catalogue Tells the range of each control; it outlives the view.
            explicit MixerView(const SushiDSP::NodeCatalogue& catalogue =
                                   SushiDSP::registry_node_catalogue());

            /// @brief Draws the view and carries out its edits.
            /// @param size The view's size, the bar under it included.
            /// @param page The page on show; the bar's button turns back to the gear.
            void draw(const Canvas& canvas, Vec2 size, SlotSettings& slots, MixerDesk& desk,
                      Page& page);

        private:
            const SushiDSP::NodeCatalogue& catalogue_;

            /// @brief Holds the level each strip's meter shows, by the strip's slot.
            std::map<SlotId, FallingLevel> levels_;
    };
} // namespace ui
