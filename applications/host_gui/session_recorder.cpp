/**************************************************************************/
/* session_recorder.cpp                                                   */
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
 * @file session_recorder.cpp
 * @brief Implements the recording half of a session.
 * @author Mustafa Garip & Sushi Systems
 */

#include "session_recorder.hpp"

#include <algorithm>
#include <exception>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

namespace
{
    /// @brief Holds the seconds kept before the first sound of a capture.
    constexpr double K_CAPTURE_LEAD_SECONDS = 0.25;
} // namespace

SessionRecorder::SessionRecorder(const SushiDSP::PrepareInfo& info, TapeDeck& tape,
                                 ClipLanes& lanes, SushiDSP::host::AudioFiles& files)
    : info_(info), tape_(tape), lanes_(lanes), files_(files), recorder_(info, files),
      count_in_(info.sample_rate)
{

}

TakeCut SessionRecorder::cut_of(std::uint64_t file_frames) const
{
    TakeCut cut;
    cut.file_frames = file_frames;
    cut.latency_frames = latency_;
    cut.shortest_pass =
        static_cast<std::uint64_t>(K_SHORTEST_PASS_SECONDS * info_.sample_rate);
    const RulerSpan& span = tape_.span();
    if (span.punched && span.is_marked())
    {
        cut.punch = TimelineStretch{span.begin_frame, span.end_frame};
    }
    return cut;
}

bool SessionRecorder::arm_recording(const std::string& take_name, std::string& error_out)
{
    error_out.clear();
    if (!recorder_.arm(folder(), take_name, error_out))
    {
        return false;
    }
    lane_ = lanes_.landing_track();
    live_peaks_ = WavePeaks();
    live_begin_ = capture_ != nullptr ? capture_->frames_heard() : 0;
    SushiDSP::Transport& transport = tape_.transport();
    if (transport.state() == SushiDSP::TransportState::Stopped)
    {
        // The count is set before the tape is, so no block rolls without it.
        count_in_.start(count_in_bars_, tape_.musical_clock(), transport.speed(),
                        tape_.metronome().level());
    }
    transport.record();
    return true;
}

void SessionRecorder::stop_recording(std::string* error_out)
{
    if (count_in_.counting())
    {
        // Nothing rolled yet, so the tape stays where it stands.
        tape_.transport().stop();
        count_in_.cancel();
    }
    const TakeRecorder::Recording recording = recorder_.stop();
    if (!lane_.has_value() || recording.dry_path.empty() || recording.runs.empty())
    {
        return;
    }
    const std::vector<ClipPlacement> takes =
        takes_of(recording.runs, cut_of(recording.frames), recording.dry_path);
    std::string refusal = "The take lies outside the punch.";
    if (takes.empty() || !lanes_.place_takes(*lane_, takes, refusal))
    {
        if (error_out != nullptr)
        {
            *error_out = refusal;
        }
    }
}

bool SessionRecorder::poll_recording(std::string& error_out)
{
    if (recorder_.failed())
    {
        recorder_.stop();
        count_in_.cancel();
        tape_.transport().stop();
        error_out = "recording stopped: a take file could not be written";
        return true;
    }
    if (recorder_.recording() && capture_ != nullptr)
    {
        const std::vector<float> fresh = capture_->since(live_begin_ + live_peaks_.frames());
        live_peaks_.append(fresh.data(), nullptr, fresh.size());
    }
    return false;
}

bool SessionRecorder::recording() const noexcept
{
    return recorder_.recording();
}

std::uint32_t SessionRecorder::count_in_beats_left() const noexcept
{
    return count_in_.counting() ? count_in_.beats_left(tape_.musical_clock()) : 0;
}

std::uint64_t SessionRecorder::lost_blocks() const noexcept
{
    return recorder_.lost_blocks();
}

std::optional<LiveTake> SessionRecorder::live_take() const
{
    if (!recorder_.recording() || !lane_.has_value())
    {
        return std::nullopt;
    }
    const TakeRecorder::Recording recording = recorder_.so_far();
    return LiveTake{*lane_, takes_of(recording.runs, cut_of(recording.frames), recording.dry_path),
                    capture_ != nullptr ? &live_peaks_ : nullptr};
}

bool SessionRecorder::remembers_input() const noexcept
{
    return capture_ != nullptr;
}

