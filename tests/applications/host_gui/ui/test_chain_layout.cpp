/**************************************************************************/
/* test_chain_layout.cpp                                                  */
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
 * @file test_chain_layout.cpp
 * @brief Checks that a chain is drawn in signal order, on aligned rows, with nothing overlapping.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "rig_topology.hpp"
#include "ui/chain_layout.hpp"

namespace
{
    /// @brief Lays a chain out whose effects are all of one kind.
    ui::ChainLayout lay_out(const RigTopology& topology, GearKind effects = GearKind::Pedal)
    {
        return ui::lay_out_chain(topology,
                                 [effects](ui::SlotId)
                                 {
                                     return effects;
                                 });
    }

    /// @brief Finds the drawn place of a slot.
    const ui::ChainNode& node_of(const ui::ChainLayout& layout, ui::SlotId slot)
    {
        return *std::find_if(layout.nodes.begin(), layout.nodes.end(),
                             [slot](const ui::ChainNode& node)
                             {
                                 return node.slot == slot;
                             });
    }

    /// @brief Finds a fixed box.
    const ui::ChainBox& box_of(const ui::ChainLayout& layout, ui::ChainBoxKind kind)
    {
        return *std::find_if(layout.boxes.begin(), layout.boxes.end(),
                             [kind](const ui::ChainBox& box)
                             {
                                 return box.kind == kind;
                             });
    }

    /// @brief Counts the pairs of places that cover each other.
    std::size_t overlaps(const ui::ChainLayout& layout)
    {
        std::size_t count = 0;
        for (std::size_t a = 0; a < layout.nodes.size(); ++a)
        {
            for (std::size_t b = a + 1; b < layout.nodes.size(); ++b)
            {
                const ui::ChainNode& left = layout.nodes[a];
                const ui::ChainNode& right = layout.nodes[b];
                const bool apart =
                    std::fabs(left.centre.x - right.centre.x) >=
                        0.5f * (left.size.x + right.size.x) ||
                    std::fabs(left.centre.y - right.centre.y) >=
                        0.5f * (left.size.y + right.size.y);
                count += apart ? 0u : 1u;
            }
        }
        return count;
    }

    /// @brief Counts the places that reach past the layout's edges.
    std::size_t outside(const ui::ChainLayout& layout)
    {
        return static_cast<std::size_t>(std::count_if(
            layout.nodes.begin(), layout.nodes.end(),
            [&layout](const ui::ChainNode& node)
            {
                return node.centre.x - 0.5f * node.size.x < 0.0f ||
                       node.centre.x + 0.5f * node.size.x > layout.width ||
                       node.centre.y - 0.5f * node.size.y < 0.0f ||
                       node.centre.y + 0.5f * node.size.y > ui::K_CHAIN_HEIGHT;
            }));
    }

    /// @brief Fills every stage of a chain type to its last slot.
    RigTopology full_chain(ChainType type)
    {
        RigTopology topology;
        topology.set_chain_type(type);
        ui::SlotId slot = 1;
        for (const StageAddress& address : topology.stages())
        {
            while (topology.insert(address, topology.stage(address).size(), slot))
            {
                ++slot;
            }
        }
        return topology;
    }

    /// @brief Builds a pedal 1, an amplifier 2, a cabinet 3 and an effect 4 behind it.
    RigTopology single_path()
    {
        return RigTopology::from_linear_order({{1, GearKind::Pedal},
                                               {2, GearKind::Amplifier},
                                               {3, GearKind::Cabinet},
                                               {4, GearKind::Pedal}});
    }

    /// @brief Holds a chain type with a name for its cases.
    struct TypeRow
    {
            const char* name; ///< Holds the name.
            ChainType type;   ///< Holds the type.
    };

    class Small_ChainLayoutTypes : public ::testing::TestWithParam<TypeRow>
    {
    };
} // namespace

TEST_P(Small_ChainLayoutTypes, AFullChainFitsWithNoTwoPlacesOverlapping)
{
    const ui::ChainLayout layout = lay_out(full_chain(GetParam().type));

    EXPECT_EQ(overlaps(layout), 0u);
    EXPECT_EQ(outside(layout), 0u);
}

TEST_P(Small_ChainLayoutTypes, AChainFullOfRackUnitsFitsWithNoTwoPlacesOverlapping)
{
    const ui::ChainLayout layout = lay_out(full_chain(GetParam().type), GearKind::Rack);

    EXPECT_EQ(overlaps(layout), 0u);
    EXPECT_EQ(outside(layout), 0u);
}

