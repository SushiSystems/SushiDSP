/**************************************************************************/
/* session_timeline.cpp                                                   */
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

/** @file session_timeline.cpp
 *  @brief Implements the host's lanes, clips, re-amp leg and take recording.
 *  @author Mustafa Garip
 */

#include "session_timeline.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <map>
#include <memory>
#include <set>
#include <utility>

#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/capture/track_timeline.hpp>

#include "arrangement_edits.hpp"
#include "host_gui_log_category.hpp"
#include "lane_composition.hpp"
#include "track_palette.hpp"

namespace
{
    /// @brief Holds what the player mixes a lane at.
    struct MixState
    {
            float gain = 1.0f;   ///< Holds the lane's linear gain.
            float pan = 0.0f;    ///< Holds the lane's pan position.
            bool muted = false;  ///< Marks the lane as dropped from the mix.
            bool soloed = false; ///< Marks the lane as soloed.
    };

    /// @brief Reads what the player mixes a lane at.
    MixState mix_of(const SushiDSP::TrackPlayer& player, std::size_t lane)
    {
        return {player.gain(lane), player.pan(lane), player.muted(lane), player.soloed(lane)};
    }

    /// @brief Sets what the player mixes a lane at.
    void set_mix(SushiDSP::TrackPlayer& player, std::size_t lane, const MixState& mix)
    {
        player.set_gain(lane, mix.gain);
        player.set_pan(lane, mix.pan);
        player.set_mute(lane, mix.muted);
        player.set_solo(lane, mix.soloed);
    }

    /// @brief Builds what a player reads of a lane.
    /// @param take_of Gives the take of a file, or nullptr for one that plays silence.
    template <typename TakeOf>
    std::unique_ptr<SushiDSP::TrackTimeline> timeline_of(const LaneState& lane,
                                                         SushiDSP::TakeLibrary& library,
                                                         TakeOf take_of)
    {
        std::vector<SushiDSP::Clip> clips;
        for (const SoundingClip& heard : sounding_clips(lane))
        {
            const ClipPlacement& placement = lane.clips[heard.clip];
            const SushiDSP::Take* const take = take_of(placement.path);
            if (take == nullptr)
            {
                continue;
            }
            SushiDSP::Clip clip{take, heard.start_frame, heard.take_offset, heard.length_frames};
            clip.gain = std::pow(10.0f, placement.level_db / 20.0f);
            clip.fade_in.frames = heard.fade_in_frames;
            clip.fade_out.frames = heard.fade_out_frames;
            clips.push_back(clip);
        }
        return std::make_unique<SushiDSP::TrackTimeline>(library, clips);
    }

    /// @brief Holds a clip to what its take has; a length of 0 becomes all there is.
    void fit_to_take(ClipPlacement& clip, std::uint64_t take_frames)
    {
        clip.take_offset = std::min(clip.take_offset, take_frames);
        const std::uint64_t available = take_frames - clip.take_offset;
        clip.length_frames =
            clip.length_frames == 0 ? available : std::min(clip.length_frames, available);
        clip.fade_in_frames = std::min(clip.fade_in_frames, clip.length_frames);
        clip.fade_out_frames = std::min(clip.fade_out_frames, clip.length_frames);
    }

    /// @brief Adds the files an arrangement names to a set.
    void name_files(const Arrangement& arrangement, std::set<std::string>& files)
    {
        for (const LaneState& lane : arrangement.lanes)
        {
            for (const ClipPlacement& clip : lane.clips)
            {
                files.insert(clip.path);
            }
        }
    }
} // namespace

SessionTimeline::SessionTimeline(const SushiDSP::PrepareInfo& info,
                                 SushiDSP::host::AudioFiles& files,
                                 const MakeTakeReader& make_reader)
    : info_(info), files_(files), metronome_(info.sample_rate), lanes_(K_MAX_TRACKS),
      takes_(make_reader(files, info.sample_rate), player_.takes()),
      recorder_(info, *this, *this, files)
{
    for (std::size_t index = 0; index < lanes_.size(); ++index)
    {
        lanes_[index].color = track_palette_color(index);
    }
    arrangement_.lanes.resize(lanes_.size());
    musical_clock_.set_sample_rate(info.sample_rate);
    // Both players are prepared here, before any speed is set; see applications/host_gui/README.md.
    player_.prepare(info.max_block);
    reamp_player_.prepare(info.max_block);
}

