/**************************************************************************/
/* track_window.hpp                                                       */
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
 * @file track_window.hpp
 * @brief Declares the window with the whole strip of the selected track.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>

#include "clip_lanes.hpp"
#include "freeze_desk.hpp"
#include "track_list.hpp"
#include "ui/canvas.hpp"
#include "ui/command.hpp"
#include "ui/falling_level.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Draws the strip of the selected track in a window: its rig and its freezing, a large
    /// knob for the balance and a long fader. Its header holds the same controls in small.
    class TrackWindow
    {
        public:
            /// @brief Holds the window's size without its title, in design units.
            static constexpr Vec2 K_SIZE{236.0f, 440.0f};

            /// @brief Holds what the window shows and changes.
            struct Surroundings
            {
                    TrackList& tracks;         ///< Holds the tracks and their strips.
                    ClipLanes& lanes;          ///< Holds the lanes' names and the armed one.
                    const FreezeDesk& freezer; ///< Knows which tracks are frozen.
            };

            /// @brief Draws the window.
            /// @param page The canvas of the page the window floats over.
            /// @param corner Where on the page it opens.
            /// @param peak The selected track's peak, linear.
            /// @param is_open Set to false when it is closed.
            /// @return The command a button asked for this frame, for the selected track.
            std::optional<Command> draw(const Canvas& page, Vec2 corner, const Surroundings& around,
                                        float peak, bool& is_open);

        private:
            /// @brief Draws the balance, the fader and the switches.
            void draw_strip(const Canvas& canvas, const Rect& rect, const Surroundings& around,
                            std::size_t track, float peak);

            FallingLevel level_;
    };
} // namespace ui
