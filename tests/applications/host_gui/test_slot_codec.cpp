/**************************************************************************/
/* test_slot_codec.cpp                                                    */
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
 * @file test_slot_codec.cpp
 * @brief Checks that a slot's settings survive being written and read.
 * @author Mustafa Garip & Sushi Systems
 */

#include <memory>
#include <string>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "slot_codec.hpp"

TEST(Small_SlotCodec, ASlotReadsBackAsItWasWritten)
{
    SlotSnapshot slot;
    slot.descriptor_id = "sushidsp.cabinet";
    slot.parameters = {{"level", 0.25f}, {"mix", 1.0f}};
    slot.cabinet = SushiDSP::cabinet_of("irs/one.wav");
    slot.cabinet.responses[0].delay_ms = 0.5f;
    slot.bypassed = true;
    slot.switched_off = true;
    nlohmann::json object;

    write_slot(slot, object);
    const SlotSnapshot back = slot_from_json(object);

    EXPECT_EQ(back.descriptor_id, slot.descriptor_id);
    EXPECT_EQ(back.parameters, slot.parameters);
    EXPECT_EQ(back.cabinet, slot.cabinet);
    EXPECT_TRUE(back.bypassed);
    EXPECT_TRUE(back.switched_off);
}

TEST(Small_SlotCodec, WhatAPersonChangedInTheGearReadsBack)
{
    SlotSnapshot slot;
    slot.descriptor_id = "sushidsp.jmc80";
    slot.gear.name = "Mine";
    slot.gear.parts = {{"v1a.plate_resistor", 1.5f}};
    slot.gear.programs["preamp"] = {"rack.wasm", std::make_shared<const std::string>("module")};
    nlohmann::json object;

    write_slot(slot, object);

    EXPECT_EQ(slot_from_json(object).gear, slot.gear);
}

TEST(Small_SlotCodec, WhatIsNotSetIsNotWritten)
{
    SlotSnapshot slot;
    slot.descriptor_id = "sushidsp.dt3";
    nlohmann::json object;

    write_slot(slot, object);

    EXPECT_FALSE(object.contains("cabinet"));
    EXPECT_FALSE(object.contains("gear"));
    EXPECT_FALSE(object.contains("bypassed"));
    EXPECT_FALSE(object.contains("switched_off"));
}

TEST(Small_SlotCodec, ThePathOfAnOldPresetBecomesACabinetOfOneResponse)
{
    const nlohmann::json object = {
        {"type", "sushidsp.cabinet"}, {"params", {}}, {"cabinet_ir", "irs/one.wav"}};

    const SlotSnapshot slot = slot_from_json(object);

    EXPECT_EQ(slot.cabinet, SushiDSP::cabinet_of("irs/one.wav"));
}

TEST(Small_SlotCodec, AValueThatIsNoNumberIsLeftOut)
{
    const nlohmann::json object = {{"type", "x"}, {"params", {{"good", 1.5}, {"bad", "loud"}}}};

    const SlotSnapshot slot = slot_from_json(object);

    EXPECT_EQ(slot.parameters.size(), 1u);
    EXPECT_FLOAT_EQ(slot.parameters.at("good"), 1.5f);
}

TEST(Small_SlotCodec, AnObjectWithoutATypeIsRefused)
{
    EXPECT_THROW(slot_from_json(nlohmann::json::object()), nlohmann::json::exception);
}
