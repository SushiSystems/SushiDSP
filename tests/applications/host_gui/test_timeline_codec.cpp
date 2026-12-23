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

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "arrangement_edits.hpp"
#include "audio_files.hpp"
#include "session_timeline.hpp"
#include "timeline_codec.hpp"
#include "track_palette.hpp"
#include <SushiDSP/foundation/log_capture/log_capture.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;

    /// @brief Holds a timeline to write and another to read into, on one set of in-memory files
    /// with two takes in it.
    class Small_TimelineReload : public ::testing::Test
    {
        protected:
            Small_TimelineReload() : source_({K_RATE, 64, 2}, files_), target_({K_RATE, 64, 2}, files_)
            {
                files_.add("rhythm.wav", K_RATE, {std::vector<float>(256, 0.5f)});
                files_.add("lead.wav", K_RATE, {std::vector<float>(128, 0.25f)});
            }

            /// @brief Writes a timeline into a document of its own.
            static nlohmann::json written(const SessionTimeline& timeline)
            {
                nlohmann::json document;
                timeline_to_json(timeline, document);
                return document;
            }

            /// @brief Reads a document into the second timeline.
            void read(const nlohmann::json& document)
            {
                apply_timeline(timeline_from_json(document), K_RATE, target_);
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SessionTimeline source_;
            SessionTimeline target_;
            std::string error_;
    };

    /// @brief Reads a document and returns the one line the reading logged, or "" when it logged
    /// another number of lines.
    std::string warning_of(const char* text)
    {
        SushiDSP::LogCapture capture;
        timeline_from_json(nlohmann::json::parse(text));
        const std::vector<SushiDSP::CapturedLogLine> lines = capture.lines();
        return lines.size() == 1 && lines[0].level == SushiLog::LogLevel::Warn ? lines[0].message
                                                                               : std::string();
    }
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

TEST_F(Small_TimelineReload, TheClipsOfEveryLaneReadBack)
{
    ASSERT_TRUE(source_.place_clip(0, "rhythm.wav", 0, error_)) << error_;
    ASSERT_TRUE(source_.place_clip(0, "lead.wav", 96000, error_)) << error_;
    ASSERT_TRUE(source_.place_clip(3, "lead.wav", 48000, error_)) << error_;

    read(written(source_));

    ASSERT_EQ(target_.clip_count(0), 2u);
    ASSERT_EQ(target_.clip_count(3), 1u);
    EXPECT_EQ(target_.clip(0, 1).path, "lead.wav");
    EXPECT_EQ(target_.clip(0, 1).start_frame, 96000u);
    EXPECT_EQ(target_.clip(0, 1).length_frames, 128u);
    EXPECT_EQ(target_.clip(3, 0).start_frame, 48000u);
}

TEST_F(Small_TimelineReload, TheMixOfALaneAndTheTakeFolderReadBack)
{
    source_.player().set_gain(1, 0.5f);
    source_.player().set_pan(1, -0.75f);
    source_.player().set_mute(1, true);
    source_.recorder().set_take_folder("D:/takes");

    read(written(source_));

    EXPECT_EQ(target_.player().gain(1), 0.5f);
    EXPECT_EQ(target_.player().pan(1), -0.75f);
    EXPECT_TRUE(target_.player().muted(1));
    EXPECT_EQ(target_.recorder().take_folder(), "D:/takes");
}

TEST_F(Small_TimelineReload, TheMeterTheClickAndTheSpeedReadBack)
{
    source_.musical_clock().set_meter(7, 8);
    source_.metronome().set_enabled(true);
    source_.metronome().set_level(0.25f);
    source_.transport().set_speed(0.5);

    read(written(source_));

    EXPECT_EQ(target_.musical_clock().beats_per_bar(), 7u);
    EXPECT_EQ(target_.musical_clock().beat_unit(), 8u);
    EXPECT_TRUE(target_.metronome().enabled());
    EXPECT_EQ(target_.metronome().level(), 0.25f);
    EXPECT_EQ(target_.transport().speed(), 0.5);
}

TEST_F(Small_TimelineReload, TheNumberOfLanesReadsBack)
{
    ASSERT_TRUE(source_.remove_track(source_.track_count() - 1, error_)) << error_;

    read(written(source_));

    EXPECT_EQ(target_.track_count(), source_.track_count());
}

TEST_F(Small_TimelineReload, AReadTimelineWritesTheSameDocumentAgain)
{
    ASSERT_TRUE(source_.place_clip(0, "rhythm.wav", 0, error_)) << error_;
    source_.set_span({4800, 9600, true, false});
    const nlohmann::json document = written(source_);

    read(document);

    EXPECT_EQ(written(target_), document);
}

TEST_F(Small_TimelineReload, ADocumentWithoutLanesEmptiesTheLanesAndTheirMix)
{
    ASSERT_TRUE(target_.place_clip(0, "rhythm.wav", 0, error_)) << error_;
    target_.player().set_gain(0, 0.25f);
    target_.player().set_mute(0, true);
    target_.player().set_solo(0, true);

    read(nlohmann::json::object());

    EXPECT_EQ(target_.clip_count(0), 0u);
    EXPECT_EQ(target_.player().gain(0), 1.0f);
    EXPECT_FALSE(target_.player().muted(0));
    EXPECT_FALSE(target_.player().soloed(0));
}

TEST_F(Small_TimelineReload, ADocumentWithoutATempoPlaysAtTheDefaultTempoWithTheClickOff)
{
    target_.musical_clock().set_tempo(90.0);
    target_.musical_clock().set_meter(3, 8);
    target_.metronome().set_enabled(true);
    target_.transport().set_speed(2.0);

    read(nlohmann::json::object());

    EXPECT_EQ(target_.musical_clock().beats_per_minute(), 120.0);
    EXPECT_EQ(target_.musical_clock().beats_per_bar(), 4u);
    EXPECT_FALSE(target_.metronome().enabled());
    EXPECT_EQ(target_.transport().speed(), 1.0);
}

TEST_F(Small_TimelineReload, ADocumentWithoutASpanTakesTheLoopAway)
{
    target_.set_span({100, 200, true, false});

    read(nlohmann::json::object());

    EXPECT_FALSE(target_.transport().has_loop());
}

TEST_F(Small_TimelineReload, ALaneThatNamesAFileAloneHoldsItAsOneClipFromTheStart)
{
    read({{"tracks",
           {{{"index", 2}, {"name", "rhythm"}, {"path", "rhythm.wav"}, {"gain", 0.5f}}}}});

    ASSERT_EQ(target_.clip_count(2), 1u);
    EXPECT_EQ(target_.clip(2, 0).path, "rhythm.wav");
    EXPECT_EQ(target_.clip(2, 0).start_frame, 0u);
    EXPECT_EQ(target_.clip(2, 0).length_frames, 256u);
    EXPECT_EQ(target_.track_name(2), "rhythm");
    EXPECT_EQ(target_.player().gain(2), 0.5f);
}

TEST_F(Small_TimelineReload, ALaneWithoutAColorTakesThePaletteColorOfItsPlace)
{
    source_.set_track_color(1, 0x123456FFu);
    nlohmann::json document = written(source_);
    document.at("tracks").at(1).erase("color");

    read(document);

    EXPECT_EQ(target_.track_color(1), track_palette_color(1));
}

TEST(Small_TimelineCodec, AColorThatIsNoColorIsRefused)
{
    const nlohmann::json document = {{"tracks", {{{"index", 0}, {"color", {1, 2}}}}}};

    EXPECT_THROW(timeline_from_json(document), std::runtime_error);
}

TEST(Small_TimelineCodec, WhatTheRowsLeftOutIsCountedInOneWarning)
{
    const std::string warning = warning_of(R"({
        "track_count": 3,
        "tracks": [
            {"index": 9, "name": "far", "gain": 1.0, "pan": 0.0, "muted": false, "soloed": false},
            {"index": 1, "name": "near", "pan": 0.0, "muted": false, "soloed": false,
             "clips": [{"path": ""}]}
        ]})");

    EXPECT_NE(warning.find("1 track row(s)"), std::string::npos) << warning;
    EXPECT_NE(warning.find("1 track key(s)"), std::string::npos) << warning;
    EXPECT_NE(warning.find("1 clip(s)"), std::string::npos) << warning;
}

TEST(Small_TimelineCodec, MoreLanesThanATimelineHoldsAreHeldToItsLimitAloud)
{
    const std::string expected =
        "track count of 20 was held to " + std::to_string(SessionTimeline::K_MAX_TRACKS);

    const std::string warning = warning_of(R"({"track_count": 20})");

    EXPECT_NE(warning.find(expected), std::string::npos) << warning;
}
