/**************************************************************************/
/* lane_canvas.hpp                                                        */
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
 * @file lane_canvas.hpp
 * @brief Declares the lanes with their clips and what the pointer does there.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "arrangement_desk.hpp"
#include "clip_lanes.hpp"
#include "take_desk.hpp"
#include "tape_deck.hpp"
#include "track_list.hpp"
#include "ui/canvas.hpp"
#include "ui/clip_boxes.hpp"
#include "ui/clip_gesture.hpp"
#include "ui/geometry.hpp"
#include "ui/lane_editor.hpp"
#include "ui/lane_layout.hpp"
#include "ui/timeline_look.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    /// @brief Draws the lanes, their clips and the take being recorded. The pointer selects, moves,
    /// trims and fades clips, takes several in a box, and chooses which take is heard.
    /// @see applications/host_gui/ui/README.md, "The tracks page"
    class LaneCanvas
    {
        public:
            /// @brief Holds what the lanes show and change outside themselves.
            struct Surroundings
            {
                    TrackList& tracks;       ///< Holds the selected track.
                    const ClipLanes& lanes;  ///< Holds the lanes' colours.
                    ArrangementDesk& desk;   ///< Holds the clips.
                    TapeDeck& tape;          ///< Holds the time and the tempo.
                    const TakeDesk& takes;   ///< Holds the take being recorded.
                    LaneEditor& editor;      ///< Holds the selection.
            };

            /// @brief Holds a file a list was dragged from and where it was let go.
            struct DroppedFile
            {
                    std::string path; ///< Holds the file.
                    LanePlace place;  ///< Holds the place on the lanes.
            };

            /// @brief Names what the pointer asks the page for.
            enum class Wish : std::uint8_t
            {
                None,      ///< Nothing.
                ClipMenu,  ///< The menu of the selected clips.
                LaneMenu,  ///< The menu of the selected track's lane.
                ClipWindow ///< The window of the selected clips.
            };

            /// @brief Holds what the pointer did that the page carries out.
            struct Answer
            {
                    std::optional<DroppedFile> dropped; ///< Holds the file dropped on a lane.
                    Wish wish = Wish::None;             ///< Holds what is asked for.
                    std::uint64_t frame = 0;            ///< Holds the frame it is asked for at.
            };

            /// @brief Draws the lanes from the canvas's origin.
            /// @param rows Where each lane stands; one for each lane of the desk.
            Answer draw(const Canvas& canvas, Vec2 size, const std::vector<LaneRow>& rows,
                        const TimelineLook& look, const Surroundings& around);

        private:
            /// @brief Holds a drag from its press to its release.
            struct Drag
            {
                    Vec2 from{};                         ///< Holds the point it began at.
                    LanePlace place;                     ///< Holds that point on the lanes.
                    bool has_moved = false;              ///< Marks it as more than a click.
                    std::optional<ClipGesture> clip;     ///< Holds the clip it holds.
                    std::optional<std::uint32_t> take;   ///< Holds the row of takes it runs along.
                    ClipSelection kept;                  ///< Holds what a box adds to.
            };

            /// @brief Holds what the pointer is over.
            struct Target
            {
                    std::optional<std::uint64_t> clip;   ///< Holds the clip's id.
                    ClipGrip grip = ClipGrip::Body;      ///< Holds what of it.
                    std::optional<std::uint32_t> take;   ///< Holds the row of takes.
                    std::optional<std::size_t> lane;     ///< Holds the lane.
            };

            /// @brief Finds what lies under a point.
            static Target target_at(const Arrangement& arrangement,
                                    const std::vector<LaneRow>& rows, const TimelineScale& scale,
                                    Vec2 point);

            /// @brief Begins a drag and selects what it takes hold of.
            void take_hold(const Target& target, Vec2 point, const LanePlace& place,
                           const Surroundings& around);

            /// @brief Works out what a drag makes of the arrangement.
            /// @return Nullopt for a drag that changes nothing.
            std::optional<Arrangement> edited(const LanePlace& place, const TimelineLook& look,
                                              const Surroundings& around) const;

            /// @brief Selects the clips a box touches.
            void select_in_box(const Rect& box, const std::vector<LaneRow>& rows,
                               const TimelineScale& scale, const Surroundings& around) const;

            /// @brief Follows the pointer for a frame.
            /// @return The arrangement a drag would leave, or nullopt when it changes none.
            std::optional<Arrangement> work_pointer(const Canvas& canvas, const Press& press,
                                                    const std::vector<LaneRow>& rows,
                                                    const TimelineLook& look,
                                                    const Surroundings& around);

            /// @brief Reads what the pointer asks the page for and selects what it asks it of.
            static Wish wish_of(const Press& press, const Target& target,
                                const Surroundings& around);

            std::optional<Drag> drag_;
    };
} // namespace ui