void SessionTimeline::reclaim()
{
    if (takes_.poll())
    {
        publish_lanes();
    }
    player_.reclaim();
    reamp_player_.reclaim();
}

std::string SessionTimeline::path_stem(const std::string& path)
{
    const std::size_t cut = path.find_last_of("/\\");
    const std::string name = cut == std::string::npos ? path : path.substr(cut + 1);
    const std::size_t dot = name.find_last_of('.');
    return dot == std::string::npos ? name : name.substr(0, dot);
}

std::unique_ptr<SushiDSP::TrackTimeline> SessionTimeline::played_lane(std::size_t index)
{
    const std::string& rendered = lanes_[index].rendered;
    const SushiDSP::Take* const whole = rendered.empty() ? nullptr : takes_.need(rendered).take;
    if (whole != nullptr)
    {
        const std::vector<SushiDSP::Clip> clips = {{whole, 0, 0, whole->frames()}};
        return std::make_unique<SushiDSP::TrackTimeline>(player_.takes(), clips,
                                                         SushiDSP::LaneSource::Rendered);
    }
    return timeline_of(arrangement_.lanes[index], player_.takes(),
                       [this](const std::string& path)
                       {
                           return takes_.need(path).take;
                       });
}

void SessionTimeline::set_rendered_file(std::size_t track, const std::string& path)
{
    lanes_[track].rendered = path;
    show(arrangement_);
}

const std::string& SessionTimeline::rendered_file(std::size_t track) const
{
    return lanes_[track].rendered;
}

void SessionTimeline::publish_lanes()
{
    for (std::size_t index = 0; index < arrangement_.lanes.size(); ++index)
    {
        LaneState& lane = arrangement_.lanes[index];
        for (ClipPlacement& clip : lane.clips)
        {
            const StoredTake& stored = takes_.need(clip.path);
            if (stored.state == TakeState::Ready)
            {
                fit_to_take(clip, stored.frames());
            }
        }
        player_.set_timeline(index, played_lane(index));
    }
}

void SessionTimeline::show(Arrangement next)
{
    arrangement_ = std::move(next);
    publish_lanes();
    std::set<std::string> named;
    name_files(arrangement_, named);
    for (const Arrangement* neighbour : history_.neighbours())
    {
        name_files(*neighbour, named);
    }
    for (const LaneInfo& lane : lanes_)
    {
        named.insert(lane.rendered);
    }
    takes_.keep_only(named);
}

void SessionTimeline::restore(Arrangement next)
{
    history_.clear();
    show(std::move(next));
}

const Arrangement& SessionTimeline::arrangement() const noexcept
{
    return arrangement_;
}

void SessionTimeline::commit(Arrangement next)
{
    history_.note(arrangement_);
    show(std::move(next));
}

bool SessionTimeline::can_undo() const noexcept
{
    return history_.can_undo();
}

bool SessionTimeline::can_redo() const noexcept
{
    return history_.can_redo();
}

void SessionTimeline::undo()
{
    if (history_.can_undo())
    {
        show(history_.undo(arrangement_));
    }
}

void SessionTimeline::redo()
{
    if (history_.can_redo())
    {
        show(history_.redo(arrangement_));
    }
}

const StoredTake* SessionTimeline::take(const std::string& path) const
{
    return takes_.find(path);
}

bool SessionTimeline::place_clip(std::size_t track, const std::string& path,
                                 std::uint64_t start_frame, std::string& error_out)
{
    error_out.clear();
    if (track >= lanes_.size())
    {
        error_out = "track index out of range";
        return false;
    }
    const StoredTake& stored = takes_.need(path);
    if (stored.state == TakeState::Missing)
    {
        error_out = stored.problem;
        // A file no clip names is read again the next time it is asked for.
        show(arrangement_);
        return false;
    }

    ClipPlacement placement;
    placement.path = path;
    placement.start_frame = start_frame;
    placement.length_frames = stored.frames();
    commit(with_clip(arrangement_, track, std::move(placement)));
    if (lanes_[track].name.empty() || lanes_[track].name == default_track_name(track))
    {
        lanes_[track].name = path_stem(path);
    }
    return true;
}

