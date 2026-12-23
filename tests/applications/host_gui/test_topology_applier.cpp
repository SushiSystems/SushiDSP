/**************************************************************************/
/* test_topology_applier.cpp                                              */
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
 * @file test_topology_applier.cpp
 * @brief Checks how a rig is rewired to its chain, and the hidden slots that come with it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/path_rig.hpp"
#include "applications/host_gui/rig_products.hpp"
#include "rig_controller.hpp"
#include "rig_topology.hpp"
#include "topology_applier.hpp"

using TestSupport::count_of;
using TestSupport::has_edge;
using TestSupport::K_AMPLIFIER;
using TestSupport::K_CABINET;
using TestSupport::K_PEDAL;
using TestSupport::PathRig;
using TestSupport::SlotId;
using TestSupport::Slots;
using TestSupport::test_info;
using TestSupport::TwoRoomRig;

namespace
{
    /// @brief Holds the rigs the cases build. The room is its in-memory adapter: a case reads how
    /// the room is wired and filled, never what it renders.
    class Small_TopologyApplier : public TestSupport::RigProductsInMemoryRoom
    {
    };
} // namespace

TEST_F(Small_TopologyApplier, AnEmptyTopologyAppliesToAnEmptyRig)
{
    RigController controller = rig(test_info());
    RigTopology topology;
    TopologyApplier applier;

    EXPECT_NO_THROW(applier.apply(topology, controller));

    EXPECT_TRUE(controller.slot_order().empty());
    EXPECT_TRUE(applier.hidden().rooms.empty());
}

TEST_F(Small_TopologyApplier, APathIsWiredFromItsPedalToTheMasterStrip)
{
    const PathRig built(catalogue());

    const HiddenSlots& hidden = built.applier.hidden();
    EXPECT_TRUE(has_edge(built.rig, built.pedal, built.amplifier));
    EXPECT_TRUE(has_edge(built.rig, built.amplifier, built.cabinet));
    EXPECT_TRUE(has_edge(built.rig, built.cabinet, *hidden.cabinet_strips[0]));
    EXPECT_TRUE(has_edge(built.rig, *hidden.cabinet_strips[0], *hidden.cabinet_bus));
    EXPECT_TRUE(has_edge(built.rig, *hidden.cabinet_bus, *hidden.amp_bus));
    EXPECT_TRUE(has_edge(built.rig, *hidden.amp_bus, *hidden.master_strip));
}

TEST_F(Small_TopologyApplier, ANewRigSoundsAsItsCabinetDoes)
{
    const PathRig built(catalogue());

    const HiddenSlots& hidden = built.applier.hidden();
    EXPECT_FALSE(built.rig.is_switched_off(*hidden.cabinet_bus));
    EXPECT_TRUE(built.rig.is_switched_off(*hidden.rooms[0].listener_strip));
    EXPECT_TRUE(built.rig.is_switched_off(*hidden.di_strip));
}

TEST_F(Small_TopologyApplier, ANewRigComputesNoRoom)
{
    PathRig built(catalogue());

    EXPECT_TRUE(built.rig.nodes_of(*built.applier.hidden().rooms[0].room).empty());
}

TEST_F(Small_TopologyApplier, AListenerSwitchedOnStaysOnWhenTheRigIsRewired)
{
    PathRig built(catalogue());
    const SlotId listener = *built.applier.hidden().rooms[0].listener_strip;
    built.rig.set_switched_off(listener, false);

    built.applier.add_microphone(built.topology, built.rig, 0);

    EXPECT_EQ(built.applier.hidden().rooms[0].listener_strip, listener);
    EXPECT_FALSE(built.rig.is_switched_off(listener));
}

TEST_F(Small_TopologyApplier, TheRoomHoldsTheCabinetUnderItsOwnSlot)
{
    const PathRig built(catalogue());

    ASSERT_EQ(built.room(0).sources().size(), 1u);
    EXPECT_EQ(built.room(0).sources()[0].id, built.cabinet);
}

