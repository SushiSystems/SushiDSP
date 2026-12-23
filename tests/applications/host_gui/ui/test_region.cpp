/**************************************************************************/
/* test_region.cpp                                                        */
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
 * @file test_region.cpp
 * @brief Checks that a region scrolls what is larger than it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/region.hpp"

namespace
{
    constexpr ui::Rect K_PLACE{100.0f, 100.0f, 300.0f, 200.0f};

    /// @brief Draws a text a height down a region whose content is that tall.
    void draw_tall(const ui::Canvas& canvas)
    {
        const ui::Region region(canvas, "region", K_PLACE, {0.0f, 600.0f});
        region.canvas().text({10.0f, 390.0f}, "below", {});
    }
} // namespace

TEST(Small_Region, TheWheelBringsUpWhatStoodBelowTheEdge)
{
    TestSupport::InMemoryScreen screen(draw_tall);
    ASSERT_FALSE(screen.shows("below"));

    screen.turn_wheel(K_PLACE.centre(), -4.0f);

    EXPECT_TRUE(screen.shows("below"));
}

TEST(Small_Region, ARegionsOwnZeroIsItsCorner)
{
    ImVec2 corner;
    const TestSupport::InMemoryScreen screen(
        [&corner](const ui::Canvas& canvas)
        {
            const ui::Region region(canvas, "region", K_PLACE);
            corner = region.canvas().at({0.0f, 0.0f});
        });

    EXPECT_EQ(corner.x, K_PLACE.x);
    EXPECT_EQ(corner.y, K_PLACE.y);
}
