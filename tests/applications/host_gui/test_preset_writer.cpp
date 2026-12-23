/**************************************************************************/
/* test_preset_writer.cpp                                                 */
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
 * @file test_preset_writer.cpp
 * @brief Checks what a rig is written as in a preset document.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "applications/host_gui/rig_products.hpp"
#include "preset_format.hpp"
#include "preset_writer.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";

    /// @brief Holds a graph with one pedal in front of a delay.
    class Small_PresetWriter : public TestSupport::RigProducts
    {
        protected:
            Small_PresetWriter()
                : graph_({48000.0, 64, 1}, {}, catalogue()), pedal_(graph_.add_node(K_PEDAL, false)),
                  delay_(graph_.add_node("sushidsp.dt3", false))
            {
                graph_.connect(pedal_, delay_);
            }

            SlotGraph graph_;
            SlotGraph::SlotId pedal_;
            SlotGraph::SlotId delay_;
    };
} // namespace

TEST_F(Small_PresetWriter, ADocumentNamesTheFormatThisBuildWrites)
{
    EXPECT_EQ(rig_to_json(graph_, catalogue()).at("format"), K_PRESET_FORMAT);
}

TEST_F(Small_PresetWriter, EverySlotIsWrittenInChainOrder)
{
    const nlohmann::json nodes = rig_to_json(graph_, catalogue()).at("nodes");

    ASSERT_EQ(nodes.size(), 2u);
    EXPECT_EQ(nodes[0].at("type"), K_PEDAL);
    EXPECT_EQ(nodes[1].at("type"), "sushidsp.dt3");
}

TEST_F(Small_PresetWriter, OnlyABypassedSlotCarriesTheFlag)
{
    graph_.set_bypassed(pedal_, true);

    const nlohmann::json nodes = rig_to_json(graph_, catalogue()).at("nodes");

    EXPECT_EQ(nodes[0].at("bypassed"), true);
    EXPECT_FALSE(nodes[1].contains("bypassed"));
}