TEST_F(Small_TopologyApplier, OpeningAPathCopiesTheFirstWithItsSettings)
{
    PathRig built(catalogue());
    built.rig.set_parameter(built.pedal, "drive", 0.8f);

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);

    const Slots& preamp = built.topology.stage({StageKind::Preamp, 1});
    ASSERT_EQ(preamp.size(), 1u);
    EXPECT_EQ(built.rig.descriptor_id(preamp[0]), K_PEDAL);
    EXPECT_FLOAT_EQ(built.rig.get_parameter(preamp[0], "drive"), 0.8f);
    EXPECT_EQ(built.topology.stage({StageKind::Amplifier, 1}).size(), 1u);
    EXPECT_EQ(built.topology.stage({StageKind::Cabinet, 1}).size(), 1u);
}

TEST_F(Small_TopologyApplier, ClosingAPathTakesItsGearOutOfTheGraph)
{
    PathRig built(catalogue());
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::Single);

    EXPECT_EQ(count_of(built.rig, K_AMPLIFIER), 1u);
    EXPECT_EQ(count_of(built.rig, K_CABINET), 1u);
    EXPECT_EQ(built.topology.active_slots(), (Slots{built.pedal, built.amplifier, built.cabinet}));
}

TEST_F(Small_TopologyApplier, ThreePathsStandThreeCabinetsApartInOneRoom)
{
    PathRig built(catalogue());

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::ThreeWay);

    const SushiDSP::Room::Arrangement room = built.room(0);
    ASSERT_EQ(room.sources().size(), 3u);
    EXPECT_NE(room.sources()[0].pose.position.y, room.sources()[1].pose.position.y);
    EXPECT_NE(room.sources()[1].pose.position.y, room.sources()[2].pose.position.y);
}

TEST_F(Small_TopologyApplier, ARefusedEditLeavesTheRigAndTheTopologyAsTheyWere)
{
    PathRig built(catalogue());
    const Slots before = built.rig.slot_order();
    const std::size_t edges = built.rig.edge_records().size();

    // A slot listed twice closes a cycle, which the graph refuses to compile.
    EXPECT_THROW(built.applier.edit(built.topology, built.rig,
                                    [&](RigTopology& edited, RigTransaction&)
                                    {
                                        edited.insert({StageKind::Loop, 0}, 0, built.pedal);
                                    }),
                 std::runtime_error);

    EXPECT_EQ(built.rig.slot_order(), before);
    EXPECT_EQ(built.rig.edge_records().size(), edges);
    EXPECT_TRUE(built.topology.stage({StageKind::Loop, 0}).empty());
}

TEST_F(Small_TopologyApplier, ARefusedEditTakesBackTheGearItAdded)
{
    PathRig built(catalogue());

    EXPECT_THROW(built.applier.edit(built.topology, built.rig,
                                    [&](RigTopology&, RigTransaction& edit)
                                    {
                                        edit.add(K_PEDAL);
                                        throw std::runtime_error("refused");
                                    }),
                 std::runtime_error);

    EXPECT_EQ(count_of(built.rig, K_PEDAL), 1u);
}

TEST_F(Small_TopologyApplier, TheHiddenSlotsGoWithTheLastGear)
{
    PathRig built(catalogue());

    built.applier.edit(built.topology, built.rig,
                       [&](RigTopology& edited, RigTransaction&)
                       {
                           edited.remove(built.pedal);
                           edited.remove(built.amplifier);
                           edited.remove(built.cabinet);
                       });

    EXPECT_TRUE(built.rig.slot_order().empty());
}

TEST_F(Small_TopologyApplier, TwoCabinetsOfOneAmplifierShareItsOutput)
{
    PathRig built(catalogue());

    const SlotId second = built.add_second_cabinet();

    EXPECT_TRUE(has_edge(built.rig, built.amplifier, built.cabinet));
    EXPECT_TRUE(has_edge(built.rig, built.amplifier, second));
    EXPECT_EQ(built.room(0).sources().size(), 2u);
}

