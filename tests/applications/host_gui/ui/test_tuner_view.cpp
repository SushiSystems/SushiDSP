/**************************************************************************/
/* test_tuner_view.cpp                                                    */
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
 * @file test_tuner_view.cpp
 * @brief Checks what the tuner says and what its two buttons do.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/tuner_view.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1130.0f, 540.0f};

    /// @brief Holds the tuner's page.
    class Small_TunerView : public ::testing::Test
    {
        protected:
            /// @brief Lets the tuner hear the A string of a guitar, 110 Hz.
            void play_the_a_string()
            {
                tuner_.update(
                    [](std::vector<float>& samples)
                    {
                        samples.resize(InputTap::K_WINDOW);
                        for (std::size_t frame = 0; frame < samples.size(); ++frame)
                        {
                            samples[frame] = 0.3f * std::sin(6.2831853f * 110.0f *
                                                             static_cast<float>(frame) / 48000.0f);
                        }
                    },
                    48000.0, 0.0);
                screen_.show();
            }

            Tuner tuner_;
            bool muted_ = false;
            ui::Page page_ = ui::Page::Tuner;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::draw_tuner_view(canvas, K_VIEW, tuner_, muted_, page_);
                }};
    };
} // namespace

TEST_F(Small_TunerView, InSilenceItAsksForAString)
{
    EXPECT_TRUE(screen_.shows("Play one string"));
}

TEST_F(Small_TunerView, APlayedStringIsShownWithItsFrequency)
{
    play_the_a_string();

    EXPECT_TRUE(screen_.shows("110.0 Hz"));
    EXPECT_FALSE(screen_.shows("Play one string"));
}

TEST_F(Small_TunerView, MuteSilencesTheRigAndASecondClickLetsItSound)
{
    screen_.click("Mute");
    const bool after_one = muted_;

    screen_.click("Mute");

    EXPECT_TRUE(after_one);
    EXPECT_FALSE(muted_);
}

TEST_F(Small_TunerView, TheCrossGoesBackToTheGear)
{
    screen_.click(ui::Vec2{K_VIEW.x - 37.0f, K_VIEW.y - 26.0f});

    EXPECT_EQ(page_, ui::Page::Gear);
}
