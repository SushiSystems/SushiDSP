/**************************************************************************/
/* test_rig_wiring.cpp                                                    */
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
 * @file test_rig_wiring.cpp
 * @brief Checks the edges a chain and its hidden slots are wired with.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>

#include <gtest/gtest.h>

#include "effects_loop_ports.hpp"
#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "rig_wiring.hpp"

namespace
{
    using Slots = std::vector<ui::SlotId>;

    constexpr ui::SlotId K_PEDAL = 1;
    constexpr ui::SlotId K_AMPLIFIER = 2;
    constexpr ui::SlotId K_CABINET = 3;
    constexpr ui::SlotId K_CABINET_BUS = 50;
    constexpr ui::SlotId K_DI_STRIP = 51;
    constexpr ui::SlotId K_AMP_BUS = 52;
    constexpr ui::SlotId K_MASTER = 53;

    /// @brief Names the hidden slots of one room by its number: room 100, 200 and so on.
    RoomSlots room_slots(ui::SlotId base, std::size_t microphones)
    {
        RoomSlots room;
        room.room = base;
        room.listener_strip = base + 1;
        room.bus = base + 2;
        room.room_sum = base + 3;
        room.room_strip = base + 4;
        for (std::size_t index = 0; index < microphones; ++index)
        {
            const auto first = static_cast<ui::SlotId>(base + 10 + 2 * index);
            room.microphones.push_back({first, first + 1});
        }
        return room;
    }

    /// @brief Names every hidden slot of a rig, with a strip for each cabinet lane.
    HiddenSlots hidden_slots(std::size_t rooms, std::size_t microphones)
    {
        HiddenSlots hidden;
        hidden.cabinet_strips = {ui::SlotId{40}, ui::SlotId{41}, ui::SlotId{42}};
        hidden.cabinet_bus = K_CABINET_BUS;
        hidden.di_strip = K_DI_STRIP;
        hidden.amp_bus = K_AMP_BUS;
        hidden.master_strip = K_MASTER;
        for (std::size_t room = 0; room < rooms; ++room)
        {
            hidden.rooms.push_back(
                room_slots(static_cast<ui::SlotId>(100 * (room + 1)), microphones));
        }
        return hidden;
    }

    /// @brief Builds a pedal, an amplifier and a cabinet on one path.
    RigTopology single_path()
    {
        return RigTopology::from_linear_order({{K_PEDAL, GearKind::Pedal},
                                               {K_AMPLIFIER, GearKind::Amplifier},
                                               {K_CABINET, GearKind::Cabinet}});
    }

    /// @brief Reports whether a wiring holds an edge.
    bool has_edge(const RigWiring& wiring, ui::SlotId from, ui::SlotId to, std::uint32_t port = 0,
                  std::uint32_t to_port = 0)
    {
        return std::any_of(wiring.edges.begin(), wiring.edges.end(),
                           [&](const RigEdge& edge)
                           {
                               return edge.from == from && edge.to == to &&
                                      edge.from_port == port && edge.to_port == to_port;
                           });
    }

    /// @brief Reports whether a slot reads an input channel.
    bool reads(const RigWiring& wiring, ui::SlotId slot, std::uint32_t channel)
    {
        return std::any_of(wiring.inputs.begin(), wiring.inputs.end(),
                           [&](const RigInput& input)
                           {
                               return input.slot == slot && input.channel == channel;
                           });
    }
} // namespace

TEST(Small_RigWiring, ASinglePathRunsFromTheInputToTheCabinetStrip)
{
    const RigWiring wiring = wire_rig(single_path(), hidden_slots(1, 0), {});

    EXPECT_TRUE(reads(wiring, K_PEDAL, 0));
    EXPECT_TRUE(has_edge(wiring, K_PEDAL, K_AMPLIFIER));
    EXPECT_TRUE(has_edge(wiring, K_AMPLIFIER, K_CABINET));
    EXPECT_TRUE(has_edge(wiring, K_CABINET, 40));
    EXPECT_TRUE(has_edge(wiring, 40, K_CABINET_BUS));
}

TEST(Small_RigWiring, LoopEffectsRunFromTheAmplifiersSendToItsReturn)
{
    RigTopology topology = single_path();
    ASSERT_TRUE(topology.insert({StageKind::Loop, 0}, 0, 8));
    ASSERT_TRUE(topology.insert({StageKind::Loop, 0}, 1, 9));

    const RigWiring wiring = wire_rig(topology, hidden_slots(1, 0), {});

    EXPECT_TRUE(has_edge(wiring, K_AMPLIFIER, 8, K_LOOP_SEND_PORT));
    EXPECT_TRUE(has_edge(wiring, 8, 9));
    EXPECT_TRUE(has_edge(wiring, 9, K_AMPLIFIER, 0, K_LOOP_RETURN_PORT));
    EXPECT_TRUE(has_edge(wiring, K_AMPLIFIER, K_CABINET));
}

TEST(Small_RigWiring, LoopEffectsOfAPathWithNoAmplifierRunInLine)
{
    RigTopology topology = RigTopology::from_linear_order(
        {{K_PEDAL, GearKind::Pedal}, {K_CABINET, GearKind::Cabinet}});
    ASSERT_TRUE(topology.insert({StageKind::Loop, 0}, 0, 8));

    const RigWiring wiring = wire_rig(topology, hidden_slots(1, 0), {});

    EXPECT_TRUE(has_edge(wiring, K_PEDAL, 8));
    EXPECT_TRUE(has_edge(wiring, 8, K_CABINET));
}

