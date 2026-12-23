/**************************************************************************/
/* test_session_timeline.cpp                                              */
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
 * @file test_session_timeline.cpp
 * @brief Tests the lanes a SessionTimeline adds and removes and the lane names and colours a preset
 * keeps.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "audio_files.hpp"
#include "session_timeline.hpp"
#include "track_palette.hpp"

namespace
{
    /// @brief Names every lane of a timeline "lane <index>".
    void name_every_lane(SessionTimeline& session)
    {
        for (std::size_t index = 0; index < session.track_count(); ++index)
        {
            session.set_track_name(index, "lane " + std::to_string(index));
        }
    }
} // namespace

TEST(Small_SessionTimeline, AddAfterRemoveReturnsTheCountToWhereItStarted)
{
    SessionTimeline session({48000.0, 256, 1});
    const std::size_t before = session.track_count();
    ASSERT_GT(before, 0u);
    std::string error;
    ASSERT_TRUE(session.remove_track(before - 1, error)) << error;
    ASSERT_EQ(session.track_count(), before - 1);

    ASSERT_TRUE(session.add_track(error)) << error;

    EXPECT_EQ(session.track_count(), before);
}

TEST(Small_SessionTimeline, AnAddedLaneTakesTheDefaultNameAndThePaletteColor)
{
    SessionTimeline session({48000.0, 256, 1});
    const std::size_t before = session.track_count();
    std::string error;
    ASSERT_TRUE(session.remove_track(before - 1, error)) << error;

    ASSERT_TRUE(session.add_track(error)) << error;

    EXPECT_EQ(session.track_name(before - 1), SessionTimeline::default_track_name(before - 1));
    EXPECT_EQ(session.track_color(before - 1), track_palette_color(before - 1));
}

TEST(Small_SessionTimeline, AddingPastTheLimitIsRefusedWithAReason)
{
    SessionTimeline session({48000.0, 256, 1});
    const std::size_t before = session.track_count();

    std::string error;
    EXPECT_FALSE(session.add_track(error));

    EXPECT_FALSE(error.empty());
    EXPECT_EQ(session.track_count(), before);
}

TEST(Small_SessionTimeline, RemovingTheMiddleTrackMovesTheOthersDownWithTheirNamesAndColors)
{
    SessionTimeline session({48000.0, 256, 1});
    name_every_lane(session);
    const std::size_t before = session.track_count();
    const SessionTimeline::TrackColor color_of_two = session.track_color(2);
    const SessionTimeline::TrackColor color_of_four = session.track_color(4);

    std::string error;
    ASSERT_TRUE(session.remove_track(3, error)) << error;

    EXPECT_EQ(session.track_count(), before - 1);
    EXPECT_EQ(session.track_name(2), "lane 2");
    EXPECT_EQ(session.track_color(2), color_of_two);
    EXPECT_EQ(session.track_name(3), "lane 4");
    EXPECT_EQ(session.track_color(3), color_of_four);
}

namespace
{
    /// @brief Holds a timeline at a thousand frames a second whose files live in memory.
    class Small_SessionTimelineLanes : public ::testing::Test
    {
        protected:
            Small_SessionTimelineLanes() : timeline_({1000.0, 64, 1}, files_)
            {
                files_.add("riff.wav", 1000.0, {std::vector<float>(500, 0.5f)});
            }

