/**************************************************************************/
/* track_headers.hpp                                                      */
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
 * @file track_headers.hpp
 * @brief Declares the headers left of the lanes.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "arrangement_desk.hpp"
#include "clip_lanes.hpp"
#include "freeze_desk.hpp"
#include "track_list.hpp"
#include "ui/canvas.hpp"
#include "ui/command.hpp"
#include "ui/falling_level.hpp"
#include "ui/geometry.hpp"
#include "ui/lane_layout.hpp"

namespace ui
{
    /// @brief Draws the header of each lane: its number, its name, its switches, its balance, its
    /// level and its meter, and in a lane that is high enough the ways to its rig.
    class TrackHeaders
    {
        public:
            /// @brief Holds what a header shows and changes.
            struct Surroundings
            {
                    TrackList& tracks;         ///< Holds the tracks and their strips.
                    ClipLanes& lanes;          ///< Holds the lanes' names and colours.
                    const FreezeDesk& freezer; ///< Knows which tracks are frozen.
            };

            /// @brief Holds how many takes a lane holds and whether it shows them.
            struct Takes
            {
                    std::uint32_t count = 1; ///< Counts the rows its clips lie on.
                    bool is_open = false;    ///< Marks them as shown.
            };

            /// @brief Holds what a header was asked for. Its track is then the selected one.
            struct Answer
            {
                    std::optional<Command> command; ///< Holds what a button asked for.
                    bool wants_menu = false;        ///< Marks the track's menu as asked for.
            };

            /// @brief Holds the least height of a header that shows the ways to its rig.
            static constexpr float K_WITH_RIG = 98.0f;

            /// @brief Draws one track's header. A double click on it asks for the track's window,
            /// the right button for its menu.
            /// @param rect Holds the header without the rows of takes under it.
            /// @param peak The track's peak, linear.
            Answer draw(const Canvas& canvas, const Rect& rect, const Surroundings& around,
                      std::size_t track, float peak, const Takes& takes);

            /// @brief Draws the names of a lane's takes; a click has one of them heard throughout.
            /// @param width The headers' width.
            static void draw_takes(const Canvas& canvas, float width, const LaneRow& row,
                                   ArrangementDesk& clips, std::size_t track);

        private:
            /// @brief Draws the switches, the balance and the level in one row.
            static void draw_strip(const Canvas& canvas, const Rect& rect,
                                   const Surroundings& around, std::size_t track);

            /// @brief Counts the characters a name holds, the terminator included.
            static constexpr std::size_t K_NAME_CAPACITY = 64;

            std::array<std::array<char, K_NAME_CAPACITY>, TrackList::K_MAX_TRACKS> names_{};
            std::array<FallingLevel, TrackList::K_MAX_TRACKS> levels_{};
    };
} // namespace ui
