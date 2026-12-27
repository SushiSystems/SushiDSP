/**************************************************************************/
/* gear_selector.hpp                                                      */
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
 * @file gear_selector.hpp
 * @brief Declares the column on the right that lists every piece of gear, room and microphone.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <SushiDSP/nodes/room/microphone_model.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>

#include "ui/canvas.hpp"
#include "ui/gear_filter.hpp"
#include "ui/package_list.hpp"

namespace ui
{
    /// @brief Holds what the rig holds now, which the list marks.
    struct SelectorMarks
    {
            std::optional<std::size_t> gear; ///< Holds the selected gear's catalogue index.
            std::optional<SushiDSP::room::RoomKind> room;             ///< Holds the room on show.
            std::optional<SushiDSP::room::MicrophoneKind> microphone; ///< Holds the selected one.
    };

    /// @brief Holds what was chosen in the list this frame; at most one is set.
    struct SelectorChoice
    {
            std::optional<std::size_t> gear; ///< Holds gear to add, as a catalogue index.
            std::optional<SushiDSP::room::RoomKind> room; ///< Holds a room to move into.
            std::optional<SushiDSP::room::MicrophoneKind> microphone; ///< Holds a microphone.
            PackageChoice package; ///< Holds a package to add or to delete.
    };

    /// @brief Lists the gear under four tabs with a search field, what people baked under what is
    /// shipped. Gear is dragged to the chain or added with a double click; the cabinets' tab lists
    /// microphones and rooms as well.
    class GearSelector
    {
        public:
            /// @brief Turns to a tab, and to the speakers on the cabinets' one.
            void show(GearTab tab);

            /// @brief Draws the column.
            /// @param packages The baked gear.
            /// @return What was chosen this frame.
            SelectorChoice draw(const Canvas& canvas, Vec2 size, const SelectorMarks& marks,
                                const std::vector<ShelvedPackage>& packages);

        private:
            /// @brief Names the lists of the cabinets' tab.
            enum class CabinetList : std::uint8_t
            {
                Speakers,
                Microphones,
                Rooms
            };

            /// @brief Draws the search field.
            void draw_search(const Canvas& canvas, float width);

            /// @brief Draws the four tabs, and the three lists of the cabinets' tab under them.
            /// @return The height below which the list starts.
            float draw_tabs(const Canvas& canvas, float width);

            /// @brief Draws a heading that opens and closes its group.
            /// @return True while the group is open.
            bool draw_heading(const Canvas& canvas, const Rect& rect, const std::string& name);

            /// @brief Draws the gear of the tab on show, then the packages.
            void draw_gear_list(const Canvas& canvas, const Rect& rect, const SelectorMarks& marks,
                                const std::vector<ShelvedPackage>& packages,
                                SelectorChoice& choice);

            /// @brief Draws the shipped gear of one heading, two in a row.
            /// @return The height it took.
            float draw_group(const Canvas& list, float width, const GearGroup& group,
                             const SelectorMarks& marks, SelectorChoice& choice);

            /// @brief Draws the shipped microphones.
            void draw_microphones(const Canvas& canvas, const Rect& rect,
                                  const SelectorMarks& marks, SelectorChoice& choice);

            /// @brief Draws the shipped rooms, each as a small picture.
            void draw_rooms(const Canvas& canvas, const Rect& rect, const SelectorMarks& marks,
                            SelectorChoice& choice);

            GearTab tab_ = GearTab::Amplifiers;
            CabinetList cabinet_list_ = CabinetList::Speakers;
            std::array<char, 64> search_{};
            std::set<std::string> closed_;
            PackageList baked_;
            float list_height_ = 0.0f;
    };
} // namespace ui