TEST_F(Small_TopologyApplier, AnIsolatedCabinetStandsAloneInARoomLikeTheOneItLeft)
{
    const TwoRoomRig built(catalogue());

    ASSERT_EQ(built.applier.hidden().rooms.size(), 2u);
    ASSERT_EQ(built.room(0).sources().size(), 1u);
    ASSERT_EQ(built.room(1).sources().size(), 1u);
    EXPECT_EQ(built.room(0).sources()[0].id, built.cabinet);
    EXPECT_EQ(built.room(1).sources()[0].id, built.second);
    EXPECT_EQ(built.room(1).shell().dimensions.x, built.room(0).shell().dimensions.x);
}

TEST_F(Small_TopologyApplier, AnIsolatedCabinetFeedsOnlyItsOwnRoom)
{
    const TwoRoomRig built(catalogue());

    const HiddenSlots& hidden = built.applier.hidden();
    EXPECT_TRUE(has_edge(built.rig, built.second, *hidden.rooms[1].room));
    EXPECT_FALSE(has_edge(built.rig, built.second, *hidden.rooms[0].room));
    EXPECT_FALSE(has_edge(built.rig, built.cabinet, *hidden.rooms[1].room));
}

TEST_F(Small_TopologyApplier, MovingACabinetBackClosesTheRoomItLeavesEmpty)
{
    TwoRoomRig built(catalogue());

    built.applier.move_cabinet(built.topology, built.rig, 1, 0);

    EXPECT_EQ(built.applier.hidden().rooms.size(), 1u);
    EXPECT_EQ(built.room(0).sources().size(), 2u);
    EXPECT_EQ(count_of(built.rig, "sushidsp.room"), 1u);
}

TEST_F(Small_TopologyApplier, ACabinetTakesTheMicrophoneInFrontOfItAlong)
{
    PathRig built(catalogue());
    built.add_second_cabinet();
    const SlotId microphone = built.applier.add_microphone(built.topology, built.rig, 0);

    // The first cabinet is the one a new microphone stands in front of.
    built.applier.move_cabinet(built.topology, built.rig, 0, 1);

    const std::size_t room = built.topology.cabinet_room(0);
    ASSERT_EQ(built.applier.hidden().rooms[room].microphones.size(), 1u);
    EXPECT_EQ(built.applier.hidden().rooms[room].microphones[0].microphone, microphone);
    EXPECT_NE(built.room(room).find_microphone(microphone), nullptr);
}

TEST_F(Small_TopologyApplier, AMoveIntoARoomThatDoesNotExistIsRefused)
{
    PathRig built(catalogue());

    EXPECT_THROW(built.applier.move_cabinet(built.topology, built.rig, 0, 5), std::runtime_error);

    EXPECT_EQ(built.applier.hidden().rooms.size(), 1u);
}

TEST_F(Small_TopologyApplier, AMicrophoneRunsThroughItsStripIntoItsRoomsBus)
{
    PathRig built(catalogue());

    const SlotId microphone = built.applier.add_microphone(built.topology, built.rig, 0);

    const RoomSlots& room = built.applier.hidden().rooms[0];
    ASSERT_EQ(room.microphones.size(), 1u);
    EXPECT_EQ(room.microphones[0].microphone, microphone);
    EXPECT_TRUE(has_edge(built.rig, *room.room, microphone, 1));
    EXPECT_TRUE(has_edge(built.rig, microphone, room.microphones[0].strip));
    EXPECT_TRUE(has_edge(built.rig, room.microphones[0].strip, *room.bus));
    EXPECT_TRUE(has_edge(built.rig, *room.bus, built.amp_bus()));
}

