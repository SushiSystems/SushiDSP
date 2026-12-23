/**************************************************************************/
/* file_dialog.hpp                                                        */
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
 * @file file_dialog.hpp
 * @brief Declares the window a file is chosen in.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "ui/directory_listing.hpp"

namespace ui
{
    /// @brief Says what a file is chosen for.
    struct FileRequest
    {
            std::string title;                   ///< Holds the window's title.
            std::string action;                  ///< Holds the word on its button.
            std::string directory;               ///< Holds the folder it starts in.
            std::vector<std::string> extensions; ///< Holds what is listed, e.g. ".wav".
            std::string name;                    ///< Holds the name offered for a new file.
            bool is_new = false;                 ///< Marks the file as one to be written.
    };

    /// @brief Shows the folders and the files of a kind. One to be read is chosen with a click; one
    /// to be written has a name, and a file that is there is replaced only after a question.
    class FileDialog
    {
        public:
            /// @brief Opens the window.
            /// @param request What the file is for; extensions is not empty, and a new file gets
            /// the first of them.
            void open(FileRequest request);

            /// @brief Reports whether the window is open.
            bool is_open() const noexcept;

            /// @brief Closes the window without a choice.
            void close() noexcept;

            /// @brief Draws the window while it is open.
            /// @return The file's path, on the frame it was chosen.
            std::optional<std::string> draw();

            /// @brief Reads the folder last on show.
            const std::string& directory() const noexcept;

        private:
            /// @brief Draws the name of a new file with its button.
            std::optional<std::string> draw_name();

            /// @brief Returns the path of the name in the field, with its extension.
            std::string named_path() const;

            FileRequest request_;
            std::array<char, 200> name_{};
            bool is_open_ = false;
            bool asks_ = false;
    };
} // namespace ui
