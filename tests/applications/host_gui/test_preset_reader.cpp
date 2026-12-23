/**************************************************************************/
/* test_preset_reader.cpp                                                 */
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
 * @file test_preset_reader.cpp
 * @brief Checks that a preset is read whole before a rig is touched.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "applications/host_gui/rig_products.hpp"
#include "preset_format.hpp"
#include "preset_reader.hpp"
#include "preset_writer.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";

    class Small_PresetReader : public TestSupport::RigProducts
    {
        protected:
            /// @brief Reads a document on the fixture's catalogue.
            RigPlan read(const nlohmann::json& document) const
            {
                return read_rig_plan(document, info_, catalogue());
            }

            const SushiDSP::PrepareInfo info_{48000.0, 64, 1};
    };
} // namespace

TEST_F(Small_PresetReader, AWrittenRigIsBuiltAgainWithItsValues)
{
    SlotGraph source(info_, {}, catalogue());
    const SlotGraph::SlotId pedal = source.add_node(K_PEDAL, false);
    source.connect(pedal, source.add_node("sushidsp.dt3", false));
    source.set_parameter(pedal, "drive", 0.66f);
    const RigPlan plan = read(rig_to_json(source, catalogue()));

    SlotGraph target(info_, {}, catalogue());
    apply_rig_plan(plan, target);

    ASSERT_EQ(target.slot_order().size(), 2u);
    EXPECT_FLOAT_EQ(target.get_parameter(target.slot_order()[0], "drive"), 0.66f);
    EXPECT_EQ(target.edges().size(), 1u);
}

TEST_F(Small_PresetReader, AFormatOfTheFutureIsRefused)
{
    EXPECT_THROW(read({{"format", K_PRESET_FORMAT + 1}, {"nodes", nlohmann::json::array()}}),
                 std::runtime_error);
}

TEST_F(Small_PresetReader, ASlotOfAnUnlistedProductIsKeptWithItsValues)
{
    const nlohmann::json node = {{"id", 0}, {"type", "no.such.gear"}, {"params", {{"warp", 0.5}}}};

    const RigPlan plan =
        read({{"format", 3}, {"nodes", {node}}, {"edges", nlohmann::json::array()}});

    ASSERT_EQ(plan.slots.size(), 1u);
    EXPECT_EQ(plan.slots[0].snapshot.descriptor_id, "no.such.gear");
    EXPECT_FLOAT_EQ(plan.slots[0].snapshot.parameters.at("warp"), 0.5f);
}

TEST_F(Small_PresetReader, ApplyingAPlanReplacesWhatTheGraphHeld)
{
    SlotGraph target(info_, {}, catalogue());
    target.add_node("sushidsp.dt3");
    const nlohmann::json node = {{"id", 0}, {"type", K_PEDAL}, {"params", nlohmann::json::object()}};

    apply_rig_plan(read({{"format", 3}, {"nodes", {node}}, {"edges", nlohmann::json::array()}}),
                   target);

    ASSERT_EQ(target.slot_order().size(), 1u);
    EXPECT_EQ(target.descriptor_id(target.slot_order()[0]), K_PEDAL);
}
