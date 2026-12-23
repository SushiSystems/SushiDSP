/**************************************************************************/
/* test_icons.cpp                                                         */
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
 * @file test_icons.cpp
 * @brief Checks that every icon is drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/icons.hpp"

namespace
{
    /// @brief Runs a case for one icon.
    class Small_Icons : public ::testing::TestWithParam<int>
    {
    };
} // namespace

TEST_P(Small_Icons, AnIconAddsShapesToTheScreen)
{
    bool drawn = false;
    TestSupport::InMemoryScreen screen(
        [&drawn](const ui::Canvas& canvas)
        {
            if (drawn)
            {
                ui::draw_icon(canvas, static_cast<ui::Icon>(GetParam()), {400.0f, 300.0f},
                              ui::rgba(255, 255, 255));
            }
        });
    const int empty = screen.triangles();

    drawn = true;
    screen.show();

    EXPECT_GT(screen.triangles(), empty);
}

INSTANTIATE_TEST_SUITE_P(All, Small_Icons,
                         ::testing::Range(0, static_cast<int>(ui::Icon::Capture) + 1));
