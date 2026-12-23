/**************************************************************************/
/* test_text_field.cpp                                                    */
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
 * @file test_text_field.cpp
 * @brief Checks that a field shows its owner's text and reports an edit.
 * @author Mustafa Garip & Sushi Systems
 */

#include <array>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/text_field.hpp"

namespace
{
    /// @brief Holds a field on a screen and the text of its owner.
    class Small_TextField : public ::testing::Test
    {
        protected:
            std::array<char, 32> buffer_{};
            std::string owned_ = "first";
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    if (ui::TextField("##field", buffer_.data(), buffer_.size(), owned_, "a hint"))
                    {
                        owned_ = buffer_.data();
                    }
                }};
    };
} // namespace

TEST_F(Small_TextField, AChangeOfTheOwnersTextIsShown)
{
    owned_ = "second";

    screen_.show();

    EXPECT_TRUE(screen_.shows("second"));
}

TEST_F(Small_TextField, WhatIsTypedReachesTheOwner)
{
    screen_.click("first");

    screen_.type("X");

    EXPECT_NE(owned_.find('X'), std::string::npos);
}

TEST_F(Small_TextField, AnEmptyFieldShowsItsHint)
{
    owned_.clear();

    screen_.show();

    EXPECT_TRUE(screen_.shows("a hint"));
}
