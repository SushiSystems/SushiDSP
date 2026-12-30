/**************************************************************************/
/* track_freezer.cpp                                                      */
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
 * @file track_freezer.cpp
 * @brief Implements what renders tracks into files and plays them from there.
 * @author Mustafa Garip & Sushi Systems
 */

#include "track_freezer.hpp"

#include <algorithm>
#include <exception>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"
#include "session_file.hpp"

namespace
{
    /// @brief Reports whether two clips sound the same.
    bool sound_alike(const ClipPlacement& left, const ClipPlacement& right)
    {
        const auto heard = [](const ClipPlacement& clip)
        {
            return std::tie(clip.path, clip.start_frame, clip.take_offset, clip.length_frames,
                            clip.level_db, clip.fade_in_frames, clip.fade_out_frames, clip.layer);
        };
        return heard(left) == heard(right);
    }

    /// @brief Reports whether two stretches name the same row over the same frames.
    bool choose_alike(const HeardStretch& left, const HeardStretch& right)
    {
        return left.begin_frame == right.begin_frame && left.end_frame == right.end_frame &&
               left.layer == right.layer;
    }
} // namespace

TrackFreezer::TrackFreezer(Session& session, std::string folder, std::string hrtf_path,
                           SushiDSP::host::AudioFiles& files)
    : session_(session), folder_(std::move(folder)), hrtf_path_(std::move(hrtf_path)),
      files_(files)
{

}

TrackFreezer::~TrackFreezer()
{
    bounce_.cancel();
    while (bounce_.running())
    {
        std::this_thread::yield();
    }
    for (const auto& [rig, rendered] : frozen_)
    {
        files_.remove(rendered.path);
    }
    if (rendering_ != nullptr)
    {
        files_.remove(pending_.path);
    }
}

TrackFreezer::Rendered TrackFreezer::state_of(std::size_t track) const
{
    return {std::string(), session_.rig(track).save_rig_to_json(),
            session_.timeline().arrangement().lanes[track]};
}

bool TrackFreezer::has_clips_of(const Rendered& rendered, std::size_t track) const
{
    const LaneState& lane = session_.timeline().arrangement().lanes[track];
    return std::equal(lane.clips.begin(), lane.clips.end(), rendered.lane.clips.begin(),
                      rendered.lane.clips.end(), sound_alike) &&
           std::equal(lane.choices.begin(), lane.choices.end(), rendered.lane.choices.begin(),
                      rendered.lane.choices.end(), choose_alike);
}

std::optional<std::size_t> TrackFreezer::track_of(const RigController* rig) const
{
    for (std::size_t track = 0; track < session_.track_count(); ++track)
    {
        if (&session_.rig(track) == rig)
        {
            return track;
        }
    }
    return std::nullopt;
}

FreezeState TrackFreezer::freeze_state(std::size_t track) const
{
    const RigController* const rig = &session_.rig(track);
    if (frozen_.count(rig) != 0)
    {
        return FreezeState::Frozen;
    }
    return rig == rendering_ ? FreezeState::Rendering : FreezeState::Live;
}

bool TrackFreezer::freeze(std::size_t track, std::string& error_out)
{
    if (rendering_ != nullptr)
    {
        error_out = "Another track is being frozen.";
        return false;
    }
    if (session_.strip(track).rig_bypassed)
    {
        error_out = "This track passes its rig by, so there is nothing to freeze.";
        return false;
    }
    if (session_.timeline().clip_count(track) == 0)
    {
        error_out = "This track holds no clip to freeze.";
        return false;
    }
    try
    {
        pending_ = state_of(track);
        pending_.path = folder_ + "/track_" + std::to_string(++file_count_) + ".wav";
        BounceRequest request;
        request.session_json = session_to_json(session_);
        request.path = pending_.path;
        request.hrtf_path = hrtf_path_;
        request.info = session_.info();
        request.catalogue = &session_.catalogue();
        request.format = BounceFormat::Wav32Float;
        request.only_track = track;
        request.files = &files_;
        bounce_.start(std::move(request));
    }
    catch (const std::exception& problem)
    {
        error_out = problem.what();
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "track {} could not be written out to be frozen: {}; it stays live", track,
                    error_out);
        return false;
    }
    rendering_ = &session_.rig(track);
    return true;
}

void TrackFreezer::drop(const RigController* rig)
{
    const auto found = frozen_.find(rig);
    if (found == frozen_.end())
    {
        return;
    }
    const std::string path = found->second.path;
    frozen_.erase(found);
    if (const std::optional<std::size_t> track = track_of(rig))
    {
        session_.timeline().set_rendered_file(*track, std::string());
    }
    files_.remove(path);
}

void TrackFreezer::thaw(std::size_t track)
{
    drop(&session_.rig(track));
}

float TrackFreezer::freeze_progress() const
{
    return bounce_.progress();
}

void TrackFreezer::poll(double now, std::string& error_out)
{
    std::string problem;
    if (bounce_.take_result(problem))
    {
        const RigController* const rig = std::exchange(rendering_, nullptr);
        const std::optional<std::size_t> track = track_of(rig);
        const bool stands = track.has_value() && has_clips_of(pending_, *track) &&
                            session_.rig(*track).save_rig_to_json() == pending_.rig;
        if (problem.empty() && stands)
        {
            session_.timeline().set_rendered_file(*track, pending_.path);
            frozen_[rig] = std::exchange(pending_, Rendered());
        }
        else
        {
            files_.remove(pending_.path);
            error_out = problem.empty() ? "The track changed while it was frozen; it stays live."
                                        : problem;
        }
    }

    const bool compares_rigs = now - compared_at_ >= K_COMPARE_SECONDS;
    if (compares_rigs)
    {
        compared_at_ = now;
    }
    std::vector<const RigController*> changed;
    for (const auto& [rig, rendered] : frozen_)
    {
        const std::optional<std::size_t> track = track_of(rig);
        const bool stands = track.has_value() && !session_.strip(*track).rig_bypassed &&
                            has_clips_of(rendered, *track) &&
                            (!compares_rigs || *track != session_.selected() ||
                             session_.rig(*track).save_rig_to_json() == rendered.rig);
        if (!stands)
        {
            changed.push_back(rig);
        }
    }
    for (const RigController* const rig : changed)
    {
        drop(rig);
    }
}
