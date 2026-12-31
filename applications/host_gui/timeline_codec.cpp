/**************************************************************************/
/* timeline_codec.cpp                                                     */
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
 * @file timeline_codec.cpp
 * @brief Implements the JSON form of a session timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#include "timeline_codec.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/log/log.hpp>

#include "arrangement_edits.hpp"
#include "file_name.hpp"
#include "host_gui_log_category.hpp"
#include "track_palette.hpp"

namespace
{
    /// @brief Writes a lane's colour as its four channels, red first.
    nlohmann::json color_to_json(SessionTimeline::TrackColor color)
    {
        return nlohmann::json::array(
            {(color >> 24) & 0xFFu, (color >> 16) & 0xFFu, (color >> 8) & 0xFFu, color & 0xFFu});
    }

    /// @brief Reads a colour written by color_to_json.
    /// @throws std::runtime_error when the array does not hold four channels in 0-255.
    SessionTimeline::TrackColor color_from_json(const nlohmann::json& array)
    {
        if (!array.is_array() || array.size() != 4)
        {
            throw std::runtime_error("RigController: a preset's track colour is not four numbers");
        }
        SessionTimeline::TrackColor color = 0;
        for (const nlohmann::json& channel : array)
        {
            if (!channel.is_number_unsigned() || channel.get<std::uint64_t>() > 255u)
            {
                throw std::runtime_error(
                    "RigController: a preset's track colour channel is not a byte");
            }
            color = (color << 8) | channel.get<SessionTimeline::TrackColor>();
        }
        return color;
    }

    /// @brief Counts what a load took a default for or dropped, to be written as one record.
    struct LoadDefaults
    {
            std::size_t skipped_rows = 0;    ///< Holds the track rows whose index no lane carries.
            std::size_t defaulted_keys = 0;  ///< Holds the track keys a row left out.
            std::size_t dropped_clips = 0;   ///< Holds the clips dropped for an empty path.

            /// @brief Returns whether anything was counted.
            [[nodiscard]] bool any() const noexcept
            {
                return skipped_rows != 0 || defaulted_keys != 0 || dropped_clips != 0;
            }
    };

    /// @brief Writes a clip.
    nlohmann::json clip_to_json(const ClipPlacement& clip)
    {
        return {{"path", clip.path},
                {"start_frame", clip.start_frame},
                {"take_offset", clip.take_offset},
                {"length_frames", clip.length_frames},
                {"level_db", clip.level_db},
                {"fade_in_frames", clip.fade_in_frames},
                {"fade_out_frames", clip.fade_out_frames},
                {"layer", clip.layer}};
    }

    /// @brief Reads what clip_to_json() wrote; a missing key keeps its default.
    ClipPlacement clip_from_json(const nlohmann::json& object)
    {
        ClipPlacement clip;
        clip.path = object.value("path", clip.path);
        clip.start_frame = object.value("start_frame", clip.start_frame);
        clip.take_offset = object.value("take_offset", clip.take_offset);
        clip.length_frames = object.value("length_frames", clip.length_frames);
        clip.level_db = object.value("level_db", clip.level_db);
        clip.fade_in_frames = object.value("fade_in_frames", clip.fade_in_frames);
        clip.fade_out_frames = object.value("fade_out_frames", clip.fade_out_frames);
        clip.layer = object.value("layer", clip.layer);
        return clip;
    }

    /// @brief Writes the stretches over which a lane plays a chosen row.
    nlohmann::json choices_to_json(const std::vector<HeardStretch>& choices)
    {
        nlohmann::json array = nlohmann::json::array();
        for (const HeardStretch& choice : choices)
        {
            array.push_back({{"begin_frame", choice.begin_frame},
                             {"end_frame", choice.end_frame},
                             {"layer", choice.layer}});
        }
        return array;
    }

    /// @brief Reads what choices_to_json() wrote.
    std::vector<HeardStretch> choices_from_json(const nlohmann::json& array)
    {
        std::vector<HeardStretch> choices;
        for (const nlohmann::json& object : array)
        {
            choices.push_back({object.value("begin_frame", std::uint64_t{0}),
                               object.value("end_frame", std::uint64_t{0}),
                               object.value("layer", std::uint32_t{0})});
        }
        return choices;
    }

