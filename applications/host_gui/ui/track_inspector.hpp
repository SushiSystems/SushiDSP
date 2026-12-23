/**************************************************************************/
/* track_inspector.hpp                                                    */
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
 * @file track_inspector.hpp
 * @brief Declares the panel of the selected track and the selected clips.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "arrangement_desk.hpp"
#include "clip_lanes.hpp"
#include "freeze_desk.hpp"
#include "track_list.hpp"
#include "ui/canvas.hpp"
#include "ui/falling_level.hpp"
#include "ui/geometry.hpp"
#include "ui/lane_editor.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"

namespace ui
{
    /// @brief Draws the strip of the selected track with its rig and its freezing and, while clips
    /// are selected, their level and their fades.
    class TrackInspector
    {
        public:
            /// @brief Holds the panel's width, in design units.
            static constexpr float K_WIDTH = 204.0f;

            /// @brief Holds what the panel shows and changes.
            struct Surroundings
            {
                    TrackList& tracks;        ///< Holds the tracks and their strips.
                    ClipLanes& lanes;         ///< Holds the lanes' names and the armed one.
                    ArrangementDesk& desk;    ///< Holds the clips.
                    FreezeDesk& freezer;      ///< Freezes tracks.
                    const LaneEditor& editor; ///< Holds the selected clips.
                    double sample_rate;       ///< Holds the rate fades are counted at.
                    Notice& notice;           ///< Takes what was refused.
                    Page& page;               ///< Holds the page on show.
            };

            /// @brief Draws the panel from the canvas's origin.
            /// @param peak The selected track's peak, linear.
            /// @return The track that is asked to be removed, on the frame it is.
            std::optional<std::size_t> draw(const Canvas& canvas, Vec2 size,
                                            const Surroundings& around, float peak);

        private:
            /// @brief Holds a value of the clips while its slider is held.
            struct Held
            {
                    int row = -1;       ///< Holds the slider's row.
                    float value = 0.0f; ///< Holds where it stands.
            };

            /// @brief Draws the track's name, its rig and how its clips are played.
            static void draw_rig(const Canvas& canvas, const Surroundings& around,
                                 std::size_t track);

            /// @brief Draws the balance, the fader and the switches.
            void draw_strip(const Canvas& canvas, const Rect& rect, const Surroundings& around,
                            std::size_t track, float peak);

            /// @brief Draws the level and the fades of the selected clips.
            void draw_clips(const Canvas& canvas, const Rect& rect, const Surroundings& around);

            FallingLevel level_;
            Held held_;
    };
} // namespace ui
