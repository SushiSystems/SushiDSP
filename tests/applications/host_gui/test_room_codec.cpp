/**************************************************************************/
/* test_room_codec.cpp                                                    */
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
 * @file test_room_codec.cpp
 * @brief Checks that a room survives being written and read under other slot numbers.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>
#include <string>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "room_codec.hpp"

namespace
{
    using SushiDSP::room::CabinetKind;
    using SushiDSP::room::MicrophoneKind;

    /// @brief Builds a room with cabinet 7 and microphone 9 in it.
    SushiDSP::Room::Arrangement furnished_room()
    {
        SushiDSP::Room::Arrangement room;
        std::string refusal;
        room.add_source({7,
                         {{1.0, 1.25, 0.5}, 0.25},
                         SushiDSP::room::cabinet_preset(CabinetKind::TwoByTwelve).geometry},
                        refusal);
        SushiDSP::Room::MicrophonePlacement microphone;
        microphone.id = 9;
        microphone.pose = {{1.5, 1.25, 0.5}, 3.0};
        microphone.kind = MicrophoneKind::Ms57;
        room.add_microphone(microphone, refusal);
        return room;
    }
} // namespace

TEST(Small_RoomCodec, ACabinetAndAMicrophoneTakeTheSlotsTheirNodesAreBuiltAs)
{
    const nlohmann::json written = arrangement_to_json(furnished_room(), {{7, 70}, {9, 90}});

    const SushiDSP::Room::Arrangement back =
        arrangement_from_json(written, {{70, 107}, {90, 109}});

    ASSERT_NE(back.find_source(107), nullptr);
    EXPECT_EQ(back.find_source(107)->pose.position.y, 1.25);
    ASSERT_NE(back.find_microphone(109), nullptr);
    EXPECT_EQ(back.find_microphone(109)->kind, MicrophoneKind::Ms57);
}

TEST(Small_RoomCodec, ARowWithoutANodeKeepsItsIdentity)
{
    const nlohmann::json written = arrangement_to_json(furnished_room(), {});

    const SushiDSP::Room::Arrangement back = arrangement_from_json(written, {});

    EXPECT_NE(back.find_source(7), nullptr);
    EXPECT_NE(back.find_microphone(9), nullptr);
}

TEST(Small_RoomCodec, AShippedCabinetIsWrittenByItsKey)
{
    const nlohmann::json written = arrangement_to_json(furnished_room(), {});

    EXPECT_EQ(written.at("sources").at(0).at("cabinet"),
              SushiDSP::room::cabinet_preset(CabinetKind::TwoByTwelve).key);
}

TEST(Small_RoomCodec, AFieldThatIsLeftOutKeepsTheStarterRooms)
{
    const SushiDSP::room::RoomScene scene = room_scene_from_json(nlohmann::json::object());

    const SushiDSP::Room::Arrangement starter;
    EXPECT_EQ(scene.dimensions.x, starter.shell().dimensions.x);
}

TEST(Small_RoomCodec, ARoomThatNamesNoFurnitureHoldsNone)
{
    EXPECT_EQ(room_scene_from_json(nlohmann::json::object()).furnishing_count, 0u);
}

TEST(Small_RoomCodec, AMicrophonePatternNoOneKnowsIsRefused)
{
    nlohmann::json written = arrangement_to_json(furnished_room(), {});
    written["microphones"][0]["pattern"] = "square";

    EXPECT_THROW(arrangement_from_json(written, {}), std::runtime_error);
}

TEST(Small_RoomCodec, ABoxOfItsOwnMeasuresReadsBackAsItWasWritten)
{
    SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET2X12;
    box.height_m = 0.625;
    box.back_opening = 0.5;
    SushiDSP::Room::Arrangement room = furnished_room();
    room.set_source_cabinet(7, box);

    const SushiDSP::Room::Arrangement back =
        arrangement_from_json(arrangement_to_json(room, {}), {});

    ASSERT_NE(back.find_source(7), nullptr);
    EXPECT_TRUE(same_geometry(back.find_source(7)->cabinet, box));
}

TEST(Small_RoomCodec, ABoxNoCabinetCanHaveIsRefused)
{
    SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET2X12;
    box.height_m = 0.625;
    SushiDSP::Room::Arrangement room = furnished_room();
    room.set_source_cabinet(7, box);
    nlohmann::json written = arrangement_to_json(room, {});
    written["sources"][0]["box"]["columns"] = 40;

    EXPECT_THROW(arrangement_from_json(written, {}), std::runtime_error);
}
