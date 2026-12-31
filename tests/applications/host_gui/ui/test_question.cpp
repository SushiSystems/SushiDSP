/**************************************************************************/
/* test_question.cpp                                                      */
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
 * @file test_question.cpp
 * @brief Tests the window that waits for an answer.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/question.hpp"

namespace
{
    /// @brief Holds a question with one line of text in it.
    class Small_Question : public ::testing::Test
    {
        protected:
            bool is_asked_ = false;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas&)
                                                {
                                                    if (ui::begin_question("Sure?", is_asked_))
                                                    {
                                                        ImGui::TextUnformatted("Both are kept.");
                                                        ImGui::EndPopup();
                                                    }
                                                }};
    };
} // namespace

TEST_F(Small_Question, ItIsNotThereUntilItIsAsked)
{
    EXPECT_FALSE(screen_.shows("Both are kept."));
}

TEST_F(Small_Question, ItStandsOnTheScreenWhileItIsAsked)
{
    is_asked_ = true;

    screen_.show();
    screen_.show();

    EXPECT_TRUE(screen_.shows("Sure?"));
    EXPECT_TRUE(screen_.shows("Both are kept."));
}
