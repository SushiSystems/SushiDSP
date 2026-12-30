/**************************************************************************/
/* test_rig_editor.cpp                                                    */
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
 * @file test_rig_editor.cpp
 * @brief Checks the edits a person makes to a rig and what a refused one leaves behind.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "applications/host_gui/rig_products.hpp"
#include "gear_catalogue.hpp"
#include "rig_controller.hpp"
#include "rig_editor.hpp"
#include "rig_topology.hpp"

namespace
{
    using SlotId = RigEditor::SlotId;
    using SushiDSP::room::CabinetKind;

    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";
    constexpr const char* K_DELAY = "sushidsp.dt3";
    constexpr const char* K_FIRST_AMPLIFIER = "sushidsp.jmc80";
    constexpr const char* K_OTHER_AMPLIFIER = "sushidsp.amp5051";
    constexpr StageAddress K_PREAMP{StageKind::Preamp, 0};
    constexpr StageAddress K_AMPLIFIER{StageKind::Amplifier, 0};
    constexpr StageAddress K_CABINET{StageKind::Cabinet, 0};

    /// @brief Reads the catalogue entry of a product.
    const GearItem& gear(const char* product, std::optional<CabinetKind> cabinet = std::nullopt)
    {
        return gear_catalogue().at(find_gear(product, cabinet).value());
    }

    /// @brief Holds a rig with the starter gear: a bypassed overdrive, an amplifier, a cabinet.
    class Small_RigEditor : public TestSupport::RigProductsInMemoryRoom
    {
        protected:
            Small_RigEditor()
                : rig_(RigProductsInMemoryRoom::rig({48000.0, 64, 2})), editor_("no such file")
            {
                editor_.open(rig_);
                editor_.place_starter_gear();
            }

            /// @brief Reads the first slot of a stage.
            SlotId first_of(const StageAddress& address) const
            {
                return editor_.topology().stage(address).at(0);
            }

            /// @brief Reads the product in the first slot of a stage.
            std::string product_in(const StageAddress& address) const
            {
                return rig_.descriptor_id(first_of(address));
            }

            RigController rig_;
            RigEditor editor_;
    };
} // namespace

TEST_F(Small_RigEditor, TheStarterGearIsABypassedOverdriveAnAmplifierAndACabinet)
{
    EXPECT_EQ(product_in(K_PREAMP), K_PEDAL);
    EXPECT_TRUE(rig_.is_bypassed(first_of(K_PREAMP)));
    EXPECT_EQ(product_in(K_AMPLIFIER), K_FIRST_AMPLIFIER);
    EXPECT_EQ(product_in(K_CABINET), "sushidsp.cabinet");
    EXPECT_EQ(editor_.selected(), first_of(K_AMPLIFIER));
}

TEST_F(Small_RigEditor, StarterGearLeavesARigThatHoldsGearAlone)
{
    const std::vector<SlotId> before = rig_.slot_order();

    editor_.place_starter_gear();

    EXPECT_EQ(rig_.slot_order(), before);
}

TEST_F(Small_RigEditor, PlacedGearIsSelected)
{
    editor_.place(gear(K_DELAY), {StageKind::Loop, 0}, 0);

    EXPECT_EQ(editor_.error(), "");
    EXPECT_EQ(product_in({StageKind::Loop, 0}), K_DELAY);
    EXPECT_EQ(editor_.selected(), first_of({StageKind::Loop, 0}));
}

TEST_F(Small_RigEditor, AnAmplifierInAnEffectStageIsRefusedWithAReason)
{
    const std::vector<SlotId> before = rig_.slot_order();

    editor_.place(gear(K_OTHER_AMPLIFIER), K_PREAMP, 0);

    EXPECT_NE(editor_.error(), "");
    EXPECT_EQ(rig_.slot_order(), before);
}

TEST_F(Small_RigEditor, AddingAnEffectPutsItBehindTheSelectedOne)
{
    editor_.select(first_of(K_PREAMP));

    editor_.add(gear(K_DELAY));

    ASSERT_EQ(editor_.topology().stage(K_PREAMP).size(), 2u);
    EXPECT_EQ(rig_.descriptor_id(editor_.topology().stage(K_PREAMP)[1]), K_DELAY);
}

