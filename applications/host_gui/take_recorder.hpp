/**************************************************************************/
/* take_recorder.hpp                                                      */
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
 * @file take_recorder.hpp
 * @brief Declares the recorder of a session, which writes both legs of a take.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/nodes/capture/recording_bus.hpp>
#include <SushiDSP/nodes/capture/roll_log.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

#include "audio_files.hpp"

/// @brief Returns where the dry file of a take goes: a name that is taken gets a number, "-2" and
/// on, so a take never replaces another.
std::string free_take_path(const SushiDSP::host::AudioFiles& files, const std::string& folder,
                           const std::string& wanted_name);

/// @brief Writes what was played and what was heard into two files, and notes where the tape
/// stood meanwhile. The control thread arms and stops it; the audio thread writes.
class TakeRecorder
{
    public:
        /// @brief Holds a take, finished or still running.
        struct Recording
        {
                std::string dry_path;                    ///< Holds the file of what was played.
                std::uint64_t frames = 0;                ///< Counts the frames in it.
                std::vector<SushiDSP::RolledRun> runs;   ///< Holds where the tape stood.
        };

        /// @param files Writes the files; it outlives the recorder.
        TakeRecorder(const SushiDSP::PrepareInfo& info, SushiDSP::host::AudioFiles& files);

        /// @brief Opens the two files of a take. A name whose files exist gets a number, so a take
        /// never replaces another.
        /// @param error_out Receives why the files could not be opened.
        /// @return True when the take records.
        bool arm(const std::string& folder, const std::string& name, std::string& error_out);

        /// @brief Closes both files.
        /// @return The take; its dry_path is empty when nothing was armed.
        Recording stop();

        /// @brief Reads the take so far.
        Recording so_far() const;

        /// @brief Reports whether a take is being written.
        bool recording() const noexcept;

        /// @brief Reports whether a file could not be written.
        bool failed() const noexcept;

        /// @brief Counts the blocks lost to a slow disk since the recorder was built.
        std::uint64_t lost_blocks() const noexcept;

        /// @brief Adds a block to the take. Audio thread: allocates nothing and never waits.
        /// @param heard The mix, one pointer a channel.
        /// @param played The guitar's channel.
        /// @param rolling True when the tape rolls over the block.
        void write(const float* const* heard, const float* played, std::uint32_t frames,
                   const SushiDSP::Transport& transport, bool rolling) noexcept;

    private:
        SushiDSP::host::AudioFiles& files_;
        SushiDSP::RecordingBus bus_;
        SushiDSP::RollLog runs_;

        /// @brief Counts the frames both files took since the take was armed.
        std::atomic<std::uint64_t> written_{0};

        std::string dry_path_;
};
