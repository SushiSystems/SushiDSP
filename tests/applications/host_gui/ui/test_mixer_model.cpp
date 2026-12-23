/**************************************************************************/
/* test_mixer_model.cpp                                                   */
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
 * @file test_mixer_model.cpp
 * @brief Checks which strips the mixer shows for a rig.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "ui/mixer_model.hpp"

namespace
{
    /// @brief Builds the hidden slots of a rig of one cabinet in one room with two microphones,
    /// the second of them far.
    HiddenSlots hidden_slots()
    {
        HiddenSlots hidden;
        hidden.cabinet_strips[0] = 40;
        hidden.cabinet_bus = 50;
        hidden.di_strip = 51;
        hidden.amp_bus = 52;
        hidden.master_strip = 53;
        hidden.cabinet_bus_feeders = {40};
        hidden.amp_bus_feeders = {50, 102, 101, 51};
        RoomSlots room;
        room.room = 100;
        room.listener_strip = 101;
        room.bus = 102;
        room.room_sum = 103;
        room.room_strip = 104;
        room.microphones = {{110, 111}, {112, 113}};
        room.bus_feeders = {111, 104};
        room.room_sum_feeders = {113};
        hidden.rooms.push_back(room);
        return hidden;
    }

    /// @brief Builds an amplifier into a cabinet.
    RigTopology amplifier_and_cabinet()
    {
        return RigTopology::from_linear_order({{2, GearKind::Amplifier}, {3, GearKind::Cabinet}});
    }

    /// @brief Finds the strip that stands for a slot in any group.
    const ui::MixerStrip* strip_of(const std::vector<ui::MixerGroup>& groups, ui::SlotId slot)
    {
        for (const ui::MixerGroup& group : groups)
        {
            for (const ui::MixerStrip& strip : group.strips)
            {
                if (strip.strip == slot)
                {
                    return &strip;
                }
            }
        }
        return nullptr;
    }
} // namespace

TEST(Small_MixerModel, ARigWithoutGearHasNoStrips)
{
    EXPECT_TRUE(ui::mixer_groups(RigTopology(), HiddenSlots()).empty());
}

TEST(Small_MixerModel, TheGroupsFollowTheSignal)
{
    const std::vector<ui::MixerGroup> groups =
        ui::mixer_groups(amplifier_and_cabinet(), hidden_slots());

    ASSERT_EQ(groups.size(), 4u);
    EXPECT_EQ(groups[0].kind, ui::MixerGroupKind::Cabinets);
    EXPECT_EQ(groups[1].kind, ui::MixerGroupKind::Room);
    EXPECT_EQ(groups[2].kind, ui::MixerGroupKind::Direct);
    EXPECT_EQ(groups[3].kind, ui::MixerGroupKind::Master);
}

TEST(Small_MixerModel, AMicrophonesFlagsAreTheBusInputItsStripFeeds)
{
    const std::vector<ui::MixerGroup> groups =
        ui::mixer_groups(amplifier_and_cabinet(), hidden_slots());

    const ui::MixerStrip* strip = strip_of(groups, 111);
    ASSERT_NE(strip, nullptr);
    ASSERT_TRUE(strip->flags.has_value());
    EXPECT_EQ(strip->flags->bus, 102u);
    EXPECT_EQ(strip->flags->input, 0u);
    EXPECT_FALSE(strip->far);
}

TEST(Small_MixerModel, AFarMicrophonesFlagsAreOnTheRoomsSum)
{
    const std::vector<ui::MixerGroup> groups =
        ui::mixer_groups(amplifier_and_cabinet(), hidden_slots());

    const ui::MixerStrip* strip = strip_of(groups, 113);
    ASSERT_NE(strip, nullptr);
    ASSERT_TRUE(strip->flags.has_value());
    EXPECT_EQ(strip->flags->bus, 103u);
    EXPECT_TRUE(strip->far);
}

TEST(Small_MixerModel, TheListenersFlagsAreItsInputOnTheAmpBus)
{
    const std::vector<ui::MixerGroup> groups =
        ui::mixer_groups(amplifier_and_cabinet(), hidden_slots());

    const ui::MixerStrip* strip = strip_of(groups, 101);
    ASSERT_NE(strip, nullptr);
    ASSERT_TRUE(strip->flags.has_value());
    EXPECT_EQ(strip->flags->bus, 52u);
    EXPECT_EQ(strip->flags->input, 2u);
    EXPECT_TRUE(strip->stereo);
}

TEST(Small_MixerModel, TheMasterStripHasNoMuteAndNoPower)
{
    const std::vector<ui::MixerGroup> groups =
        ui::mixer_groups(amplifier_and_cabinet(), hidden_slots());

    const ui::MixerStrip* strip = strip_of(groups, 53);
    ASSERT_NE(strip, nullptr);
    EXPECT_FALSE(strip->flags.has_value());
    EXPECT_FALSE(strip->power.has_value());
}

TEST(Small_MixerModel, EveryOtherStripIsSwitchedOffAtItsOwnSlot)
{
    std::vector<std::optional<ui::SlotId>> powers;
    std::vector<std::optional<ui::SlotId>> strips;
    for (const ui::MixerGroup& group : ui::mixer_groups(amplifier_and_cabinet(), hidden_slots()))
    {
        for (const ui::MixerStrip& strip : group.strips)
        {
            powers.push_back(strip.power);
            strips.push_back(strip.strip);
        }
    }
    powers.pop_back();
    strips.pop_back();

    EXPECT_EQ(powers, strips);
}

TEST(Small_MixerModel, ARoomIsSwitchedOffAtItsNodeAndTheCabinetsAtTheirBus)
{
    const std::vector<ui::MixerGroup> groups =
        ui::mixer_groups(amplifier_and_cabinet(), hidden_slots());

    EXPECT_EQ(groups.at(0).power, std::optional<ui::SlotId>(50));
    EXPECT_EQ(groups.at(1).power, std::optional<ui::SlotId>(100));
    EXPECT_FALSE(groups.at(2).power.has_value());
    EXPECT_FALSE(groups.at(3).power.has_value());
}
