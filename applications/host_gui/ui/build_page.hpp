/**************************************************************************/
/* build_page.hpp                                                         */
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
 * @file build_page.hpp
 * @brief Shows how a cabinet is built: its box, its back and its loudspeakers.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include "cabinet_desk.hpp"
#include "ui/cabinet_stage.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/panel_library.hpp"
#include "ui/response_files.hpp"

namespace ui
{
    /// @brief Lays out the page a cabinet is built on: the layouts and the coverings above, the
    /// cabinet in 3D, and the knobs of its measures under it. A speaker is exchanged in the menu it
    /// opens. A knob is heard when it is let go.
    class BuildPage
    {
        public:
            /// @brief Binds the page to the folder responses are looked for in at first.
            explicit BuildPage(std::string response_directory);

            /// @brief Draws the page and carries out its edits.
            /// @param amplifier The colors of the amplifier that feeds the cabinet.
            void draw(const Canvas& canvas, Vec2 size, CabinetDesk& desk, SlotId cabinet,
                      const PanelSkin& amplifier);

            /// @brief Closes the page's window and forgets the last refusal and an edit that was
            /// not let go.
            void reset();

        private:
            /// @brief Draws the button that opens the list of layouts, and that list.
            /// @return True when another one was chosen.
            bool draw_layouts(const Canvas& canvas, SushiDSP::CabinetDesign& design) const;

            /// @brief Draws the coverings to choose from, the last one ending at an edge.
            /// @param amplifier The colors of the amplifier, for the covering that follows it.
            /// @return True when another one was chosen.
            bool draw_finishes(const Canvas& canvas, float right, const PanelSkin& amplifier,
                               SushiDSP::CabinetDesign& design);

            /// @brief Draws the menu of the speaker it was opened on.
            /// @return True when a speaker was exchanged.
            bool draw_menu(CabinetDesk& desk, SushiDSP::CabinetBuild& build);

            /// @brief Draws the knobs of the box.
            /// @return True when one was turned.
            static bool draw_knobs(const Canvas& canvas, float width,
                                   SushiDSP::CabinetBuild& build);

            ResponseFiles files_;
            std::string refusal_;
            std::optional<SlotId> cabinet_;
            std::optional<SushiDSP::CabinetDesign> held_; ///< Holds an edit until it is let go.
            CabinetStage stage_;
            std::size_t chosen_ = 0; ///< Holds the speaker with the menu.
    };
} // namespace ui
