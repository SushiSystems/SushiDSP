/**************************************************************************/
/* project_files.hpp                                                      */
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
 * @file project_files.hpp
 * @brief Declares the windows a project is opened, saved, exported and closed through.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "project_desk.hpp"
#include "ui/file_dialog.hpp"
#include "ui/notice.hpp"

namespace ui
{
    /// @brief Leads through opening, saving, exporting and closing a project. Whatever would lose
    /// unsaved work asks first, and what the last run left behind is offered at the start.
    class ProjectFiles
    {
        public:
            /// @brief Binds the windows to the folder they start in.
            explicit ProjectFiles(std::string folder);

            /// @brief Starts an empty project.
            void start_new(ProjectDesk& project);

            /// @brief Opens a project that is chosen from a list.
            void open(ProjectDesk& project);

            /// @brief Saves the project to its file, or asks for one when it has none.
            void save(ProjectDesk& project, Notice& notice);

            /// @brief Saves the project to a file that is asked for.
            void save_as(const ProjectDesk& project);

            /// @brief Exports the mix into a file that is asked for.
            void export_mix(const ProjectDesk& project);

            /// @brief Ends the program.
            void close(ProjectDesk& project);

            /// @brief Reports whether the program is to end.
            bool is_closed() const noexcept;

            /// @brief Draws the windows that are open and carries out what was chosen in them. Call
            /// once per frame, outside every other window.
            void draw(ProjectDesk& project, Notice& notice);

        private:
            /// @brief Names what waits for an answer.
            enum class Step : std::uint8_t
            {
                None,  ///< Nothing.
                New,   ///< An empty project.
                Open,  ///< A project from the list.
                Close, ///< The end of the program.
                Save,  ///< The file to save to.
                Export ///< The file to export to.
            };

            /// @brief Takes a step that loses unsaved work, or asks first.
            void leave(ProjectDesk& project, Step step);

            /// @brief Takes a step.
            void take(ProjectDesk& project, Step step);

            /// @brief Draws the question about unsaved work.
            void draw_unsaved(ProjectDesk& project, Notice& notice);

            /// @brief Draws the question about what the last run left.
            void draw_left_behind(ProjectDesk& project, Notice& notice) const;

            /// @brief Draws the choice of the export's format.
            void draw_export(ProjectDesk& project, Notice& notice);

            /// @brief Saves to a file and takes the step that waited for it.
            void save_to(ProjectDesk& project, const std::string& path, Notice& notice);

            std::string folder_;
            FileDialog dialog_;

            /// @brief Holds what the file dialog is open for.
            Step choosing_ = Step::None;

            /// @brief Holds the step the question about unsaved work is asked for.
            Step asked_ = Step::None;

            /// @brief Holds the step that follows a save.
            Step after_save_ = Step::None;

            std::size_t export_format_ = 0;
            bool format_open_ = false;
            std::string exported_;
            bool is_closed_ = false;
    };
} // namespace ui
