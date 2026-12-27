/**************************************************************************/
/* session_caretaker.cpp                                                  */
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
 * @file session_caretaker.cpp
 * @brief Implements what looks after the session on show.
 * @author Mustafa Garip & Sushi Systems
 */

#include "session_caretaker.hpp"

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"
#include "session_file.hpp"

SessionCaretaker::SessionCaretaker(const HostFolders& folders, SushiDSP::host::TextFiles& files)
    : folders_(folders), files_(files), keeper_(folders.recovery, files)
{
}

void SessionCaretaker::take_over(Session& session, std::uint32_t count_in_bars)
{
    session_ = &session;
    session.set_response_library(folders_.responses);
    std::string refusal;
    if (!session.set_hrtf_path(folders_.hrtf, refusal))
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "no bundled HRTF set: {}; rooms use the spherical-head fallback, so front "
                    "and back sound alike (see assets/hrtf/README.md)",
                    refusal);
    }
    SessionRecorder& recorder = session.timeline().recorder();
    recorder.set_default_take_folder(folders_.takes);
    recorder.set_count_in_bars(count_in_bars);
    project_.emplace(session, bounce_, keeper_, folders_.hrtf, files_);
    presets_.emplace(session, files_);
    freezer_.emplace(session, folders_.frozen, folders_.hrtf);
    if (was_saved_)
    {
        // Another rate writes other frames, which is no change of the user's.
        keeper_.settle(keeper_.path(), session_to_json(session));
    }
}

void SessionCaretaker::let_go()
{
    if (session_ == nullptr)
    {
        return;
    }
    was_saved_ = !project_->has_unsaved_work();
    freezer_.reset();
    presets_.reset();
    project_.reset();
    session_ = nullptr;
}

ProjectDesk& SessionCaretaker::project()
{
    return *project_;
}

RigPresets& SessionCaretaker::presets()
{
    return *presets_;
}

FreezeDesk& SessionCaretaker::freezer()
{
    return *freezer_;
}

void SessionCaretaker::begin_project()
{
    keeper_.settle(std::string(), session_to_json(*session_));
}

std::string SessionCaretaker::poll(double now)
{
    std::string problem;
    session_->timeline().recorder().poll_recording(problem);
    freezer_->poll(now, problem);
    keeper_.poll(now,
                 [this]
                 {
                     return session_to_json(*session_);
                 });
    return problem;
}

void SessionCaretaker::close()
{
    keeper_.close();
}
