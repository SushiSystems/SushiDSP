/**************************************************************************/
/* test_chain_editor.cpp                                                  */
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
 * @file test_chain_editor.cpp
 * @brief Tests the edits of the gear in a chain.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "chain_editor.hpp"
#include "stock_cabinets.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";
    constexpr const char* K_DELAY = "sushidsp.dt3";
    constexpr const char* K_FIRST_AMPLIFIER = "sushidsp.jmc80";
    constexpr const char* K_OTHER_AMPLIFIER = "sushidsp.amp5051";
    constexpr StageAddress K_PREAMP{StageKind::Preamp, 0};
    constexpr StageAddress K_AMPLIFIER{StageKind::Amplifier, 0};
    constexpr StageAddress K_CABINET{StageKind::Cabinet, 0};

    /// @brief Holds a rig with the starter gear: a bypassed overdrive, an amplifier, a cabinet.
    class Small_ChainEditor : public TestSupport::EditedRig
    {
        protected:
            /// @brief Reads the first slot of a stage.
            SlotId first_of(const StageAddress& address) const
            {
                return chain_.topology().stage(address).at(0);
            }

            /// @brief Reads the product in the first slot of a stage.
            std::string product_in(const StageAddress& address) const
            {
                return rig_.descriptor_id(first_of(address));
            }
    };
} // namespace

TEST_F(Small_ChainEditor, TheStarterGearIsABypassedOverdriveAnAmplifierAndACabinet)
{
    EXPECT_EQ(product_in(K_PREAMP), K_PEDAL);
    EXPECT_TRUE(rig_.is_bypassed(first_of(K_PREAMP)));
    EXPECT_EQ(product_in(K_AMPLIFIER), K_FIRST_AMPLIFIER);
    EXPECT_EQ(product_in(K_CABINET), "sushidsp.cabinet");
    EXPECT_EQ(chain_.selected(), first_of(K_AMPLIFIER));
}

TEST_F(Small_ChainEditor, StarterGearLeavesARigThatHoldsGearAlone)
{
    const std::vector<SlotId> before = rig_.slot_order();

    editor_.place_starter_gear();

    EXPECT_EQ(rig_.slot_order(), before);
}

TEST_F(Small_ChainEditor, PlacedGearIsSelected)
{
    chain_.place(gear(K_DELAY), {StageKind::Loop, 0}, 0);

    EXPECT_EQ(chain_.error(), "");
    EXPECT_EQ(product_in({StageKind::Loop, 0}), K_DELAY);
    EXPECT_EQ(chain_.selected(), first_of({StageKind::Loop, 0}));
}

TEST_F(Small_ChainEditor, AnAmplifierInAnEffectStageIsRefusedWithAReason)
{
    const std::vector<SlotId> before = rig_.slot_order();

    chain_.place(gear(K_OTHER_AMPLIFIER), K_PREAMP, 0);

    EXPECT_NE(chain_.error(), "");
    EXPECT_EQ(rig_.slot_order(), before);
}

TEST_F(Small_ChainEditor, AddingAnEffectPutsItBehindTheSelectedOne)
{
    chain_.select(first_of(K_PREAMP));

    chain_.add(gear(K_DELAY));

    ASSERT_EQ(chain_.topology().stage(K_PREAMP).size(), 2u);
    EXPECT_EQ(rig_.descriptor_id(chain_.topology().stage(K_PREAMP)[1]), K_DELAY);
}

TEST_F(Small_ChainEditor, AddingAnAmplifierTakesTheSelectedOnesPlace)
{
    chain_.add(gear(K_OTHER_AMPLIFIER));

    EXPECT_EQ(chain_.topology().stage(K_AMPLIFIER).size(), 1u);
    EXPECT_EQ(product_in(K_AMPLIFIER), K_OTHER_AMPLIFIER);
}

TEST_F(Small_ChainEditor, ExchangingACabinetsBoxKeepsItsSlotAndTakesTheNewBox)
{
    const SlotId cabinet = first_of(K_CABINET);

    chain_.exchange(cabinet, gear("sushidsp.cabinet", StockCabinet::OneByTwelve));

    ASSERT_EQ(first_of(K_CABINET), cabinet);
    const std::optional<std::size_t> now = chain_.gear_of(cabinet);
    ASSERT_TRUE(now.has_value());
    EXPECT_EQ(gear_catalogue()[*now].cabinet, StockCabinet::OneByTwelve);
}

TEST_F(Small_ChainEditor, ARackUnitTakesThePlaceOfThePedalItIsDroppedOn)
{
    chain_.exchange(first_of(K_PREAMP), gear("sushidsp.program_eq"));

    EXPECT_EQ(chain_.error(), "");
    EXPECT_EQ(product_in(K_PREAMP), "sushidsp.program_eq");
}

