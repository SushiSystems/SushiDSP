/**************************************************************************/
/* session_bounce.cpp                                                     */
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
 *  @file session_bounce.cpp
 *  @brief Implements the export's offline render and its two writers.
 *  @author Mustafa Garip & Sushi Systems
 */

#include "session_bounce.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <memory>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/io/audio_file_writer.hpp>
#include <SushiDSP/foundation/io/wav_writer.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include "host_gui_log_category.hpp"
#if defined(SUSHIDSP_HAVE_LAME)
#include "mp3_encoder.hpp"
#endif
#include "session.hpp"
#include "session_file.hpp"
#include "session_renderer.hpp"

namespace
{
    /// @brief Returns the largest magnitude of a block's two channels.
    float block_peak(const float* left, const float* right, std::uint32_t frames) noexcept
    {
        float peak = 0.0f;
        for (std::uint32_t frame = 0; frame < frames; ++frame)
        {
            peak = std::max(peak, std::max(std::fabs(left[frame]), std::fabs(right[frame])));
        }
        return peak;
    }

    /// @brief Leaves one track of a session, its fader at rest and the master out.
    void keep_only_track(Session& session, std::size_t track)
    {
        std::string ignored;
        for (std::size_t index = session.track_count(); index-- > 0;)
        {
            if (index != track)
            {
                session.remove_track(index, false, ignored);
            }
        }
        session.set_strip(0, TrackStrip());
        MasterSettings master = default_master_settings();
        master.ceiling_on = false;
        session.master().set_settings(master);
    }
} // namespace

SessionBounce::~SessionBounce()
{
    if (worker_.joinable())
    {
        worker_.join();
    }
}

bool SessionBounce::can_write(BounceFormat format) noexcept
{
#if defined(SUSHIDSP_HAVE_LAME)
    static_cast<void>(format);
    return true;
#else
    return format != BounceFormat::Mp3;
#endif
}

bool SessionBounce::start(BounceRequest request)
{
    if (running_.load(std::memory_order_acquire))
    {
        return false;
    }
    if (worker_.joinable())
    {
        worker_.join();
    }
    progress_.store(0.0f, std::memory_order_release);
    finished_.store(false, std::memory_order_release);
    cancelled_.store(false, std::memory_order_release);
    running_.store(true, std::memory_order_release);
    request.cancelled = &cancelled_;
    worker_ = std::thread(
        [this, request = std::move(request)]
        {
            error_ = render(request, &progress_);
            finished_.store(true, std::memory_order_release);
            running_.store(false, std::memory_order_release);
        });
    return true;
}

void SessionBounce::cancel() noexcept
{
    cancelled_.store(true, std::memory_order_release);
}

bool SessionBounce::running() const noexcept
{
    return running_.load(std::memory_order_acquire);
}

float SessionBounce::progress() const noexcept
{
    return progress_.load(std::memory_order_acquire);
}

bool SessionBounce::take_result(std::string& error_out)
{
    if (!finished_.exchange(false, std::memory_order_acq_rel))
    {
        return false;
    }
    error_out = error_;
    return true;
}

