/**************************************************************************/
/* arrangement_view.hpp                                                   */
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
 * @file arrangement_view.hpp
 * @brief Declares the tracks on their timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <imgui.h>

#include "audio_import_queue.hpp"
#include "track_list.hpp"
#include "ui/canvas.hpp"
#include "ui/clip_window.hpp"
#include "ui/command.hpp"
#include "ui/geometry.hpp"
#include "ui/lane_canvas.hpp"
#include "ui/lane_layout.hpp"
#include "ui/master_panel.hpp"
#include "ui/ruler.hpp"
#include "ui/track_headers.hpp"
#include "ui/track_window.hpp"
#include "ui/tracks_commands.hpp"
#include "ui/tracks_desks.hpp"
#include "ui/tracks_menus.hpp"

namespace ui
{
    /// @brief Lays the tracks page out: the menus on top, the master strip on the left, then the
    /// headers beside their lanes and the ruler over them.
    /// @see applications/host_gui/ui/README.md, "The tracks page"
    class ArrangementView
    {
        public:
            /// @brief Draws the page from the canvas's origin and carries out its edits.
            /// @param imports Decodes the files that only a decoder reads.
            void draw(const Canvas& canvas, Vec2 size, const TracksDesks& desks,
                      SushiDSP::host::AudioImportQueue& imports);

            /// @brief Takes a file dropped at a position of the screen: puts it on the lane there
            /// as a clip, or queues it for decoding.
            /// @return Why it was refused, or "".
            std::string take_file(const TracksDesks& desks,
                                  SushiDSP::host::AudioImportQueue& imports,
                                  const std::string& path, ImVec2 screen);

            /// @brief Carries out what a key asks for.
            void carry_out(Command command, const TracksDesks& desks);

        private:
            /// @brief Holds the peak of every track, read once a frame.
            using Peaks = std::array<float, TrackList::K_MAX_TRACKS>;

            /// @brief Holds where the lanes were drawn last, to find the one under a point.
            struct Drawn
            {
                    ImVec2 corner{0.0f, 0.0f};  ///< Holds the lanes' top-left corner on the screen.
                    Vec2 size{};                ///< Holds the size of what is in view.
                    float scale = 1.0f;         ///< Holds how many pixels a unit takes.
                    std::vector<LaneRow> rows;  ///< Holds the lanes.
            };

            /// @brief Works out where the lanes stand in a height and keeps them in view.
            void lay_out(const TracksDesks& desks, float height);

            /// @brief Draws the headers and the button that adds a track.
            void draw_headers(const Canvas& canvas, const Rect& rect, const TracksDesks& desks,
                              const Peaks& peaks);

            /// @brief Draws the ruler, the lanes, the playhead and the scroll bar.
            void draw_timeline(const Canvas& canvas, const Rect& rect, const TracksDesks& desks,
                               SushiDSP::host::AudioImportQueue& imports);

            /// @brief Zooms and scrolls with the wheel and the middle button over a rectangle.
            void work_wheel(const Canvas& canvas, const Rect& rect);

            /// @brief Draws the menus the right button opens over the headers and the lanes.
            void draw_menus(const TracksDesks& desks);

            /// @brief Draws the windows of the selected track and of the selected clips while they
            /// are open.
            void draw_windows(const Canvas& canvas, const TracksDesks& desks, const Peaks& peaks);

            /// @brief Draws the question before a track with clips is removed.
            void draw_removal(const TracksDesks& desks);

            /// @brief Returns a frame laid against the grid while clips are.
            std::uint64_t on_the_grid(const TracksDesks& desks, std::uint64_t frame) const;

            /// @brief Puts a file on a lane, laid against the grid, or queues it for decoding.
            /// @return Why it was refused, or "".
            std::string place_file(const TracksDesks& desks,
                                   SushiDSP::host::AudioImportQueue& imports,
                                   const std::string& path, const LanePlace& place) const;

            TracksState state_;
            TrackHeaders headers_;
            TrackWindow track_window_;
            ClipWindow clip_window_;
            MasterPanel master_;
            LaneCanvas lanes_;
            Ruler ruler_;
            Drawn drawn_;
            float scrolled_down_ = 0.0f;

            /// @brief Holds the menu the right button asked for, until it is opened.
            std::optional<TracksMenu> wanted_menu_;

            /// @brief Holds the frame the menu of a lane was opened at.
            std::uint64_t menu_frame_ = 0;
    };
} // namespace ui
