/**************************************************************************/
/* master_strip.cpp                                                       */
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
 * @file master_strip.cpp
 * @brief Implements the strip the whole mix runs through.
 * @author Mustafa Garip & Sushi Systems
 */

#include "master_strip.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>

namespace
{
    /// @brief Holds how long a switch of the strip takes, in seconds.
    constexpr double K_SWITCH_SECONDS = 0.01;

    /// @brief Returns the controls of a unit at their start.
    std::vector<float> starting_values(const SushiDSP::NodeDescriptor& descriptor)
    {
        std::vector<float> values;
        for (std::size_t index = 0; index < descriptor.parameter_count; ++index)
        {
            values.push_back(descriptor.parameters[index].default_value);
        }
        return values;
    }

    /// @brief Returns a gain in decibels as a factor.
    float gain_of(float decibels) noexcept
    {
        return std::pow(10.0f, decibels / 20.0f);
    }
} // namespace

MasterSettings default_master_settings()
{
    MasterSettings settings;
    settings.equalizer.values = starting_values(SushiDSP::program_eq_descriptor());
    settings.limiter.values = starting_values(SushiDSP::fet_limiter_descriptor());
    return settings;
}

void StageSwitch::set(bool is_on) noexcept
{
    on_.store(is_on, std::memory_order_relaxed);
}

bool StageSwitch::is_on() const noexcept
{
    return on_.load(std::memory_order_relaxed);
}

bool StageSwitch::runs() noexcept
{
    if (amount_ < 0.0f)
    {
        // Nothing was heard yet, so there is nothing to fade from.
        amount_ = is_on() ? 1.0f : 0.0f;
    }
    return is_on() || amount_ > 0.0f;
}

void StageSwitch::blend(float* const* mix, const float* const* stage, std::uint32_t channels,
                        std::uint32_t frames, float step) noexcept
{
    const float target = is_on() ? 1.0f : 0.0f;
    if (amount_ == target)
    {
        for (std::uint32_t channel = 0; channel < channels && target > 0.0f; ++channel)
        {
            std::copy_n(stage[channel], frames, mix[channel]);
        }
        return;
    }
    const float move = target > amount_ ? step : -step;
    float amount = amount_;
    for (std::uint32_t frame = 0; frame < frames; ++frame)
    {
        amount = std::clamp(amount + move, 0.0f, 1.0f);
        for (std::uint32_t channel = 0; channel < channels; ++channel)
        {
            mix[channel][frame] += amount * (stage[channel][frame] - mix[channel][frame]);
        }
    }
    amount_ = amount;
}

StereoUnit::StereoUnit(const SushiDSP::NodeDescriptor& descriptor,
                       const SushiDSP::PrepareInfo& info)
    : controls_(descriptor.parameter_count)
{
    for (std::unique_ptr<SushiDSP::AudioNode>& side : sides_)
    {
        side = descriptor.make({info.sample_rate, info.max_block, 1});
        side->prepare({info.sample_rate, info.max_block, 1});
    }
    latency_ = sides_[0]->latency_samples();
    for (std::size_t index = 0; index < controls_.size(); ++index)
    {
        const float start = descriptor.parameters[index].default_value;
        controls_[index].wanted.store(start, std::memory_order_relaxed);
        controls_[index].applied = start;
    }
}

void StereoUnit::set(const MasterUnit& unit) noexcept
{
    const std::size_t count = std::min(controls_.size(), unit.values.size());
    for (std::size_t index = 0; index < count; ++index)
    {
        controls_[index].wanted.store(unit.values[index], std::memory_order_relaxed);
    }
    switch_.set(unit.is_on);
}

std::uint32_t StereoUnit::latency_frames() const noexcept
{
    return switch_.is_on() ? latency_ : 0;
}

