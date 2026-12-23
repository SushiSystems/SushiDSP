/**************************************************************************/
/* test_unread_ports.cpp                                                  */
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
 * @file test_unread_ports.cpp
 * @brief Tests that RoomNode leaves out a receiver nothing reads and that the others do not notice.
 * @author Mustafa Garip & Sushi Systems
 */

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_node.hpp>

#include "nodes/room/test_room_node/room_node_rig.hpp"

namespace
{
    using namespace SushiDSP::test::room_node_rig;

    /// @brief Holds the blocks each render runs: 43 ms, past the direct sound and the first
    /// reflections of the garage.
    constexpr std::uint32_t K_BLOCKS = 8;

    /// @brief Holds what a render left on the listener's two channels and the microphone's one.
    struct Heard
    {
            std::vector<float> ears;       ///< Holds the left ear's blocks, each before its right.
            std::vector<float> microphone; ///< Holds the microphone.
    };

    /// @brief Renders an impulse through the garage, with a listener and a microphone in it.
    /// @param reads_ears False hands the node no channels for the listener's port.
    /// @param reads_microphone False hands it none for the microphone's.
    /// @return What the two ports carried; a port that was not read keeps the sentinel 9.
    Heard render_ports(bool reads_ears, bool reads_microphone)
    {
        const std::unique_ptr<SushiDSP::room::RoomNode> node =
            prepared_node(microphone_scene(), K_LISTENER_MICROPHONE);
        std::vector<float> input = impulse(K_BLOCKS * K_BLOCK);
        Heard heard{std::vector<float>(2 * input.size(), 9.0f),
                    std::vector<float>(input.size(), 9.0f)};
        for (std::uint32_t block = 0; block < K_BLOCKS; ++block)
        {
            const std::size_t at = static_cast<std::size_t>(block) * K_BLOCK;
            float* const left = heard.ears.data() + 2 * at;
            float* const ears[2] = {left, left + K_BLOCK};
            float* const microphone[1] = {heard.microphone.data() + at};
            std::array<float* const*, SushiDSP::room::RoomNode::K_OUTPUT_PORTS> ports{};
            ports[0] = reads_ears ? ears : nullptr;
            ports[1] = reads_microphone ? microphone : nullptr;
            const float* const inputs[1] = {input.data() + at};
            SushiDSP::ProcessContext context{ports[0], inputs, K_BLOCK, 0.0, ports.data()};
            node->process(context);
        }
        return heard;
    }

    /// @brief Holds the head every node of the cases reads.
    class Medium_RoomNodeUnreadPorts : public SphericalHeadTest
    {
    };
} // namespace

TEST_F(Medium_RoomNodeUnreadPorts, RoomNodeMicrophoneIsTheSameWhenNobodyReadsTheListener)
{
    const Heard both = render_ports(true, true);

    const Heard alone = render_ports(false, true);

    EXPECT_EQ(alone.microphone, both.microphone);
    EXPECT_GT(peak_of(both.microphone, 0, both.microphone.size()), 0.0);
}

TEST_F(Medium_RoomNodeUnreadPorts, RoomNodeListenerIsTheSameWhenNobodyReadsTheMicrophone)
{
    const Heard both = render_ports(true, true);

    const Heard alone = render_ports(true, false);

    EXPECT_EQ(alone.ears, both.ears);
    EXPECT_GT(peak_of(both.ears, 0, both.ears.size()), 0.0);
}

TEST_F(Medium_RoomNodeUnreadPorts, RoomNodeWithoutAnInputWritesOnlyThePortsThatAreRead)
{
    const std::unique_ptr<SushiDSP::room::RoomNode> node =
        prepared_node(microphone_scene(), K_LISTENER_MICROPHONE);
    std::vector<float> microphone(K_BLOCK, 9.0f);
    float* const channels[1] = {microphone.data()};
    std::array<float* const*, SushiDSP::room::RoomNode::K_OUTPUT_PORTS> ports{};
    ports[1] = channels;
    SushiDSP::ProcessContext context{nullptr, nullptr, K_BLOCK, 0.0, ports.data()};

    node->process(context);

    EXPECT_EQ(microphone, std::vector<float>(K_BLOCK, 0.0f));
}
