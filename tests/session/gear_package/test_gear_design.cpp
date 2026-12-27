/**************************************************************************/
/* test_gear_design.cpp                                                   */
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
 * @file test_gear_design.cpp
 * @brief Tests when two designs are one and when a design is the stock circuit.
 * @author Mustafa Garip
 */

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/session/gear_package/gear_design.hpp>

namespace
{
    /// @brief Returns a design with one part, one program and one knob.
    SushiDSP::GearDesign design(const std::string& module = "code")
    {
        SushiDSP::GearDesign made;
        made.name = "Hot";
        made.base = "sushidsp.hv4";
        made.parts = {{"v1a.plate_resistor", 1.5f}};
        made.programs = {{"preamp", {"my_preamp", std::make_shared<const std::string>(module)}}};
        made.knobs = {{"gain", 7.0f}};
        return made;
    }
} // namespace

TEST(Small_GearDesign, CodeIsComparedByWhatItHolds)
{
    EXPECT_TRUE(design("code") == design("code"));
    EXPECT_FALSE(design("code") == design("other"));
}

TEST(Small_GearDesign, AnotherPartValueIsAnotherDesign)
{
    SushiDSP::GearDesign other = design();
    other.parts["v1a.plate_resistor"] = 1.6f;

    EXPECT_FALSE(design() == other);
}

TEST(Small_GearDesign, AProductWithANameAndTurnedKnobsKeepsTheStockCircuit)
{
    SushiDSP::GearDesign knobs_only = design();
    knobs_only.parts.clear();
    knobs_only.programs.clear();

    EXPECT_TRUE(SushiDSP::is_stock_circuit(knobs_only));
    EXPECT_FALSE(SushiDSP::is_stock_circuit(design()));
}
