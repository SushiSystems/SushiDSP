/**************************************************************************/
/* clip_window.hpp                                                        */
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
 * @file clip_window.hpp
 * @brief Declares the window with the level and the fades of the selected clips.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>

#include "arrangement_desk.hpp"
#include "arrangement_edits.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/lane_editor.hpp"

namespace ui
{
    /// @brief Draws the level and the fades of the selected clips in a window. A drag of a slider
    /// is one step of undo.
    class ClipWindow
    {
        public:
            /// @brief Holds the window's size without its title, in design units.
            static constexpr Vec2 K_SIZE{236.0f, 180.0f};

            /// @brief Draws the window.
            /// @param page The canvas of the page the window floats over.
            /// @param corner Where on the page it opens.
            /// @param sample_rate The rate the fades are counted at.
            /// @param is_open Set to false when it is closed.
            void draw(const Canvas& page, Vec2 corner, ArrangementDesk& desk,
                      const LaneEditor& editor, double sample_rate, bool& is_open);

        private:
            /// @brief Names what a row of the window sets.
            enum class Row : std::uint8_t
            {
                None,   ///< Nothing.
                Level,  ///< The level.
                FadeIn, ///< The fade at the beginning.
                FadeOut ///< The fade at the end.
            };

            /// @brief Holds a value of the clips while its slider is held.
            struct Held
            {
                    Row row = Row::None; ///< Holds the slider's row.
                    float value = 0.0f;  ///< Holds where it stands.
            };

            /// @brief Draws one row and follows its slider and its number.
            void draw_row(const Canvas& canvas, float top, Row row, float value);

            /// @brief Gives the selected clips the held value.
            void commit(ArrangementDesk& desk, const ClipSelection& selection, double sample_rate);

            Held held_;
    };
} // namespace ui
