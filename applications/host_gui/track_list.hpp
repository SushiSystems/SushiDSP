/**************************************************************************/
/* track_list.hpp                                                         */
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
 * @file track_list.hpp
 * @brief Declares the interface of the session's tracks: which there are and how they are mixed.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <string>

#include <SushiDSP/nodes/capture/track_player.hpp>

/// @brief Holds a track's strip: what the mixer does to the track's rig output.
struct TrackStrip
{
        float level_db = 0.0f;     ///< The fader, in decibels.
        float pan = 0.0f;          ///< The balance, -1 hard left to +1 hard right.
        bool muted = false;        ///< True when the track is dropped from the mix.
        bool soloed = false;       ///< True when the track is one of the only ones heard.
        bool rig_bypassed = false; ///< True when the track's audio does not run through its rig.
        bool switched_off = false; ///< True when the track is silent and nothing of it is computed.
};

/// @brief Reads and edits the session's tracks. GUI thread only.
class TrackList
{
    public:
        /// @brief Caps the tracks a session carries.
        static constexpr std::size_t K_MAX_TRACKS = SushiDSP::TrackPlayer::K_MAX_TRACKS;

        virtual ~TrackList() = default;

        /// @brief Counts the tracks.
        virtual std::size_t track_count() const noexcept = 0;

        /// @brief Adds a track with an empty rig at the end.
        /// @param error_out Receives the reason when the session is full.
        /// @return True when the session carries one more track.
        virtual bool add_track(std::string& error_out) = 0;

        /// @brief Removes a track, its lane and its rig; the tracks after it move down one. The
        /// last track is never removed.
        /// @param delete_files True also deletes the files only that lane's clips read.
        /// @param error_out Receives the reason when the track is not removed.
        /// @return True when the track is gone.
        virtual bool remove_track(std::size_t index, bool delete_files,
                                  std::string& error_out) = 0;

        /// @brief Reports which track the rig view shows and the live input feeds.
        virtual std::size_t selected() const noexcept = 0;

        /// @brief Selects a track; an index past the last selects the last.
        virtual void select(std::size_t index) = 0;

        /// @brief Reads a track's strip.
        /// @pre index is below track_count().
        virtual const TrackStrip& strip(std::size_t index) const = 0;

        /// @brief Replaces a track's strip; an index out of range does nothing.
        virtual void set_strip(std::size_t index, const TrackStrip& strip) = 0;

        /// @brief Reads how loud a track was since the last call, behind its fader, and starts
        /// over.
        /// @pre index is below track_count().
        virtual float take_track_peak(std::size_t index) = 0;

        /// @brief Reads the path of the preset a track's rig was loaded from; empty when none.
        /// @pre index is below track_count().
        virtual const std::string& preset_path(std::size_t index) const = 0;
};
