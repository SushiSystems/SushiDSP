/**************************************************************************/
/* test_reset.cpp                                                         */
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
 * @file test_reset.cpp
 * @brief Tests that a product played and reset sounds like one that has never been played.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/catalog/node_registry/node_registry.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

namespace
{
    using SushiDSP::AudioNode;
    using SushiDSP::NodeDescriptor;

    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;
    constexpr std::size_t K_FRAMES = 2048;

    /// @brief Lists every product with one input and one output.
    std::vector<const NodeDescriptor*> mono_products()
    {
        std::vector<const NodeDescriptor*> result;
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            const SushiDSP::PortLayout& ports = entry.descriptor->ports;
            if (ports.input_channels == 1 && ports.output_channels == 1)
            {
                result.push_back(entry.descriptor);
            }
        }
        return result;
    }

    /// @brief Builds a product that is ready to play.
    std::unique_ptr<AudioNode> prepared(const NodeDescriptor& product)
    {
        const SushiDSP::PrepareInfo info{K_SAMPLE_RATE, K_BLOCK, 1};
        std::unique_ptr<AudioNode> node = product.make(info);
        node->prepare(info);
        return node;
    }

    /// @brief Plays @p input through a node block by block, without preparing it again.
    std::vector<float> play(AudioNode& node, const std::vector<float>& input)
    {
        std::vector<float> output(input.size(), 0.0f);
        for (std::size_t first = 0; first + K_BLOCK <= input.size(); first += K_BLOCK)
        {
            const float* const in[] = {input.data() + first};
            float* const out[] = {output.data() + first};
            SushiDSP::ProcessContext context{};
            context.inputs = in;
            context.outputs = out;
            context.frames = K_BLOCK;
            node.process(context);
        }
        return output;
    }

    /// @brief Returns a case's name: the product's id without its prefix.
    std::string product_name(const ::testing::TestParamInfo<const NodeDescriptor*>& info)
    {
        const std::string id = info.param->id;
        return id.substr(id.rfind('.') + 1);
    }

    /// @brief Holds the product each case tests.
    class Medium_NodeReset : public ::testing::TestWithParam<const NodeDescriptor*>
    {
    };
} // namespace

TEST_P(Medium_NodeReset, MakesTheNextRenderTheFirstOne)
{
    const std::vector<float> note =
        SushiDSP::measure::sine_stimulus(110.0, K_SAMPLE_RATE, K_FRAMES, 0.25f);
    const std::unique_ptr<AudioNode> played = prepared(*GetParam());
    const std::unique_ptr<AudioNode> fresh = prepared(*GetParam());
    play(*played, note);

    played->reset();

    EXPECT_EQ(play(*played, note), play(*fresh, note));
}

INSTANTIATE_TEST_SUITE_P(Registry, Medium_NodeReset, ::testing::ValuesIn(mono_products()),
                         product_name);
