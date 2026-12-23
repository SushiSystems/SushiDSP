/**************************************************************************/
/* test_bottom_bar.cpp                                                    */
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
 * @file test_bottom_bar.cpp
 * @brief Checks that the transport, the tracks and the levels obey the bar.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "session.hpp"
#include "ui/bottom_bar.hpp"

namespace
{
    using SushiDSP::TransportState;

    /// @brief Holds where the bar stands: low on the screen, so that its menus open above it.
    constexpr float K_TOP = 800.0f;

    constexpr ui::Vec2 K_INPUT_SLIDER{85.0f, K_TOP + 45.0f};
    constexpr ui::Vec2 K_TUNER{192.0f, K_TOP + 30.0f};
    constexpr ui::Vec2 K_SECOND_TRACK{406.0f, K_TOP + 19.0f};
    constexpr ui::Vec2 K_RECORD{516.0f, K_TOP + 30.0f};
    constexpr ui::Vec2 K_PLAY{556.0f, K_TOP + 30.0f};
    constexpr ui::Vec2 K_REWIND{596.0f, K_TOP + 30.0f};
    constexpr ui::Vec2 K_LOOP{636.0f, K_TOP + 30.0f};
    constexpr ui::Vec2 K_METRONOME{1022.0f, K_TOP + 30.0f};

    /// @brief Keeps the two levels.
    class RecordedLevels final : public AudioLevels
    {
        public:
            void set_input_level_db(float decibels) noexcept override
            {
                input = decibels;
            }

            float input_level_db() const noexcept override
            {
                return input;
            }

            void set_output_level_db(float decibels) noexcept override
            {
                output = decibels;
            }

            float output_level_db() const noexcept override
            {
                return output;
            }

            float take_input_peak() noexcept override
            {
                return 0.0f;
            }

            float take_output_peak() noexcept override
            {
                return 0.0f;
            }

            float input = 0.0f;  ///< Holds the input's level.
            float output = 0.0f; ///< Holds the output's level.
    };

    /// @brief Holds the bar over a session of one track.
    class Small_BottomBar : public TestSupport::RigProductsInMemoryFiles
    {
        protected:
            Small_BottomBar() : session_({48000.0, 64, 2}, catalogue(), files())
            {
            }

            /// @brief Returns the session's transport.
            SushiDSP::Transport& transport()
            {
                return session_.timeline().transport();
            }

            Session session_;
            RecordedLevels levels_;
            ui::TapeControls controls_;
            Tuner tuner_;
            ui::Notice notice_;
            ui::Page page_ = ui::Page::Gear;
            ui::BottomBar bar_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    bar_.draw(canvas.moved({0.0f, K_TOP}), ui::BottomBar::K_WIDTH,
                              {levels_, session_, session_.timeline(),
                               session_.timeline().recorder(), controls_, tuner_, notice_, page_});
                }};
    };
} // namespace

TEST_F(Small_BottomBar, TheInputSliderSetsTheInputLevel)
{
    screen_.drag(K_INPUT_SLIDER, {K_INPUT_SLIDER.x + 20.0f, K_INPUT_SLIDER.y});

    EXPECT_GT(levels_.input, 0.0f);
    EXPECT_EQ(levels_.output, 0.0f);
}

TEST_F(Small_BottomBar, TheTunerButtonOpensTheTuner)
{
    screen_.click(K_TUNER);

    EXPECT_EQ(page_, ui::Page::Tuner);
}

TEST_F(Small_BottomBar, TheFirstFreeTrackButtonAddsATrackAndSelectsIt)
{
    screen_.click(K_SECOND_TRACK);

    EXPECT_EQ(session_.track_count(), 2u);
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_BottomBar, OneButtonPlaysAndStopsTheTape)
{
    screen_.click(K_PLAY);
    const TransportState after_one = transport().state();

    screen_.click(K_PLAY);

    EXPECT_NE(after_one, TransportState::Stopped);
    EXPECT_EQ(transport().state(), TransportState::Stopped);
}

TEST_F(Small_BottomBar, ASecondClickOnRecordEndsTheTake)
{
    screen_.click(K_RECORD);
    const bool after_one = session_.timeline().recorder().recording();

    screen_.click(K_RECORD);

    EXPECT_TRUE(after_one);
    EXPECT_FALSE(session_.timeline().recorder().recording());
}

TEST_F(Small_BottomBar, RewindGoesBackToTheBeginning)
{
    transport().seek(4800);

    screen_.click(K_REWIND);

    EXPECT_EQ(transport().position_frames(), 0u);
}

TEST_F(Small_BottomBar, ANewLoopPlaysTheFirstFourBars)
{
    screen_.click(K_LOOP);

    ASSERT_TRUE(transport().has_loop());
    EXPECT_EQ(transport().loop_begin_frames(), 0u);
    EXPECT_EQ(transport().loop_end_frames(), 4u * 4u * 24000u);
}

TEST_F(Small_BottomBar, TheMetronomeButtonSwitchesTheClick)
{
    screen_.click(K_METRONOME);

    EXPECT_TRUE(session_.timeline().metronome().enabled());
}

TEST_F(Small_BottomBar, TwoTapsSetTheTempoTheyWereAPartBy)
{
    const double before = session_.timeline().musical_clock().beats_per_minute();

    screen_.click("Tap");
    screen_.click("Tap");

    EXPECT_EQ(before, 120.0);
    EXPECT_NEAR(session_.timeline().musical_clock().beats_per_minute(), 60.0 / 1.1, 1.0);
}

TEST_F(Small_BottomBar, TheMetersButtonOpensItsMenu)
{
    screen_.click("4/4");

    EXPECT_TRUE(screen_.shows("Beats in a bar"));
}
