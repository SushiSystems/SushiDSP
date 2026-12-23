/**************************************************************************/
/* project_keeper.cpp                                                     */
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
 * @file project_keeper.cpp
 * @brief Implements what knows whether a project is saved and keeps a copy of it.
 * @author Mustafa Garip & Sushi Systems
 */

#include "project_keeper.hpp"

#include <exception>
#include <utility>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

ProjectKeeper::ProjectKeeper(std::string copy_path, SushiDSP::host::TextFiles& files)
    : copy_path_(std::move(copy_path)), files_(files)
{
    std::string missing;
    if (!files_.read(copy_path_, left_behind_, missing))
    {
        left_behind_.clear();
    }
}

const std::string& ProjectKeeper::left_behind() const noexcept
{
    return left_behind_;
}

void ProjectKeeper::drop_left_behind()
{
    left_behind_.clear();
    close();
}

const std::string& ProjectKeeper::path() const noexcept
{
    return path_;
}

void ProjectKeeper::settle(std::string path, std::string document)
{
    path_ = std::move(path);
    saved_ = std::move(document);
    close();
}

bool ProjectKeeper::is_unsaved(const std::string& document) const noexcept
{
    return document != saved_;
}

void ProjectKeeper::poll(double now, const Document& document)
{
    if (!left_behind_.empty() || now - looked_at_ < K_PERIOD_SECONDS)
    {
        return;
    }
    looked_at_ = now;
    std::string problem;
    try
    {
        std::string text = document();
        if (!is_unsaved(text) || text == copied_)
        {
            return;
        }
        if (files_.write(copy_path_, text, problem))
        {
            copied_ = std::move(text);
            return;
        }
    }
    catch (const std::exception& refusal)
    {
        problem = refusal.what();
    }
    SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                "the copy of the unsaved project could not be written to '{}': {}; it is tried "
                "again in a minute",
                copy_path_, problem);
}

void ProjectKeeper::close()
{
    if (!left_behind_.empty())
    {
        // Nobody answered yet whether that work is wanted.
        return;
    }
    copied_.clear();
    const std::string problem = files_.remove(copy_path_);
    if (!problem.empty())
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the copy of the project '{}' could not be deleted: {}; the next start offers "
                    "it again",
                    copy_path_, problem);
    }
}
