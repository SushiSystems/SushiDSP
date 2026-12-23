/**************************************************************************/
/* master_panel.hpp                                                       */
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
 * @file master_panel.hpp
 * @brief Declares the panel of the master strip.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>

#include "master_desk.hpp"
#include "ui/canvas.hpp"
#include "ui/falling_level.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Draws the strip the whole mix runs through, from its equalizer to its ceiling, with
    /// the loudness of what leaves it.
    /// @see applications/host_gui/README.md, "The master"
    class MasterPanel
    {
        public:
            /// @brief Holds the panel's width, in design units.
            static constexpr float K_WIDTH = 252.0f;

            /// @brief Draws the panel from the canvas's origin.
            void draw(const Canvas& canvas, Vec2 size, MasterDesk& desk);

        private:
            /// @brief Draws the fader and the ceiling with their meters.
            /// @return True when a setting changed.
            bool draw_level(const Canvas& canvas, const Rect& rect, MasterSettings& settings,
                            const SushiDSP::LoudnessReading& loudness, float reduction_db);

            /// @brief Draws the readings of the loudness and the button that starts them over.
            static void draw_loudness(const Canvas& canvas, const Rect& rect, MasterDesk& desk,
                                      const SushiDSP::LoudnessReading& loudness);

            FallingLevel reduction_;
    };
} // namespace ui
