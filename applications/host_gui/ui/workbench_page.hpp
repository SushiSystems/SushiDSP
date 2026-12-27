/**************************************************************************/
/* workbench_page.hpp                                                     */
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
 * @file workbench_page.hpp
 * @brief Declares the page a person opens a piece of gear on.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "gear_desk.hpp"
#include "package_shelf.hpp"
#include "ui/bake_window.hpp"
#include "ui/canvas.hpp"
#include "ui/file_dialog.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Shows a slot's gear opened up: every part on the left, the places a person's code can
    /// stand in on the right. A part is heard when the pointer lets go of it.
    class WorkbenchPage
    {
        public:
            /// @brief Names the gear on the page.
            struct Opened
            {
                    SlotId slot;              ///< Holds the slot.
                    const std::string& name;  ///< Holds what its gear is called.
                    const GearInside& inside; ///< Holds what is in it.
            };

            /// @brief Draws the page and carries out its edits.
            void draw(const Canvas& canvas, Vec2 size, const Opened& gear, GearDesk& desk,
                      PackageShelf& shelf);

            /// @brief Closes the windows and forgets the slot.
            void reset();

        private:
            /// @brief Names what a person asked of the code in a socket.
            enum class CodeAction : std::uint8_t
            {
                None,
                Choose, ///< Choose a file.
                Reread, ///< Read the file it came from again.
                Remove  ///< Take it out.
            };

            /// @brief Draws the parts by their groups and changes the draft.
            void draw_parts(const Canvas& canvas, const Rect& rect,
                            const std::vector<SushiDSP::Part>& parts);

            /// @brief Draws one socket.
            /// @return What was asked of its code.
            CodeAction draw_socket(const Canvas& canvas, float width,
                                   const SushiDSP::GearSocket& socket) const;

            /// @brief Draws the sockets and carries out what was asked of one.
            void draw_sockets(const Canvas& canvas, const Rect& rect, const Opened& gear,
                              GearDesk& desk, const PackageShelf& shelf);

            /// @brief Draws the buttons over the page.
            void draw_buttons(const Canvas& canvas, float width, const Opened& gear,
                              GearDesk& desk);

            /// @brief Puts a file's code into a socket.
            void load(const std::string& socket, const std::string& path, GearDesk& desk,
                      const PackageShelf& shelf, SlotId slot);

            /// @brief Draws the bake window and bakes when it is asked to.
            void draw_bake(GearDesk& desk, PackageShelf& shelf, SlotId slot);

            /// @brief Builds the gear as the draft has it.
            void apply(GearDesk& desk, SlotId slot);

            std::optional<SlotId> slot_;
            SushiDSP::GearDesign draft_;

            /// @brief Holds whether the draft differs from what is heard.
            bool is_turning_ = false;

            FileDialog dialog_;
            std::string asked_socket_;
            std::string code_folder_;

            /// @brief Holds the file each socket's code was read from, to read it again.
            std::map<std::string, std::string> code_paths_;

            BakeWindow bake_;
            std::string refusal_;
            float parts_height_ = 0.0f;
    };
} // namespace ui
