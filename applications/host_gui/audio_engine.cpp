/**************************************************************************/
/* audio_engine.cpp                                                       */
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
 * @file audio_engine.cpp
 * @brief Implements the host's audio.
 * @author Mustafa Garip & Sushi Systems
 */

#include "audio_engine.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include <SushiDSP/foundation/audio_format/channel_selection.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/room/room_node.hpp>

#include "host_gui_log_category.hpp"
#include "session_file.hpp"

namespace
{
    /// @brief Holds the time between two lines about the host's counters.
    constexpr std::chrono::seconds K_REPORT_PERIOD{5};

    /// @brief Holds how much of the guitar is remembered for a capture, in seconds.
    constexpr double K_REMEMBERED_SECONDS = 300.0;

    /// @brief Converts decibels to a linear gain.
    float gain_of(float decibels) noexcept
    {
        return std::pow(10.0f, decibels / 20.0f);
    }

    /// @brief Writes a session out; empty when there is none or it cannot be written.
    std::string document_of(const Session* session)
    {
        if (session == nullptr)
        {
            return "";
        }
        try
        {
            return session_to_json(*session);
        }
        catch (const std::exception& error)
        {
            SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY,
                         "the session could not be written out for the new device: {}; the new "
                         "device starts with an empty one",
                         error.what());
            return "";
        }
    }
} // namespace

AudioEngine::AudioEngine(OpenDevice open) : open_(std::move(open))
{

}

AudioEngine::~AudioEngine()
{
    if (device_ != nullptr)
    {
        device_->stop();
    }
}

bool AudioEngine::connect(const DeviceChoice& choice, std::string& note_out)
{
    note_out.clear();
    if (session_ != nullptr)
    {
        carried_ = document_of(session_.get());
    }

    // Two drivers may hold one sound card, so the old device goes before the new one opens.
    device_report_.reset();
    host_report_.reset();
    if (device_ != nullptr)
    {
        device_->stop();
        device_.reset();
    }
    session_.reset();
    try
    {
        device_ = open_(choice);
        prepare(choice);
        if (!carried_.empty())
        {
            try
            {
                session_from_json(*session_, carried_);
            }
            catch (const std::exception& error)
            {
                note_out = std::string("The rig did not carry over: ") + error.what();
                SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY,
                             "the session was refused at the new device's rate: {}; an empty one "
                             "plays",
                             error.what());
                new_project(*session_);
            }
        }
        device_->start(
            [this](const float* const* inputs, float* const* outputs, std::uint32_t frames)
            {
                render(inputs, outputs, frames);
            });
        watch_counters();
    }
    catch (const std::exception& error)
    {
        note_out = error.what();
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY,
                     "the audio device could not be opened or the session built: {}; no device is "
                     "connected",
                     error.what());
        device_.reset();
        session_.reset();
        return false;
    }
    carried_.clear();
    ++connections_;
    return true;
}

void AudioEngine::prepare(const DeviceChoice& choice)
{
    format_ = device_->format();
    routing_.input = SushiDSP::channel_selection_input_index(choice.input);
    routing_.output = choice.output;
    routing_.device_inputs = format_.input_channels;
    routing_.device_outputs = std::max(1u, format_.output_channels);
    routing_.rig_channels =
        std::min<std::uint32_t>(routing_.device_outputs, SushiDSP::RigGraph::K_MAX_CHANNELS);
    if (!SushiDSP::rig_output_adapts_to_device(routing_.rig_channels, routing_.device_outputs))
    {
        throw std::runtime_error("no channel adaptation rule from the rig's " +
                                 std::to_string(routing_.rig_channels) +
                                 " output channels to the device's " +
                                 std::to_string(routing_.device_outputs));
    }
    session_ = std::make_unique<Session>(
        SushiDSP::PrepareInfo{format_.sample_rate, format_.block_size, routing_.rig_channels},
        SushiDSP::registry_node_catalogue(), SushiDSP::host::disk_audio_files(),
        make_background_take_reader);
    session_->timeline().recorder().remember_input(K_REMEMBERED_SECONDS);
    publish_latency();
    renderer_.prepare(format_.block_size);

    // The session renders two channels whatever the device takes of them.
    constexpr std::uint32_t K_CHANNELS = SessionRenderer::K_CHANNELS;
    input_.assign(format_.block_size, 0.0f);
    second_input_.assign(format_.block_size, 0.0f);
    output_.assign(static_cast<std::size_t>(format_.block_size) * K_CHANNELS, 0.0f);
    output_pointers_.resize(K_CHANNELS);
    output_readers_.resize(K_CHANNELS);
    for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
    {
        output_pointers_[channel] =
            output_.data() + static_cast<std::size_t>(channel) * format_.block_size;
        output_readers_[channel] = output_pointers_[channel];
    }
}

