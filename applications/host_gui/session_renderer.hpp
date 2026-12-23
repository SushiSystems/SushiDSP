/**************************************************************************/
/* session_renderer.hpp                                                   */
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
 *  @file session_renderer.hpp
 *  @brief Declares the one place a block of the session is rendered: every track through its rig.
 *  @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/core/level_probe.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/foundation/core/rt_counter.hpp>
#include <SushiDSP/foundation/core/rt_counter_report.hpp>

#include "session.hpp"

/// @brief Renders one block of a session: each track's lane, and the live input on the selected
/// track, through that track's rig and strip into the mix, then the recorder, the master, the
/// click and the transport. A rig that is fed nothing rests once its tail has ended. The device
/// callback and the export both call it. Audio thread; allocation-free after prepare().
/// @see docs/agent/2026_10_13_TRACK_RIGS_AND_PLUGIN/SPEC.md, section 4.2
class SessionRenderer
{
    public:
        /// @brief Counts the channels a rig takes and gives.
        static constexpr std::uint32_t K_CHANNELS = 2;

        /// @brief Holds the level under which a rig that is fed nothing counts as silent, linear:
        /// -120 dBFS.
        static constexpr float K_REST_LEVEL = 1.0e-6f;

        /// @brief Holds how long a rig stays silent before it rests, in seconds: longer than the
        /// gap between two repeats of any delay.
        static constexpr double K_TAIL_HOLD_SECONDS = 2.0;

        /// @brief Holds what render() counts instead of logging.
        struct Counters
        {
                /// @brief Blocks longer than the prepared size, whose tail was not rendered; the
                /// peak is the longest block asked.
                SushiDSP::RtCounter cut_block;

                /// @brief Adds the counter to @p reporter under its name.
                void add_to(SushiDSP::RtCounterReporter& reporter) const
                {
                    reporter.add("cut_block", cut_block);
                }
        };

        /// @brief Returns what render() counted; read it on the control thread.
        [[nodiscard]] const Counters& counters() const noexcept;

        /// @brief Sizes the block buffers; control thread.
        /// @param max_block_frames The longest block render() will see.
        void prepare(std::uint32_t max_block_frames);

        /// @brief Renders one block into the master.
        /// @param session The session; its audio table and its timeline are read.
        /// @param live The live input, K_CHANNELS pointers of frames samples, or nullptr for
        /// silence.
        /// @param outputs K_CHANNELS writable buffers of frames samples; overwritten.
        /// @param frames The block length, at most the prepared one; a longer block is cut and
        /// counted in counters().cut_block.
        /// @pre prepare() has run.
        void render(Session& session, const float* const* live, float* const* outputs,
                    std::uint32_t frames) noexcept;

    private:
        /// @brief Holds a stretch of a block over which the tape rolls or does not.
        struct Run
        {
                std::uint32_t offset = 0; ///< Holds the stretch's first frame in the block.
                std::uint32_t frames = 0; ///< Holds how long it is.
                bool rolling = false;     ///< Marks the tape as rolling.
        };

        /// @brief Holds how long a track's rig has been silent.
        struct Rest
        {
                const SushiDSP::RigGraph* graph = nullptr; ///< Names the rig it was counted on.
                std::uint64_t quiet_frames = 0;            ///< Counts its silent frames in a row.
        };

        /// @brief Renders a stretch of a block.
        void render_run(Session& session, const float* const* live, float* const* outputs,
                        const Run& run) noexcept;

        /// @brief Adds one track to the mix.
        /// @param played The live input the track is fed, or nullptr.
        /// @param mix The mix's channels at the run's first frame.
        void render_track(Session& session, std::uint32_t index, const float* const* played,
                          float* const* mix, const Run& run) noexcept;

        /// @brief Reports whether a rig need not run: it is fed nothing and its tail has ended.
        /// @param fed True when a clip or the guitar reaches the rig in this run.
        bool is_at_rest(std::uint32_t index, const SushiDSP::RigGraph* graph, bool fed,
                        std::uint32_t frames, double sample_rate) noexcept;

        /// @brief Adds two channels to the mix at a strip's gains.
        /// @param meter Takes their peak before the gains; nullptr adds nothing.
        /// @return The peak.
        static float mix_track(const float* const* from, const std::array<float, 2>& gains,
                               float* const* mix, std::uint32_t frames,
                               SushiDSP::LevelProbe* meter) noexcept;

        /// @brief Returns one channel of a scratch bus.
        float* channel(std::vector<float>& bus, std::uint32_t index) noexcept;

        /// @brief Holds what render() counted.
        Counters counters_;

        /// @brief Holds the interned lane name of each track, for the profiler.
        std::array<std::uint32_t, Session::K_MAX_TRACKS> track_lanes_{};

        /// @brief Holds how long each track's rig has been silent.
        std::array<Rest, Session::K_MAX_TRACKS> rests_{};

        /// @brief Bounds the block length prepare() sized the buffers for.
        std::uint32_t max_block_ = 0;

        /// @brief Stores a track's input, K_CHANNELS blocks.
        std::vector<float> input_;

        /// @brief Stores a track's lane, K_CHANNELS blocks.
        std::vector<float> lane_;

        /// @brief Stores a track's rig output, K_CHANNELS blocks.
        std::vector<float> rig_out_;

        /// @brief Stores a block of silence, the recorder's dry leg when nothing is plugged in.
        std::vector<float> silence_;
};
