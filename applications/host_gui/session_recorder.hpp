/**************************************************************************/
/* session_recorder.hpp                                                   */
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
 * @file session_recorder.hpp
 * @brief Declares the recording half of a session.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/nodes/capture/count_in.hpp>

#include "audio_files.hpp"
#include "clip_lanes.hpp"
#include "input_capture.hpp"
#include "recorded_takes.hpp"
#include "take_desk.hpp"
#include "take_recorder.hpp"
#include "tape_deck.hpp"
#include "wave_peaks.hpp"

/// @brief Records takes onto the lanes of a session: it runs the count-in, the two files, the
/// memory of the input and the cut into passes. The audio thread calls count_in() and write().
/// @see applications/host_gui/README.md, "Recording"
class SessionRecorder final : public TakeDesk
{
    public:
        /// @brief Holds the length a pass of a loop needs to count as one, in seconds.
        static constexpr double K_SHORTEST_PASS_SECONDS = 0.5;

        /// @param tape Runs the tape; it outlives the recorder.
        /// @param lanes Takes the takes; it outlives the recorder.
        /// @param files Holds the files; it outlives the recorder.
        SessionRecorder(const SushiDSP::PrepareInfo& info, TapeDeck& tape, ClipLanes& lanes,
                        SushiDSP::host::AudioFiles& files);

        bool arm_recording(const std::string& take_name, std::string& error_out) override;
        void stop_recording(std::string* error_out = nullptr) override;
        bool poll_recording(std::string& error_out) override;
        bool recording() const noexcept override;
        std::uint32_t count_in_beats_left() const noexcept override;
        std::uint64_t lost_blocks() const noexcept override;
        std::optional<LiveTake> live_take() const override;
        bool remembers_input() const noexcept override;
        bool capture_input(const std::string& take_name, std::string& error_out) override;
        std::uint32_t count_in_bars() const noexcept override;
        void set_count_in_bars(std::uint32_t bars) noexcept override;
        std::string take_folder() const override;
        void set_take_folder(const std::string& path) override;

        /// @brief Takes the folder a project names, or the host's own when that one is on a
        /// computer nobody chose here.
        void restore_take_folder(const std::string& path);

        /// @brief Names the folder takes go to while take_folder() names none.
        void set_default_take_folder(const std::string& path);

        /// @brief Remembers the last seconds of the input from now on: four bytes a sample.
        /// @pre No audio thread writes yet.
        void remember_input(double seconds);

        /// @brief Sets how late the input arrives: what a take is moved back by, in frames.
        void set_input_latency(std::uint64_t frames) noexcept;

        /// @brief Reads how late the input arrives, in frames.
        std::uint64_t input_latency() const noexcept;

        /// @brief Returns the count-in, which the audio thread runs.
        SushiDSP::CountIn& count_in() noexcept;

        /// @brief Adds a block to the take and to the memory. Audio thread: allocates nothing and
        /// never waits.
        /// @param heard The mix, one pointer a channel.
        /// @param played The guitar's channel, or nullptr when nothing is plugged in.
        /// @param rolling True when the tape rolls over the block.
        /// @pre played is not nullptr while recording().
        void write(const float* const* heard, const float* played, std::uint32_t frames,
                   bool rolling) noexcept;

    private:
        /// @brief Returns the folder takes go to.
        const std::string& folder() const noexcept;

        /// @brief Says how a recording of a length is cut.
        TakeCut cut_of(std::uint64_t file_frames) const;

        /// @brief Writes what was captured into a file.
        /// @return False, with the reason, when it could not be written.
        bool write_capture(const std::string& path, const float* samples, std::size_t frames,
                           std::string& error_out);

        SushiDSP::PrepareInfo info_;
        TapeDeck& tape_;
        ClipLanes& lanes_;
        SushiDSP::host::AudioFiles& files_;
        TakeRecorder recorder_;
        SushiDSP::CountIn count_in_;
        std::unique_ptr<InputCapture> capture_;

        std::uint32_t count_in_bars_ = 0;
        std::uint64_t latency_ = 0;
        std::string folder_;
        std::string default_folder_;

        /// @brief Holds the lane of the take being recorded.
        std::optional<std::size_t> lane_;

        /// @brief Holds the picture of the take being recorded.
        WavePeaks live_peaks_;

        /// @brief Holds the memory's frame the take being recorded began at.
        std::uint64_t live_begin_ = 0;
};
