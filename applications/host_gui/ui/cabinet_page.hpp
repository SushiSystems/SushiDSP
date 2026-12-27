/**************************************************************************/
/* cabinet_page.hpp                                                       */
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
 * @file cabinet_page.hpp
 * @brief Shows a cabinet's responses with their settings.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include "cabinet_desk.hpp"
#include "package_shelf.hpp"
#include "ui/bake_window.hpp"
#include "ui/cabinet_curves.hpp"
#include "ui/canvas.hpp"
#include "ui/file_dialog.hpp"
#include "ui/geometry.hpp"
#include "ui/response_row.hpp"

namespace ui
{
    /// @brief Mixes a cabinet from its impulse responses: what they let through above, a row of
    /// controls for each under it, and the whole at the bottom. Every change is heard at once.
    class CabinetPage
    {
        public:
            /// @brief Binds the page to the folder responses are looked for in at first.
            explicit CabinetPage(std::string response_directory);

            /// @brief Draws the page and carries out its edits.
            /// @param shelf Takes the cabinet when it is baked.
            void draw(const Canvas& canvas, Vec2 size, CabinetDesk& desk, PackageShelf& shelf,
                      SlotId cabinet);

            /// @brief Adds a file to a cabinet as another response.
            /// @return Why it was not added, or "".
            std::string add_file(CabinetDesk& desk, SlotId cabinet, const std::string& path);

            /// @brief Closes the file window and forgets the last refusal.
            void reset();

        private:
            /// @brief Names what the file window chooses a file for.
            enum class Purpose : std::uint8_t
            {
                Add,
                Replace,
                Export
            };

            /// @brief Draws the buttons over the curves.
            /// @return True when the recipe changed.
            bool draw_buttons(const Canvas& canvas, float width, CabinetDesk& desk,
                              SushiDSP::CabinetDesign& design);

            /// @brief Draws the rows and carries out what was asked on them.
            /// @return True when the recipe changed.
            bool draw_rows(const Canvas& canvas, const Rect& rect, CabinetDesk& desk,
                           SushiDSP::CabinetDesign& design);

            /// @brief Carries out what was asked of one response.
            /// @return True when the recipe changed.
            bool carry_out(ResponseAction action, std::size_t response, CabinetDesk& desk,
                           SushiDSP::CabinetDesign& design);

            /// @brief Opens the file window.
            void ask_for_file(Purpose purpose, const CabinetDesk& desk);

            /// @brief Draws the file window and carries out the choice made in it.
            /// @return True when the recipe changed.
            bool draw_dialog(CabinetDesk& desk, SushiDSP::CabinetDesign& design);

            /// @brief Draws the bake window and bakes when it is asked to.
            /// @return True when the recipe changed.
            bool draw_bake(CabinetDesk& desk, PackageShelf& shelf, SushiDSP::CabinetDesign& design);

            std::string response_directory_;
            CabinetCurves curves_;
            FileDialog dialog_;
            BakeWindow bake_;
            Purpose purpose_ = Purpose::Add;
            std::size_t replaced_ = 0;
            std::optional<SlotId> cabinet_;
            std::string refusal_;
    };
} // namespace ui
