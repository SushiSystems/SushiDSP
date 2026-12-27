/**************************************************************************/
/* test_bake_window.cpp                                                   */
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
 * @file test_bake_window.cpp
 * @brief Tests the window a person signs gear in before it is baked.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/bake_window.hpp"

namespace
{
    /// @brief Holds the open window over four texts.
    class Small_BakeWindow : public ::testing::Test
    {
        protected:
            /// @brief Opens the window over a name.
            void open(const std::string& name)
            {
                name_ = name;
                window_.open();
                screen_.show();
            }

            std::string name_, author_, licence_, notes_;
            int bakes_ = 0;
            ui::BakeWindow window_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    bakes_ += window_.draw({name_, author_, licence_, notes_}).bakes ? 1 : 0;
                }};
    };
} // namespace

TEST_F(Small_BakeWindow, ATypedNameReachesItsOwner)
{
    open("");
    screen_.click("What it is called");

    screen_.type("Mine");

    EXPECT_EQ(name_, "Mine");
}

TEST_F(Small_BakeWindow, TheButtonAsksForABakeOnce)
{
    open("Mine");

    screen_.click("Bake");

    EXPECT_EQ(bakes_, 1);
}

TEST_F(Small_BakeWindow, GearWithoutANameIsNotBaked)
{
    open("");

    screen_.click("Bake");

    EXPECT_EQ(bakes_, 0);
}

TEST_F(Small_BakeWindow, WhatCameOfTheBakeIsShown)
{
    open("Mine");

    window_.report("It is silent.", false);
    screen_.show();

    EXPECT_TRUE(screen_.shows("It is silent."));
}
