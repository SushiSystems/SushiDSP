/**************************************************************************/
/* benchmark_session.cpp                                                  */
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
 * @file benchmark_session.cpp
 * @brief Times a block of a full session as more of its tracks sound.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>

#include "applications/host_gui/rig_steps.hpp"
#include "audio_files.hpp"
#include "session.hpp"
#include "session_renderer.hpp"

namespace
{
    using SushiDSP::bench::K_BLOCK_SIZE;
    using SushiDSP::bench::K_SAMPLE_RATE;

    /// @brief Holds the frames of each track's take, ten seconds, which the tape repeats.
    constexpr std::uint64_t K_TAKE_FRAMES = 480000;

    /// @brief Holds the blocks rendered before the clock runs, past the time a silent rig takes to
    /// rest: three seconds.
    constexpr int K_SETTLING_BLOCKS = 563;

    /// @brief Holds a session of eight tracks, each with a pedal and an amplifier.
    class FullSession
    {
        public:
            /// @brief Builds the session and starts its tape.
            /// @param sounding How many tracks, from the first, hold a take.
            /// @param is_bypassed True plays the takes past the rigs, as a frozen track does.
            FullSession(std::size_t sounding, bool is_bypassed)
            {
                std::vector<float> noise(static_cast<std::size_t>(K_TAKE_FRAMES));
                std::uint32_t state = 1;
                for (float& sample : noise)
                {
                    state = state * 1664525u + 1013904223u;
                    sample = 0.2f * (static_cast<float>(state >> 8) / 8388608.0f - 1.0f);
                }
                files_.add("take.wav", K_SAMPLE_RATE, {noise});
                std::string error;
                while (session_.track_count() < Session::K_MAX_TRACKS)
                {
                    session_.add_track(error);
                }
                for (std::size_t track = 0; track < session_.track_count(); ++track)
                {
                    TestSupport::append_slot(session_.rig(track), "sushidsp.tubedreamer");
                    TestSupport::append_slot(session_.rig(track), "sushidsp.jmc80");
                    TrackStrip strip = session_.strip(track);
                    strip.rig_bypassed = is_bypassed;
                    session_.set_strip(track, strip);
                    if (track < sounding)
                    {
                        session_.timeline().place_clip(track, "take.wav", 0, error);
                    }
                }
                session_.timeline().set_span({0, K_TAKE_FRAMES, true, false});
                session_.timeline().transport().play();
                renderer_.prepare(K_BLOCK_SIZE);
                for (int block = 0; block < K_SETTLING_BLOCKS; ++block)
                {
                    render();
                }
            }

            /// @brief Renders one block.
            void render() noexcept
            {
                float* const outputs[2] = {left_.data(), right_.data()};
                renderer_.render(session_, nullptr, outputs, K_BLOCK_SIZE);
            }

        private:
            SushiDSP::host::InMemoryAudioFiles files_;
            Session session_{{K_SAMPLE_RATE, K_BLOCK_SIZE, 2},
                             SushiDSP::registry_node_catalogue(),
                             files_};
            SessionRenderer renderer_;
            std::vector<float> left_ = std::vector<float>(K_BLOCK_SIZE);
            std::vector<float> right_ = std::vector<float>(K_BLOCK_SIZE);
    };

    /// @brief Times a session and prints its row.
    void report(const char* name, std::size_t sounding, bool is_bypassed)
    {
        FullSession session(sounding, is_bypassed);
        const auto render = [&session]
        {
            session.render();
        };
        // 256 frames at 48 kHz leave the audio thread 5.33 ms for everything in the block.
        SushiDSP::bench::print(SushiDSP::bench::measure_unrecorded(name, K_BLOCK_SIZE,
                                                                   K_SAMPLE_RATE, render),
                               5.33);
    }

    const SushiDSP::bench::BenchmarkRegistration K_SESSION_CASES{
        "Session",
        []
        {
            report("Session, 1 of 8 rigs sounds", 1, false);
            report("Session, 2 of 8 rigs sound", 2, false);
            report("Session, 4 of 8 rigs sound", 4, false);
            report("Session, 8 of 8 rigs sound", 8, false);
            report("Session, 8 tracks past rigs", 8, true);
        }};
} // namespace
