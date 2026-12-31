/**************************************************************************/
/* microphone_list.hpp                                                    */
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
 * @file microphone_list.hpp
 * @brief Declares the list of the shipped microphones.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>
#include <string>

#include <SushiDSP/nodes/room/microphone_model.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/selector_tile.hpp"

namespace ui
{
    /// @brief Holds what the list of microphones shows.
    struct ListedMicrophones
    {
            const std::string& search; ///< Holds a part of the names, or "".

            /// @brief Holds the selected microphone's kind, or nullopt when none is selected.
            std::optional<SushiDSP::room::MicrophoneKind> marked;
    };

    /// @brief Lists the shipped microphones under the ways they work. Each is dragged into a room.
    class MicrophoneList
    {
        public:
            /// @brief Draws the list into a rectangle, scrolled when it is longer.
            /// @return The kind that was clicked this frame.
            std::optional<SushiDSP::room::MicrophoneKind>
            draw(const Canvas& canvas, const Rect& rect, const ListedMicrophones& listed);

        private:
            TileHeadings headings_;
            float height_ = 0.0f;
    };
} // namespace ui