TEST_F(Small_TopologyApplier, ANewMicrophoneIsHeardAndTheListenerKeepsItsMute)
{
    PathRig built(catalogue());
    built.rig.set_parameter(built.amp_bus(), "mute_1", 1.0f);

    built.applier.add_microphone(built.topology, built.rig, 0);

    // The room's bus takes input 1 and the listener moves to input 2 with its mute.
    EXPECT_FALSE(
        built.rig.is_switched_off(built.applier.hidden().rooms[0].microphones[0].strip));
    EXPECT_FLOAT_EQ(built.rig.get_parameter(built.amp_bus(), "mute_1"), 0.0f);
    EXPECT_FLOAT_EQ(built.rig.get_parameter(built.amp_bus(), "mute_2"), 1.0f);
}

TEST_F(Small_TopologyApplier, OneMicrophoneTooManyIsRefusedAndNamesTheLimit)
{
    PathRig built(catalogue());
    constexpr std::size_t K_LIMIT = SushiDSP::Room::Arrangement::K_MAX_MICROPHONES;
    for (std::size_t added = 0; added < K_LIMIT; ++added)
    {
        built.applier.add_microphone(built.topology, built.rig, 0);
    }
    const Slots before = built.rig.slot_order();

    std::string refusal;
    try
    {
        built.applier.add_microphone(built.topology, built.rig, 0);
    }
    catch (const std::runtime_error& error)
    {
        refusal = error.what();
    }

    EXPECT_NE(refusal.find("at most " + std::to_string(K_LIMIT)), std::string::npos) << refusal;
    EXPECT_EQ(built.rig.slot_order(), before);
}

TEST_F(Small_TopologyApplier, AFarMicrophoneRunsThroughTheRoomsOwnStrip)
{
    PathRig built(catalogue());
    const SlotId microphone = built.applier.add_microphone(built.topology, built.rig, 0);

    built.rig.set_parameter(microphone, "room", 1.0f);
    built.applier.apply(built.topology, built.rig);

    const RoomSlots& room = built.applier.hidden().rooms[0];
    ASSERT_TRUE(room.room_sum.has_value());
    EXPECT_TRUE(has_edge(built.rig, room.microphones[0].strip, *room.room_sum));
    EXPECT_TRUE(has_edge(built.rig, *room.room_sum, *room.room_strip));
    EXPECT_FALSE(has_edge(built.rig, room.microphones[0].strip, *room.bus));
}

TEST_F(Small_TopologyApplier, ARemovedMicrophoneLeavesTheOtherWhereItStood)
{
    PathRig built(catalogue());
    const SlotId first = built.applier.add_microphone(built.topology, built.rig, 0);
    const SlotId second = built.applier.add_microphone(built.topology, built.rig, 0);
    const double y = built.room(0).find_microphone(second)->pose.position.y;

    built.applier.remove_microphone(built.topology, built.rig, first);

    ASSERT_EQ(built.room(0).microphones().size(), 1u);
    EXPECT_EQ(built.room(0).microphones()[0].id, second);
    EXPECT_EQ(built.room(0).microphones()[0].pose.position.y, y);
}

TEST_F(Small_TopologyApplier, RemovingAMicrophoneThatIsGoneIsRefused)
{
    PathRig built(catalogue());

    EXPECT_THROW(built.applier.remove_microphone(built.topology, built.rig, built.cabinet),
                 std::runtime_error);
}

TEST_F(Small_TopologyApplier, AnApplierThatAdoptsAShapeKeepsEveryHiddenSlot)
{
    TwoRoomRig built(catalogue());
    ASSERT_TRUE(built.rig.shape().has_value());
    const RigShape shape = *built.rig.shape();
    const Slots before = built.rig.slot_order();

    TopologyApplier fresh;
    RigTopology topology = shape.topology;
    fresh.adopt(shape, built.rig);
    fresh.apply(topology, built.rig);

    EXPECT_EQ(built.rig.slot_order(), before);
    EXPECT_EQ(fresh.hidden().rooms.size(), 2u);
}

