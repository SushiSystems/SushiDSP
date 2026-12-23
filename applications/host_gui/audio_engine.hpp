/**************************************************************************/
/* audio_engine.hpp                                                       */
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
 * @file audio_engine.hpp
 * @brief Declares the host's audio: the device, the session it plays and the levels between them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/audio_device.hpp>
#include <SushiDSP/foundation/core/core_counter_report.hpp>
#include <SushiDSP/foundation/core/level_probe.hpp>
#include <SushiDSP/foundation/core/rt_counter.hpp>
#include <SushiDSP/foundation/core/rt_counter_report.hpp>
#include <SushiDSP/foundation/device/device_counter_report.hpp>

#include "audio_devices.hpp"
#include "audio_levels.hpp"
#include "gain_ramp.hpp"
#include "pitch_tracker.hpp"
#include "session.hpp"
#include "session_renderer.hpp"

/// @brief Plays a session through a device. It owns both, and what the audio thread touches
/// between them: the input's and the output's level, their meters and the tuner's tap.
/// Everything but the callback is called on the control thread.
class AudioEngine final : public AudioLevels
{
    public:
        /// @brief Opens the device a choice names, or throws std::exception.
        using OpenDevice =
            std::function<std::unique_ptr<SushiDSP::AudioDevice>(const DeviceChoice& choice)>;

        /// @brief Builds an empty session prepared at a device's rate, block and width.
        using MakeSession =
            std::function<std::unique_ptr<Session>(const SushiDSP::PrepareInfo& info)>;

        /// @brief Builds an engine that plays nothing until connect().
        AudioEngine(OpenDevice open, MakeSession make);

        /// @brief Stops the device before anything its callback reads goes away.
        ~AudioEngine();

        AudioEngine(const AudioEngine&) = delete;
        AudioEngine& operator=(const AudioEngine&) = delete;
        AudioEngine(AudioEngine&&) = delete;
        AudioEngine& operator=(AudioEngine&&) = delete;

        /// @brief Opens a device and plays the session through it. The session on show carries
        /// over: it is written out and read back at the new device's rate.
        /// @param note_out Receives why it failed, or what did not carry over.
        /// @return False when no device plays; the engine then holds no session either, and the
        /// next device that opens plays the one it held.
        bool connect(const DeviceChoice& choice, std::string& note_out);

        /// @brief Returns the session, or nullptr while no device plays.
        Session* session() noexcept;

        /// @brief Counts the devices connected so far, which tells one session from the next.
        std::uint64_t connections() const noexcept;

        /// @brief Reads the format the device plays at.
        /// @pre session() is not nullptr.
        const SushiDSP::DeviceFormat& format() const noexcept;

        /// @brief Logs the counters that moved and frees what the audio thread is done with. Call
        /// once per GUI frame.
        void poll();

        void set_input_level_db(float decibels) noexcept override;
        float input_level_db() const noexcept override;
        void set_output_level_db(float decibels) noexcept override;
        float output_level_db() const noexcept override;
        float take_input_peak() noexcept override;
        float take_output_peak() noexcept override;

        /// @brief Sets what the converters add to the delay the device reports, in seconds, which
        /// a take is moved back by as well.
        void set_extra_latency(double seconds) noexcept;

        /// @brief Silences the output, for tuning.
        void set_muted(bool muted) noexcept;

        /// @brief Reports whether the output is silenced.
        bool muted() const noexcept;

        /// @brief Returns the input's latest samples, for the tuner.
        const InputTap& input_tap() const noexcept;

    private:
        /// @brief Holds how the device's channels meet the rig's.
        struct Routing
        {
                std::size_t input = 0;                 ///< Holds the guitar's channel.
                std::uint32_t device_inputs = 0;       ///< Counts the device's inputs.
                std::uint32_t device_outputs = 0;      ///< Counts the device's outputs.
                std::uint32_t rig_channels = 0;        ///< Counts the rig's outputs.
                SushiDSP::ChannelSelection output{};   ///< Holds where the rig is heard.
        };

        /// @brief Builds the session a device plays and sizes the buffers.
        void prepare(const DeviceChoice& choice);

        /// @brief Tells the recorder how late the input arrives after what was heard.
        void publish_latency() noexcept;

        /// @brief Builds the reporters over the counters the new session moves.
        void watch_counters();

        /// @brief Renders one block. Audio thread: allocates nothing and never waits.
        void render(const float* const* inputs, float* const* outputs,
                    std::uint32_t frames) noexcept;

        /// @brief Publishes the output's gain from its level and the mute.
        void publish_output_gain() noexcept;

        OpenDevice open_;
        MakeSession make_;
        SushiDSP::DeviceFormat format_{};
        Routing routing_;
        std::unique_ptr<Session> session_;

        /// @brief Holds the session written out while no device plays it.
        std::string carried_;
        SessionRenderer renderer_;

        std::vector<float> input_;
        std::vector<float> second_input_;
        std::vector<float> output_;
        std::vector<float*> output_pointers_;
        std::vector<const float*> output_readers_;

        GainRamp input_gain_;
        GainRamp output_gain_;
        float input_level_db_ = 0.0f;
        float output_level_db_ = 0.0f;
        bool muted_ = false;
        double extra_latency_ = 0.0;

        SushiDSP::LevelProbe input_probe_;
        SushiDSP::LevelProbe output_probe_;
        InputTap input_tap_;

        SushiDSP::RtCounter oversize_callback_;
        SushiDSP::CoreCounterReport core_report_;
        std::optional<SushiDSP::DeviceCounterReport> device_report_;
        std::optional<SushiDSP::RtCounterReporter> host_report_;
        std::uint64_t connections_ = 0;

        // The callback reads every member above, so the device is the first to be destroyed.
        std::unique_ptr<SushiDSP::AudioDevice> device_;
};
