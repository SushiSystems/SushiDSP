/**************************************************************************/
/* test_timeline_codec.cpp                                                */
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
 * @file test_timeline_codec.cpp
 * @brief Checks that a timeline survives being written and read.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "arrangement_edits.hpp"
#include "audio_files.hpp"
#include "session_timeline.hpp"
#include "timeline_codec.hpp"

namespace
{
    constexpr double K_RATE = 48000.0;
} // namespace

TEST(Small_TimelineCodec, AWrittenTimelineReadsBackIntoAnotherOne)
{
    SessionTimeline source({K_RATE, 64, 2});
    source.set_track_name(1, "second guitar");
    source.set_track_color(1, 0x00FF00FFu);
    source.musical_clock().set_tempo(97.0);
    source.set_span({4800, 9600, true, true});
    nlohmann::json document;
    timeline_to_json(source, document);

    SessionTimeline target({K_RATE, 64, 2});
    apply_timeline(timeline_from_json(document), K_RATE, target);

    EXPECT_EQ(target.track_name(1), "second guitar");
    EXPECT_EQ(target.track_color(1), 0x00FF00FFu);
    EXPECT_EQ(target.musical_clock().beats_per_minute(), 97.0);
    EXPECT_EQ(target.span().begin_frame, 4800u);
    EXPECT_EQ(target.span().end_frame, 9600u);
    EXPECT_TRUE(target.span().punched);
    EXPECT_TRUE(target.transport().has_loop());
}

TEST(Small_TimelineCodec, ADocumentWithoutATimelineReadsAsTheDefaults)
{
    const TimelinePlan plan = timeline_from_json(nlohmann::json::object());

    EXPECT_EQ(plan.beats_per_minute, 120.0);
    EXPECT_EQ(plan.beats_per_bar, 4u);
    EXPECT_FALSE(plan.span.is_marked());
    EXPECT_EQ(plan.playback_speed, 1.0);
}

TEST(Small_TimelineCodec, AClipKeepsItsPlaceItsOffsetAndItsLength)
{
    const nlohmann::json clip = {{"path", "take.wav"},
                                 {"start_frame", 480},
                                 {"take_offset", 12},
                                 {"length_frames", 3600}};
    const nlohmann::json document = {{"track_count", 1},
                                     {"tracks", {{{"index", 0}, {"clips", {clip}}}}}};

    const TimelinePlan plan = timeline_from_json(document);

    ASSERT_EQ(plan.lanes.size(), 1u);
    ASSERT_EQ(plan.lanes[0].state.clips.size(), 1u);
    EXPECT_EQ(plan.lanes[0].state.clips[0].path, "take.wav");
    EXPECT_EQ(plan.lanes[0].state.clips[0].start_frame, 480u);
    EXPECT_EQ(plan.lanes[0].state.clips[0].take_offset, 12u);
    EXPECT_EQ(plan.lanes[0].state.clips[0].length_frames, 3600u);
}

TEST(Small_TimelineCodec, AClipKeepsItsLevelItsFadesAndItsRow)
{
    SushiDSP::host::InMemoryAudioFiles files;
    SessionTimeline source({K_RATE, 64, 2}, files);
    ClipPlacement clip;
    clip.path = "take.wav";
    clip.length_frames = 3600;
    clip.level_db = -4.5f;
    clip.fade_in_frames = 300;
    clip.fade_out_frames = 600;
    Arrangement arrangement = source.arrangement();
    arrangement.lanes[2].clips = {clip, clip};
    arrangement.lanes[2].clips[1].layer = 1;
    source.restore(in_order(arrangement));
    nlohmann::json document;
    timeline_to_json(source, document);

    const TimelinePlan plan = timeline_from_json(document);

    const std::vector<ClipPlacement>& clips = plan.lanes.at(2).state.clips;
    ASSERT_EQ(clips.size(), 2u);
    EXPECT_EQ(clips[1].level_db, -4.5f);
    EXPECT_EQ(clips[1].fade_in_frames, 300u);
    EXPECT_EQ(clips[1].fade_out_frames, 600u);
    EXPECT_EQ(clips[1].layer, 1u);
}

TEST(Small_TimelineCodec, AChosenStretchReadsBack)
{
    const nlohmann::json clip = {{"path", "take.wav"}, {"length_frames", 3600}};
    const nlohmann::json choice = {{"begin_frame", 480}, {"end_frame", 960}, {"layer", 0}};
    const nlohmann::json document = {
        {"track_count", 1},
        {"tracks", {{{"index", 0}, {"clips", {clip}}, {"choices", {choice}}}}}};
    SushiDSP::host::InMemoryAudioFiles files;
    SessionTimeline source({K_RATE, 64, 2}, files);
    apply_timeline(timeline_from_json(document), K_RATE, source);
    nlohmann::json written;

    timeline_to_json(source, written);

    EXPECT_EQ(written.at("tracks").at(0).at("choices").at(0), choice);
}

TEST(Small_TimelineCodec, ATimelineWrittenAtAnotherRateKeepsItsPlacesInSeconds)
{
    const nlohmann::json clip = {
        {"path", "take.wav"}, {"start_frame", 44100}, {"length_frames", 22050}};
    const nlohmann::json document = {{"sample_rate", 44100.0},
                                     {"track_count", 1},
                                     {"tracks", {{{"index", 0}, {"clips", {clip}}}}}};
    SushiDSP::host::InMemoryAudioFiles files;
    SessionTimeline target({K_RATE, 64, 2}, files);

    apply_timeline(timeline_from_json(document), K_RATE, target);

    EXPECT_EQ(target.clip(0, 0).start_frame, 48000u);
    EXPECT_EQ(target.clip(0, 0).length_frames, 24000u);
}