            /// @brief Reads the clips of a lane.
            const std::vector<ClipPlacement>& clips_on(std::size_t lane) const
            {
                return timeline_.arrangement().lanes[lane].clips;
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SessionTimeline timeline_;
            std::string error_;
    };
} // namespace

TEST_F(Small_SessionTimelineLanes, APlacedFileIsAClipAsLongAsTheFile)
{
    ASSERT_TRUE(timeline_.place_clip(2, "riff.wav", 700, error_)) << error_;

    ASSERT_EQ(clips_on(2).size(), 1u);
    EXPECT_EQ(clips_on(2)[0].start_frame, 700u);
    EXPECT_EQ(clips_on(2)[0].length_frames, 500u);
    EXPECT_EQ(timeline_.track_name(2), "riff");
}

TEST_F(Small_SessionTimelineLanes, AFileThatIsMissingIsRefusedAndNothingIsPlaced)
{
    EXPECT_FALSE(timeline_.place_clip(0, "gone.wav", 0, error_));

    EXPECT_FALSE(error_.empty());
    EXPECT_TRUE(clips_on(0).empty());
    EXPECT_FALSE(timeline_.can_undo());
}

TEST_F(Small_SessionTimelineLanes, AFileThatHoldsNoAudioIsRefusedWithAReason)
{
    files_.add_unreadable("text.wav");

    EXPECT_FALSE(timeline_.place_clip(0, "text.wav", 480, error_));

    EXPECT_FALSE(error_.empty());
    EXPECT_TRUE(clips_on(0).empty());
}

TEST_F(Small_SessionTimelineLanes, TwoClipsOfOneFileShareItsTake)
{
    ASSERT_TRUE(timeline_.place_clip(0, "riff.wav", 0, error_)) << error_;
    ASSERT_TRUE(timeline_.place_clip(0, "riff.wav", 4800, error_)) << error_;

    EXPECT_EQ(clips_on(0).size(), 2u);
    EXPECT_EQ(timeline_.player().takes().size(), 1u);
}

TEST_F(Small_SessionTimelineLanes, AClearedLaneHoldsNoClipAndNoName)
{
    ASSERT_TRUE(timeline_.place_clip(1, "riff.wav", 0, error_)) << error_;

    timeline_.clear_track(1);

    EXPECT_TRUE(clips_on(1).empty());
    EXPECT_EQ(timeline_.track_name(1), "");
    EXPECT_EQ(timeline_.track_path(1), "");
}

TEST_F(Small_SessionTimelineLanes, TheTakesOfARecordingArePlacedInOneStepOfUndo)
{
    ClipPlacement take;
    take.path = "riff.wav";
    take.length_frames = 500;
    ASSERT_TRUE(timeline_.place_takes(0, {take, take}, error_)) << error_;
    const std::size_t placed = clips_on(0).size();

    timeline_.undo();

    EXPECT_EQ(placed, 2u);
    EXPECT_TRUE(clips_on(0).empty());
    EXPECT_FALSE(timeline_.can_undo());
}

TEST_F(Small_SessionTimelineLanes, UndoAndRedoKeepTheLanesAddedSince)
{
    timeline_.remove_track(7, error_);
    timeline_.place_clip(0, "riff.wav", 0, error_);
    timeline_.add_track(error_);

    timeline_.undo();
    const std::size_t undone = clips_on(0).size();
    timeline_.redo();

    EXPECT_EQ(undone, 0u);
    EXPECT_EQ(clips_on(0).size(), 1u);
    EXPECT_EQ(timeline_.arrangement().lanes.size(), 8u);
}

TEST_F(Small_SessionTimelineLanes, ATakeLandsOnTheArmedLaneOrElseOnTheSelectedOne)
{
    timeline_.set_selected_track(3);
    const std::optional<std::size_t> without_an_armed_lane = timeline_.landing_track();

    timeline_.set_record_track(5);

    EXPECT_EQ(without_an_armed_lane, std::optional<std::size_t>(3));
    EXPECT_EQ(timeline_.landing_track(), std::optional<std::size_t>(5));
}

TEST_F(Small_SessionTimelineLanes, OnlyAMarkedStretchThatLoopsTurnsTheTapeBack)
{
    timeline_.set_span({1000, 3000, false, true});
    const bool loops_as_a_punch = timeline_.transport().has_loop();

    timeline_.set_span({1000, 3000, true, false});

    EXPECT_FALSE(loops_as_a_punch);
    EXPECT_EQ(timeline_.transport().loop_begin_frames(), 1000u);
    EXPECT_EQ(timeline_.transport().loop_end_frames(), 3000u);
}
