/**************************************************************************/
/* test_cabinet_codec.cpp                                                 */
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
 * @file test_cabinet_codec.cpp
 * @brief Checks that a cabinet's recipe reads back as it was written.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <SushiDSP/session/gear_package/cabinet_codec.hpp>

namespace
{
    /// @brief Returns a cabinet with every setting away from rest.
    SushiDSP::CabinetDesign full_design()
    {
        SushiDSP::CabinetResponse response;
        response.name = "Edge";
        response.file = "irs/edge.wav";
        response.hash = "00ff";
        response.level_db = -3.0f;
        response.inverted = true;
        response.delay_ms = 0.25f;
        response.start_ms = 1.5f;
        response.length_ms = 80.0f;
        response.fade_ms = 12.0f;
        response.low_cut_hz = 90.0f;
        response.high_cut_hz = 7000.0f;
        response.muted = true;
        response.soloed = true;
        SushiDSP::CabinetDesign design;
        design.name = "Two and one";
        design.author = "Somebody";
        design.licence = "CC0-1.0";
        design.notes = "Close.";
        design.finish = "tweed";
        design.responses = {response, SushiDSP::cabinet_of("irs/cone.wav").responses[0]};
        design.low_cut_hz = 60.0f;
        design.high_cut_hz = 9000.0f;
        design.level_db = 2.0f;
        return design;
    }
} // namespace

TEST(Small_CabinetCodec, ARecipeReadsBackAsItWasWritten)
{
    const SushiDSP::CabinetDesign design = full_design();

    EXPECT_EQ(SushiDSP::cabinet_from_json(SushiDSP::cabinet_to_json(design)), design);
}

TEST(Small_CabinetCodec, WhatStandsAtRestIsNotWritten)
{
    const nlohmann::json object = SushiDSP::cabinet_to_json(SushiDSP::cabinet_of("a.wav"));

    EXPECT_FALSE(object.contains("level_db"));
    EXPECT_FALSE(object["responses"][0].contains("delay_ms"));
    EXPECT_FALSE(object["responses"][0].contains("muted"));
}

TEST(Small_CabinetCodec, ASettingOutsideItsRangeIsHeldAtTheEnd)
{
    const nlohmann::json object = {
        {"responses", {{{"file", "a.wav"}, {"delay_ms", 1.0e9}, {"level_db", "loud"}}}}};

    const SushiDSP::CabinetDesign design = SushiDSP::cabinet_from_json(object);

    ASSERT_EQ(design.responses.size(), 1u);
    EXPECT_EQ(design.responses[0].delay_ms, SushiDSP::CabinetResponse::K_LONGEST_DELAY_MS);
    EXPECT_EQ(design.responses[0].level_db, 0.0f);
}

TEST(Small_CabinetCodec, WhatIsNoObjectIsACabinetWithoutAResponse)
{
    EXPECT_EQ(SushiDSP::cabinet_from_json(nlohmann::json(3)), SushiDSP::CabinetDesign{});
}

TEST(Small_CabinetCodec, AComputedCabinetReadsBackAsItWasWritten)
{
    SushiDSP::CabinetDesign design =
        SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::TwoByTwelve);
    design.build->width_m = 0.8f;
    design.build->spacing_m = 0.35f;
    design.build->back_opening = 0.4f;
    design.build->lining = 0.3f;
    design.build->power_watts = 60.0f;
    design.build->speakers[1] = {"moss50", "irs/cone.wav", "00ff"};
    SushiDSP::ComputedMicrophone& microphone = *design.responses[0].microphone;
    microphone.speaker = 1;
    microphone.distance_mm = 120.0f;
    microphone.angle_deg = 20.0f;
    microphone.behind = true;
    microphone.capsule = SushiDSP::CapsuleKind::Cardioid;

    EXPECT_EQ(SushiDSP::cabinet_from_json(SushiDSP::cabinet_to_json(design)), design);
}

TEST(Small_CabinetCodec, ALayoutNoOneKnowsIsReadAsAFourByTwelve)
{
    nlohmann::json object =
        SushiDSP::cabinet_to_json(SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::TwoByTwelve));
    object["build"]["layout"] = "9x15";

    EXPECT_EQ(SushiDSP::cabinet_from_json(object).build->layout,
              SushiDSP::CabinetLayout::FourByTwelve);
}
