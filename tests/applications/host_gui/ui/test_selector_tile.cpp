/**************************************************************************/
/* test_selector_tile.cpp                                                 */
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
 * @file test_selector_tile.cpp
 * @brief Tests the frame and the name of an entry in the list of gear.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/selector_tile.hpp"
#include "ui/theme.hpp"

namespace
{
    constexpr ui::Rect K_BOX{100.0f, 100.0f, 140.0f, 110.0f};

    /// @brief Holds one entry with a name.
    class Small_SelectorTile : public ::testing::Test
    {
        protected:
            bool marked_ = false;
            bool clicked_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    clicked_ = ui::draw_tile(canvas, K_BOX, marked_).clicked || clicked_;
                    ui::draw_tile_name(canvas, K_BOX, "Attic", marked_);
                }};
    };
} // namespace

TEST_F(Small_SelectorTile, AClickOnItIsReported)
{
    screen_.click(K_BOX.centre());

    EXPECT_TRUE(clicked_);
}

TEST_F(Small_SelectorTile, TheMarkedEntryIsPaintedInTheAccent)
{
    const bool before = screen_.paints(ui::palette().accent);
    marked_ = true;

    screen_.show();

    EXPECT_FALSE(before);
    EXPECT_TRUE(screen_.paints(ui::palette().accent));
}
