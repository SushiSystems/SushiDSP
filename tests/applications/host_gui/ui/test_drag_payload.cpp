/**************************************************************************/
/* test_drag_payload.cpp                                                  */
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
 * @file test_drag_payload.cpp
 * @brief Checks that a payload reaches only the place that names it.
 * @author Mustafa Garip
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/drag_payload.hpp"
#include "ui/widgets.hpp"

namespace
{
    constexpr ui::Rect K_SOURCE{100.0f, 100.0f, 80.0f, 80.0f};
    constexpr ui::Rect K_NAMED{600.0f, 100.0f, 100.0f, 100.0f};
    constexpr ui::Rect K_OTHER{800.0f, 100.0f, 100.0f, 100.0f};

    /// @brief Holds a source of the number 5 and two places, one of which names it.
    class Small_DragPayload : public ::testing::Test
    {
        protected:
            std::optional<int> named_;
            bool other_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::press_area(canvas, "source", K_SOURCE);
                    ui::offer_payload(canvas, "NUMBER", 5);
                    ui::take_payload(canvas, "named", K_NAMED, true, {"NUMBER"},
                                     [this](const ImGuiPayload& payload)
                                     {
                                         named_ = ui::read_payload<int>(&payload, "NUMBER");
                                     });
                    ui::take_payload(canvas, "other", K_OTHER, true, {"WORD"},
                                     [this](const ImGuiPayload&)
                                     {
                                         other_ = true;
                                     });
                }};
    };
} // namespace

TEST_F(Small_DragPayload, TheValueReachesThePlaceThatNamesIt)
{
    screen_.drag(K_SOURCE.centre(), K_NAMED.centre());

    EXPECT_EQ(named_, 5);
}

TEST_F(Small_DragPayload, APlaceThatNamesAnotherPayloadTakesNothing)
{
    screen_.drag(K_SOURCE.centre(), K_OTHER.centre());

    EXPECT_FALSE(named_.has_value());
    EXPECT_FALSE(other_);
}
