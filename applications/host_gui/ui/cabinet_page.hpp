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

#include <optional>
#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include "audio_files.hpp"
#include "cabinet_desk.hpp"
#include "package_shelf.hpp"
#include "ui/bake_window.hpp"
#include "ui/cabinet_curves.hpp"
#include "ui/canvas.hpp"
#include "ui/capture_window.hpp"
#include "ui/geometry.hpp"
#include "ui/response_files.hpp"

namespace ui
{
    /// @brief Lays out the page that mixes a cabinet from its impulse responses: what they let
    /// through above, the list of them under it, and the whole at the bottom. Every change is heard
    /// at once. The windows over the page do their own work.
    class CabinetPage
    {
        public:
            /// @brief Binds the page to the folder responses are looked for in at first.
            /// @param files Holds what the capture window reads and writes; it outlives the page.
            explicit CabinetPage(
                std::string response_directory,
                SushiDSP::host::AudioFiles& files = SushiDSP::host::disk_audio_files());

            /// @brief Draws the page and carries out its edits.
            /// @param shelf Takes the cabinet when it is baked.
            void draw(const Canvas& canvas, Vec2 size, CabinetDesk& desk, PackageShelf& shelf,
                      SlotId cabinet);

            /// @brief Adds a dropped file: to the capture window's recordings while it is open,
            /// otherwise to a cabinet as another response.
            /// @return Why it was not added, or "".
            std::string add_file(CabinetDesk& desk, SlotId cabinet, const std::string& path);

            /// @brief Closes the page's windows and forgets the last refusal.
            void reset();

        private:
            /// @brief Draws the buttons over the curves.
            /// @return True when the recipe changed.
            bool draw_buttons(const Canvas& canvas, float width, CabinetDesk& desk,
                              SushiDSP::CabinetDesign& design);

            /// @brief Draws the bake window and bakes when it is asked to.
            /// @return True when the recipe changed.
            bool draw_bake(CabinetDesk& desk, PackageShelf& shelf, SushiDSP::CabinetDesign& design);

            CabinetCurves curves_;
            ResponseFiles files_;
            BakeWindow bake_;
            CaptureWindow capture_;
            std::optional<SlotId> cabinet_;
            std::string refusal_;
    };
} // namespace ui