TEST_P(Small_ChainLayoutTypes, AnEmptyChainShowsAFreePlaceForEveryAmplifier)
{
    RigTopology topology;
    topology.set_chain_type(GetParam().type);

    const ui::ChainLayout layout = lay_out(topology);

    const auto amplifiers = std::count_if(layout.nodes.begin(), layout.nodes.end(),
                                          [](const ui::ChainNode& node)
                                          {
                                              return node.kind == GearKind::Amplifier &&
                                                     !node.slot.has_value();
                                          });
    EXPECT_EQ(static_cast<std::size_t>(amplifiers), RigTopology::path_count(GetParam().type));
}

INSTANTIATE_TEST_SUITE_P(Types, Small_ChainLayoutTypes,
                         ::testing::Values(TypeRow{"Single", ChainType::Single},
                                           TypeRow{"TwoWay", ChainType::TwoWay},
                                           TypeRow{"ThreeWay", ChainType::ThreeWay},
                                           TypeRow{"Parallel", ChainType::Parallel}),
                         [](const ::testing::TestParamInfo<TypeRow>& info)
                         {
                             return std::string(info.param.name);
                         });

TEST(Small_ChainLayout, GearRunsFromTheTunerToTheMixerInSignalOrder)
{
    const ui::ChainLayout layout = lay_out(single_path());

    const std::vector<float> across = {box_of(layout, ui::ChainBoxKind::Tuner).centre.x,
                                       node_of(layout, 1).centre.x,
                                       node_of(layout, 2).centre.x,
                                       node_of(layout, 3).centre.x,
                                       node_of(layout, 4).centre.x,
                                       box_of(layout, ui::ChainBoxKind::Mixer).centre.x,
                                       layout.output.x};
    EXPECT_TRUE(std::is_sorted(across.begin(), across.end()));
}

TEST(Small_ChainLayout, TheGearOfAPathStandsOnOneLine)
{
    const ui::ChainLayout layout = lay_out(single_path());

    const float line = box_of(layout, ui::ChainBoxKind::Tuner).centre.y;
    EXPECT_EQ(node_of(layout, 1).centre.y, line);
    EXPECT_EQ(node_of(layout, 2).centre.y, line);
    EXPECT_EQ(node_of(layout, 3).centre.y, line);
    EXPECT_EQ(node_of(layout, 4).centre.y, line);
    EXPECT_EQ(layout.output.y, line);
}

TEST(Small_ChainLayout, ARackUnitLiesAsWideAsAnAmplifier)
{
    const ui::ChainLayout layout = lay_out(single_path(), GearKind::Rack);

    const ui::ChainNode& rack = node_of(layout, 4);
    EXPECT_EQ(rack.kind, GearKind::Rack);
    EXPECT_EQ(rack.size.x, node_of(layout, 2).size.x);
    EXPECT_GT(rack.size.x, 3.0f * rack.size.y);
}

TEST(Small_ChainLayout, OnlyAPointAwayFromAllGearAndItsGapsIsClear)
{
    const ui::ChainLayout layout = lay_out(single_path());
    const ui::Vec2 pedal = node_of(layout, 1).centre;

    EXPECT_FALSE(ui::is_clear(layout, pedal));
    EXPECT_FALSE(ui::is_clear(layout, {pedal.x + 27.0f, pedal.y}));
    EXPECT_FALSE(ui::is_clear(layout, node_of(layout, 2).centre));
    EXPECT_TRUE(ui::is_clear(layout, {pedal.x, pedal.y - 90.0f}));
}

TEST(Small_ChainLayout, APointOnAPlaceFindsItAndAPointBesideItDoesNot)
{
    const ui::ChainLayout layout = lay_out(single_path());
    const ui::ChainNode& amplifier = node_of(layout, 2);

    const std::optional<std::size_t> hit = ui::node_at(layout, amplifier.centre);

    ASSERT_TRUE(hit.has_value());
    EXPECT_EQ(layout.nodes[*hit].slot, ui::SlotId{2});
    EXPECT_FALSE(ui::node_at(layout, {amplifier.centre.x, 2.0f}).has_value());
}

TEST(Small_ChainLayout, APointBehindAnEffectFindsTheGapBehindIt)
{
    const ui::ChainLayout layout = lay_out(single_path());
    const ui::ChainNode& pedal = node_of(layout, 1);

    const std::optional<std::size_t> gap =
        ui::gap_at(layout, {pedal.centre.x + 0.5f * pedal.size.x + 2.0f, pedal.centre.y});

    ASSERT_TRUE(gap.has_value());
    EXPECT_EQ(layout.gaps[*gap].address, (StageAddress{StageKind::Preamp, 0}));
    EXPECT_EQ(layout.gaps[*gap].index, 1u);
}

TEST(Small_ChainLayout, AFullStageOffersNoGap)
{
    const ui::ChainLayout layout = lay_out(full_chain(ChainType::Single));

    EXPECT_TRUE(std::none_of(layout.gaps.begin(), layout.gaps.end(),
                             [](const ui::ChainGap& gap)
                             {
                                 return gap.open;
                             }));
}
