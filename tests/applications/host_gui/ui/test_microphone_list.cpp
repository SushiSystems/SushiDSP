/**************************************************************************/
/* test_microphone_list.cpp                                               */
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
 * @file test_microphone_list.cpp
 * @brief Tests the list of the shipped microphones.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/microphone_list.hpp"

namespace
{
    using SushiDSP::room::MicrophoneKind;

    /// @brief Holds the list and the last microphone clicked in it.
    class Small_MicrophoneList : public ::testing::Test
    {
        protected:
            std::string search_;
            ui::MicrophoneList list_;
            std::optional<MicrophoneKind> clicked_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const std::optional<MicrophoneKind> clicked =
                        list_.draw(canvas, {0.0f, 0.0f, 300.0f, 700.0f}, {search_, std::nullopt});
                    clicked_ = clicked.has_value() ? clicked : clicked_;
                }};
    };
} // namespace

TEST_F(Small_MicrophoneList, AClickChoosesAMicrophone)
{
    screen_.click("DM 421");

    EXPECT_EQ(clicked_, MicrophoneKind::Dm421);
}

TEST_F(Small_MicrophoneList, AClosedHeadingHidesTheMicrophonesOfItsTransducer)
{
    const bool listed = screen_.shows("MS 57");

    screen_.click("Dynamic");

    EXPECT_TRUE(listed);
    EXPECT_FALSE(screen_.shows("MS 57"));
    EXPECT_TRUE(screen_.shows("4083 Ribbon"));
}

TEST_F(Small_MicrophoneList, ASearchLeavesOnlyTheNamesThatCarryIt)
{
    search_ = "dm";

    screen_.show();

    EXPECT_TRUE(screen_.shows("DM 421"));
    EXPECT_FALSE(screen_.shows("MS 57"));
    EXPECT_FALSE(screen_.shows("Condenser"));
}

TEST_F(Small_MicrophoneList, ASearchThatFindsNothingSaysSo)
{
    search_ = "no such microphone";

    screen_.show();

    EXPECT_TRUE(screen_.shows("Nothing by that name here."));
}
