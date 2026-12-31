/**************************************************************************/
/* cabinet_stage.hpp                                                      */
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
 * @file cabinet_stage.hpp
 * @brief Declares the view in which a cabinet is turned and its speakers are picked.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/panel_library.hpp"
#include "ui/scene_camera.hpp"

namespace ui
{
    /// @brief Shows a computed cabinet in 3D with the microphones that hear it. A drag turns it,
    /// the wheel comes closer, and buttons turn to the front or the back and take the cloth off.
    class CabinetStage
    {
        public:
            /// @brief Holds the cabinet on show.
            struct Shown
            {
                    const SushiDSP::CabinetDesign& design; ///< Holds the recipe, which is built.
                    const PanelSkin& dress;                ///< Holds the box's colors.

                    /// @brief Holds the places whose file is not there.
                    const std::vector<std::size_t>& missing;
            };

            /// @brief Turns the view to the front, a little from the side.
            CabinetStage();

            /// @brief Draws the cabinet and works the view.
            /// @return The speaker that was clicked.
            std::optional<std::size_t> draw(const Canvas& canvas, const Rect& rect,
                                            const Shown& shown);

            /// @brief Covers the speakers with the cloth, or takes it off.
            void show_cloth(bool on) noexcept;

        private:
            /// @brief Turns to the front or to the back.
            void face(bool front) noexcept;

            /// @brief Aims the camera so that the whole box fits.
            void aim(const Canvas& canvas, const Rect& rect,
                     const SushiDSP::Room::SourcePlacement& placed);

            /// @brief Finds the speaker under a screen point.
            std::optional<std::size_t> speaker_at(const SushiDSP::Room::SourcePlacement& placed,
                                                  Vec2 screen) const;

            /// @brief Writes what stands in each place, when it can be seen.
            void write_names(const Canvas& canvas, const SushiDSP::Room::SourcePlacement& placed,
                             const Shown& shown) const;

            /// @brief Draws the buttons over the view.
            void draw_buttons(const Canvas& canvas, const Rect& rect);

            SceneCamera camera_;
            double closeness_ = 1.0; ///< Multiplies the distance the whole box fits at.
            float dragged_ = 0.0f;   ///< Holds how far the pointer went since the button is down.
            bool cloth_ = false;
            bool over_ = false; ///< True while the pointer was over the view a frame ago.
    };
} // namespace ui