void StereoUnit::process(float* const* mix, float* const* scratch, std::uint32_t frames,
                         float step) noexcept
{
    if (!switch_.runs())
    {
        return;
    }
    for (std::size_t index = 0; index < controls_.size(); ++index)
    {
        Control& control = controls_[index];
        const float wanted = control.wanted.load(std::memory_order_relaxed);
        if (wanted != control.applied)
        {
            control.applied = wanted;
            for (const std::unique_ptr<SushiDSP::AudioNode>& side : sides_)
            {
                side->set_parameter_for_audio_thread(static_cast<std::uint16_t>(index), wanted);
            }
        }
    }
    for (std::size_t side = 0; side < sides_.size(); ++side)
    {
        float* const output[1] = {scratch[side]};
        const float* const input[1] = {mix[side]};
        SushiDSP::ProcessContext context{output, input, frames, 0.0};
        sides_[side]->process(context);
    }
    const float* const made[2] = {scratch[0], scratch[1]};
    switch_.blend(mix, made, 2, frames, step);
}

MasterStrip::MasterStrip(const SushiDSP::PrepareInfo& info)
    : settings_(default_master_settings()), equalizer_(SushiDSP::program_eq_descriptor(), info),
      limiter_(SushiDSP::fet_limiter_descriptor(), info),
      switch_step_(static_cast<float>(1.0 / (K_SWITCH_SECONDS * info.sample_rate)))
{
    ceiling_.prepare(info.sample_rate);
    meter_.prepare(info.sample_rate);
    for (std::vector<float>& channel : scratch_)
    {
        channel.assign(info.max_block, 0.0f);
    }
    set_settings(settings_);
}

const MasterSettings& MasterStrip::settings() const noexcept
{
    return settings_;
}

void MasterStrip::set_settings(const MasterSettings& settings)
{
    settings_ = settings;
    equalizer_.set(settings.equalizer);
    limiter_.set(settings.limiter);
    fader_.set(gain_of(settings.level_db));
    ceiling_.set_ceiling_db(settings.ceiling_db);
    ceiling_switch_.set(settings.ceiling_on);
}

SushiDSP::LoudnessReading MasterStrip::loudness() const
{
    return meter_.read();
}

void MasterStrip::restart_loudness()
{
    meter_.restart();
}

float MasterStrip::take_ceiling_reduction_db()
{
    return -20.0f * std::log10(std::max(ceiling_.take_reduction(), 1.0e-5f));
}

std::uint32_t MasterStrip::latency_frames() const
{
    return equalizer_.latency_frames() + limiter_.latency_frames() +
           (settings_.ceiling_on ? ceiling_.latency_frames() : 0);
}

void MasterStrip::process(float* const* mix, std::uint32_t frames, bool rolling) noexcept
{
    float* const scratch[K_CHANNELS] = {scratch_[0].data(), scratch_[1].data()};
    equalizer_.process(mix, scratch, frames, switch_step_);
    limiter_.process(mix, scratch, frames, switch_step_);
    if (!has_played_)
    {
        fader_.jump();
        has_played_ = true;
    }
    fader_.apply(mix, K_CHANNELS, frames);
    if (ceiling_switch_.runs())
    {
        for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
        {
            std::copy_n(mix[channel], frames, scratch[channel]);
        }
        ceiling_.process(scratch, frames);
        const float* const held[K_CHANNELS] = {scratch[0], scratch[1]};
        ceiling_switch_.blend(mix, held, K_CHANNELS, frames, switch_step_);
    }

    const float* const heard[K_CHANNELS] = {mix[0], mix[1]};
    measure(heard, frames, rolling);
}

void MasterStrip::measure(const float* const* heard, std::uint32_t frames, bool rolling) noexcept
{
    if (rolling && !was_rolling_)
    {
        song_waits_ = true;
        frames_to_song_ = equalizer_.latency_frames() + limiter_.latency_frames() +
                          (ceiling_switch_.runs() ? ceiling_.latency_frames() : 0);
    }
    was_rolling_ = rolling;
    std::uint32_t before = 0;
    if (song_waits_)
    {
        before = std::min(frames, frames_to_song_);
        meter_.process(heard, before, false);
        frames_to_song_ -= before;
        song_waits_ = frames_to_song_ > 0;
        if (!song_waits_)
        {
            meter_.restart();
        }
    }
    const float* const song[K_CHANNELS] = {heard[0] + before, heard[1] + before};
    meter_.process(song, frames - before, rolling);
}
