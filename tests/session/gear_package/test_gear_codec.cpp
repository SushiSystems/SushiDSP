/**************************************************************************/
/* test_gear_codec.cpp                                                    */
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
 * @file test_gear_codec.cpp
 * @brief Tests how a changed piece of gear is written and read.
 * @author Mustafa Garip
 */

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <SushiDSP/session/gear_package/gear_codec.hpp>

namespace
{
    /// @brief Returns a design with everything set.
    SushiDSP::GearDesign full_design()
    {
        SushiDSP::GearDesign design;
        design.name = "Rack into a head";
        design.author = "Somebody";
        design.licence = "CC0-1.0";
        design.notes = "For rhythm.";
        design.base = "sushidsp.mark5k";
        design.parts = {{"v1a.plate_resistor", 1.5f}, {"v1a.tube", 2.0f}};
        design.programs["preamp"] = {
            "rack_preamp.wasm", std::make_shared<const std::string>(std::string("\0asm\1", 5))};
        design.knobs = {{"gain", 7.0f}};
        return design;
    }
} // namespace

TEST(Small_GearCodec, ADesignReadsBackAsItWasWritten)
{
    EXPECT_EQ(SushiDSP::gear_from_json(SushiDSP::gear_to_json(full_design())), full_design());
}

TEST(Small_GearCodec, WhatIsEmptyIsNotWritten)
{
    EXPECT_TRUE(SushiDSP::gear_to_json(SushiDSP::GearDesign()).empty());
}

TEST(Small_GearCodec, WhatIsNoNumberAndNoModuleIsLeftOut)
{
    const nlohmann::json object = {
        {"parts", {{"good", 2.0}, {"bad", "two"}}},
        {"programs", {{"send", {{"module", "not base64!"}}}, {"input", 5}, {"output", {}}}}};

    const SushiDSP::GearDesign design = SushiDSP::gear_from_json(object);

    EXPECT_EQ(design.parts, (SushiDSP::PartValues{{"good", 2.0f}}));
    EXPECT_TRUE(design.programs.empty());
}

TEST(Small_GearCodec, OnlyPartsAndCodeChangeTheCircuit)
{
    SushiDSP::GearDesign named;
    named.name = "Mine";
    named.knobs = {{"gain", 7.0f}};

    EXPECT_TRUE(SushiDSP::is_stock_circuit(named));
    EXPECT_FALSE(SushiDSP::is_stock_circuit(full_design()));
}