bool SessionTimeline::place_takes(std::size_t track, const std::vector<ClipPlacement>& takes,
                                  std::string& error_out)
{
    error_out.clear();
    if (track >= lanes_.size())
    {
        error_out = "track index out of range";
        return false;
    }
    for (const ClipPlacement& take : takes)
    {
        const StoredTake& stored = takes_.need(take.path);
        if (stored.state == TakeState::Missing)
        {
            error_out = stored.problem;
            show(arrangement_);
            return false;
        }
    }
    commit(with_takes(arrangement_, track, takes));
    return true;
}

bool SessionTimeline::remove_clip(std::size_t track, std::size_t clip_index, std::string& error_out)
{
    error_out.clear();
    if (clip_index >= clip_count(track))
    {
        error_out = "no clip at that index";
        return false;
    }
    commit(without_clips(arrangement_, {clip(track, clip_index).id}));
    return true;
}

bool SessionTimeline::move_clip(std::size_t track, std::size_t clip_index,
                                std::uint64_t start_frame, std::string& error_out)
{
    error_out.clear();
    if (clip_index >= clip_count(track))
    {
        error_out = "no clip at that index";
        return false;
    }
    const ClipPlacement moved = clip(track, clip_index);
    commit(with_clips_moved(arrangement_, {moved.id},
                            static_cast<std::int64_t>(start_frame) -
                                static_cast<std::int64_t>(moved.start_frame),
                            0));
    return true;
}

std::size_t SessionTimeline::clip_count(std::size_t track) const
{
    return track < lanes_.size() ? arrangement_.lanes[track].clips.size() : 0u;
}

SessionTimeline::ClipPlacement SessionTimeline::clip(std::size_t track,
                                                     std::size_t clip_index) const
{
    return clip_index < clip_count(track) ? arrangement_.lanes[track].clips[clip_index]
                                          : ClipPlacement{};
}

std::string SessionTimeline::default_track_name(std::size_t index)
{
    return "Track " + std::to_string(index + 1);
}

bool SessionTimeline::add_track(std::string& error_out)
{
    error_out.clear();
    if (lanes_.size() >= K_MAX_TRACKS)
    {
        error_out = "the arrangement already carries " + std::to_string(K_MAX_TRACKS) + " tracks";
        return false;
    }

    const std::size_t index = lanes_.size();
    lanes_.push_back({default_track_name(index), track_palette_color(index), std::string()});
    arrangement_.lanes.emplace_back();
    history_.add_lane();
    publish_lanes();
    set_mix(player_, index, MixState{});
    return true;
}

std::vector<std::string> SessionTimeline::files_only_track_reads(std::size_t index) const
{
    std::map<std::string, bool> only_here;
    for (std::size_t lane = 0; lane < arrangement_.lanes.size(); ++lane)
    {
        for (const ClipPlacement& clip : arrangement_.lanes[lane].clips)
        {
            const auto entry = only_here.try_emplace(clip.path, true).first;
            entry->second = entry->second && lane == index;
        }
    }
    std::vector<std::string> files;
    for (const auto& [path, is_only_here] : only_here)
    {
        if (is_only_here)
        {
            files.push_back(path);
        }
    }
    return files;
}

bool SessionTimeline::erase_track(std::size_t index, std::string& error_out)
{
    error_out.clear();
    if (index >= lanes_.size())
    {
        error_out = "track index out of range";
        return false;
    }

    std::vector<MixState> mix;
    for (std::size_t lane = 0; lane < lanes_.size(); ++lane)
    {
        mix.push_back(mix_of(player_, lane));
    }
    const auto cut = static_cast<std::ptrdiff_t>(index);
    mix.erase(mix.begin() + cut);
    lanes_.erase(lanes_.begin() + cut);
    arrangement_.lanes.erase(arrangement_.lanes.begin() + cut);
    history_.remove_lane(index);

    show(arrangement_);
    for (std::size_t lane = index; lane < lanes_.size(); ++lane)
    {
        set_mix(player_, lane, mix[lane]);
    }
    const std::size_t vacated = lanes_.size();
    player_.set_timeline(vacated, std::make_unique<SushiDSP::TrackTimeline>(
                                      player_.takes(), std::vector<SushiDSP::Clip>{}));
    set_mix(player_, vacated, MixState{});

    if (reamp_track_ == index)
    {
        clear_reamp_track();
    }
    for (std::optional<std::size_t>* const named :
         {&reamp_track_, &record_track_, &selected_track_})
    {
        if (*named == index)
        {
            named->reset();
        }
        else if (named->has_value() && **named > index)
        {
            *named = **named - 1;
        }
    }
    return true;
}

