/**************************************************************************/
/* ruler.hpp                                                              */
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
 * @file ruler.hpp
 * @brief Declares the ruler of the tracks page.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <functional>
#include <optional>

#include "tape_deck.hpp"
#include "ui/canvas.hpp"
#include "ui/timeline_look.hpp"

namespace ui
{
    /// @brief Draws the bars over the lanes. The band along its top holds the marked stretch, which
    /// a drag draws, moves or stretches; the numbers under it take the tape to where they are
    /// clicked.
    class Ruler
    {
        public:
            /// @brief Holds the ruler's height.
            static constexpr float K_HEIGHT = 38.0f;

            /// @brief Holds the height of the band with the marked stretch.
            static constexpr float K_BAND = 15.0f;

            /// @brief Draws the ruler from the canvas's origin.
            void draw(const Canvas& canvas, float width, TapeDeck& tape, const TimelineLook& look);

        private:
            /// @brief Holds a drag along the band: the edge that stays, or the whole stretch.
            struct Drag
            {
                    std::uint64_t still = 0;            ///< Holds the frame that stays.
                    std::optional<std::uint64_t> grabbed; ///< Holds the frame a move began at.
                    RulerSpan before;                   ///< Holds the stretch it began on.
                    bool has_moved = false;             ///< Marks it as more than a click.
            };

            /// @brief Follows a drag along the band.
            void work_band(const Canvas& canvas, float width, TapeDeck& tape,
                           const TimelineLook& look,
                           const std::function<std::uint64_t(std::uint64_t)>& snap);

            /// @brief Draws the menu of the marked stretch while it is open.
            static void draw_menu(TapeDeck& tape);

            std::optional<Drag> drag_;
    };
} // namespace ui
