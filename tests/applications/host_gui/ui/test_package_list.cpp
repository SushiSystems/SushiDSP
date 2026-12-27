/**************************************************************************/
/* test_package_list.cpp                                                  */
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
 * @file test_package_list.cpp
 * @brief Tests the list of baked gear.
 * @author Mustafa Garip
 */

#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/package_list.hpp"

namespace
{
    constexpr float K_WIDTH = 270.0f;

    /// @brief Points at the cross of the first package.
    constexpr ui::Vec2 K_CROSS{K_WIDTH - 19.0f, 24.0f};

    /// @brief Holds the list of two packages and what was chosen in it.
    class Small_PackageList : public ::testing::Test
    {
        protected:
            std::vector<ShelvedPackage> packages_{{"a", "My drive", "Me", "sushidsp.tubedreamer"},
                                                  {"b", "My cabinet", "", ""}};
            std::optional<std::string> placed_;
            std::optional<std::string> removed_;
            ui::PackageList list_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::PackageChoice choice;
                    list_.draw(canvas, K_WIDTH, packages_, {0, 1}, choice);
                    placed_ = choice.placed.has_value() ? choice.placed : placed_;
                    removed_ = choice.removed.has_value() ? choice.removed : removed_;
                }};
    };
} // namespace

TEST_F(Small_PackageList, APackageShowsItsMakerAndWhatItWasMadeFrom)
{
    EXPECT_TRUE(screen_.shows("My drive"));
    EXPECT_TRUE(screen_.shows("by Me, from Tube Dreamer"));
}

TEST_F(Small_PackageList, ADoubleClickChoosesThePackage)
{
    screen_.double_click(screen_.place_of("My cabinet"));

    EXPECT_EQ(placed_, "b");
}

TEST_F(Small_PackageList, OneClickOnTheCrossOnlyAsks)
{
    screen_.click(K_CROSS);

    EXPECT_FALSE(removed_.has_value());
    EXPECT_TRUE(screen_.shows("Click the cross again"));
}

TEST_F(Small_PackageList, TheSecondClickOnTheCrossDeletes)
{
    screen_.click(K_CROSS);

    screen_.click(K_CROSS);

    EXPECT_EQ(removed_, "a");
}