TEST_F(Small_RigEditor, AddingAnAmplifierTakesTheSelectedOnesPlace)
{
    editor_.add(gear(K_OTHER_AMPLIFIER));

    EXPECT_EQ(editor_.topology().stage(K_AMPLIFIER).size(), 1u);
    EXPECT_EQ(product_in(K_AMPLIFIER), K_OTHER_AMPLIFIER);
}

TEST_F(Small_RigEditor, ExchangingACabinetsBoxKeepsItsSlotAndTakesTheNewBox)
{
    const SlotId cabinet = first_of(K_CABINET);

    editor_.exchange(cabinet, gear("sushidsp.cabinet", CabinetKind::OneByTwelve));

    ASSERT_EQ(first_of(K_CABINET), cabinet);
    const std::optional<std::size_t> now = editor_.gear_of(cabinet);
    ASSERT_TRUE(now.has_value());
    EXPECT_EQ(gear_catalogue()[*now].cabinet, CabinetKind::OneByTwelve);
}

TEST_F(Small_RigEditor, ARackUnitTakesThePlaceOfThePedalItIsDroppedOn)
{
    editor_.exchange(first_of(K_PREAMP), gear("sushidsp.program_eq"));

    EXPECT_EQ(editor_.error(), "");
    EXPECT_EQ(product_in(K_PREAMP), "sushidsp.program_eq");
}

TEST_F(Small_RigEditor, AnAmplifierDoesNotTakeThePlaceOfAPedal)
{
    editor_.exchange(first_of(K_PREAMP), gear(K_OTHER_AMPLIFIER));

    EXPECT_NE(editor_.error(), "");
    EXPECT_EQ(product_in(K_PREAMP), K_PEDAL);
}

TEST_F(Small_RigEditor, SteppingForwardThenBackReturnsToTheSameAmplifier)
{
    editor_.step_gear(first_of(K_AMPLIFIER), 1);
    const std::string next = product_in(K_AMPLIFIER);
    editor_.step_gear(first_of(K_AMPLIFIER), -1);

    EXPECT_NE(next, K_FIRST_AMPLIFIER);
    EXPECT_EQ(product_in(K_AMPLIFIER), K_FIRST_AMPLIFIER);
}

TEST_F(Small_RigEditor, SteppingThroughEveryAmplifierPassesTheBlankOne)
{
    std::set<std::string> seen;
    while (seen.insert(product_in(K_AMPLIFIER)).second)
    {
        editor_.step_gear(first_of(K_AMPLIFIER), 1);
    }

    EXPECT_GT(seen.size(), 2u);
    EXPECT_EQ(seen.count("sushidsp.blank_amplifier"), 0u);
}

TEST_F(Small_RigEditor, MovingASlotBehindItsNeighbourSwapsTheirOrder)
{
    const SlotId pedal = first_of(K_PREAMP);
    editor_.place(gear(K_DELAY), K_PREAMP, 1);
    const SlotId delay = editor_.topology().stage(K_PREAMP).at(1);

    // The place is counted as the stage stands now, with the pedal still in it.
    editor_.move(pedal, K_PREAMP, 2);

    EXPECT_EQ(editor_.topology().stage(K_PREAMP), (std::vector<SlotId>{delay, pedal}));
}

TEST_F(Small_RigEditor, SwappingGearOfTwoKindsIsRefused)
{
    editor_.swap(first_of(K_PREAMP), first_of(K_AMPLIFIER));

    EXPECT_NE(editor_.error(), "");
    EXPECT_EQ(product_in(K_AMPLIFIER), K_FIRST_AMPLIFIER);
}

TEST_F(Small_RigEditor, AnExchangedCabinetStandsOnTheFloor)
{
    const SlotId cabinet = first_of(K_CABINET);

    editor_.exchange(cabinet, gear("sushidsp.cabinet", CabinetKind::OneByTwelve));

    const SushiDSP::Room::Arrangement room =
        rig_.room_arrangement(*editor_.hidden().rooms.at(0).room);
    const SushiDSP::Room::SourcePlacement* const placed = room.find_source(first_of(K_CABINET));
    ASSERT_NE(placed, nullptr);
    EXPECT_DOUBLE_EQ(placed->pose.position.z, 0.5 * placed->cabinet.height_m);
}