    /// @brief Reads every "tracks" row of a preset, dropping a row whose index no lane of the
    /// coming arrangement carries.
    /// @param document The preset.
    /// @param track_count How many lanes the arrangement will carry.
    /// @param defaults Counts the rows skipped, the keys defaulted and the clips dropped.
    /// @return The rows, in the order the preset wrote them.
    /// @throws std::runtime_error for a row the codec does not read.
    std::vector<TimelinePlan::Lane> lanes_from_json(const nlohmann::json& document,
                                                    std::size_t track_count,
                                                    LoadDefaults& defaults)
    {
        std::vector<TimelinePlan::Lane> rows;
        if (!document.contains("tracks"))
        {
            return rows;
        }
        for (const nlohmann::json& track_json : document.at("tracks"))
        {
            const std::size_t index = track_json.value("index", track_count);
            if (index >= track_count)
            {
                ++defaults.skipped_rows;
                continue;
            }
            for (const char* key : {"name", "gain", "pan", "muted", "soloed"})
            {
                defaults.defaulted_keys += track_json.contains(key) ? 0 : 1;
            }

            TimelinePlan::Lane row;
            row.index = index;
            if (track_json.contains("name"))
            {
                row.name = track_json.at("name").get<std::string>();
            }
            if (track_json.contains("color"))
            {
                row.color = color_from_json(track_json.at("color"));
            }
            row.gain = track_json.value("gain", 1.0f);
            row.pan = track_json.value("pan", 0.0f);
            row.muted = track_json.value("muted", false);
            row.soloed = track_json.value("soloed", false);

            if (track_json.contains("clips"))
            {
                for (const nlohmann::json& clip_json : track_json.at("clips"))
                {
                    const ClipPlacement placement = clip_from_json(clip_json);
                    if (!placement.path.empty())
                    {
                        row.state.clips.push_back(placement);
                    }
                    else
                    {
                        ++defaults.dropped_clips;
                    }
                }
            }
            else if (!track_json.value("path", std::string()).empty())
            {
                // A row that names only a file is one clip at frame 0.
                ClipPlacement placement;
                placement.path = track_json.at("path").get<std::string>();
                row.state.clips.push_back(placement);
            }
            if (track_json.contains("choices"))
            {
                row.state.choices = choices_from_json(track_json.at("choices"));
            }
            rows.push_back(std::move(row));
        }
        return rows;
    }

    /// @brief Gives a timeline the number of lanes a plan carries.
    void fit_track_count(std::size_t track_count, SessionTimeline& session)
    {
        std::string refusal;
        while (session.track_count() > track_count)
        {
            session.remove_track(session.track_count() - 1, refusal);
        }
        while (session.track_count() < track_count)
        {
            session.add_track(refusal);
        }
    }

    /// @brief Returns a frame counted at one rate in frames of another.
    std::uint64_t at_rate(std::uint64_t frame, double ratio)
    {
        return ratio == 1.0 ? frame
                            : static_cast<std::uint64_t>(
                                  std::llround(static_cast<double>(frame) * ratio));
    }

    /// @brief Returns what a lane plays, its frames counted at another rate.
    LaneState at_rate(LaneState lane, double ratio)
    {
        for (ClipPlacement& clip : lane.clips)
        {
            clip.start_frame = at_rate(clip.start_frame, ratio);
            clip.take_offset = at_rate(clip.take_offset, ratio);
            clip.length_frames = at_rate(clip.length_frames, ratio);
            clip.fade_in_frames = at_rate(clip.fade_in_frames, ratio);
            clip.fade_out_frames = at_rate(clip.fade_out_frames, ratio);
        }
        for (HeardStretch& choice : lane.choices)
        {
            choice.begin_frame = at_rate(choice.begin_frame, ratio);
            choice.end_frame = at_rate(choice.end_frame, ratio);
        }
        return lane;
    }

    /// @brief Gives a lane the name, the colour and the mix a plan holds for it.
    void apply_lane(const TimelinePlan::Lane& lane, SessionTimeline& session)
    {
        const std::string first_file =
            lane.state.clips.empty() ? std::string() : lane.state.clips.front().path;
        session.set_track_name(lane.index,
                               lane.name.value_or(file_stem_of(first_file)));
        session.set_track_color(lane.index,
                                lane.color.value_or(track_palette_color(lane.index)));
        session.player().set_gain(lane.index, lane.gain);
        session.player().set_pan(lane.index, lane.pan);
        session.player().set_mute(lane.index, lane.muted);
        session.player().set_solo(lane.index, lane.soloed);
    }
} // namespace