TEST_F(Small_ChainEditor, AnAmplifierDoesNotTakeThePlaceOfAPedal)
{
    chain_.exchange(first_of(K_PREAMP), gear(K_OTHER_AMPLIFIER));

    EXPECT_NE(chain_.error(), "");
    EXPECT_EQ(product_in(K_PREAMP), K_PEDAL);
}

TEST_F(Small_ChainEditor, SteppingForwardThenBackReturnsToTheSameAmplifier)
{
    chain_.step_gear(first_of(K_AMPLIFIER), 1);
    const std::string next = product_in(K_AMPLIFIER);
    chain_.step_gear(first_of(K_AMPLIFIER), -1);

    EXPECT_NE(next, K_FIRST_AMPLIFIER);
    EXPECT_EQ(product_in(K_AMPLIFIER), K_FIRST_AMPLIFIER);
}

TEST_F(Small_ChainEditor, SteppingThroughEveryAmplifierPassesTheBlankOne)
{
    std::set<std::string> seen;
    while (seen.insert(product_in(K_AMPLIFIER)).second)
    {
        chain_.step_gear(first_of(K_AMPLIFIER), 1);
    }

    EXPECT_GT(seen.size(), 2u);
    EXPECT_EQ(seen.count("sushidsp.blank_amplifier"), 0u);
}

TEST_F(Small_ChainEditor, MovingASlotBehindItsNeighbourSwapsTheirOrder)
{
    const SlotId pedal = first_of(K_PREAMP);
    chain_.place(gear(K_DELAY), K_PREAMP, 1);
    const SlotId delay = chain_.topology().stage(K_PREAMP).at(1);

    // The place is counted as the stage stands now, with the pedal still in it.
    chain_.move(pedal, K_PREAMP, 2);

    EXPECT_EQ(chain_.topology().stage(K_PREAMP), (std::vector<SlotId>{delay, pedal}));
}

TEST_F(Small_ChainEditor, SwappingGearOfTwoKindsIsRefused)
{
    chain_.swap(first_of(K_PREAMP), first_of(K_AMPLIFIER));

    EXPECT_NE(chain_.error(), "");
    EXPECT_EQ(product_in(K_AMPLIFIER), K_FIRST_AMPLIFIER);
}

TEST_F(Small_ChainEditor, RemovedGearLeavesTheSelectionToTheAmplifier)
{
    const SlotId pedal = first_of(K_PREAMP);
    chain_.select(pedal);

    chain_.remove(pedal);

    EXPECT_TRUE(chain_.topology().stage(K_PREAMP).empty());
    EXPECT_EQ(chain_.selected(), first_of(K_AMPLIFIER));
}

TEST_F(Small_ChainEditor, AClosedPathLeavesTheSelectionToTheFirstAmplifier)
{
    chain_.set_chain_type(ChainType::TwoWay);
    chain_.select(first_of({StageKind::Amplifier, 1}));

    chain_.set_chain_type(ChainType::Single);

    EXPECT_EQ(chain_.selected(), first_of(K_AMPLIFIER));
}

TEST_F(Small_ChainEditor, AnEmptyChainHasNoSelection)
{
    chain_.remove(first_of(K_CABINET));
    chain_.remove(first_of(K_AMPLIFIER));
    chain_.remove(first_of(K_PREAMP));

    EXPECT_FALSE(chain_.selected().has_value());
}

TEST_F(Small_ChainEditor, PastedSettingsAreTheCopiedOnes)
{
    const SlotId first = first_of(K_PREAMP);
    rig_.set_parameter(first, "drive", 0.9f);
    chain_.copy_settings(first);
    chain_.place(gear(K_PEDAL), K_PREAMP, 1);
    const SlotId second = chain_.topology().stage(K_PREAMP).at(1);

    ASSERT_TRUE(chain_.can_paste_settings(second));
    chain_.paste_settings(second);

    EXPECT_FLOAT_EQ(rig_.get_parameter(second, "drive"), 0.9f);
}

TEST_F(Small_ChainEditor, SettingsOfAnotherProductCannotBePasted)
{
    chain_.copy_settings(first_of(K_PREAMP));

    EXPECT_FALSE(chain_.can_paste_settings(first_of(K_AMPLIFIER)));
}

TEST_F(Small_ChainEditor, TheDirectPathOfANewRigIsSwitchedOnByItsBox)
{
    const SlotId direct = *editor_.hidden().di_strip;
    ASSERT_TRUE(mixer_.is_switched_off(direct));

    chain_.toggle_direct_mute();

    EXPECT_FALSE(mixer_.is_switched_off(direct));
    EXPECT_FALSE(chain_.is_direct_muted());
}

TEST_F(Small_ChainEditor, ADirectPathMutedByItsBoxStaysOn)
{
    chain_.toggle_direct_mute();

    chain_.toggle_direct_mute();

    EXPECT_TRUE(chain_.is_direct_muted());
    EXPECT_FALSE(mixer_.is_switched_off(*editor_.hidden().di_strip));
}
