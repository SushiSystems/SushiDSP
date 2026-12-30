/**************************************************************************/
/* test_room_list.cpp                                                     */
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
 * @file test_room_list.cpp
 * @brief Tests the list of the rooms a cabinet can stand in.
 * @author Mustafa Garip
 */

#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/room_list.hpp"

namespace
{
    using SushiDSP::room::RoomKind;

    /// @brief Holds the list with one saved room and what was chosen in it.
    class Small_RoomList : public ::testing::Test
    {
        protected:
            /// @brief Draws the list and keeps what was chosen.
            void draw(const ui::Canvas& canvas)
            {
                const ui::RoomChoice choice =
                    list_.draw(canvas, {0.0f, 0.0f, 300.0f, 880.0f}, {}, saved_);
                shipped_ = choice.shipped.has_value() ? choice.shipped : shipped_;
                chosen_ = choice.saved.has_value() ? choice.saved : chosen_;
                removed_ = choice.removed.has_value() ? choice.removed : removed_;
            }

            /// @brief Returns the cross over the picture of the saved room.
            ui::Vec2 cross() const
            {
                const ui::Vec2 name = screen_.place_of("Attic");
                return {name.x + 55.0f, name.y - 81.0f};
            }

            std::vector<SavedRoom> saved_{
                {"rooms/Attic.sdroom", "Attic",
                 SushiDSP::Room::Arrangement::from_scene(
                     SushiDSP::room::room_preset(RoomKind::Garage).scene())}};
            ui::RoomList list_;
            std::optional<RoomKind> shipped_;
            std::optional<std::string> chosen_;
            std::optional<std::string> removed_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    draw(canvas);
                                                }};
    };
} // namespace

TEST_F(Small_RoomList, AClickChoosesAShippedRoom)
{
    screen_.click("Bathroom");

    EXPECT_EQ(shipped_, RoomKind::Bathroom);
    EXPECT_FALSE(chosen_.has_value());
}

TEST_F(Small_RoomList, AClickChoosesASavedRoom)
{
    screen_.click("Attic");

    EXPECT_EQ(chosen_, "rooms/Attic.sdroom");
    EXPECT_FALSE(shipped_.has_value());
}

TEST_F(Small_RoomList, TheCrossAsksBeforeItDeletesTheRoom)
{
    const ui::Vec2 at = cross();

    screen_.click(at);
    const bool asked = screen_.shows("Delete it?");
    const bool kept = !removed_.has_value();
    screen_.click(at);

    EXPECT_TRUE(asked);
    EXPECT_TRUE(kept);
    EXPECT_EQ(removed_, "rooms/Attic.sdroom");
    EXPECT_FALSE(chosen_.has_value());
}
