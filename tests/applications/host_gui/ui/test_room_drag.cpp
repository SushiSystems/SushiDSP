/**************************************************************************/
/* test_room_drag.cpp                                                     */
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
 * @file test_room_drag.cpp
 * @brief Checks the drag that carries a microphone or a furnishing to a room.
 * @author Mustafa Garip
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/room_drag.hpp"
#include "ui/widgets.hpp"

namespace
{
    using SushiDSP::room::FurnitureId;
    using SushiDSP::room::MicrophoneKind;

    constexpr ui::Rect K_MICROPHONE{100.0f, 100.0f, 80.0f, 80.0f};
    constexpr ui::Rect K_FURNISHING{100.0f, 300.0f, 80.0f, 80.0f};
    constexpr ui::Rect K_TARGET{600.0f, 100.0f, 200.0f, 200.0f};

    /// @brief Holds an entry of each kind and a place that takes them.
    class Small_RoomDrag : public ::testing::Test
    {
        protected:
            std::optional<ui::RoomLoad> dropped_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::press_area(canvas, "microphone", K_MICROPHONE);
                    ui::offer_microphone(canvas, MicrophoneKind::Dm421);
                    ui::press_area(canvas, "furnishing", K_FURNISHING);
                    ui::offer_furniture(canvas, FurnitureId::Desk);
                    if (const std::optional<ui::RoomLoad> drop =
                            ui::take_room_load(canvas, "target", K_TARGET, true))
                    {
                        dropped_ = drop;
                    }
                }};
    };
} // namespace

TEST_F(Small_RoomDrag, AMicrophoneIsCarriedAsItsKind)
{
    screen_.drag(K_MICROPHONE.centre(), K_TARGET.centre());

    ASSERT_TRUE(dropped_.has_value());
    EXPECT_EQ(*dropped_, ui::RoomLoad{MicrophoneKind::Dm421});
}

TEST_F(Small_RoomDrag, AFurnishingIsCarriedAsItsKind)
{
    screen_.drag(K_FURNISHING.centre(), K_TARGET.centre());

    ASSERT_TRUE(dropped_.has_value());
    EXPECT_EQ(*dropped_, ui::RoomLoad{FurnitureId::Desk});
}