TEST_F(Small_TopologyApplier, APathThatOpensAgainHasTheGearItClosedWith)
{
    PathRig built(catalogue());
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);
    const StageAddress second{StageKind::Amplifier, 1};
    built.rig.set_parameter(built.topology.stage(second)[0], "treble", 0.17f);
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::Single);

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);

    ASSERT_EQ(built.topology.stage(second).size(), 1u);
    EXPECT_FLOAT_EQ(built.rig.get_parameter(built.topology.stage(second)[0], "treble"), 0.17f);
}

TEST_F(Small_TopologyApplier, APathThatClosedEmptyOpensEmpty)
{
    PathRig built(catalogue());
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);
    const StageAddress second{StageKind::Preamp, 1};
    built.applier.edit(built.topology, built.rig,
                       [&](RigTopology& edited, RigTransaction&)
                       {
                           edited.remove(edited.stage(second)[0]);
                       });
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::Single);

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);

    EXPECT_TRUE(built.topology.stage(second).empty());
}

TEST_F(Small_TopologyApplier, ACabinetThatSharedARoomComesBackToItsPlaceThere)
{
    PathRig built(catalogue());
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);
    const StageAddress second{StageKind::Cabinet, 1};
    SushiDSP::Room::Arrangement room = built.room(0);
    const SushiDSP::Room::Pose moved{{1.25, 1.5, 0.4}, 0.25};
    ASSERT_TRUE(room.move_source(built.topology.stage(second)[0], moved));
    std::string refusal;
    ASSERT_TRUE(
        built.rig.set_room_arrangement(*built.applier.hidden().rooms[0].room, room, refusal));
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::Single);

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);

    ASSERT_EQ(built.applier.hidden().rooms.size(), 1u);
    const SushiDSP::Room::Arrangement now = built.room(0);
    const SushiDSP::Room::SourcePlacement* const back =
        now.find_source(built.topology.stage(second)[0]);
    ASSERT_NE(back, nullptr);
    EXPECT_EQ(back->pose.position.x, moved.position.x);
    EXPECT_EQ(back->pose.position.y, moved.position.y);
    EXPECT_EQ(back->pose.yaw_rad, moved.yaw_rad);
}

TEST_F(Small_TopologyApplier, ACabinetThatStoodAloneComesBackToItsRoomWithItsMicrophones)
{
    PathRig built(catalogue());
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);
    built.applier.move_cabinet(built.topology, built.rig, 1, 1);
    built.applier.add_microphone(built.topology, built.rig, 1);
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::Single);
    ASSERT_EQ(built.applier.hidden().rooms.size(), 1u);

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);

    ASSERT_EQ(built.applier.hidden().rooms.size(), 2u);
    EXPECT_EQ(built.topology.cabinet_room(1), 1u);
    EXPECT_EQ(built.room(1).sources().size(), 1u);
    EXPECT_EQ(built.room(1).microphones().size(), 1u);
}

TEST_F(Small_TopologyApplier, ARefusedSwitchKeepsWhatRestsForTheNextOne)
{
    PathRig built(catalogue());
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);
    const StageAddress second{StageKind::Amplifier, 1};
    built.rig.set_parameter(built.topology.stage(second)[0], "treble", 0.17f);
    built.applier.switch_chain_type(built.topology, built.rig, ChainType::Single);
    // A slot listed twice closes a cycle, which the graph refuses to compile.
    RigTopology broken = built.topology;
    ASSERT_TRUE(broken.insert({StageKind::Loop, 0}, 0, built.pedal));
    EXPECT_THROW(built.applier.switch_chain_type(broken, built.rig, ChainType::TwoWay),
                 std::runtime_error);

    built.applier.switch_chain_type(built.topology, built.rig, ChainType::TwoWay);

    EXPECT_FLOAT_EQ(built.rig.get_parameter(built.topology.stage(second)[0], "treble"), 0.17f);
}
