/**************************************************************************/
/* session_renderer.cpp                                                   */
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
 *  @file session_renderer.cpp
 *  @brief Implements the block: lanes and live input through each track's rig into the master.
 *  @author Mustafa Garip & Sushi Systems
 */

#include "session_renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <string>

#include <SushiDSP/nodes/capture/transport.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/foundation/profile/profile.hpp>
#include <SushiDSP/foundation/profile/profile_runtime.hpp>
#include <SushiDSP/foundation/profile/sushidsp_profile_names.hpp>

void SessionRenderer::prepare(std::uint32_t max_block_frames)
{
    max_block_ = max_block_frames;
    input_.assign(static_cast<std::size_t>(K_CHANNELS) * max_block_frames, 0.0f);
    rig_out_.assign(static_cast<std::size_t>(K_CHANNELS) * max_block_frames, 0.0f);
    lane_.assign(static_cast<std::size_t>(K_CHANNELS) * max_block_frames, 0.0f);
    silence_.assign(max_block_frames, 0.0f);
    rests_.fill(Rest{});
    for (std::size_t index = 0; index < track_lanes_.size(); ++index)
    {
        track_lanes_[index] = SushiDSP::profile::intern_name("track." + std::to_string(index));
    }
}

const SessionRenderer::Counters& SessionRenderer::counters() const noexcept
{
    return counters_;
}

float* SessionRenderer::channel(std::vector<float>& bus, std::uint32_t index) noexcept
{
    return bus.data() + static_cast<std::size_t>(index) * max_block_;
}

void SessionRenderer::render(Session& session, const float* const* live, float* const* outputs,
                             std::uint32_t frames) noexcept
{
    SD_ZONE_GROUP(SushiDSP::profile::names::K_PROCESS_ZONE,
                  SushiDSP::profile::names::K_SESSION_GROUP);
    if (frames > max_block_)
    {
        counters_.cut_block.note(frames);
    }
    frames = std::min(frames, max_block_);
    for (std::uint32_t index = 0; index < K_CHANNELS; ++index)
    {
        std::fill_n(outputs[index], frames, 0.0f);
    }

    SessionTimeline& timeline = session.timeline();
    SushiDSP::CountIn& count_in = timeline.recorder().count_in();
    const bool started = timeline.transport().state() != SushiDSP::TransportState::Stopped;
    // The tape rolls from the sample on which the count-in ends.
    const std::uint32_t counted = started ? count_in.frames_due(frames) : 0;
    if (counted > 0)
    {
        render_run(session, live, outputs, {0, counted, false});
    }
    if (counted < frames)
    {
        render_run(session, live, outputs, {counted, frames - counted, started});
    }
    count_in.process(outputs, K_CHANNELS, frames, timeline.musical_clock());
    session.audio().blocks.fetch_add(1, std::memory_order_acq_rel);
}

void SessionRenderer::render_run(Session& session, const float* const* live, float* const* outputs,
                                 const Run& run) noexcept
{
    float* const mix[K_CHANNELS] = {outputs[0] + run.offset, outputs[1] + run.offset};
    const float* const played[K_CHANNELS] = {live != nullptr ? live[0] + run.offset : nullptr,
                                             live != nullptr ? live[1] + run.offset : nullptr};
    const std::uint32_t selected = session.audio().selected.load(std::memory_order_acquire);
    for (std::uint32_t index = 0; index < Session::K_MAX_TRACKS; ++index)
    {
        const bool monitored = index == selected && live != nullptr;
        render_track(session, index, monitored ? played : nullptr, mix, run);
    }

    SessionTimeline& timeline = session.timeline();
    {
        SD_ZONE_GROUP(SushiDSP::profile::names::K_SESSION_RECORDER_ZONE,
                      SushiDSP::profile::names::K_SESSION_GROUP);
        // The dry leg is what was played, so the armed track's rig renders it again on playback.
        timeline.recorder().write(mix, live != nullptr ? played[0] : silence_.data(), run.frames,
                                  run.rolling);
    }
    session.master().process(mix, run.frames, run.rolling);

    // The click is added after the recorder and the master; see applications/host_gui/README.md.
    if (run.rolling)
    {
        SD_ZONE_GROUP(SushiDSP::profile::names::K_SESSION_METRONOME_ZONE,
                      SushiDSP::profile::names::K_SESSION_GROUP);
        timeline.metronome().process(mix, K_CHANNELS, run.frames, timeline.transport(),
                                     timeline.musical_clock());
        timeline.transport().advance(run.frames);
    }
}

