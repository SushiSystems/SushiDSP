/**************************************************************************/
/* take_recorder.cpp                                                      */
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
 * @file take_recorder.cpp
 * @brief Implements the recorder of a session.
 * @author Mustafa Garip & Sushi Systems
 */

#include "take_recorder.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

namespace
{
    /// @brief Joins a folder and a file name the way the recording bus does.
    std::string joined(const std::string& folder, const std::string& file_name)
    {
        const bool closed = folder.empty() || folder.back() == '/' || folder.back() == '\\';
        return closed ? folder + file_name : folder + '/' + file_name;
    }

    /// @brief Returns the first name whose files do not exist: the wanted one, then "-2" and on.
    std::string free_name(const SushiDSP::host::AudioFiles& files, const std::string& folder,
                          const std::string& wanted)
    {
        std::string name = wanted;
        for (std::size_t number = 2; files.exists(joined(folder, name + "-dry.wav")) ||
                                     files.exists(joined(folder, name + "-processed.wav"));
             ++number)
        {
            name = wanted + "-" + std::to_string(number);
        }
        return name;
    }
} // namespace

std::string free_take_path(const SushiDSP::host::AudioFiles& files, const std::string& folder,
                           const std::string& wanted_name)
{
    return joined(folder, free_name(files, folder, wanted_name) + "-dry.wav");
}

TakeRecorder::TakeRecorder(const SushiDSP::PrepareInfo& info, SushiDSP::host::AudioFiles& files)
    : files_(files), bus_(std::max(1u, info.channels), info.sample_rate,
                          SushiDSP::RecordingBus::K_RING_CAPACITY_FRAMES,
                          SushiDSP::RecordingBus::K_RING_CAPACITY_FRAMES, files.writer_opener())
{

}

bool TakeRecorder::arm(const std::string& folder, const std::string& name, std::string& error_out)
{
    if (name.empty())
    {
        error_out = "a take needs a name";
        return false;
    }
    const std::string free = free_name(files_, folder, name);
    runs_.clear();
    written_.store(0, std::memory_order_relaxed);
    if (!bus_.arm(folder, free))
    {
        error_out = "could not open the take files in '" + folder + "'";
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY,
                     "recording '{}' could not open its take files in '{}'; nothing is armed",
                     free, folder);
        return false;
    }
    dry_path_ = joined(folder, free + "-dry.wav");
    return true;
}

TakeRecorder::Recording TakeRecorder::stop()
{
    bus_.stop();
    Recording recording = so_far();
    dry_path_.clear();
    return recording;
}

TakeRecorder::Recording TakeRecorder::so_far() const
{
    return {dry_path_, written_.load(std::memory_order_acquire), runs_.runs()};
}

bool TakeRecorder::recording() const noexcept
{
    return bus_.is_recording();
}

bool TakeRecorder::failed() const noexcept
{
    return bus_.failed();
}

std::uint64_t TakeRecorder::lost_blocks() const noexcept
{
    return bus_.dropped_blocks();
}

void TakeRecorder::write(const float* const* heard, const float* played, std::uint32_t frames,
                         const SushiDSP::Transport& transport, bool rolling) noexcept
{
    if (!bus_.is_recording() || !bus_.write(heard, played, frames))
    {
        return;
    }
    const std::uint64_t first = written_.load(std::memory_order_relaxed);
    if (rolling)
    {
        runs_.note(first, transport, frames);
    }
    written_.store(first + frames, std::memory_order_release);
}
