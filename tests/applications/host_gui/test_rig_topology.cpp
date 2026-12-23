/**************************************************************************/
/* test_rig_topology.cpp                                                  */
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
 * @file test_rig_topology.cpp
 * @brief Checks the stages of a chain, its chain types and the rooms of its cabinets.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include "rig_topology.hpp"

namespace
{
    using Slots = std::vector<RigTopology::SlotId>;

    constexpr StageAddress K_PREAMP{StageKind::Preamp, 0};
    constexpr StageAddress K_AMPLIFIER{StageKind::Amplifier, 0};
    constexpr StageAddress K_CABINET{StageKind::Cabinet, 0};

    /// @brief Builds a single path: pedal 1, amplifier 2, cabinet 3 and an effect 4 after it.
    RigTopology single_path()
    {
        return RigTopology::from_linear_order({{1, GearKind::Pedal},
                                               {2, GearKind::Amplifier},
                                               {3, GearKind::Cabinet},
                                               {4, GearKind::Pedal}});
    }

    /// @brief Holds a chain type with the paths and the inputs it opens.
    struct ChainTypeRow
    {
            ChainType type;     ///< Holds the type.
            std::size_t paths;  ///< Counts its amplifiers.
            std::size_t inputs; ///< Counts its input stages.
            bool direct;        ///< True when it carries a direct path.
    };

    class Small_RigTopologyChainTypes : public ::testing::TestWithParam<ChainTypeRow>
    {
    };
} // namespace

TEST(Small_RigTopology, ALinearOrderFillsTheStagesInSignalOrder)
{
    const RigTopology topology = single_path();

    EXPECT_EQ(topology.stage(K_PREAMP), (Slots{1}));
    EXPECT_EQ(topology.stage(K_AMPLIFIER), (Slots{2}));
    EXPECT_EQ(topology.stage(K_CABINET), (Slots{3}));
    EXPECT_EQ(topology.stage({StageKind::CabinetEffects, 0}), (Slots{4}));
}

TEST(Small_RigTopology, ALinearOrderWithTwoAmplifiersIsRefused)
{
    EXPECT_THROW(RigTopology::from_linear_order(
                     {{1, GearKind::Amplifier}, {2, GearKind::Amplifier}}),
                 std::runtime_error);
}

TEST_P(Small_RigTopologyChainTypes, AChainTypeOpensItsPathsAndInputs)
{
    const ChainTypeRow& row = GetParam();

    EXPECT_EQ(RigTopology::path_count(row.type), row.paths);
    EXPECT_EQ(RigTopology::lane_count(row.type, StageKind::Input), row.inputs);
    EXPECT_EQ(RigTopology::lane_count(row.type, StageKind::DirectInput), row.direct ? 1u : 0u);
}

TEST_P(Small_RigTopologyChainTypes, TheMainPathSurvivesEverySwitch)
{
    RigTopology topology = single_path();

    topology.set_chain_type(GetParam().type);

    EXPECT_EQ(topology.stage(K_AMPLIFIER), (Slots{2}));
    EXPECT_EQ(topology.stage(K_CABINET), (Slots{3}));
}

INSTANTIATE_TEST_SUITE_P(ChainTypes, Small_RigTopologyChainTypes,
                         ::testing::Values(ChainTypeRow{ChainType::Single, 1, 0, true},
                                           ChainTypeRow{ChainType::TwoWay, 2, 1, true},
                                           ChainTypeRow{ChainType::ThreeWay, 3, 1, false},
                                           ChainTypeRow{ChainType::Parallel, 2, 2, true}));

TEST(Small_RigTopology, OpeningAPathNamesTheStagesThatOpened)
{
    RigTopology topology = single_path();

    const ChainTypeChange change = topology.set_chain_type(ChainType::TwoWay);

    const StageAddress amplifier{StageKind::Amplifier, 1};
    EXPECT_NE(std::find(change.opened.begin(), change.opened.end(), amplifier),
              change.opened.end());
    EXPECT_TRUE(topology.stage(amplifier).empty());
    EXPECT_TRUE(change.closed.empty());
}

TEST(Small_RigTopology, ClosingAPathHandsOverOnlyItsOwnSlots)
{
    RigTopology topology = single_path();
    topology.set_chain_type(ChainType::TwoWay);
    ASSERT_TRUE(topology.insert({StageKind::Amplifier, 1}, 0, 12));
    ASSERT_TRUE(topology.insert({StageKind::Cabinet, 1}, 0, 13));

    const ChainTypeChange change = topology.set_chain_type(ChainType::Single);

    Slots handed_over;
    for (const ClosedStage& stage : change.closed)
    {
        handed_over.insert(handed_over.end(), stage.slots.begin(), stage.slots.end());
    }
    EXPECT_EQ(handed_over, (Slots{12, 13}));
    EXPECT_EQ(topology.active_slots(), (Slots{1, 2, 3, 4}));
}

TEST(Small_RigTopology, EffectsBeforeTheSplitMoveIntoThePathThatStays)
{
    RigTopology topology = single_path();
    topology.set_chain_type(ChainType::TwoWay);
    ASSERT_TRUE(topology.insert({StageKind::Input, 0}, 0, 20));
    ASSERT_TRUE(topology.insert({StageKind::Shared, 0}, 0, 21));

    topology.set_chain_type(ChainType::Single);

    EXPECT_EQ(topology.stage(K_PREAMP), (Slots{20, 21, 1}));
}