void timeline_to_json(const SessionTimeline& session, nlohmann::json& document)
{
    document["sample_rate"] = session.sample_rate();
    if (!session.recorder().take_folder().empty())
    {
        document["take_folder"] = session.recorder().take_folder();
    }
    const SushiDSP::TrackPlayer& player = session.player();
    document["track_count"] = session.track_count();
    nlohmann::json tracks_json = nlohmann::json::array();
    for (std::size_t index = 0; index < session.track_count(); ++index)
    {
        nlohmann::json track_json = nlohmann::json::object();
        track_json["index"] = index;
        track_json["name"] = session.track_name(index);
        track_json["color"] = color_to_json(session.track_color(index));
        track_json["path"] = session.track_path(index);
        track_json["gain"] = player.gain(index);
        track_json["pan"] = player.pan(index);
        track_json["muted"] = player.muted(index);
        track_json["soloed"] = player.soloed(index);

        const LaneState& lane = session.arrangement().lanes[index];
        nlohmann::json clips_json = nlohmann::json::array();
        for (const ClipPlacement& clip : lane.clips)
        {
            clips_json.push_back(clip_to_json(clip));
        }
        track_json["clips"] = clips_json;
        if (!lane.choices.empty())
        {
            track_json["choices"] = choices_to_json(lane.choices);
        }
        tracks_json.push_back(track_json);
    }
    if (!tracks_json.empty())
    {
        document["tracks"] = tracks_json;
    }

    const RulerSpan& span = session.span();
    if (span.is_marked())
    {
        document["span"] = {{"begin_frame", span.begin_frame},
                            {"end_frame", span.end_frame},
                            {"looped", span.looped},
                            {"punched", span.punched}};
    }

    nlohmann::json tempo_json = nlohmann::json::object();
    tempo_json["bpm"] = session.musical_clock().beats_per_minute();
    tempo_json["beats_per_bar"] = session.musical_clock().beats_per_bar();
    tempo_json["beat_unit"] = session.musical_clock().beat_unit();
    tempo_json["metronome_enabled"] = session.metronome().enabled();
    tempo_json["metronome_level"] = session.metronome().level();
    tempo_json["playback_speed"] = session.transport().speed();
    document["tempo"] = tempo_json;
}

TimelinePlan timeline_from_json(const nlohmann::json& document)
{
    TimelinePlan plan;
    const std::size_t asked = document.value("track_count", SessionTimeline::K_MAX_TRACKS);
    plan.track_count = std::min<std::size_t>(asked, SessionTimeline::K_MAX_TRACKS);
    LoadDefaults defaults;
    plan.lanes = lanes_from_json(document, plan.track_count, defaults);
    if (defaults.any() || asked != plan.track_count)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the preset left gaps the load filled: {} track row(s) named no lane and were "
                    "skipped, {} track key(s) took a default, {} clip(s) with no path were "
                    "dropped, and a track count of {} was held to {}",
                    defaults.skipped_rows, defaults.defaulted_keys, defaults.dropped_clips, asked,
                    plan.track_count);
    }
    plan.take_folder = document.value("take_folder", std::string());
    plan.sample_rate = document.value("sample_rate", 0.0);
    if (document.contains("span"))
    {
        const nlohmann::json& span = document.at("span");
        plan.span.begin_frame = span.value("begin_frame", plan.span.begin_frame);
        plan.span.end_frame = span.value("end_frame", plan.span.end_frame);
        plan.span.looped = span.value("looped", plan.span.looped);
        plan.span.punched = span.value("punched", plan.span.punched);
    }
    if (document.contains("tempo"))
    {
        const nlohmann::json& tempo = document.at("tempo");
        plan.beats_per_minute = tempo.value("bpm", plan.beats_per_minute);
        plan.beats_per_bar = tempo.value("beats_per_bar", plan.beats_per_bar);
        plan.beat_unit = tempo.value("beat_unit", plan.beat_unit);
        plan.metronome_enabled = tempo.value("metronome_enabled", plan.metronome_enabled);
        plan.metronome_level = tempo.value("metronome_level", plan.metronome_level);
        plan.playback_speed = tempo.value("playback_speed", plan.playback_speed);
    }
    return plan;
}

void apply_timeline(const TimelinePlan& plan, double sample_rate, SessionTimeline& session)
{
    session.recorder().restore_take_folder(plan.take_folder);
    fit_track_count(plan.track_count, session);
    const double ratio = plan.sample_rate > 0.0 ? sample_rate / plan.sample_rate : 1.0;
    Arrangement next;
    next.lanes.resize(session.track_count());
    // Every lane takes its defaults first, so a preset brings its own mixer state.
    for (std::size_t index = 0; index < session.track_count(); ++index)
    {
        TimelinePlan::Lane bare;
        bare.index = index;
        apply_lane(bare, session);
    }
    for (const TimelinePlan::Lane& lane : plan.lanes)
    {
        apply_lane(lane, session);
        next.lanes[lane.index] = at_rate(lane.state, ratio);
    }
    session.restore(in_order(std::move(next)));
    RulerSpan span = plan.span;
    span.begin_frame = at_rate(span.begin_frame, ratio);
    span.end_frame = at_rate(span.end_frame, ratio);
    session.set_span(span);
    session.musical_clock().set_tempo(plan.beats_per_minute);
    session.musical_clock().set_meter(plan.beats_per_bar, plan.beat_unit);
    session.musical_clock().set_sample_rate(sample_rate);
    session.metronome().set_enabled(plan.metronome_enabled);
    session.metronome().set_level(plan.metronome_level);
    session.transport().set_speed(plan.playback_speed);
}