std::string SessionBounce::render(const BounceRequest& request, std::atomic<float>* progress)
{
    try
    {
        SushiDSP::host::AudioFiles& files =
            request.files != nullptr ? *request.files : SushiDSP::host::disk_audio_files();
        Session session(request.info,
                        request.catalogue != nullptr ? *request.catalogue
                                                     : SushiDSP::registry_node_catalogue(),
                        files);
        if (!request.hrtf_path.empty())
        {
            std::string ignored;
            session.set_hrtf_path(request.hrtf_path, ignored);
        }
        session_from_json(session, request.session_json);
        if (request.only_track.has_value())
        {
            keep_only_track(session, *request.only_track);
        }

        SessionTimeline& timeline = session.timeline();
        timeline.set_span({});
        timeline.transport().set_speed(1.0);
        timeline.metronome().set_enabled(false);
        timeline.transport().seek(0);
        timeline.transport().play();

        const std::uint32_t block = request.info.max_block;
        const std::uint64_t body = arrangement_end(timeline.arrangement());
        if (body == 0)
        {
            return "The session holds no clip to export.";
        }
        const auto silent_blocks = static_cast<std::uint64_t>(
            SessionBounce::K_SILENT_SECONDS * request.info.sample_rate / block) + 1u;
        const auto tail_limit = static_cast<std::uint64_t>(
            SessionBounce::K_MAX_TAIL_SECONDS * request.info.sample_rate);

        if (!SessionBounce::can_write(request.format))
        {
            return "This build has no MP3 encoder.";
        }
        std::unique_ptr<SushiDSP::AudioFileWriter> wav;
#if defined(SUSHIDSP_HAVE_LAME)
        std::unique_ptr<SushiDSP::host::Mp3Encoder> mp3;
        if (request.format == BounceFormat::Mp3)
        {
            mp3 = std::make_unique<SushiDSP::host::Mp3Encoder>(
                request.path, request.info.sample_rate, request.mp3_kilobits_per_second);
        }
        else
#endif
        {
            wav = files.writer_opener(request.format == BounceFormat::Wav16
                                          ? SushiDSP::WavWriter::Format::Pcm16
                                          : SushiDSP::WavWriter::Format::Float32)(
                request.path, request.info.sample_rate, SessionRenderer::K_CHANNELS);
        }

        SessionRenderer renderer;
        renderer.prepare(block);
        std::vector<float> left(block, 0.0f);
        std::vector<float> right(block, 0.0f);
        float* const outputs[SessionRenderer::K_CHANNELS] = {left.data(), right.data()};
        const float* const written[SessionRenderer::K_CHANNELS] = {left.data(), right.data()};

        // The master holds the mix back, so the file begins where the mix comes out of it.
        const std::uint32_t late = session.master().latency_frames();
        for (std::uint32_t skipped = 0; skipped < late;)
        {
            const std::uint32_t frames = std::min(block, late - skipped);
            renderer.render(session, nullptr, outputs, frames);
            skipped += frames;
        }

        std::uint64_t rendered = 0;
        std::uint64_t quiet = 0;
        while (true)
        {
            if (request.cancelled != nullptr && request.cancelled->load(std::memory_order_acquire))
            {
                return "The render was cancelled.";
            }
            renderer.render(session, nullptr, outputs, block);
            session.reclaim();
            // A float sample past full scale would wrap in a 16-bit file and clip in an MP3.
            for (std::uint32_t frame = 0; frame < block; ++frame)
            {
                left[frame] = std::clamp(left[frame], -1.0f, 1.0f);
                right[frame] = std::clamp(right[frame], -1.0f, 1.0f);
            }
#if defined(SUSHIDSP_HAVE_LAME)
            if (mp3 != nullptr)
            {
                mp3->append(left.data(), right.data(), block);
            }
#endif
            if (wav != nullptr)
            {
                wav->append(written, block);
            }
            rendered += block;
            if (progress != nullptr)
            {
                progress->store(std::min(1.0f, static_cast<float>(rendered) /
                                                   static_cast<float>(body + block)),
                                std::memory_order_release);
            }
            if (rendered < body)
            {
                continue;
            }
            quiet = block_peak(left.data(), right.data(), block) < SessionBounce::K_SILENCE
                        ? quiet + 1u
                        : 0u;
            if (quiet >= silent_blocks || rendered >= body + tail_limit)
            {
                break;
            }
        }

#if defined(SUSHIDSP_HAVE_LAME)
        if (mp3 != nullptr)
        {
            mp3->close();
        }
#endif
        if (wav != nullptr)
        {
            wav->close();
        }
        if (progress != nullptr)
        {
            progress->store(1.0f, std::memory_order_release);
        }
        return std::string();
    }
    catch (const std::exception& failure)
    {
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY, "the bounce failed: {}; the file is incomplete",
                     failure.what());
        return failure.what();
    }
}