TEST(Small_RigWiring, ACabinetAlsoFeedsTheRoomItStandsIn)
{
    const RigWiring wiring = wire_rig(single_path(), hidden_slots(1, 0), {});

    EXPECT_TRUE(has_edge(wiring, K_CABINET, 100));
}

TEST(Small_RigWiring, TheDirectPathReadsTheInputBeforeAnyEffect)
{
    const RigWiring wiring = wire_rig(single_path(), hidden_slots(1, 0), {});

    EXPECT_TRUE(reads(wiring, K_DI_STRIP, 0));
    EXPECT_TRUE(has_edge(wiring, K_DI_STRIP, K_AMP_BUS));
}

TEST(Small_RigWiring, TheDirectPathCanLeaveAfterTheEffects)
{
    RigTopology topology = single_path();
    topology.set_di_tap(DiTap::Effects);

    const RigWiring wiring = wire_rig(topology, hidden_slots(1, 0), {});

    EXPECT_TRUE(has_edge(wiring, K_PEDAL, K_DI_STRIP));
    EXPECT_FALSE(reads(wiring, K_DI_STRIP, 0));
}

TEST(Small_RigWiring, MasterEffectsStandBetweenTheMixerAndTheMasterStrip)
{
    RigTopology topology = single_path();
    ASSERT_TRUE(topology.insert({StageKind::Master, 0}, 0, 7));

    const RigWiring wiring = wire_rig(topology, hidden_slots(1, 0), {});

    EXPECT_TRUE(has_edge(wiring, K_AMP_BUS, 7));
    EXPECT_TRUE(has_edge(wiring, 7, K_MASTER));
    EXPECT_FALSE(has_edge(wiring, K_AMP_BUS, K_MASTER));
}

TEST(Small_RigWiring, ParallelPathsReadAnInputChannelEach)
{
    RigTopology topology = single_path();
    topology.set_chain_type(ChainType::Parallel);
    ASSERT_TRUE(topology.insert({StageKind::Amplifier, 1}, 0, 12));

    const RigWiring wiring = wire_rig(topology, hidden_slots(1, 0), {});

    EXPECT_TRUE(reads(wiring, K_PEDAL, 0));
    EXPECT_TRUE(reads(wiring, 12, 1));
}

TEST(Small_RigWiring, ASplitFeedsEveryPathFromTheSharedEffects)
{
    RigTopology topology = single_path();
    topology.set_chain_type(ChainType::TwoWay);
    ASSERT_TRUE(topology.insert({StageKind::Shared, 0}, 0, 20));
    ASSERT_TRUE(topology.insert({StageKind::Amplifier, 1}, 0, 12));

    const RigWiring wiring = wire_rig(topology, hidden_slots(1, 0), {});

    EXPECT_TRUE(has_edge(wiring, 20, K_PEDAL));
    EXPECT_TRUE(has_edge(wiring, 20, 12));
}

TEST(Small_RigWiring, AnIsolatedCabinetFeedsOnlyItsOwnRoom)
{
    RigTopology topology = single_path();
    ASSERT_TRUE(topology.insert({StageKind::Cabinet, 1}, 0, 5));
    ASSERT_TRUE(topology.set_cabinet_room(1, 1));

    const RigWiring wiring = wire_rig(topology, hidden_slots(2, 0), {});

    EXPECT_TRUE(has_edge(wiring, K_CABINET, 100));
    EXPECT_TRUE(has_edge(wiring, 5, 200));
    EXPECT_FALSE(has_edge(wiring, 5, 100));
    EXPECT_FALSE(has_edge(wiring, K_CABINET, 200));
}

TEST(Small_RigWiring, AMicrophoneRunsFromItsRoomPortThroughItsStripToTheRoomBus)
{
    const RigWiring wiring = wire_rig(single_path(), hidden_slots(1, 1), {});

    EXPECT_TRUE(has_edge(wiring, 100, 110, 1));
    EXPECT_TRUE(has_edge(wiring, 110, 111));
    EXPECT_TRUE(has_edge(wiring, 111, 102));
    EXPECT_TRUE(has_edge(wiring, 102, K_AMP_BUS));
}

TEST(Small_RigWiring, AFarMicrophoneRunsThroughTheRoomsStrip)
{
    const RigWiring wiring = wire_rig(single_path(), hidden_slots(1, 2), {112});

    EXPECT_TRUE(has_edge(wiring, 113, 103));
    EXPECT_TRUE(has_edge(wiring, 103, 104));
    EXPECT_TRUE(has_edge(wiring, 104, 102));
    EXPECT_EQ(wiring.bus_feeders[0], (Slots{111, 104}));
    EXPECT_EQ(wiring.room_sum_feeders[0], (Slots{113}));
}

TEST(Small_RigWiring, TheAmpBusIsFedByTheCabinetsThenEachRoomThenTheDirectPath)
{
    const RigWiring wiring = wire_rig(single_path(), hidden_slots(2, 1), {});

    EXPECT_EQ(wiring.amp_bus_feeders, (Slots{K_CABINET_BUS, 102, 101, 202, 201, K_DI_STRIP}));
}
