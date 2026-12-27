/**************************************************************************/
/* test_gear_maker.cpp                                                    */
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
 * @file test_gear_maker.cpp
 * @brief Tests building gear with the parts and the code of a design.
 * @author Mustafa Garip
 */

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products.hpp"
#include "gear_maker.hpp"

namespace
{
    constexpr const char* K_BLANK_PEDAL = "sushidsp.blank_pedal";

    /// @brief Holds a maker that knows one program, whose knob starts off the middle.
    class Small_GearMaker : public TestSupport::RigProducts
    {
        protected:
            Small_GearMaker() : maker_({48000.0, 64, 1}, catalogue(), programs())
            {
                programs().add("knob", TestSupport::knob_program(
                                           {"tone", "Tone", "Hz", 100.0f, 300.0f, 250.0f}));
            }

            /// @brief Returns a design with code in the blank pedal's socket.
            static SushiDSP::GearDesign with_code(const std::string& module)
            {
                SushiDSP::GearDesign design;
                design.programs["pedal"] = TestSupport::code_file(module);
                return design;
            }

            GearMaker maker_;
            std::string reason_;
    };
} // namespace

TEST_F(Small_GearMaker, StockGearOpensWithItsPartsAndItsSockets)
{
    const auto inside = maker_.open("sushidsp.jmc80", {}, reason_);

    ASSERT_TRUE(inside.has_value()) << reason_;
    EXPECT_FALSE(inside->parts.empty());
    EXPECT_FALSE(inside->sockets.empty());
}

TEST_F(Small_GearMaker, AProductTheCatalogueLacksIsNamedInTheRefusal)
{
    EXPECT_FALSE(maker_.open("no.such.product", {}, reason_).has_value());

    EXPECT_NE(reason_.find("no.such.product"), std::string::npos);
    EXPECT_EQ(maker_.make("no.such.product", {}), nullptr);
}

TEST_F(Small_GearMaker, TheKnobsOfCodeAreFoundInsideWithWhereTheyStart)
{
    const auto inside = maker_.open(K_BLANK_PEDAL, with_code("knob"), reason_);

    ASSERT_TRUE(inside.has_value()) << reason_;
    ASSERT_EQ(inside->knobs.size(), 1u);
    EXPECT_EQ(inside->knobs[0].label, "Tone");
    EXPECT_FLOAT_EQ(inside->starts.at("knob_1"), 0.75f);
}

TEST_F(Small_GearMaker, CodeThatIsRefusedOpensNothingButStillPlaysStock)
{
    EXPECT_FALSE(maker_.open(K_BLANK_PEDAL, with_code("unknown"), reason_).has_value());

    EXPECT_NE(reason_, "");
    EXPECT_NE(maker_.make(K_BLANK_PEDAL, with_code("unknown")), nullptr);
}