bool SessionTimeline::remove_track(std::size_t index, std::string& error_out)
{
    return erase_track(index, error_out);
}

bool SessionTimeline::remove_track_and_files(std::size_t index, std::string& error_out)
{
    error_out.clear();
    if (index >= lanes_.size())
    {
        error_out = "track index out of range";
        return false;
    }

    const std::vector<std::string> files = files_only_track_reads(index);
    const bool erased = erase_track(index, error_out);

    bool deleted = true;
    for (const std::string& path : files)
    {
        const std::string refusal = files_.remove(path);
        if (!refusal.empty())
        {
            deleted = false;
            if (error_out.empty())
            {
                error_out = "could not delete '" + path + "': " + refusal;
            }
        }
    }
    return erased && deleted;
}

SessionTimeline::TrackColor SessionTimeline::track_color(std::size_t index) const
{
    return index < lanes_.size() ? lanes_[index].color : TrackColor{0};
}

void SessionTimeline::set_track_color(std::size_t index, TrackColor color)
{
    if (index < lanes_.size())
    {
        lanes_[index].color = color;
    }
}

void SessionTimeline::clear_track(std::size_t index)
{
    if (index >= lanes_.size())
    {
        return;
    }
    lanes_[index] = LaneInfo{std::string(), track_palette_color(index), std::string()};
    Arrangement next = arrangement_;
    next.lanes[index] = LaneState{};
    commit(std::move(next));
    set_mix(player_, index, MixState{});
    if (reamp_track_ == index)
    {
        clear_reamp_track();
    }
}

std::string SessionTimeline::track_name(std::size_t index) const
{
    return index < lanes_.size() ? lanes_[index].name : std::string();
}

void SessionTimeline::set_track_name(std::size_t index, const std::string& name)
{
    if (index < lanes_.size())
    {
        lanes_[index].name = name;
    }
}

std::string SessionTimeline::track_path(std::size_t index) const
{
    return clip(index, 0).path;
}

bool SessionTimeline::set_reamp_track(std::size_t index, std::string& error_out)
{
    error_out.clear();
    if (clip_count(index) == 0)
    {
        clear_reamp_track();
        return false;
    }

    // The re-amp leg mirrors the lane's frames; see applications/host_gui/README.md.
    std::map<std::string, const SushiDSP::Take*> loaded;
    for (const ClipPlacement& clip : arrangement_.lanes[index].clips)
    {
        if (loaded.count(clip.path) != 0)
        {
            continue;
        }
        ReadTake read = read_take(files_, clip.path, info_.sample_rate);
        if (read.take == nullptr)
        {
            error_out = read.problem;
            return false;
        }
        loaded[clip.path] = reamp_player_.takes().insert(std::move(read.take));
    }
    reamp_player_.set_timeline(0, timeline_of(arrangement_.lanes[index], reamp_player_.takes(),
                                              [&loaded](const std::string& path)
                                              {
                                                  return loaded.at(path);
                                              }));
    reamp_player_.set_mute(0, false);
    reamp_track_ = index;
    return true;
}

void SessionTimeline::clear_reamp_track()
{
    reamp_player_.set_timeline(0, std::make_unique<SushiDSP::TrackTimeline>(
                                      reamp_player_.takes(), std::vector<SushiDSP::Clip>{}));
    reamp_track_ = std::nullopt;
}

void SessionTimeline::set_record_track(std::optional<std::size_t> track)
{
    record_track_ = track.has_value() && *track < lanes_.size() ? track : std::nullopt;
}

void SessionTimeline::set_selected_track(std::optional<std::size_t> track) noexcept
{
    selected_track_ = track.has_value() && *track < lanes_.size() ? track : std::nullopt;
}

std::optional<std::size_t> SessionTimeline::landing_track() const
{
    return record_track_.has_value() ? record_track_ : selected_track_;
}

const RulerSpan& SessionTimeline::span() const noexcept
{
    return span_;
}

void SessionTimeline::set_span(const RulerSpan& span)
{
    span_ = span;
    if (span.looped && span.is_marked())
    {
        transport_.set_loop(span.begin_frame, span.end_frame);
    }
    else
    {
        transport_.clear_loop();
    }
}

double SessionTimeline::sample_rate() const noexcept
{
    return info_.sample_rate;
}
