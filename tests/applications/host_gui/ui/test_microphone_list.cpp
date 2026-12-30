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
            std::optional<MicrophoneKind> marked_;
            std::optional<MicrophoneKind> clicked_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const std::optional<MicrophoneKind> clicked =
                        ui::draw_microphone_list(canvas, {0.0f, 0.0f, 300.0f, 700.0f}, marked_);
                    clicked_ = clicked.has_value() ? clicked : clicked_;
                }};
    };
} // namespace

TEST_F(Small_MicrophoneList, AClickChoosesAMicrophone)
{
    screen_.click("DM 421");

    EXPECT_EQ(clicked_, MicrophoneKind::Dm421);
}

TEST_F(Small_MicrophoneList, TheLineUnderItSaysWhatAClickDoes)
{
    const bool drags = screen_.shows("Drag one into the room.");
    marked_ = MicrophoneKind::Dm421;

    screen_.show();

    EXPECT_TRUE(drags);
    EXPECT_TRUE(screen_.shows("A click gives it to the selected mic."));
}
