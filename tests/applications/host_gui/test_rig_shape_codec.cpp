/**************************************************************************/
/* test_rig_shape_codec.cpp                                               */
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
 * @file test_rig_shape_codec.cpp
 * @brief Checks that a rig's shape survives its preset form and that older presets are read.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/log_capture/log_capture.hpp>

#include "gear_kind.hpp"
#include "rig_shape.hpp"
#include "rig_shape_codec.hpp"
#include "rig_topology.hpp"

namespace
{
    using Slots = std::vector<ui::SlotId>;

    /// @brief Builds a shape of two isolated cabinets, one microphone and a master effect.
    RigShape two_room_shape()
    {
        RigShape shape;
        shape.topology = RigTopology::from_linear_order(
            {{1, GearKind::Pedal}, {2, GearKind::Amplifier}, {3, GearKind::Cabinet}});
        shape.topology.insert({StageKind::Cabinet, 1}, 0, 5);
        shape.topology.insert({StageKind::Master, 0}, 0, 6);
        shape.topology.set_cabinet_room(1, 1);
        shape.topology.set_di_tap(DiTap::Effects);
        shape.hidden.cabinet_strips = {ui::SlotId{40}, ui::SlotId{41}, std::nullopt};
        shape.hidden.cabinet_bus = 50;
        shape.hidden.amp_bus = 52;
        shape.hidden.master_strip = 53;
        RoomSlots first;
        first.room = 100;
        first.listener_strip = 101;
        first.bus = 102;
        first.microphones = {{110, 111}};
        RoomSlots second;
        second.room = 200;
        second.listener_strip = 201;
        shape.hidden.rooms = {first, second};
        return shape;
    }

    /// @brief Maps every slot of the shape to a preset id of its own: the slot plus 1000.
    PresetIdBySlot ids_of(RigShape shape)
    {
        PresetIdBySlot ids;
        for (const ui::SlotId slot : shape.topology.active_slots())
        {
            ids[slot] = slot + 1000;
        }
        shape.hidden.for_each_slot(
            [&ids](ui::SlotId& slot)
            {
                ids[slot] = slot + 1000;
            });
        return ids;
    }

    /// @brief Maps the preset ids of ids_of() to slots 500 above the ones they were written from.
    SlotByPresetId slots_of(const PresetIdBySlot& ids)
    {
        SlotByPresetId slots;
        for (const auto& [slot, id] : ids)
        {
            slots[static_cast<int>(id)] = slot + 500;
        }
        return slots;
    }

    /// @brief Names every slot an effect; a format 3 preset never asks.
    GearKind any_effect(ui::SlotId)
    {
        return GearKind::Pedal;
    }

    /// @brief Writes a shape and reads it back under other slots.
    RigShape round_trip(const RigShape& shape)
    {
        const PresetIdBySlot ids = ids_of(shape);
        return rig_shape_from_json(rig_shape_to_json(shape, ids), 3, slots_of(ids), any_effect);
    }
} // namespace

TEST(Small_RigShapeCodec, AShapeKeepsItsStages)
{
    const RigShape read = round_trip(two_room_shape());

    EXPECT_EQ(read.topology.chain_type(), ChainType::Single);
    EXPECT_EQ(read.topology.stage({StageKind::Preamp, 0}), (Slots{501}));
    EXPECT_EQ(read.topology.stage({StageKind::Amplifier, 0}), (Slots{502}));
    EXPECT_EQ(read.topology.stage({StageKind::Cabinet, 1}), (Slots{505}));
    EXPECT_EQ(read.topology.stage({StageKind::Master, 0}), (Slots{506}));
}

TEST(Small_RigShapeCodec, AShapeKeepsTheRoomOfEveryCabinet)
{
    const RigShape read = round_trip(two_room_shape());

    EXPECT_EQ(read.topology.cabinet_room(0), 0u);
    EXPECT_EQ(read.topology.cabinet_room(1), 1u);
    ASSERT_EQ(read.hidden.rooms.size(), 2u);
    EXPECT_EQ(read.hidden.rooms[1].room, ui::SlotId{700});
}

TEST(Small_RigShapeCodec, AShapeKeepsItsMicrophonesAndStrips)
{
    const RigShape read = round_trip(two_room_shape());

    ASSERT_EQ(read.hidden.rooms[0].microphones.size(), 1u);
    EXPECT_EQ(read.hidden.rooms[0].microphones[0].microphone, 610u);
    EXPECT_EQ(read.hidden.rooms[0].microphones[0].strip, 611u);
    EXPECT_EQ(read.hidden.cabinet_strips[1], ui::SlotId{541});
    EXPECT_EQ(read.hidden.amp_bus, ui::SlotId{552});
}

TEST(Small_RigShapeCodec, AShapeKeepsWhereTheDirectPathLeaves)
{
    EXPECT_EQ(round_trip(two_room_shape()).topology.di_tap(), DiTap::Effects);
}

TEST(Small_RigShapeCodec, GearOfAStageNoWordNamesIsLeftOutAndNotPutAtTheInput)
{
    const PresetIdBySlot ids = ids_of(two_room_shape());
    nlohmann::json json = rig_shape_to_json(two_room_shape(), ids);
    json["stages"] = nlohmann::json::parse(R"([{"stage": "balcony", "lane": 0, "slots": [1001]},
                                               {"stage": "amplifier", "lane": 0, "slots": [1002]}])");

    const RigShape read = rig_shape_from_json(json, 3, slots_of(ids), any_effect);

    EXPECT_EQ(read.topology.active_slots(), (Slots{502}));
}

TEST(Small_RigShapeCodec, ARestingStageNoWordNamesIsLeftOut)
{
    const PresetIdBySlot ids = ids_of(two_room_shape());
    nlohmann::json json = rig_shape_to_json(two_room_shape(), ids);
    json["resting"] = nlohmann::json::parse(R"([{"stage": "balcony", "lane": 0},
                                                {"stage": "preamp", "lane": 1}])");

    const RigShape read = rig_shape_from_json(json, 4, slots_of(ids), any_effect);

    ASSERT_EQ(read.resting.size(), 1u);
    EXPECT_EQ(read.resting[0].address.kind, StageKind::Preamp);
}

TEST(Small_RigShapeCodec, AnUnknownChainTypeIsSaidInTheLogAndReadAsASingleChain)
{
    const PresetIdBySlot ids = ids_of(two_room_shape());
    nlohmann::json json = rig_shape_to_json(two_room_shape(), ids);
    json["chain_type"] = "spiral";
    SushiDSP::LogCapture capture;

    const RigShape read = rig_shape_from_json(json, 3, slots_of(ids), any_effect);

    EXPECT_EQ(read.topology.chain_type(), ChainType::Single);
    ASSERT_EQ(capture.lines().size(), 1u);
    EXPECT_NE(capture.lines()[0].message.find("'spiral'"), std::string::npos);
}

TEST(Small_RigShapeCodec, ASlotThePresetDoesNotHoldIsLeftOut)
{
    const RigShape shape = two_room_shape();
    PresetIdBySlot ids = ids_of(shape);
    ids.erase(6);

    const RigShape read =
        rig_shape_from_json(rig_shape_to_json(shape, ids), 3, slots_of(ids), any_effect);

    EXPECT_TRUE(read.topology.stage({StageKind::Master, 0}).empty());
}
