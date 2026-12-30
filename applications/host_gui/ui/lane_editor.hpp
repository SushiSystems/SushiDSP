/**************************************************************************/
/* lane_editor.hpp                                                        */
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
 * @file lane_editor.hpp
 * @brief Declares the selection of clips and the edits that work on it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "arrangement.hpp"
#include "arrangement_desk.hpp"
#include "arrangement_edits.hpp"

namespace ui
{
    /// @brief Holds the selected clips and the copied ones, and carries out the edits of the keys
    /// and the buttons on them.
    class LaneEditor
    {
        public:
            /// @brief Reads the selected clips.
            const ClipSelection& selection() const noexcept;

            /// @brief Selects clips and nothing else.
            void select(ClipSelection selection);

            /// @brief Selects every clip.
            void select_all(const Arrangement& arrangement);

            /// @brief Adds a clip to the selection, or takes it out when it is in.
            void toggle(std::uint64_t clip);

            /// @brief Drops the clips an arrangement no longer holds from the selection.
            void follow(const Arrangement& arrangement);

            /// @brief Reads the stretch from the first selected clip to the last, or nullopt when
            /// none is.
            std::optional<HeardStretch> extent(const Arrangement& arrangement) const;

            /// @brief Cuts the selected clips at a frame, or every clip there when none is.
            void split(ArrangementDesk& desk, std::uint64_t frame);

            /// @brief Repeats the selected clips after them and selects the new ones.
            void duplicate(ArrangementDesk& desk);

            /// @brief Copies the selected clips.
            void copy(const ArrangementDesk& desk);

            /// @brief Reports whether there are copied clips to put down.
            bool has_copies() const noexcept;

            /// @brief Puts the copied clips on a lane at a frame and selects them.
            /// @pre lane is below the desk's lane count.
            void paste(ArrangementDesk& desk, std::size_t lane, std::uint64_t frame);

            /// @brief Takes the selected clips off their lanes.
            void remove(ArrangementDesk& desk);

        private:
            /// @brief Takes an edit over and selects the clips it added.
            void commit_and_select(ArrangementDesk& desk, Arrangement next);

            ClipSelection selection_;
            ClipBoard board_;
    };
} // namespace ui
