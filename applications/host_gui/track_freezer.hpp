/**************************************************************************/
/* track_freezer.hpp                                                      */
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
 * @file track_freezer.hpp
 * @brief Declares what renders tracks into files and plays them from there.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "arrangement.hpp"
#include "audio_files.hpp"
#include "freeze_desk.hpp"
#include "session.hpp"
#include "session_bounce.hpp"

/// @brief Renders one track at a time with the export's renderer and has the timeline play the
/// file. A track thaws by itself when its clips, its rig or its rig's switch change.
/// @see applications/host_gui/README.md, "Frozen tracks"
class TrackFreezer final : public FreezeDesk
{
    public:
        /// @brief Holds how often a frozen track's rig is compared, in seconds.
        static constexpr double K_COMPARE_SECONDS = 0.25;

        /// @param session The session; it is alive in every call but the destructor.
        /// @param folder The folder the files go to.
        /// @param hrtf_path The HRTF set the rendered rooms read; empty for none.
        /// @param files Holds the files; it outlives the object.
        TrackFreezer(Session& session, std::string folder, std::string hrtf_path,
                     SushiDSP::host::AudioFiles& files = SushiDSP::host::disk_audio_files());

        /// @brief Ends a running render and deletes the files it made.
        ~TrackFreezer();
        TrackFreezer(const TrackFreezer&) = delete;
        TrackFreezer& operator=(const TrackFreezer&) = delete;
        TrackFreezer(TrackFreezer&&) = delete;
        TrackFreezer& operator=(TrackFreezer&&) = delete;

        FreezeState freeze_state(std::size_t track) const override;
        bool freeze(std::size_t track, std::string& error_out) override;
        void thaw(std::size_t track) override;
        float freeze_progress() const override;

        /// @brief Takes a finished render over and thaws the tracks that changed. Call once per
        /// GUI frame.
        /// @param now The time, in seconds.
        /// @param error_out Receives why a render failed; left as it is otherwise.
        void poll(double now, std::string& error_out);

    private:
        /// @brief Holds what a track was when it was rendered.
        struct Rendered
        {
                std::string path; ///< Holds the file.
                std::string rig;  ///< Holds the rig, as its preset.
                LaneState lane;   ///< Holds the clips.
        };

        /// @brief Returns what a track is now.
        Rendered state_of(std::size_t track) const;

        /// @brief Reports whether a track's clips are still those of a render.
        bool has_clips_of(const Rendered& rendered, std::size_t track) const;

        /// @brief Finds the track a rig belongs to; tracks move when one is removed.
        std::optional<std::size_t> track_of(const RigController* rig) const;

        /// @brief Forgets a render and deletes its file.
        void drop(const RigController* rig);

        Session& session_;
        std::string folder_;
        std::string hrtf_path_;
        SushiDSP::host::AudioFiles& files_;
        SessionBounce bounce_;

        /// @brief Holds the frozen tracks by their rigs.
        std::map<const RigController*, Rendered> frozen_;

        /// @brief Names the rig being rendered, or nullptr.
        const RigController* rendering_ = nullptr;
        Rendered pending_;

        std::uint64_t file_count_ = 0;
        double compared_at_ = 0.0;
};
