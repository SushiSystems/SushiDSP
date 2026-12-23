/**************************************************************************/
/* project_keeper.hpp                                                     */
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
 * @file project_keeper.hpp
 * @brief Declares what knows whether a project is saved and keeps a copy of it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <functional>
#include <string>

#include "text_files.hpp"

/// @brief Remembers which file a project is in and what that file holds, and keeps a copy of
/// unsaved work beside the program. The copy is deleted when nothing is unsaved, so one that is
/// found at the start was left by a run that did not end in order. GUI thread only.
/// @see applications/host_gui/README.md, "The project document"
class ProjectKeeper
{
    public:
        /// @brief Holds how often the copy is written while the project changes, in seconds.
        static constexpr double K_PERIOD_SECONDS = 60.0;

        /// @brief Writes a project out.
        using Document = std::function<std::string()>;

        /// @brief Reads the copy an earlier run left.
        /// @param copy_path The copy's file.
        /// @param files Holds the files; it outlives the object.
        ProjectKeeper(std::string copy_path, SushiDSP::host::TextFiles& files);

        /// @brief Reads the project an earlier run left, or "" when it ended in order.
        const std::string& left_behind() const noexcept;

        /// @brief Forgets what an earlier run left and deletes it.
        void drop_left_behind();

        /// @brief Reads the file the project is in, or "" when it is in none.
        const std::string& path() const noexcept;

        /// @brief Says that the project stands in its file as it is now, or is new.
        /// @param path The file, or "" for a new project.
        /// @param document The project as it is written out.
        void settle(std::string path, std::string document);

        /// @brief Reports whether a project differs from its file.
        bool is_unsaved(const std::string& document) const noexcept;

        /// @brief Writes the copy when it is time to and the project changed since. Call once per
        /// GUI frame. Until left_behind() is dropped nothing is written.
        /// @param now The time, in seconds.
        void poll(double now, const Document& document);

        /// @brief Deletes the copy, as the program ends in order. What an earlier run left stays
        /// until it is dropped.
        void close();

    private:
        std::string copy_path_;
        SushiDSP::host::TextFiles& files_;
        std::string left_behind_;
        std::string path_;
        std::string saved_;

        /// @brief Holds the copy as it was last written, or "" when there is none.
        std::string copied_;
        double looked_at_ = 0.0;
};
