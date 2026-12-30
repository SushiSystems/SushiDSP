/**************************************************************************/
/* session_project.hpp                                                    */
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
 * @file session_project.hpp
 * @brief Declares what opens, saves and exports a session.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "project_desk.hpp"
#include "project_keeper.hpp"
#include "session.hpp"
#include "session_bounce.hpp"
#include "text_files.hpp"

/// @brief Opens, saves and exports a session.
class SessionProject final : public ProjectDesk
{
    public:
        /// @brief Binds the project to its session, the export it runs, what remembers its file
        /// and its files; all four outlive the object.
        /// @param hrtf_path The HRTF set an export's rooms read; empty for none.
        SessionProject(Session& session, SessionBounce& bounce, ProjectKeeper& keeper,
                       std::string hrtf_path,
                       SushiDSP::host::TextFiles& files = SushiDSP::host::disk_text_files());

        const std::string& path() const override;
        bool has_unsaved_work() const override;
        void start_new() override;
        bool open(const std::string& path, std::string& error_out) override;
        bool save(const std::string& path, std::string& error_out) override;
        bool was_left_behind() const override;
        bool bring_back(std::string& error_out) override;
        void drop_left_behind() override;
        bool can_export(BounceFormat format) const override;
        bool start_export(const ExportChoice& choice, std::string& error_out) override;
        bool exporting() const override;
        float export_progress() const override;
        bool take_export_result(std::string& error_out) override;

    private:
        Session& session_;
        SessionBounce& bounce_;
        ProjectKeeper& keeper_;
        std::string hrtf_path_;
        SushiDSP::host::TextFiles& files_;
};