TEST(Small_RigTopology, EffectsAPathCannotHoldStepBackInFrontOfTheSplit)
{
    RigTopology topology;
    for (RigTopology::SlotId slot = 1; slot <= 8; ++slot)
    {
        topology.insert(K_PREAMP, slot, slot);
    }

    topology.set_chain_type(ChainType::TwoWay);

    EXPECT_EQ(topology.stage({StageKind::Input, 0}), (Slots{1, 2}));
    EXPECT_EQ(topology.stage(K_PREAMP), (Slots{3, 4, 5, 6, 7, 8}));
}

TEST(Small_RigTopology, AFullStageRefusesAnotherSlot)
{
    RigTopology topology = single_path();

    EXPECT_FALSE(topology.has_room(K_AMPLIFIER));
    EXPECT_FALSE(topology.insert(K_AMPLIFIER, 0, 9));
}

TEST(Small_RigTopology, AStageTheChainTypeDoesNotOpenRefusesASlot)
{
    RigTopology topology;

    EXPECT_FALSE(topology.insert({StageKind::Shared, 0}, 0, 9));
    EXPECT_FALSE(topology.insert({StageKind::Amplifier, 1}, 0, 9));
}

TEST(Small_RigTopology, AStageAcceptsOnlyItsOwnKindOfGear)
{
    EXPECT_TRUE(RigTopology::accepts(StageKind::Loop, GearKind::Pedal));
    EXPECT_TRUE(RigTopology::accepts(StageKind::Loop, GearKind::Rack));
    EXPECT_FALSE(RigTopology::accepts(StageKind::Loop, GearKind::Amplifier));
    EXPECT_TRUE(RigTopology::accepts(StageKind::Cabinet, GearKind::Cabinet));
    EXPECT_FALSE(RigTopology::accepts(StageKind::Master, GearKind::Cabinet));
}

TEST(Small_RigTopology, AMoveCarriesASlotToAnotherStage)
{
    RigTopology topology = single_path();

    ASSERT_TRUE(topology.move(1, {StageKind::Loop, 0}, 0));

    EXPECT_TRUE(topology.stage(K_PREAMP).empty());
    EXPECT_EQ(topology.stage({StageKind::Loop, 0}), (Slots{1}));
}

TEST(Small_RigTopology, AMoveIntoAFullStageLeavesTheSlotWhereItWas)
{
    RigTopology topology = single_path();

    EXPECT_FALSE(topology.move(1, K_AMPLIFIER, 0));
    EXPECT_EQ(topology.stage(K_PREAMP), (Slots{1}));
}

TEST(Small_RigTopology, ASwapExchangesTwoSlots)
{
    RigTopology topology = single_path();

    ASSERT_TRUE(topology.swap(1, 4));

    EXPECT_EQ(topology.stage(K_PREAMP), (Slots{4}));
    EXPECT_EQ(topology.stage({StageKind::CabinetEffects, 0}), (Slots{1}));
}

TEST(Small_RigTopology, ASinglePathsSecondCabinetHangsOnTheFirstAmplifier)
{
    EXPECT_EQ(RigTopology::path_of_cabinet(ChainType::Single, 1), 0u);
    EXPECT_EQ(RigTopology::path_of_cabinet(ChainType::TwoWay, 1), 1u);
}

TEST(Small_RigTopology, EveryCabinetStartsInTheFirstRoom)
{
    const RigTopology topology = single_path();

    EXPECT_EQ(topology.cabinet_room(0), 0u);
    EXPECT_EQ(topology.room_count(), 1u);
}

TEST(Small_RigTopology, ACabinetOpensARoomOfItsOwn)
{
    RigTopology topology = single_path();
    ASSERT_TRUE(topology.insert({StageKind::Cabinet, 1}, 0, 5));

    ASSERT_TRUE(topology.set_cabinet_room(1, topology.room_count()));

    EXPECT_EQ(topology.cabinet_room(0), 0u);
    EXPECT_EQ(topology.cabinet_room(1), 1u);
    EXPECT_EQ(topology.room_count(), 2u);
}

TEST(Small_RigTopology, ARoomPastTheNextOneIsRefused)
{
    RigTopology topology = single_path();

    EXPECT_FALSE(topology.set_cabinet_room(0, topology.room_count() + 1));
}

TEST(Small_RigTopology, ARoomNoCabinetStandsInClosesAndTheRestMoveDown)
{
    RigTopology topology = single_path();
    ASSERT_TRUE(topology.insert({StageKind::Cabinet, 1}, 0, 5));
    ASSERT_TRUE(topology.set_cabinet_room(1, 1));
    ASSERT_TRUE(topology.set_cabinet_room(0, 1));

    const std::vector<std::size_t> kept = topology.close_empty_rooms();

    EXPECT_EQ(kept, (std::vector<std::size_t>{1}));
    EXPECT_EQ(topology.cabinet_room(0), 0u);
    EXPECT_EQ(topology.cabinet_room(1), 0u);
}
