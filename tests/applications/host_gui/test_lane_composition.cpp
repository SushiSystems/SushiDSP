/**************************************************************************/
/* test_lane_composition.cpp                                              */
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
 * @file test_lane_composition.cpp
 * @brief Tests which stretches of a lane's clips are heard.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "lane_composition.hpp"

using TestSupport::arrangement_of;
using TestSupport::clip_of;

namespace
{
    /// @brief Names what is heard of a lane, stretch by stretch.
    std::vector<std::string> heard_on(const LaneState& lane)
    {
        std::vector<std::string> names;
        for (const SoundingClip& heard : sounding_clips(lane))
        {
            names.push_back(lane.clips[heard.clip].path);
        }
        return names;
    }

    /// @brief Returns the frame a stretch ends at.
    std::uint64_t end_of(const SoundingClip& heard)
    {
        return heard.start_frame + heard.length_frames;
    }

    /// @brief Builds a lane of clips and choices at random places.
    LaneState scattered_lane(std::mt19937& random)
    {
        const auto below = [&random](std::uint32_t limit)
        {
            return static_cast<std::uint32_t>(random() % limit);
        };
        std::vector<ClipPlacement> clips;
        for (int index = 0; index < 8; ++index)
        {
            clips.push_back(clip_of("t", below(6000), 1 + below(3000), below(3)));
        }
        Arrangement arrangement = arrangement_of({clips});
        for (int index = 0; index < 3; ++index)
        {
            const std::uint64_t begin = below(8000);
            arrangement = with_choice(arrangement, 0, {begin, begin + 1 + below(1500), below(3)});
        }
        return arrangement.lanes[0];
    }

    /// @brief Counts the stretches that lie inside another, sound with two others, or read past
    /// their clip.
    std::size_t faults_in(const LaneState& lane)
    {
        const std::vector<SoundingClip> heard = sounding_clips(lane);
        std::size_t faults = 0;
        for (std::size_t index = 0; index < heard.size(); ++index)
        {
            const ClipPlacement& clip = lane.clips[heard[index].clip];
            const bool leaves_clip = heard[index].start_frame < clip.start_frame ||
                                     end_of(heard[index]) > clip_end(clip);
            const bool nested = index > 0 && end_of(heard[index - 1]) >= end_of(heard[index]);
            const bool crowded =
                index > 1 && end_of(heard[index - 2]) > heard[index].start_frame;
            faults += leaves_clip || nested || crowded ? 1 : 0;
        }
        return faults;
    }
} // namespace

TEST(Small_LaneComposition, ClipsThatStandApartAreHeardWhole)
{
    const LaneState lane =
        arrangement_of({{clip_of("a", 0, 1000), clip_of("b", 5000, 700)}}).lanes[0];

    const std::vector<SoundingClip> heard = sounding_clips(lane);

    ASSERT_EQ(heard.size(), 2u);
    EXPECT_EQ(heard[0].length_frames, 1000u);
    EXPECT_EQ(heard[1].start_frame, 5000u);
    EXPECT_EQ(heard[1].length_frames, 700u);
}

TEST(Small_LaneComposition, TheTopmostRowIsHeardWhereTakesLieOnEachOther)
{
    const LaneState lane =
        arrangement_of({{clip_of("under", 0, 10000), clip_of("over", 4000, 2000, 1)}}).lanes[0];

    EXPECT_EQ(heard_on(lane), (std::vector<std::string>{"under", "over", "under"}));
}

TEST(Small_LaneComposition, TheChosenRowIsHeardOverItsStretch)
{
    const Arrangement lanes = with_choice(
        arrangement_of({{clip_of("under", 0, 10000), clip_of("over", 0, 10000, 1)}}), 0,
        {4000, 6000, 0});

    EXPECT_EQ(heard_on(lanes.lanes[0]), (std::vector<std::string>{"over", "under", "over"}));
}

TEST(Small_LaneComposition, AChosenRowWithoutAClipThereLeavesTheTopmostHeard)
{
    const Arrangement lanes = with_choice(
        arrangement_of({{clip_of("under", 0, 1000), clip_of("over", 4000, 2000, 1)}}), 0,
        {4000, 6000, 0});

    EXPECT_EQ(heard_on(lanes.lanes[0]), (std::vector<std::string>{"under", "over"}));
}

TEST(Small_LaneComposition, TwoClipsDraggedOverEachOtherShareAllTheyOverlap)
{
    const LaneState lane =
        arrangement_of({{clip_of("a", 0, 10000), clip_of("b", 7000, 10000)}}).lanes[0];

    const std::vector<SoundingClip> heard = sounding_clips(lane);

    ASSERT_EQ(heard.size(), 2u);
    EXPECT_EQ(end_of(heard[0]) - heard[1].start_frame, 3000u);
}

TEST(Small_LaneComposition, TwoRowsShareTheLengthOfAJoinWhereTheHeardOneChanges)
{
    const LaneState lane =
        arrangement_of({{clip_of("under", 0, 20000), clip_of("over", 8000, 30000, 1)}}).lanes[0];

    const std::vector<SoundingClip> heard = sounding_clips(lane);

    ASSERT_EQ(heard.size(), 2u);
    EXPECT_EQ(end_of(heard[0]) - heard[1].start_frame, K_ROW_JOIN_FRAMES);
}

TEST(Small_LaneComposition, AStretchReadsItsTakeWhereItIsHeard)
{
    ClipPlacement over = clip_of("over", 4000, 2000, 1);
    over.take_offset = 100;
    const LaneState lane = arrangement_of({{clip_of("under", 0, 10000), over}}).lanes[0];

    const SoundingClip last = sounding_clips(lane).back();

    // The clip under it begins at frame 0 of its take, so both counts agree.
    EXPECT_EQ(last.take_offset, last.start_frame);
}

TEST(Small_LaneComposition, AFadeThatLiesUnderAnotherClipIsNotHeard)
{
    ClipPlacement under = clip_of("under", 0, 10000);
    under.fade_out_frames = 500;
    const LaneState lane = arrangement_of({{under, clip_of("over", 4000, 9000, 1)}}).lanes[0];

    EXPECT_EQ(sounding_clips(lane).front().fade_out_frames, 0u);
}

// Every lane must be one a TrackTimeline takes: it refuses nested clips and three at one frame.
TEST(Small_LaneComposition, AnyLaneComesOutInAFormThePlayerTakes)
{
    std::mt19937 random(20261223u);
    std::size_t faults = 0;
    for (int lane = 0; lane < 400; ++lane)
    {
        faults += faults_in(scattered_lane(random));
    }

    EXPECT_EQ(faults, 0u);
}
