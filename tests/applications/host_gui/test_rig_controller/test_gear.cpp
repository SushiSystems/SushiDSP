/**************************************************************************/
/* test_gear.cpp                                                          */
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
 * @file test_gear.cpp
 * @brief Tests what a rig does with gear a person changed.
 * @author Mustafa Garip
 */

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "rig_controller.hpp"

namespace
{
    constexpr const char* K_AMPLIFIER = "sushidsp.jmc80";
    constexpr const char* K_BLANK_PEDAL = "sushidsp.blank_pedal";

    /// @brief Holds a rig that can run two programs: one that doubles and one with a knob.
    class Small_RigControllerGear : public TestSupport::RigProducts
    {
        protected:
            using SlotId = RigController::SlotId;

            Small_RigControllerGear() : rig_(rig({48000.0, 64, 1}))
            {
                programs().add("double", TestSupport::scaling_program(2.0f));
                programs().add("knob", TestSupport::knob_program(
                                           {"tone", "Tone", "Hz", 100.0f, 300.0f, 250.0f}));
            }

            /// @brief Puts code into the blank pedal of a slot.
            bool load(SlotId slot, const std::string& module)
            {
                SushiDSP::GearDesign design = rig_.gear_design(slot);
                design.programs["pedal"] = TestSupport::code_file(module);
                return rig_.set_gear_design(slot, design, reason_);
            }

            /// @brief Returns the last sample of a block of ones.
            float played()
            {
                const std::vector<float> input(64, 1.0f);
                std::vector<float> output(64, 0.0f);
                const float* const inputs[] = {input.data()};
                float* const outputs[] = {output.data()};
                SushiDSP::ProcessContext context{outputs, inputs, 64, 0.0};
                rig_.active_graph()->process(context);
                return output.back();
            }

            RigController rig_;
            std::string reason_;
    };
} // namespace

TEST_F(Small_RigControllerGear, ADesignNamesItsProductAndWhereItsKnobsStand)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_AMPLIFIER);
    rig_.set_parameter(slot, "master", 0.25f);

    const SushiDSP::GearDesign design = rig_.gear_design(slot);

    EXPECT_EQ(design.base, K_AMPLIFIER);
    EXPECT_FLOAT_EQ(design.knobs.at("master"), 0.25f);
}

TEST_F(Small_RigControllerGear, AChangedPartStaysInTheSlot)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_AMPLIFIER);
    const std::string part = rig_.gear_inside(slot).value().parts.front().id;
    SushiDSP::GearDesign design = rig_.gear_design(slot);
    design.parts[part] = 1.25f;

    ASSERT_TRUE(rig_.set_gear_design(slot, design, reason_)) << reason_;

    EXPECT_FLOAT_EQ(rig_.gear_design(slot).parts.at(part), 1.25f);
}

TEST_F(Small_RigControllerGear, CodeInASlotIsHeard)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_BLANK_PEDAL);

    ASSERT_TRUE(load(slot, "double")) << reason_;

    EXPECT_FLOAT_EQ(played(), 2.0f);
}

TEST_F(Small_RigControllerGear, CodeThatIsRefusedLeavesTheSlotAsItWas)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_BLANK_PEDAL);
    ASSERT_TRUE(load(slot, "double")) << reason_;

    EXPECT_FALSE(load(slot, "unknown"));

    EXPECT_NE(reason_, "");
    EXPECT_EQ(rig_.gear_design(slot).programs.at("pedal").name, "double");
}

TEST_F(Small_RigControllerGear, CodeMovesItsKnobsToWhereTheyStart)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_BLANK_PEDAL);

    ASSERT_TRUE(load(slot, "knob")) << reason_;

    EXPECT_FLOAT_EQ(rig_.get_parameter(slot, "knob_1"), 0.75f);
}

TEST_F(Small_RigControllerGear, ANewNameBuildsNothingAnew)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_BLANK_PEDAL);
    ASSERT_TRUE(load(slot, "double")) << reason_;
    const std::size_t loads = programs().loads();
    const std::uint64_t revision = rig_.gear_revision(slot);
    SushiDSP::GearDesign design = rig_.gear_design(slot);
    design.name = "Doubler";

    ASSERT_TRUE(rig_.set_gear_design(slot, design, reason_)) << reason_;

    EXPECT_EQ(rig_.gear_design(slot).name, "Doubler");
    EXPECT_NE(rig_.gear_revision(slot), revision);
    EXPECT_EQ(programs().loads(), loads);
}

TEST_F(Small_RigControllerGear, StockGearIsHeardWithoutItsChangesAndKeepsThem)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_BLANK_PEDAL);
    ASSERT_TRUE(load(slot, "double")) << reason_;

    rig_.set_plays_stock(slot, true);

    EXPECT_FLOAT_EQ(played(), 1.0f);
    EXPECT_EQ(rig_.gear_design(slot).programs.size(), 1u);
}

TEST_F(Small_RigControllerGear, ARestoredSlotHasTheSameGear)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_BLANK_PEDAL);
    ASSERT_TRUE(load(slot, "double")) << reason_;

    const SlotId copy = rig_.restore(rig_.snapshot(slot).value(), false);

    EXPECT_EQ(rig_.gear_design(copy), rig_.gear_design(slot));
    EXPECT_NE(rig_.gear_revision(copy), rig_.gear_revision(slot));
}

TEST_F(Small_RigControllerGear, GearThatCannotBeOpenedHasNothingInside)
{
    const SlotId slot = TestSupport::append_slot(rig_, "sushidsp.dt3");

    const GearInside inside = rig_.gear_inside(slot).value();

    EXPECT_TRUE(inside.parts.empty());
    EXPECT_TRUE(inside.sockets.empty());
}

TEST_F(Small_RigControllerGear, ACheckPlaysTheGearInTheSlot)
{
    const SlotId slot = TestSupport::append_slot(rig_, K_BLANK_PEDAL);
    ASSERT_TRUE(load(slot, "double")) << reason_;

    const auto report = rig_.check_gear(slot, reason_);

    ASSERT_TRUE(report.has_value()) << reason_;
    EXPECT_EQ(report->verdict, SushiDSP::BakeVerdict::Passed);
}