bool SessionRecorder::write_capture(const std::string& path, const float* samples,
                                    std::size_t frames, std::string& error_out)
{
    try
    {
        const auto writer = files_.writer_opener()(path, info_.sample_rate, 1);
        constexpr std::size_t K_PIECE = 1u << 16;
        for (std::size_t done = 0; done < frames; done += K_PIECE)
        {
            const float* const channels[1] = {samples + done};
            writer->append(channels, static_cast<std::uint32_t>(std::min(K_PIECE, frames - done)));
        }
        writer->close();
        return true;
    }
    catch (const std::exception& problem)
    {
        error_out = problem.what();
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY, "the capture '{}' could not be written: {}", path,
                     error_out);
        return false;
    }
}

bool SessionRecorder::capture_input(const std::string& take_name, std::string& error_out)
{
    const std::optional<std::size_t> lane = lanes_.landing_track();
    if (capture_ == nullptr || !lane.has_value())
    {
        error_out = "No input is remembered.";
        return false;
    }
    const InputCapture::Captured captured = capture_->everything();
    const std::size_t sound = first_sound(
        captured.samples, static_cast<std::size_t>(K_CAPTURE_LEAD_SECONDS * info_.sample_rate));
    if (sound == captured.samples.size())
    {
        error_out = "Nothing was played in the last minutes.";
        return false;
    }

    std::vector<SushiDSP::RolledRun> runs;
    for (const SushiDSP::RolledRun& run : last_roll(captured.runs))
    {
        if (run.stream_frame + run.frames > sound)
        {
            runs.push_back(run);
        }
    }
    std::uint64_t latency = latency_;
    if (runs.empty())
    {
        // The tape stood still, so the phrase begins where it stands.
        runs.push_back({sound, tape_.transport().position_frames(), 0});
        latency = 0;
    }
    const std::uint64_t begin = std::min<std::uint64_t>(sound, runs.front().stream_frame);
    const std::uint64_t frames = captured.samples.size() - begin;
    for (SushiDSP::RolledRun& run : runs)
    {
        run.stream_frame -= begin;
    }
    // What was played on after the tape stopped belongs to the last pass.
    runs.back().frames = frames - runs.back().stream_frame;

    const std::string path = free_take_path(files_, folder(), take_name);
    if (!write_capture(path, captured.samples.data() + begin, static_cast<std::size_t>(frames),
                       error_out))
    {
        return false;
    }
    TakeCut cut = cut_of(frames);
    cut.latency_frames = latency;
    cut.punch.reset();
    return lanes_.place_takes(*lane, takes_of(runs, cut, path), error_out);
}

std::uint32_t SessionRecorder::count_in_bars() const noexcept
{
    return count_in_bars_;
}

void SessionRecorder::set_count_in_bars(std::uint32_t bars) noexcept
{
    count_in_bars_ = bars;
}

std::string SessionRecorder::take_folder() const
{
    return folder_;
}

void SessionRecorder::set_take_folder(const std::string& path)
{
    files_.allow(path);
    folder_ = path;
}

void SessionRecorder::restore_take_folder(const std::string& path)
{
    const bool is_allowed = files_.allows(path);
    if (!is_allowed)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the project keeps its takes in '{}', on another computer nobody chose here; "
                    "they go to the host's own folder",
                    path);
    }
    folder_ = is_allowed ? path : std::string();
}

void SessionRecorder::set_default_take_folder(const std::string& path)
{
    default_folder_ = path;
}

const std::string& SessionRecorder::folder() const noexcept
{
    return folder_.empty() ? default_folder_ : folder_;
}

void SessionRecorder::remember_input(double seconds)
{
    capture_ = std::make_unique<InputCapture>(info_.sample_rate, seconds);
}

void SessionRecorder::set_input_latency(std::uint64_t frames) noexcept
{
    latency_ = frames;
}

std::uint64_t SessionRecorder::input_latency() const noexcept
{
    return latency_;
}

SushiDSP::CountIn& SessionRecorder::count_in() noexcept
{
    return count_in_;
}

void SessionRecorder::write(const float* const* heard, const float* played, std::uint32_t frames,
                            bool rolling) noexcept
{
    const SushiDSP::Transport& transport = tape_.transport();
    recorder_.write(heard, played, frames, transport, rolling);
    if (capture_ != nullptr && played != nullptr)
    {
        capture_->write(played, frames, transport, rolling);
    }
}
