/**************************************************************************/
/* test_room_preset.cpp                                                   */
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
 * @file test_room_preset.cpp
 * @brief Checks that every shipped room can be rendered and rings as a room of its kind does.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/eyring_decay.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

namespace
{
    using SushiDSP::room::EyringDecay;
    using SushiDSP::room::K_ROOM_KIND_COUNT;
    using SushiDSP::room::room_preset;
    using SushiDSP::room::RoomKind;
    using SushiDSP::room::RoomScene;

    /// @brief Names the 500 Hz octave band's index.
    constexpr std::size_t K_BAND_500_HZ = 2;

    /// @brief Returns a shipped room's reverberation time at 500 Hz, in seconds.
    double decay_of(RoomKind kind)
    {
        return EyringDecay::rt60_seconds(room_preset(kind).scene())[K_BAND_500_HZ];
    }

    /// @brief Lists every shipped room.
    std::vector<RoomKind> every_room()
    {
        std::vector<RoomKind> rooms;
        for (std::size_t index = 0; index < K_ROOM_KIND_COUNT; ++index)
        {
            rooms.push_back(static_cast<RoomKind>(index));
        }
        return rooms;
    }

    /// @brief Names a case after its room, letters only.
    std::string room_name(const ::testing::TestParamInfo<RoomKind>& info)
    {
        std::string name = room_preset(info.param).name;
        name.erase(std::remove_if(name.begin(), name.end(),
                                  [](unsigned char letter)
                                  {
                                      return std::isalnum(letter) == 0;
                                  }),
                   name.end());
        return name;
    }

    class Small_RoomPreset : public ::testing::TestWithParam<RoomKind>
    {
    };
} // namespace

TEST_P(Small_RoomPreset, AShippedRoomIsValid)
{
    std::string reason;
    EXPECT_TRUE(room_preset(GetParam()).scene().is_valid(reason)) << reason;
}

TEST_P(Small_RoomPreset, AShippedRoomIsRecognisedByItsShell)
{
    RoomScene scene = room_preset(GetParam()).scene();
    scene.source_position.x += 0.1;
    scene.listener_yaw_rad = 0.3;

    RoomKind found{};
    ASSERT_TRUE(SushiDSP::room::room_kind_of(scene, found));

    EXPECT_EQ(found, GetParam());
}

INSTANTIATE_TEST_SUITE_P(Rooms, Small_RoomPreset, ::testing::ValuesIn(every_room()), room_name);

TEST(Small_RoomPresets, AnEditedRoomIsNoShippedOne)
{
    RoomScene scene = room_preset(RoomKind::Garage).scene();
    scene.dimensions.x += 0.5;

    RoomKind found{};
    EXPECT_FALSE(SushiDSP::room::room_kind_of(scene, found));
}

// Occupied symphony halls ring for 1.6 to 2.2 s at mid frequencies. See the module's README.
TEST(Small_RoomPresets, TheConcertHallRingsAsAnOccupiedHallDoes)
{
    EXPECT_GT(decay_of(RoomKind::ConcertHall), 1.6);
    EXPECT_LT(decay_of(RoomKind::ConcertHall), 2.2);
}

TEST(Small_RoomPresets, HardRoomsRingLongerThanDampedOnesOfTheirSize)
{
    EXPECT_GT(decay_of(RoomKind::Garage), decay_of(RoomKind::RehearsalRoom));
    EXPECT_GT(decay_of(RoomKind::Garage), decay_of(RoomKind::Studio));
    EXPECT_GT(decay_of(RoomKind::Bathroom), decay_of(RoomKind::Studio));
}

namespace
{
    /// @brief Holds a garage with two cabinets and a microphone in front of the second.
    class Small_MoveIntoRoom : public ::testing::Test
    {
        protected:
            Small_MoveIntoRoom()
            {
                room_.set_shell(room_preset(RoomKind::Garage).scene());
                std::string reason;
                room_.add_source({1, {{0.5, 1.2, 0.5}, 0.0}}, reason);
                room_.add_source({2, {{0.5, 2.4, 0.5}, 0.0}}, reason);
                SushiDSP::Room::MicrophonePlacement microphone;
                microphone.id = 3;
                microphone.pose = {{0.8, 2.4, 0.5}, 0.0};
                room_.add_microphone(microphone, reason);
            }

            SushiDSP::Room::Arrangement room_;
    };
} // namespace

TEST_F(Small_MoveIntoRoom, TheFirstCabinetAndTheListenerTakeTheNewRoomsPlaces)
{
    const RoomScene hall = room_preset(RoomKind::ConcertHall).scene();

    SushiDSP::Room::move_into(room_, hall);

    EXPECT_EQ(room_.find_source(1)->pose.position.x, hall.source_position.x);
    EXPECT_EQ(room_.listener().position.x, hall.listener_position.x);
    EXPECT_EQ(room_.shell().dimensions.x, hall.dimensions.x);
}

TEST_F(Small_MoveIntoRoom, AMicrophoneStaysInFrontOfItsOwnCabinet)
{
    SushiDSP::Room::move_into(room_, room_preset(RoomKind::ConcertHall).scene());

    const SushiDSP::room::Vec3 cabinet = room_.find_source(2)->pose.position;
    const SushiDSP::room::Vec3 microphone = room_.find_microphone(3)->pose.position;
    EXPECT_NEAR(microphone.x - cabinet.x, 0.3, 1.0e-9);
    EXPECT_NEAR(microphone.y - cabinet.y, 0.0, 1.0e-9);
}

TEST_F(Small_MoveIntoRoom, EverythingStandsInsideASmallerRoom)
{
    SushiDSP::Room::move_into(room_, room_preset(RoomKind::Bathroom).scene());

    std::string reason;
    EXPECT_TRUE(room_.is_valid(reason)) << reason;
}
