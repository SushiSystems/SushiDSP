/**************************************************************************/
/* test_silent_node.cpp                                                   */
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
 * @file test_silent_node.cpp
 * @brief Checks that the node in the place of what is off plays silence and nothing else.
 * @author Mustafa Garip & Sushi Systems
 */

#include <array>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/rig_graph.hpp>

#include "silent_node.hpp"

namespace
{
    constexpr std::uint32_t K_BLOCK = 32;
} // namespace

TEST(Small_SilentNode, EveryPortThatIsReadPlaysSilence)
{
    SilentNode node;
    std::vector<float> first(K_BLOCK, 0.5f);
    std::vector<float> last(K_BLOCK, 0.5f);
    float* const first_channels[1] = {first.data()};
    float* const last_channels[1] = {last.data()};
    std::array<float* const*, SushiDSP::RigGraph::K_MAX_OUTPUT_PORTS> table{};
    table.front() = first_channels;
    table.back() = last_channels;
    SushiDSP::ProcessContext context{first_channels, nullptr, K_BLOCK, 0.0, table.data()};

    node.process(context);

    EXPECT_EQ(first, std::vector<float>(K_BLOCK, 0.0f));
    EXPECT_EQ(last, std::vector<float>(K_BLOCK, 0.0f));
}

TEST(Small_SilentNode, ACallerWithoutAPortTableGetsSilenceToo)
{
    SilentNode node;
    std::vector<float> out(K_BLOCK, 0.5f);
    float* const channels[1] = {out.data()};
    SushiDSP::ProcessContext context{channels, nullptr, K_BLOCK, 0.0};

    node.process(context);

    EXPECT_EQ(out, std::vector<float>(K_BLOCK, 0.0f));
}
