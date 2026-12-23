/**************************************************************************/
/* test_master_panel.cpp                                                  */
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
 * @file test_master_panel.cpp
 * @brief Tests the panel of the master strip.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/master_panel.hpp"

namespace
{
    /// @brief Keeps the strip's settings and gives the readings a case sets.
    class RecordedMaster final : public MasterDesk
    {
        public:
            const MasterSettings& settings() const noexcept override
            {
                return held;
            }

            void set_settings(const MasterSettings& settings) override
            {
                held = settings;
            }

            SushiDSP::LoudnessReading loudness() const override
            {
                return reading;
            }

            void restart_loudness() override
            {
                ++restarts;
            }

            float take_ceiling_reduction_db() override
            {
                return reduction;
            }

            std::uint32_t latency_frames() const override
            {
                return 0;
            }

            MasterSettings held = default_master_settings(); ///< Holds the strip.
            SushiDSP::LoudnessReading reading;                ///< Holds the readings.
            float reduction = 0.0f;                           ///< Holds the ceiling's reduction.
            int restarts = 0;                                 ///< Counts the measures begun.
    };

    /// @brief Holds the panel as high as the window of the program leaves it.
    class Small_MasterPanel : public ::testing::Test
    {
        protected:
            RecordedMaster master_;
            ui::MasterPanel panel_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    panel_.draw(canvas, {ui::MasterPanel::K_WIDTH, 740.0f}, master_);
                }};
    };
} // namespace

TEST_F(Small_MasterPanel, AUnitIsSwitchedInByTheRockerBesideItsName)
{
    const ui::Vec2 name = screen_.place_of("FET Limiter");

    screen_.click(ui::Vec2{31.0f, name.y});

    EXPECT_TRUE(master_.held.limiter.is_on);
    EXPECT_FALSE(master_.held.equalizer.is_on);
}

TEST_F(Small_MasterPanel, TheCeilingIsSwitchedByItsOwnRocker)
{
    const ui::Vec2 name = screen_.place_of("Ceiling");

    screen_.click(ui::Vec2{name.x, name.y + 23.0f});

    EXPECT_FALSE(master_.held.ceiling_on);
}

TEST_F(Small_MasterPanel, TheReadingsStandBesideTheirNames)
{
    master_.reading.short_term = -13.6f;
    master_.reading.integrated = -14.2f;
    master_.reading.true_peak = -1.1f;

    screen_.show();

    EXPECT_TRUE(screen_.shows("-13.6"));
    EXPECT_TRUE(screen_.shows("-14.2"));
    EXPECT_TRUE(screen_.shows("-1.1"));
}

TEST_F(Small_MasterPanel, TheButtonStartsTheMeasureOver)
{
    screen_.click("Measure anew");

    EXPECT_EQ(master_.restarts, 1);
}

TEST_F(Small_MasterPanel, WhatTheCeilingHoldsBackIsShown)
{
    master_.reduction = 3.4f;

    screen_.show();

    EXPECT_TRUE(screen_.shows("-3.4 dB"));
}
