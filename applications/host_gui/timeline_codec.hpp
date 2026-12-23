/**************************************************************************/
/* timeline_codec.hpp                                                     */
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
 * @file timeline_codec.hpp
 * @brief Declares the functions that write a session timeline into a preset and read it back.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "session_timeline.hpp"

/// @brief Holds the session half of a preset, read and checked, so that a timeline is touched only
/// once the whole preset has parsed.
struct TimelinePlan
{
        /// @brief Holds one lane.
        struct Lane
        {
                std::size_t index = 0;                             ///< Holds the lane it restores.
                std::optional<std::string> name;                   ///< Holds the name, when given.
                std::optional<SessionTimeline::TrackColor> color;  ///< Holds the color, when given.
                float gain = 1.0f;                                 ///< Holds the lane's gain.
                float pan = 0.0f;                                  ///< Holds the lane's pan.
                bool muted = false;                                ///< Marks the lane muted.
                bool soloed = false;                               ///< Marks the lane soloed.
                LaneState state;                                   ///< Holds what it plays.
        };

        std::size_t track_count = 0;    ///< Holds how many lanes the timeline carries.
        std::vector<Lane> lanes;        ///< Holds the lanes the preset names.
        std::string take_folder;        ///< Holds the folder takes go to; "" for the default.
        double sample_rate = 0.0;       ///< Holds the rate of its frames; 0 for the session's.
        RulerSpan span;                 ///< Holds the stretch marked on the ruler.
        double beats_per_minute = 120.0;      ///< Holds the tempo.
        std::uint32_t beats_per_bar = 4;      ///< Holds the beats of a bar.
        std::uint32_t beat_unit = 4;          ///< Holds the note a beat stands for.
        bool metronome_enabled = false;       ///< Marks the click switched on.
        float metronome_level = 0.5f;         ///< Holds the click's level.
        double playback_speed = 1.0;          ///< Holds the playback speed.
};

/// @brief Writes a timeline's lanes, clips, ruler, tempo and take folder into a preset document.
void timeline_to_json(const SessionTimeline& session, nlohmann::json& document);

/// @brief Reads what timeline_to_json wrote. A key the document omits takes TimelinePlan's default,
/// and a preset without "track_count" carries every lane; what was filled in is logged once.
/// @throws std::runtime_error for a row the codec does not read.
TimelinePlan timeline_from_json(const nlohmann::json& document);

/// @brief Replaces a timeline's lanes, ruler and tempo with a plan's.
/// @param sample_rate The session's rate, which the plan's frames are converted to.
void apply_timeline(const TimelinePlan& plan, double sample_rate, SessionTimeline& session);
