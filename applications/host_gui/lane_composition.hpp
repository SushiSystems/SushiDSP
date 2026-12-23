/**************************************************************************/
/* lane_composition.hpp                                                   */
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
 * @file lane_composition.hpp
 * @brief Declares what is heard of a lane whose clips lie on top of each other.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "arrangement.hpp"

/// @brief Holds a stretch of a clip that is heard.
struct SoundingClip
{
        std::size_t clip = 0;              ///< Holds the clip's index on its lane.
        std::uint64_t start_frame = 0;     ///< Holds the timeline frame it is first heard at.
        std::uint64_t take_offset = 0;     ///< Holds the take frame heard there.
        std::uint64_t length_frames = 0;   ///< Holds how long it is heard.
        std::uint64_t fade_in_frames = 0;  ///< Holds the clip's own fade left at its beginning.
        std::uint64_t fade_out_frames = 0; ///< Holds the clip's own fade left at its end.
};

/// @brief Holds how long two rows are faded across each other where the heard one changes: 10 ms
/// at 48 kHz.
inline constexpr std::uint64_t K_ROW_JOIN_FRAMES = 480;

/// @brief Works out what a lane plays. At each frame the chosen row is heard, or the topmost one
/// with a clip there, and on a row the clip that starts last. Neighbours overlap by the stretch
/// they share, so that a TrackTimeline fades one into the other.
/// @return The stretches in the order they start: none inside another, no three at one frame.
/// @see applications/host_gui/README.md, "What a lane plays"
std::vector<SoundingClip> sounding_clips(const LaneState& lane);
