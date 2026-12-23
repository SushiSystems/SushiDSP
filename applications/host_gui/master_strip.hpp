/**************************************************************************/
/* master_strip.hpp                                                       */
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
 * @file master_strip.hpp
 * @brief Declares the strip the whole mix runs through.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/nodes/master/ceiling_limiter.hpp>
#include <SushiDSP/nodes/master/loudness_meter.hpp>

#include "gain_ramp.hpp"
#include "master_desk.hpp"

/// @brief Fades a stage of the strip in and out, so that its switch is not heard. A stage that is
/// out and faded need not run.
class StageSwitch
{
    public:
        /// @brief Switches the stage; any thread.
        void set(bool is_on) noexcept;

        /// @brief Reads the switch; any thread.
        bool is_on() const noexcept;

        /// @brief Reports whether the stage has to run for the next block. Audio thread.
        bool runs() noexcept;

        /// @brief Replaces the mix by the stage's output as far as the switch has moved. Audio
        /// thread.
        /// @param mix The mix, which receives the result.
        /// @param stage What the stage made of it.
        /// @param step How far the switch moves in a sample.
        void blend(float* const* mix, const float* const* stage, std::uint32_t channels,
                   std::uint32_t frames, float step) noexcept;

    private:
        std::atomic<bool> on_{false};

        /// @brief Holds how far the stage is in, 0 to 1; below 0 before the first block.
        float amount_ = -1.0f;
};

/// @brief Runs a mono rack unit twice, once a side, behind one set of controls.
class StereoUnit
{
    public:
        /// @brief Builds the unit of a descriptor for a session.
        StereoUnit(const SushiDSP::NodeDescriptor& descriptor, const SushiDSP::PrepareInfo& info);

        /// @brief Sets the switch and the controls. GUI thread.
        void set(const MasterUnit& unit) noexcept;

        /// @brief Counts the frames the unit holds the mix back; 0 while it is out.
        std::uint32_t latency_frames() const noexcept;

        /// @brief Runs the mix through the unit in place. Audio thread: allocates nothing.
        /// @param scratch Two buffers as long as the block.
        /// @param step How far the switch moves in a sample.
        void process(float* const* mix, float* const* scratch, std::uint32_t frames,
                     float step) noexcept;

    private:
        /// @brief Holds one control on its way to the audio thread.
        struct Control
        {
                std::atomic<float> wanted{0.0f}; ///< Holds where the GUI thread set it.
                float applied = 0.0f;            ///< Holds what the nodes were last given.
        };

        std::array<std::unique_ptr<SushiDSP::AudioNode>, 2> sides_;
        std::vector<Control> controls_;
        StageSwitch switch_;
        std::uint32_t latency_ = 0;
};

/// @brief Runs the whole mix through the Program EQ, the FET Limiter, the fader and the ceiling,
/// and measures what comes out. The GUI thread sets it through MasterDesk; the audio thread runs
/// process().
/// @see applications/host_gui/README.md, "The master"
class MasterStrip final : public MasterDesk
{
    public:
        /// @brief Counts the channels.
        static constexpr std::uint32_t K_CHANNELS = 2;

        /// @brief Builds the strip at rest for a session.
        explicit MasterStrip(const SushiDSP::PrepareInfo& info);

        const MasterSettings& settings() const noexcept override;
        void set_settings(const MasterSettings& settings) override;
        SushiDSP::LoudnessReading loudness() const override;
        void restart_loudness() override;
        float take_ceiling_reduction_db() override;
        std::uint32_t latency_frames() const override;

        /// @brief Runs a block through the strip in place. Audio thread: allocates nothing and
        /// never waits.
        /// @param mix K_CHANNELS buffers of frames samples, no longer than the prepared block.
        /// @param rolling True when the tape rolls over the block. The measure of the whole song
        /// starts over each time the tape starts and rests while it stands.
        void process(float* const* mix, std::uint32_t frames, bool rolling) noexcept;

    private:
        /// @brief Measures what a block sounds like. What was played before the tape started is
        /// still on its way through the strip then, so the song begins that much later.
        void measure(const float* const* heard, std::uint32_t frames, bool rolling) noexcept;

        MasterSettings settings_;
        StereoUnit equalizer_;
        StereoUnit limiter_;
        GainRamp fader_;
        SushiDSP::CeilingLimiter ceiling_;
        StageSwitch ceiling_switch_;
        SushiDSP::LoudnessMeter meter_;

        /// @brief Holds the blocks a stage works on.
        std::array<std::vector<float>, K_CHANNELS> scratch_;

        /// @brief Holds how far a switch moves in a sample.
        float switch_step_ = 1.0f;

        bool has_played_ = false;
        bool was_rolling_ = false;

        /// @brief Marks a song whose first frame has not come out of the strip yet.
        bool song_waits_ = false;

        /// @brief Counts the frames until it does.
        std::uint32_t frames_to_song_ = 0;
};
