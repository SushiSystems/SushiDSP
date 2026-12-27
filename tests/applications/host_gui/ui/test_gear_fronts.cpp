/**************************************************************************/
/* test_gear_fronts.cpp                                                   */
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
 * @file test_gear_fronts.cpp
 * @brief Tests how a slot's gear looks once a person has changed it.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "ui/gear_art.hpp"
#include "ui/gear_fronts.hpp"

namespace
{
    /// @brief Holds the fronts of a rig that can run a program with one knob.
    class Small_GearFronts : public TestSupport::EditedRig
    {
        protected:
            Small_GearFronts()
            {
                programs().add("knob", TestSupport::knob_program(
                                           {"tone", "Tone", "Hz", 100.0f, 300.0f, 250.0f}));
            }

            /// @brief Returns the front of a slot.
            const ui::GearFront& front_of(SlotId slot)
            {
                return fronts_.on(rig_)(slot, gear_catalogue()[editor_.gear_of(slot).value()]);
            }

            /// @brief Gives a slot's gear another design.
            void change(SlotId slot, const SushiDSP::GearDesign& design)
            {
                std::string reason;
                ASSERT_TRUE(rig_.set_gear_design(slot, design, reason)) << reason;
            }

            ui::GearFronts fronts_;
    };
} // namespace

TEST_F(Small_GearFronts, StockGearHasTheFrontAndTheNameOfItsProduct)
{
    const SlotId amplifier = slot_in(StageKind::Amplifier);
    const GearItem& item = gear_catalogue()[editor_.gear_of(amplifier).value()];

    const ui::GearFront& front = front_of(amplifier);

    EXPECT_EQ(front.name, item.name);
    EXPECT_EQ(front.panel.controls.size(), ui::panel_of(item).controls.size());
    EXPECT_TRUE(front.knobs.empty());
}

TEST_F(Small_GearFronts, ANewNameShowsOnTheFront)
{
    const SlotId amplifier = slot_in(StageKind::Amplifier);
    front_of(amplifier);
    SushiDSP::GearDesign design = rig_.gear_design(amplifier);
    design.name = "Mine";

    change(amplifier, design);

    EXPECT_EQ(front_of(amplifier).name, "Mine");
}

TEST_F(Small_GearFronts, BlankGearShowsTheKnobsOfItsCode)
{
    editor_.add(gear("sushidsp.blank_pedal"));
    const SlotId pedal = editor_.selected().value();
    const std::size_t before = front_of(pedal).panel.controls.size();
    SushiDSP::GearDesign design;
    design.programs["pedal"] = TestSupport::code_file("knob");

    change(pedal, design);

    EXPECT_EQ(before, 0u);
    ASSERT_EQ(front_of(pedal).panel.controls.size(), 1u);
    EXPECT_EQ(front_of(pedal).panel.controls[0].caption, "Tone");
    EXPECT_EQ(front_of(pedal).knobs[0].unit, "Hz");
}

TEST_F(Small_GearFronts, WhatIsInsideFollowsTheGear)
{
    const SlotId amplifier = slot_in(StageKind::Amplifier);
    const GearItem& item = gear_catalogue()[editor_.gear_of(amplifier).value()];

    EXPECT_FALSE(fronts_.inside(amplifier, item, rig_).parts.empty());
}