void AudioEngine::publish_latency() noexcept
{
    if (session_ == nullptr)
    {
        return;
    }
    // A note answers what left one buffer ago and arrives one buffer later.
    const double frames = 2.0 * format_.block_size + extra_latency_ * format_.sample_rate;
    session_->timeline().recorder().set_input_latency(
        static_cast<std::uint64_t>(std::max(0.0, std::round(frames))));
}

void AudioEngine::set_extra_latency(double seconds) noexcept
{
    extra_latency_ = seconds;
    publish_latency();
}

void AudioEngine::watch_counters()
{
    device_report_.emplace();
    device_report_->add_device(*device_);
    host_report_.emplace(K_REPORT_PERIOD);
    renderer_.counters().add_to(*host_report_);
    session_->timeline().player().counters().add_to(*host_report_);
    SushiDSP::room::RoomNode::counters().add_to(*host_report_);
    host_report_->add("oversize_callback", oversize_callback_);
    Session& session = *session_;
    host_report_->add("recorder_dropped_blocks",
                      [&session]
                      {
                          return session.timeline().recorder().lost_blocks();
                      });
}

void AudioEngine::render(const float* const* inputs, float* const* outputs,
                         std::uint32_t frames) noexcept
{
    if (frames > input_.size())
    {
        oversize_callback_.note(frames);
        for (std::uint32_t channel = 0; channel < routing_.device_outputs; ++channel)
        {
            std::fill_n(outputs[channel], frames, 0.0f);
        }
        return;
    }
    if (inputs == nullptr || routing_.device_inputs == 0)
    {
        std::fill_n(input_.data(), frames, 0.0f);
        std::fill_n(second_input_.data(), frames, 0.0f);
    }
    else
    {
        // A mono device repeats its channel; a stereo one gives the other input.
        const bool stereo = routing_.device_inputs >= 2;
        const std::size_t first = stereo ? routing_.input : 0;
        const std::size_t second = stereo ? (first == 0 ? 1 : 0) : 0;
        std::copy_n(inputs[first], frames, input_.data());
        std::copy_n(inputs[second], frames, second_input_.data());
    }
    float* const live[SessionRenderer::K_CHANNELS] = {input_.data(), second_input_.data()};
    input_gain_.apply(live, SessionRenderer::K_CHANNELS, frames);
    input_probe_.report(live[0], frames);
    input_tap_.write(live[0], frames);

    const float* const heard[SessionRenderer::K_CHANNELS] = {live[0], live[1]};
    renderer_.render(*session_, heard, output_pointers_.data(), frames);
    output_gain_.apply(output_pointers_.data(), SessionRenderer::K_CHANNELS, frames);
    output_probe_.report(output_pointers_[0], frames);
    output_probe_.report(output_pointers_[1], frames);
    SushiDSP::write_rig_output_to_device(output_readers_.data(), routing_.rig_channels, outputs,
                                         routing_.device_outputs, frames, routing_.output);
}

Session* AudioEngine::session() noexcept
{
    return session_.get();
}

std::uint64_t AudioEngine::connections() const noexcept
{
    return connections_;
}

const SushiDSP::DeviceFormat& AudioEngine::format() const noexcept
{
    return format_;
}

void AudioEngine::poll()
{
    const SushiDSP::RtCounterReporter::Clock::time_point now =
        SushiDSP::RtCounterReporter::Clock::now();
    if (device_report_.has_value())
    {
        device_report_->poll(now);
    }
    core_report_.poll(now);
    if (host_report_.has_value())
    {
        const std::string line = host_report_->poll(now);
        if (!line.empty())
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "{}", line);
        }
    }
    if (session_ != nullptr)
    {
        session_->reclaim();
    }
}

void AudioEngine::set_input_level_db(float decibels) noexcept
{
    input_level_db_ = decibels;
    input_gain_.set(gain_of(decibels));
}

float AudioEngine::input_level_db() const noexcept
{
    return input_level_db_;
}

void AudioEngine::set_output_level_db(float decibels) noexcept
{
    output_level_db_ = decibels;
    publish_output_gain();
}

float AudioEngine::output_level_db() const noexcept
{
    return output_level_db_;
}

void AudioEngine::set_muted(bool muted) noexcept
{
    muted_ = muted;
    publish_output_gain();
}

bool AudioEngine::muted() const noexcept
{
    return muted_;
}

void AudioEngine::publish_output_gain() noexcept
{
    output_gain_.set(muted_ ? 0.0f : gain_of(output_level_db_));
}

float AudioEngine::take_input_peak() noexcept
{
    return input_probe_.read_peak();
}

float AudioEngine::take_output_peak() noexcept
{
    return output_probe_.read_peak();
}

const InputTap& AudioEngine::input_tap() const noexcept
{
    return input_tap_;
}
