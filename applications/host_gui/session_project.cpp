/**************************************************************************/
/* session_project.cpp                                                    */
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
 * @file session_project.cpp
 * @brief Implements the project file and the export of a session.
 * @author Mustafa Garip & Sushi Systems
 */

#include "session_project.hpp"

#include <exception>
#include <utility>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"
#include "session_file.hpp"

namespace
{
    /// @brief Records why an action on a project failed.
    /// @return False.
    bool refuse(const char* action, const std::string& path, const std::exception& problem,
                std::string& error_out)
    {
        error_out = problem.what();
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "{} the project '{}' failed: {}", action, path,
                    error_out);
        return false;
    }
} // namespace

SessionProject::SessionProject(Session& session, SessionBounce& bounce, ProjectKeeper& keeper,
                               std::string hrtf_path, SushiDSP::host::TextFiles& files)
    : session_(session), bounce_(bounce), keeper_(keeper), hrtf_path_(std::move(hrtf_path)),
      files_(files)
{

}

const std::string& SessionProject::path() const
{
    return keeper_.path();
}

bool SessionProject::has_unsaved_work() const
{
    try
    {
        return keeper_.is_unsaved(session_to_json(session_));
    }
    catch (const std::exception& problem)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the project could not be written out to compare it: {}; it counts as unsaved",
                    problem.what());
        return true;
    }
}

void SessionProject::start_new()
{
    new_project(session_);
    keeper_.settle(std::string(), session_to_json(session_));
}

bool SessionProject::open(const std::string& path, std::string& error_out)
{
    try
    {
        std::string text;
        if (!read_text_file(path, text, error_out, files_))
        {
            return false;
        }
        // The person chose this path, so what the project keeps on the same computer is read.
        session_.files().allow(path);
        session_from_json(session_, text);
        keeper_.settle(path, session_to_json(session_));
        return true;
    }
    catch (const std::exception& problem)
    {
        return refuse("opening", path, problem, error_out);
    }
}

bool SessionProject::was_left_behind() const
{
    return !keeper_.left_behind().empty();
}

bool SessionProject::bring_back(std::string& error_out)
{
    const std::string text = keeper_.left_behind();
    try
    {
        session_from_json(session_, text);
        keeper_.settle(std::string(), std::string());
        keeper_.drop_left_behind();
        return true;
    }
    catch (const std::exception& problem)
    {
        return refuse("bringing back", "the copy of unsaved work", problem, error_out);
    }
}

void SessionProject::drop_left_behind()
{
    keeper_.drop_left_behind();
}

bool SessionProject::save(const std::string& path, std::string& error_out)
{
    try
    {
        // The project is serialized before the file is opened, which truncates it.
        const std::string text = session_to_json(session_);
        if (!write_text_file(path, text, error_out, files_))
        {
            return false;
        }
        session_.files().allow(path);
        keeper_.settle(path, text);
        return true;
    }
    catch (const std::exception& problem)
    {
        return refuse("saving", path, problem, error_out);
    }
}

bool SessionProject::can_export(BounceFormat format) const
{
    return SessionBounce::can_write(format);
}

bool SessionProject::start_export(const ExportChoice& choice, std::string& error_out)
{
    try
    {
        session_.files().allow(choice.path);
        BounceRequest request;
        request.session_json = session_to_json(session_);
        request.path = choice.path;
        request.hrtf_path = hrtf_path_;
        request.info = session_.info();
        request.catalogue = &session_.catalogue();
        request.files = &session_.files();
        request.format = choice.format;
        request.mp3_kilobits_per_second = choice.mp3_kilobits_per_second;
        if (!bounce_.start(std::move(request)))
        {
            error_out = "an export is already running";
            return false;
        }
        return true;
    }
    catch (const std::exception& problem)
    {
        return refuse("exporting", choice.path, problem, error_out);
    }
}

bool SessionProject::exporting() const
{
    return bounce_.running();
}

float SessionProject::export_progress() const
{
    return bounce_.progress();
}

bool SessionProject::take_export_result(std::string& error_out)
{
    return bounce_.take_result(error_out);
}