TEST_F(Small_RigEditor, RemovedGearLeavesTheSelectionToTheAmplifier)
{
    const SlotId pedal = first_of(K_PREAMP);
    editor_.select(pedal);

    editor_.remove(pedal);

    EXPECT_TRUE(editor_.topology().stage(K_PREAMP).empty());
    EXPECT_EQ(editor_.selected(), first_of(K_AMPLIFIER));
}

TEST_F(Small_RigEditor, AClosedPathLeavesTheSelectionToTheFirstAmplifier)
{
    editor_.set_chain_type(ChainType::TwoWay);
    editor_.select(first_of({StageKind::Amplifier, 1}));

    editor_.set_chain_type(ChainType::Single);

    EXPECT_EQ(editor_.selected(), first_of(K_AMPLIFIER));
}

TEST_F(Small_RigEditor, AnEmptyChainHasNoSelection)
{
    editor_.remove(first_of(K_CABINET));
    editor_.remove(first_of(K_AMPLIFIER));
    editor_.remove(first_of(K_PREAMP));

    EXPECT_FALSE(editor_.selected().has_value());
}

TEST_F(Small_RigEditor, PastedSettingsAreTheCopiedOnes)
{
    const SlotId first = first_of(K_PREAMP);
    rig_.set_parameter(first, "drive", 0.9f);
    editor_.copy_settings(first);
    editor_.place(gear(K_PEDAL), K_PREAMP, 1);
    const SlotId second = editor_.topology().stage(K_PREAMP).at(1);

    ASSERT_TRUE(editor_.can_paste_settings(second));
    editor_.paste_settings(second);

    EXPECT_FLOAT_EQ(rig_.get_parameter(second, "drive"), 0.9f);
}

TEST_F(Small_RigEditor, SettingsOfAnotherProductCannotBePasted)
{
    editor_.copy_settings(first_of(K_PREAMP));

    EXPECT_FALSE(editor_.can_paste_settings(first_of(K_AMPLIFIER)));
}

TEST_F(Small_RigEditor, AnotherEditorOpensTheRigWithTheSameChain)
{
    editor_.set_chain_type(ChainType::TwoWay);
    editor_.move_cabinet(1, 1);

    RigEditor fresh("no such file");
    fresh.open(rig_);

    EXPECT_EQ(fresh.topology().chain_type(), ChainType::TwoWay);
    EXPECT_EQ(fresh.topology().active_slots(), editor_.topology().active_slots());
    EXPECT_EQ(fresh.topology().cabinet_room(1), 1u);
}

TEST_F(Small_RigEditor, TheDirectPathOfANewRigIsSwitchedOnByItsBox)
{
    const SlotId direct = *editor_.hidden().di_strip;
    ASSERT_TRUE(editor_.is_switched_off(direct));

    editor_.toggle_direct_mute();

    EXPECT_FALSE(editor_.is_switched_off(direct));
    EXPECT_FALSE(editor_.is_direct_muted());
}

TEST_F(Small_RigEditor, ADirectPathMutedByItsBoxStaysOn)
{
    editor_.toggle_direct_mute();

    editor_.toggle_direct_mute();

    EXPECT_TRUE(editor_.is_direct_muted());
    EXPECT_FALSE(editor_.is_switched_off(*editor_.hidden().di_strip));
}

TEST_F(Small_RigEditor, ARoomIsComputedWhileItsListenerIsOn)
{
    const SushiDSP::room::RoomHost* const before = editor_.room_node(0);

    editor_.set_switched_off(*editor_.hidden().rooms[0].listener_strip, false);

    EXPECT_EQ(before, nullptr);
    EXPECT_NE(editor_.room_node(0), nullptr);
}

TEST_F(Small_RigEditor, ARoomThatIsNotComputedKeepsItsEditsAndTheyReachItsNode)
{
    SushiDSP::Room::Arrangement room = editor_.room(0);
    SushiDSP::Room::Pose listener = room.listener();
    listener.position.x += 0.25;
    room.set_listener(listener);

    editor_.arrange_room(0, room);
    editor_.set_switched_off(*editor_.hidden().rooms[0].listener_strip, false);

    ASSERT_NE(editor_.room_node(0), nullptr);
    EXPECT_EQ(editor_.room_node(0)->arrangement().listener().position.x, listener.position.x);
}

TEST_F(Small_RigEditor, AMicrophoneRefusedForItsRoomLeavesAReason)
{
    EXPECT_FALSE(editor_.add_microphone(7).has_value());
    EXPECT_NE(editor_.error(), "");
}
