/**************************************************************************/
/* test_studio_edits.cpp                                                  */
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
 * @file test_studio_edits.cpp
 * @brief Checks what each button of the studio changes in the rooms and the selection.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>
#include <optional>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "ui/scene_solids.hpp"
#include "ui/studio_edits.hpp"

namespace
{
    using SushiDSP::room::FurnitureId;
    using SushiDSP::room::MicrophoneKind;
    using SushiDSP::room::RoomKind;

    /// @brief Holds the starter rig's one room and nothing selected in it.
    class Small_StudioEdits : public TestSupport::EditedRig
    {
        protected:
            ui::StudioSelection selection_;
    };
} // namespace

TEST_F(Small_StudioEdits, ANewMicrophoneIsTheSelectedOne)
{
    ui::add_microphone(rooms_, selection_);

    ASSERT_TRUE(selection_.item.has_value());
    EXPECT_EQ(selection_.item->kind, ui::SceneItemKind::Microphone);
    EXPECT_NE(rooms_.room(0).find_microphone(selection_.item->id), nullptr);
}

TEST_F(Small_StudioEdits, AChosenMicrophoneTakesTheSelectedOnesPlace)
{
    ui::add_microphone(rooms_, selection_);

    ui::choose_microphone(rooms_, selection_, MicrophoneKind::Ribbon4083);

    EXPECT_EQ(ui::selected_microphone_kind(rooms_, selection_), MicrophoneKind::Ribbon4083);
}

TEST_F(Small_StudioEdits, AnotherRoomKeepsTheCabinetsAndTheMicrophones)
{
    const std::size_t cabinets = rooms_.room(0).sources().size();
    const std::size_t microphones = rooms_.room(0).microphones().size();

    ui::move_into(rooms_, selection_, SushiDSP::room::room_preset(RoomKind::Garage).scene());

    EXPECT_EQ(ui::selected_room_kind(rooms_, selection_), RoomKind::Garage);
    EXPECT_EQ(rooms_.room(0).sources().size(), cabinets);
    EXPECT_EQ(rooms_.room(0).microphones().size(), microphones);
}

TEST_F(Small_StudioEdits, NewFurnitureStandsInTheMiddleOfTheRoomAndIsSelected)
{
    ui::add_furniture(rooms_, selection_, static_cast<FurnitureId>(0));

    ASSERT_TRUE(selection_.item.has_value());
    EXPECT_EQ(selection_.item->kind, ui::SceneItemKind::Furnishing);
    const SushiDSP::room::RoomScene shell = rooms_.room(0).shell();
    EXPECT_DOUBLE_EQ(shell.furnishings[selection_.item->id].x_m, 0.5 * shell.dimensions.x);
}

TEST_F(Small_StudioEdits, AMicrophonePutOnACabinetStandsBeforeItsBaffleAndFacesIt)
{
    const SushiDSP::Room::Arrangement before = rooms_.room(0);
    const SushiDSP::Room::SourcePlacement& cabinet = before.sources().at(0);
    const ui::Point3 on_it{cabinet.pose.position.x, cabinet.pose.position.y,
                           cabinet.pose.position.z};

    ui::put_microphone(rooms_, selection_, MicrophoneKind::Dm421, on_it);

    ASSERT_TRUE(selection_.item.has_value());
    const SushiDSP::Room::Arrangement after = rooms_.room(0);
    const SushiDSP::Room::Pose pose = after.find_microphone(selection_.item->id)->pose;
    const std::optional<ui::MicrophoneAim> aim = ui::nearest_cone(after, pose.position);
    ASSERT_TRUE(aim.has_value());
    EXPECT_GT(aim->in_front_m, 0.0);
    EXPECT_NEAR(std::cos(pose.yaw_rad - cabinet.pose.yaw_rad), -1.0, 1.0e-6);
}

TEST_F(Small_StudioEdits, AMicrophonePutBehindACabinetStaysThereAndFacesIt)
{
    const SushiDSP::Room::SourcePlacement cabinet = rooms_.room(0).sources().at(0);
    const double back = cabinet.cabinet.depth_m + 0.05;
    const ui::Point3 behind{cabinet.pose.position.x - back * std::cos(cabinet.pose.yaw_rad),
                            cabinet.pose.position.y - back * std::sin(cabinet.pose.yaw_rad),
                            cabinet.pose.position.z};

    ui::put_microphone(rooms_, selection_, MicrophoneKind::Dm421, behind);

    ASSERT_TRUE(selection_.item.has_value());
    const SushiDSP::Room::Arrangement after = rooms_.room(0);
    const std::optional<ui::MicrophoneAim> aim =
        ui::nearest_cone(after, after.find_microphone(selection_.item->id)->pose.position);
    ASSERT_TRUE(aim.has_value());
    EXPECT_LT(aim->in_front_m, 0.0);
}

TEST_F(Small_StudioEdits, AChangedShellIsNoShippedRoom)
{
    SushiDSP::Room::Arrangement room = rooms_.room(0);
    SushiDSP::room::RoomScene shell = room.shell();
    shell.dimensions.x += 0.5;
    room.set_shell(shell);
    rooms_.arrange_room(0, room);

    EXPECT_FALSE(ui::selected_room_kind(rooms_, selection_).has_value());
}
