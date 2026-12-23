/**************************************************************************/
/* test_notice.cpp                                                        */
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
 * @file test_notice.cpp
 * @brief Checks how long a message stays on the screen.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/notice.hpp"

namespace
{
    /// @brief Holds a notice on a screen.
    class Small_Notice : public ::testing::Test
    {
        protected:
            /// @brief Says a line and draws it.
            void say(const char* text, ui::Notice::Tone tone)
            {
                notice_.say(text, tone);
                screen_.show();
            }

            ui::Notice notice_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    notice_.draw(canvas, {720.0f, 80.0f}, 900.0f);
                }};
    };
} // namespace

TEST_F(Small_Notice, ADoneMessageGoesAwayByItself)
{
    say("Saved Lead", ui::Notice::Tone::Done);
    const bool at_first = screen_.shows("Saved Lead");

    screen_.wait(5.0f);

    EXPECT_TRUE(at_first);
    EXPECT_FALSE(screen_.shows("Saved Lead"));
}

TEST_F(Small_Notice, ARefusalStaysLongerThanADoneMessage)
{
    say("Refused", ui::Notice::Tone::Refused);

    screen_.wait(5.0f);

    EXPECT_TRUE(screen_.shows("Refused"));
}

TEST_F(Small_Notice, AClickSendsAMessageAway)
{
    say("Refused", ui::Notice::Tone::Refused);

    screen_.click("Refused");

    EXPECT_FALSE(screen_.shows("Refused"));
}

TEST_F(Small_Notice, AnEmptyLineLeavesTheMessageOnShow)
{
    say("Refused", ui::Notice::Tone::Refused);

    say("", ui::Notice::Tone::Done);

    EXPECT_TRUE(screen_.shows("Refused"));
}
