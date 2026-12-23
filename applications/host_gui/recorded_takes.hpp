/**************************************************************************/
/* recorded_takes.hpp                                                     */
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
 * @file recorded_takes.hpp
 * @brief Declares how the passes of a recording become clips.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/nodes/capture/roll_log.hpp>

#include "arrangement.hpp"

/// @brief Holds a stretch of the timeline, its end not included.
struct TimelineStretch
{
        std::uint64_t begin_frame = 0; ///< Holds the first frame.
        std::uint64_t end_frame = 0;   ///< Holds the frame after the last.
};

/// @brief Says how a recording is cut into clips.
struct TakeCut
{
        std::uint64_t file_frames = 0;    ///< Holds how long the file is.
        std::uint64_t latency_frames = 0; ///< Holds how late the input arrives.
        std::uint64_t shortest_pass = 0;  ///< Holds the length a pass after the first needs.
        std::optional<TimelineStretch> punch; ///< Holds the stretch that is kept; nullopt for all.
};

/// @brief Turns each run of a recording into a clip that lies where it was played: a frame of the
/// input answers what was heard TakeCut::latency_frames earlier.
/// @param runs The runs, their stream frames counted from the file's first.
/// @param path The file.
/// @return The clips in the order they were played; a run nothing is left of gives none.
/// @see applications/host_gui/README.md, "Recording"
std::vector<ClipPlacement> takes_of(const std::vector<SushiDSP::RolledRun>& runs,
                                    const TakeCut& cut, const std::string& path);

/// @brief Returns the runs the tape rolled last without stopping: a loop's passes, or one run.
std::vector<SushiDSP::RolledRun> last_roll(const std::vector<SushiDSP::RolledRun>& runs);

/// @brief Finds where the first sound of a recording begins, with a short lead before it.
/// @param lead The frames kept before the sound.
/// @return The frame; samples.size() when the recording is silent.
std::size_t first_sound(const std::vector<float>& samples, std::size_t lead) noexcept;
