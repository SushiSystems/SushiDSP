/**************************************************************************/
/* test_musical_grid.cpp                                                  */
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
 * @file test_musical_grid.cpp
 * @brief Tests which lines the tracks page's grid shows and rounds to.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/capture/musical_clock.hpp>

#include "ui/musical_grid.hpp"

namespace
{
    using ui::GridFeel;
    using ui::GridStep;

    constexpr GridStep K_BAR{1, 1};
    constexpr GridStep K_BEAT{0, 1};
    constexpr GridStep K_SIXTEENTH{0, 4};
    constexpr GridStep K_TRIPLET{0, 3};

    /// @brief Holds a clock of 120 BPM in 4/4 at 48 kHz, whose beat is 24000 frames.
    class Small_MusicalGrid : public ::testing::Test
    {
        protected:
            /// @brief Returns the step of a zoom.
            GridStep step_at(double pixels_per_frame, GridFeel feel) const
            {
                ui::TimelineScale scale;
                scale.set_pixels_per_frame(pixels_per_frame);
                return ui::grid_step(scale, clock_, feel);
            }

            /// @brief Counts the first lines of a step that are rounded to another frame.
            std::size_t lines_that_move(const GridStep& step) const
            {
                ui::TimelineScale scale;
                scale.set_pixels_per_frame(0.002);
                std::size_t moved = 0;
                for (const ui::GridLine& line : ui::grid_lines(scale, clock_, step, 4000.0f))
                {
                    moved += ui::snapped(line.frame, step, clock_) == line.frame ? 0u : 1u;
                }
                return moved;
            }

            SushiDSP::MusicalClock clock_;
    };
} // namespace

TEST_F(Small_MusicalGrid, TheGridGrowsFinerAsTheViewComesNearer)
{
    // A beat is 48, 4.8 and 0.48 units wide, and lines stand at least 11 apart.
    const GridStep near = step_at(0.002, GridFeel::Straight);
    const GridStep middle = step_at(0.0002, GridFeel::Straight);
    const GridStep far = step_at(0.00002, GridFeel::Straight);

    EXPECT_EQ(near.bars, 0u);
    EXPECT_EQ(near.parts, 4u);
    EXPECT_EQ(middle.bars, 1u);
    EXPECT_EQ(far.bars, 8u);
}

TEST_F(Small_MusicalGrid, TripletsDivideABeatInThreeAndInSix)
{
    EXPECT_EQ(step_at(0.002, GridFeel::Triplet).parts, 3u);
    EXPECT_EQ(step_at(0.003, GridFeel::Triplet).parts, 6u);
}

TEST_F(Small_MusicalGrid, AFrameIsRoundedToTheNearestLine)
{
    EXPECT_EQ(ui::snapped(150000u, K_BAR, clock_), 192000u);
    EXPECT_EQ(ui::snapped(100000u, K_BEAT, clock_), 96000u);
    EXPECT_EQ(ui::snapped(110000u, K_BEAT, clock_), 120000u);
    EXPECT_EQ(ui::snapped(9100u, K_SIXTEENTH, clock_), 12000u);
    EXPECT_EQ(ui::snapped(12100u, K_TRIPLET, clock_), 16000u);
}

TEST_F(Small_MusicalGrid, AFrameBetweenTwoLinesGoesToTheEarlier)
{
    EXPECT_EQ(ui::snapped(12000u, K_BEAT, clock_), 0u);
}

TEST_F(Small_MusicalGrid, AFrameOnALineStaysThereAtAnUnevenTempo)
{
    clock_.set_tempo(133.7);

    EXPECT_EQ(lines_that_move(K_BAR), 0u);
    EXPECT_EQ(lines_that_move(K_SIXTEENTH), 0u);
    EXPECT_EQ(lines_that_move(K_TRIPLET), 0u);
}

TEST_F(Small_MusicalGrid, LinesNameTheBarAndWhatTheyOpen)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.002);

    const std::vector<ui::GridLine> lines = ui::grid_lines(scale, clock_, {0, 2}, 800.0f);

    ASSERT_EQ(lines.size(), 34u);
    EXPECT_EQ(lines[0].mark, ui::GridMark::Bar);
    EXPECT_EQ(lines[1].mark, ui::GridMark::Part);
    EXPECT_EQ(lines[1].frame, 12000u);
    EXPECT_EQ(lines[2].mark, ui::GridMark::Beat);
    EXPECT_FLOAT_EQ(lines[2].x, 48.0f);
    EXPECT_EQ(lines[8].mark, ui::GridMark::Bar);
    EXPECT_EQ(lines[8].bar, 2u);
}

TEST_F(Small_MusicalGrid, TheFirstLineLiesInsideAScrolledView)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.002);
    scale.set_scroll_frames(100000u);

    const std::vector<ui::GridLine> lines = ui::grid_lines(scale, clock_, K_BEAT, 400.0f);

    ASSERT_FALSE(lines.empty());
    EXPECT_EQ(lines[0].frame, 120000u);
    EXPECT_FLOAT_EQ(lines[0].x, 40.0f);
    EXPECT_EQ(lines[0].bar, 2u);
}
