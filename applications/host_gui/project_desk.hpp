/**************************************************************************/
/* project_desk.hpp                                                       */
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
 * @file project_desk.hpp
 * @brief Declares the interface that opens, saves and exports the project.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "session_bounce.hpp"

/// @brief Names the file an export writes and how.
struct ExportChoice
{
        std::string path;                          ///< Holds the file.
        BounceFormat format = BounceFormat::Wav16; ///< Holds its kind.
        int mp3_kilobits_per_second = 320;         ///< Holds an MP3's bit rate.
};

/// @brief Opens, saves and exports the project. Each call that can be refused writes the reason
/// and returns false. GUI thread only.
class ProjectDesk
{
    public:
        virtual ~ProjectDesk() = default;

        /// @brief Reads the file the project is in, or "" when it is in none.
        virtual const std::string& path() const = 0;

        /// @brief Reports whether the project differs from its file. It writes the project out, so
        /// ask it for an action and not for every frame.
        virtual bool has_unsaved_work() const = 0;

        /// @brief Starts an empty project; what was not saved is lost.
        virtual void start_new() = 0;

        /// @brief Replaces the project from a file.
        virtual bool open(const std::string& path, std::string& error_out) = 0;

        /// @brief Writes the project to a file.
        virtual bool save(const std::string& path, std::string& error_out) = 0;

        /// @brief Reports whether the last run ended with work that was not saved.
        virtual bool was_left_behind() const = 0;

        /// @brief Opens the work the last run left, which stays unsaved.
        virtual bool bring_back(std::string& error_out) = 0;

        /// @brief Throws the work the last run left away.
        virtual void drop_left_behind() = 0;

        /// @brief Reports whether an export can write a format.
        virtual bool can_export(BounceFormat format) const = 0;

        /// @brief Starts to render the mix of every track into a file.
        virtual bool start_export(const ExportChoice& choice, std::string& error_out) = 0;

        /// @brief Reports whether an export runs.
        virtual bool exporting() const = 0;

        /// @brief Reads how far the running export is, 0 to 1.
        virtual float export_progress() const = 0;

        /// @brief Collects a finished export's outcome, once.
        /// @param error_out Receives why it failed; empty when the file was written.
        /// @return True on the call that finds an export finished since the last call.
        virtual bool take_export_result(std::string& error_out) = 0;
};