bool SessionRenderer::is_at_rest(std::uint32_t index, const SushiDSP::RigGraph* graph, bool fed,
                                 std::uint32_t frames, double sample_rate) noexcept
{
    Rest& rest = rests_[index];
    if (fed)
    {
        rest = {graph, 0};
        return false;
    }
    if (rest.graph != graph)
    {
        // A rig that was never fed is silent.
        rest = {graph, std::numeric_limits<std::uint64_t>::max()};
        return true;
    }
    const auto hold = static_cast<std::uint64_t>(K_TAIL_HOLD_SECONDS * sample_rate);
    const bool rests = rest.quiet_frames >= hold;
    rest.quiet_frames += rests ? 0 : frames;
    return rests;
}

void SessionRenderer::render_track(Session& session, std::uint32_t index,
                                   const float* const* played, float* const* mix,
                                   const Run& run) noexcept
{
    Session::AudioTrack& track = session.audio().tracks[index];
    RigController* const rig = track.rig.load(std::memory_order_acquire);
    if (rig == nullptr)
    {
        return;
    }
    // The graph is taken for a track that is off too, so the ones before it can be freed.
    SushiDSP::RigGraph* const graph = rig->graph_slot().acquire_for_audio_thread();
    if (track.switched_off.load(std::memory_order_acquire))
    {
        return;
    }
    SD_LANE(track_lanes_[index]);

    float* const input[K_CHANNELS] = {channel(input_, 0), channel(input_, 1)};
    float* const lane[K_CHANNELS] = {channel(lane_, 0), channel(lane_, 1)};
    const bool past_rig = track.rig_bypassed.load(std::memory_order_acquire);
    for (std::uint32_t side = 0; side < K_CHANNELS; ++side)
    {
        std::fill_n(input[side], run.frames, 0.0f);
        if (played != nullptr)
        {
            std::copy_n(played[side], run.frames, input[side]);
        }
        std::fill_n(lane[side], run.frames, 0.0f);
    }
    SushiDSP::LaneSound sound = SushiDSP::LaneSound::None;
    if (run.rolling)
    {
        SD_ZONE_GROUP(SushiDSP::profile::names::K_SESSION_LANE_ZONE,
                      SushiDSP::profile::names::K_SESSION_GROUP);
        SessionTimeline& timeline = session.timeline();
        sound = timeline.player().process_lane(index, lane, K_CHANNELS, run.frames,
                                               timeline.transport());
    }
    const bool dry = sound == SushiDSP::LaneSound::Dry;
    for (std::uint32_t side = 0; side < K_CHANNELS && dry; ++side)
    {
        std::transform(lane[side], lane[side] + run.frames, input[side], input[side],
                       std::plus<float>());
    }

    const std::array<float, K_CHANNELS> gains = {
        track.gain_left.load(std::memory_order_acquire),
        track.gain_right.load(std::memory_order_acquire)};
    const bool fed = played != nullptr || dry;
    if (past_rig || graph == nullptr || graph->is_empty())
    {
        mix_track(input, gains, mix, run.frames, fed ? &track.meter : nullptr);
    }
    else if (!is_at_rest(index, graph, fed, run.frames, session.info().sample_rate))
    {
        float* const made[K_CHANNELS] = {channel(rig_out_, 0), channel(rig_out_, 1)};
        const float* const heard[K_CHANNELS] = {input[0], input[1]};
        {
            SD_ZONE_GROUP(SushiDSP::profile::names::K_SESSION_RIG_ZONE,
                          SushiDSP::profile::names::K_SESSION_GROUP);
            SushiDSP::ProcessContext context{made, heard, run.frames, 0.0};
            graph->process(context);
        }
        // A rig prepared for one channel writes one; it is heard on both sides.
        if (session.info().channels < K_CHANNELS)
        {
            std::copy_n(made[0], run.frames, made[1]);
        }
        if (mix_track(made, gains, mix, run.frames, &track.meter) > K_REST_LEVEL)
        {
            rests_[index].quiet_frames = 0;
        }
    }
    if (sound == SushiDSP::LaneSound::Rendered)
    {
        // What a frozen lane holds has been through the rig already.
        mix_track(lane, gains, mix, run.frames, &track.meter);
    }
}

float SessionRenderer::mix_track(const float* const* from, const std::array<float, 2>& gains,
                                 float* const* mix, std::uint32_t frames,
                                 SushiDSP::LevelProbe* meter) noexcept
{
    SD_ZONE_GROUP(SushiDSP::profile::names::K_SESSION_MIX_ZONE,
                  SushiDSP::profile::names::K_SESSION_GROUP);
    if (meter == nullptr)
    {
        return 0.0f;
    }
    float peak = 0.0f;
    for (std::uint32_t side = 0; side < K_CHANNELS; ++side)
    {
        const float gain = gains[side];
        const float* const __restrict source = from[side];
        float* const __restrict target = mix[side];
        for (std::uint32_t frame = 0; frame < frames; ++frame)
        {
            target[frame] += gain * source[frame];
            peak = std::max(peak, std::fabs(source[frame]));
        }
    }
    meter->report(&peak, 1);
    return peak;
}
