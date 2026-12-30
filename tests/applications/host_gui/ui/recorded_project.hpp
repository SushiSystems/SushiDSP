/**************************************************************************/
/* recorded_project.hpp                                                   */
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
 * @file recorded_project.hpp
 * @brief Declares a project that notes what is asked of it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>
#include <string>

#include "project_desk.hpp"

namespace TestSupport
{
    /// @brief Notes what is asked of a project and answers as a case says.
    class RecordedProject final : public ProjectDesk
    {
        public:
            const std::string& path() const override
            {
                return file;
            }

            bool has_unsaved_work() const override
            {
                return is_unsaved;
            }

            void start_new() override
            {
                ++started;
            }

            bool open(const std::string& path, std::string& error_out) override
            {
                opened = path;
                error_out = refusal;
                return refusal.empty();
            }

            bool save(const std::string& path, std::string& error_out) override
            {
                saved = path;
                error_out = refusal;
                return refusal.empty();
            }

            bool was_left_behind() const override
            {
                return is_left_behind;
            }

            bool bring_back(std::string&) override
            {
                is_left_behind = false;
                ++brought_back;
                return true;
            }

            void drop_left_behind() override
            {
                is_left_behind = false;
                ++dropped;
            }

            bool can_export(BounceFormat format) const override
            {
                return writes_mp3 || format != BounceFormat::Mp3;
            }

            bool start_export(const ExportChoice& choice, std::string&) override
            {
                exported = choice;
                return true;
            }

            bool exporting() const override
            {
                return is_exporting;
            }

            float export_progress() const override
            {
                return 0.5f;
            }

            bool take_export_result(std::string& error_out) override
            {
                error_out = result.value_or("");
                const bool is_finished = result.has_value();
                result.reset();
                return is_finished;
            }

            std::string file;                  ///< Holds the project's file.
            std::string refusal;               ///< Holds why a file is not opened or saved.
            bool is_unsaved = false;           ///< Marks the project as changed.
            bool is_left_behind = false;       ///< Marks a copy of the last run as there.
            bool writes_mp3 = true;            ///< Holds whether an export can write an MP3.
            bool is_exporting = false;         ///< Marks an export as running.
            std::optional<std::string> result; ///< Holds how an export ended, once it did.
            int started = 0;                   ///< Counts the new projects.
            int brought_back = 0;              ///< Counts the copies brought back.
            int dropped = 0;                   ///< Counts the copies thrown away.
            std::string opened;                ///< Holds the last file opened.
            std::string saved;                 ///< Holds the last file saved.
            ExportChoice exported;             ///< Holds the last export asked for.
    };
} // namespace TestSupport
