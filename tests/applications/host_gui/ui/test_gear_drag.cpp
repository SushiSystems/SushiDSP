/**************************************************************************/
/* test_gear_drag.cpp                                                     */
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
 * @file test_gear_drag.cpp
 * @brief Checks that gear offered at one place is taken where it is wanted.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/gear_drag.hpp"
#include "ui/widgets.hpp"

namespace
{
    constexpr ui::Rect K_SOURCE{100.0f, 100.0f, 80.0f, 80.0f};
    constexpr ui::Rect K_TARGET{600.0f, 100.0f, 200.0f, 200.0f};

    /// @brief Holds an entry that offers gear 3 and a place that may want it.
    class Small_GearDrag : public ::testing::Test
    {
        protected:
            bool wanted_ = true;
            std::optional<ui::GearDrag> dropped_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::press_area(canvas, "source", K_SOURCE);
                    ui::offer_gear(canvas, 3);
                    if (const std::optional<ui::GearDrag> drop =
                            ui::take_drop(canvas, "target", K_TARGET, wanted_))
                    {
                        dropped_ = drop;
                    }
                }};
    };
} // namespace

TEST_F(Small_GearDrag, GearLetGoOverAPlaceThatWantsItIsTaken)
{
    screen_.drag(K_SOURCE.centre(), K_TARGET.centre());

    ASSERT_TRUE(dropped_.has_value());
    EXPECT_EQ(dropped_->gear, std::optional<std::size_t>(3));
    EXPECT_FALSE(dropped_->slot.has_value());
}

TEST_F(Small_GearDrag, APlaceThatDoesNotWantItTakesNothing)
{
    wanted_ = false;

    screen_.drag(K_SOURCE.centre(), K_TARGET.centre());

    EXPECT_FALSE(dropped_.has_value());
}

TEST_F(Small_GearDrag, GearLetGoBesideThePlaceIsNotTaken)
{
    screen_.drag(K_SOURCE.centre(), {600.0f, 500.0f});

    EXPECT_FALSE(dropped_.has_value());
}
