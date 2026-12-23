/**************************************************************************/
/* clip_lanes.hpp                                                         */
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
 * @file clip_lanes.hpp
 * @brief Declares the interface of the arrangement's lanes and what lands on them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "arrangement.hpp"

/// @brief Names and colours the arrangement's lanes and puts files and takes on them. A lane out
/// of range reads as empty and refuses an edit. GUI thread only.
class ClipLanes
{
    public:
        /// @brief Holds a lane's colour, packed as 0xRRGGBBAA.
        using TrackColor = std::uint32_t;

        virtual ~ClipLanes() = default;

        /// @brief Counts the lanes.
        virtual std::size_t track_count() const noexcept = 0;

        /// @brief Reads a lane's name.
        virtual std::string track_name(std::size_t track) const = 0;

        /// @brief Renames a lane.
        virtual void set_track_name(std::size_t track, const std::string& name) = 0;

        /// @brief Reads a lane's colour.
        virtual TrackColor track_color(std::size_t track) const = 0;

        /// @brief Sets a lane's colour.
        virtual void set_track_color(std::size_t track, TrackColor color) = 0;

        /// @brief Reads the lane armed for recording, or nullopt when none is.
        virtual std::optional<std::size_t> record_track() const = 0;

        /// @brief Arms a lane for recording, or none.
        virtual void set_record_track(std::optional<std::size_t> track) = 0;

        /// @brief Reads the lane a take lands on: the armed one or, when none is, the selected one.
        virtual std::optional<std::size_t> landing_track() const = 0;

        /// @brief Puts a file on a lane as a clip beginning at a timeline frame.
        /// @param error_out Receives why it was refused.
        /// @return True when the lane holds the clip.
        virtual bool place_clip(std::size_t track, const std::string& path,
                                std::uint64_t start_frame, std::string& error_out) = 0;

        /// @brief Puts the takes of one recording on a lane, each over what it covers.
        /// @param error_out Receives why they were refused.
        /// @return True when the lane holds the takes.
        virtual bool place_takes(std::size_t track, const std::vector<ClipPlacement>& takes,
                                 std::string& error_out) = 0;
};
