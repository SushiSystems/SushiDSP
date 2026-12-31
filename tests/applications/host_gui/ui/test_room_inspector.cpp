/**************************************************************************/
/* test_room_inspector.cpp                                                */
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
 * @file test_room_inspector.cpp
 * @brief Checks that the pane edits the room and the selected item by number.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/room_inspector.hpp"
#include "ui/scene_solids.hpp"
#include "ui/studio_edits.hpp"

namespace
{
    /// @brief Holds the pane over the starter rig's room.
    class Small_RoomInspector : public TestSupport::EditedRig
    {
        protected:
            ui::StudioSelection selection_;
            ui::RoomInspector inspector_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    ImGui::BeginChild("pane", ImVec2(300.0f, 880.0f));
                    inspector_.draw({rooms_, rig_}, 0, selection_.item);
                    ImGui::EndChild();
                }};
    };
} // namespace

TEST_F(Small_RoomInspector, ADraggedLengthResizesTheRoom)
{
    const double before = rooms_.room(0).shell().dimensions.x;
    const ui::Vec2 label = screen_.place_of("Length");

    screen_.drag({label.x + 150.0f, label.y}, {label.x + 200.0f, label.y});

    EXPECT_GT(rooms_.room(0).shell().dimensions.x, before);
}

TEST_F(Small_RoomInspector, AChosenPatternReachesTheMicrophoneAndItsSlot)
{
    ui::add_microphone(rooms_, selection_);
    screen_.show();
    const auto microphone = static_cast<SlotId>(selection_.item->id);
    const ui::Vec2 label = screen_.place_of("Pattern");
    screen_.click(ui::Vec2{label.x + 150.0f, label.y});

    screen_.click("Figure eight");

    EXPECT_EQ(rig_.get_parameter(microphone, "pattern"), 3.0f);
    EXPECT_EQ(rooms_.room(0).find_microphone(microphone)->pattern,
              SushiDSP::PolarPattern::FigureEight);
}

TEST_F(Small_RoomInspector, FurnitureIsTakenOutOfTheRoomAndOfTheSelection)
{
    const std::uint32_t before = rooms_.room(0).shell().furnishing_count;
    ui::add_furniture(rooms_, selection_, static_cast<SushiDSP::room::FurnitureId>(0));
    screen_.show();

    screen_.click("Take it out of the room");

    EXPECT_EQ(rooms_.room(0).shell().furnishing_count, before);
    EXPECT_FALSE(selection_.item.has_value());
}

TEST_F(Small_RoomInspector, AnItemThatIsGoneIsNoLongerSelected)
{
    selection_.item = ui::SceneItem{ui::SceneItemKind::Microphone, 4242, {}, 0.0};

    screen_.show();

    EXPECT_FALSE(selection_.item.has_value());
}

TEST_F(Small_RoomInspector, ADistanceUnderZeroPutsTheMicrophoneBehindTheCabinet)
{
    ui::add_microphone(rooms_, selection_);
    screen_.show();
    const ui::Vec2 label = screen_.place_of("Distance");

    screen_.drag({label.x + 150.0f, label.y}, {label.x - 850.0f, label.y});

    const SushiDSP::Room::Arrangement room = rooms_.room(0);
    const std::optional<ui::MicrophoneAim> aim =
        ui::nearest_cone(room, room.find_microphone(selection_.item->id)->pose.position);
    ASSERT_TRUE(aim.has_value());
    EXPECT_LT(aim->in_front_m, -room.sources().at(aim->source).cabinet.depth_m);
}
