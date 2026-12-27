/**************************************************************************/
/* test_modifications.cpp                                                 */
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
 * @file test_modifications.cpp
 * @brief Tests what every product with parts and sockets owes a person who changes it.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/catalog/node_registry/node_registry.hpp>
#include <SushiDSP/foundation/core/modifiable_gear.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::AudioNode;
    using SushiDSP::GearModification;
    using SushiDSP::ModifiableGear;
    using SushiDSP::NodeDescriptor;
    using SushiDSP::NodeRole;
    using SushiDSP::Part;
    using SushiDSP::PartKind;

    constexpr double K_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief Builds a product that has not been prepared.
    std::unique_ptr<AudioNode> made(const NodeDescriptor& product)
    {
        return product.make({K_RATE, K_BLOCK, 1});
    }

    /// @brief Lists the products with a stock circuit a person can change.
    std::vector<const NodeDescriptor*> modifiable_products()
    {
        std::vector<const NodeDescriptor*> products;
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            const std::unique_ptr<AudioNode> node = made(*entry.descriptor);
            const bool is_blank =
                std::string(entry.descriptor->id).rfind("sushidsp.blank_", 0) == 0;
            if (!is_blank && dynamic_cast<const ModifiableGear*>(node.get()) != nullptr)
            {
                products.push_back(entry.descriptor);
            }
        }
        return products;
    }

    /// @brief Returns a product with changes, prepared.
    std::unique_ptr<AudioNode> changed(const NodeDescriptor& product, GearModification changes)
    {
        std::unique_ptr<AudioNode> node = made(product);
        dynamic_cast<ModifiableGear&>(*node).modify(std::move(changes));
        node->prepare({K_RATE, K_BLOCK, 1});
        return node;
    }

    /// @brief Returns what a product with changes makes of a quarter of a second of a low string.
    std::vector<float> played(const NodeDescriptor& product, const GearModification& changes)
    {
        std::unique_ptr<AudioNode> node = made(product);
        dynamic_cast<ModifiableGear&>(*node).modify(changes);
        return SushiDSP::measure::render(
            *node, SushiDSP::measure::sine_stimulus(110.0, K_RATE, 4096, 0.2f), K_RATE, K_BLOCK);
    }

    /// @brief Returns what the three-channel amplifier plays on channel 3 with a program of one
    /// knob, "gain", in place of its preamp and one of the panel's knobs moved.
    std::vector<float> played_with_gain_at(const char* knob, float value)
    {
        std::unique_ptr<AudioNode> node =
            SushiDSP::make_node("sushidsp.mark5k", {K_RATE, K_BLOCK, 1});
        dynamic_cast<ModifiableGear&>(*node).modify(
            {{}, {{"preamp", TestSupport::knob_program({"gain", "Gain", "", 0.0f, 1.0f, 0.5f})}}});
        node->set_parameter_for_control_thread(knob, value);
        return SushiDSP::measure::render(*node, std::vector<float>(1024, 0.0f), K_RATE, K_BLOCK);
    }

    /// @brief Returns every part of a product moved the same way: a value by a ratio, a choice to
    /// one of its ends.
    GearModification every_part_moved(const NodeDescriptor& product, float ratio)
    {
        const std::unique_ptr<AudioNode> stock = changed(product, {});
        GearModification moved;
        for (const Part& part : dynamic_cast<const ModifiableGear&>(*stock).parts())
        {
            moved.parts[part.id] = part.kind == PartKind::Choice
                                       ? (ratio > 1.0f ? part.highest : part.lowest)
                                       : std::clamp(ratio, part.lowest, part.highest);
        }
        return moved;
    }

    /// @brief Reports whether every sample is a finite number and one of them is not silence.
    bool sounds(const std::vector<float>& output)
    {
        return std::all_of(output.begin(), output.end(),
                           [](float sample)
                           {
                               return std::isfinite(sample);
                           }) &&
               std::any_of(output.begin(), output.end(),
                           [](float sample)
                           {
                               return std::fabs(sample) > 1.0e-6f;
                           });
    }

    class Small_ModifiableProduct : public ::testing::TestWithParam<const NodeDescriptor*>
    {
    };

    class Medium_ModifiableProduct : public ::testing::TestWithParam<const NodeDescriptor*>
    {
    };

    /// @brief Returns a product's id without what a test name may not hold.
    std::string product_name(const ::testing::TestParamInfo<const NodeDescriptor*>& product)
    {
        std::string name(product.param->id);
        std::replace(name.begin(), name.end(), '.', '_');
        return name;
    }
} // namespace

TEST(Small_ModifiableProducts, EveryAmplifierIsModifiable)
{
    for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
    {
        const std::unique_ptr<AudioNode> node = made(*entry.descriptor);
        EXPECT_TRUE(entry.category.role != NodeRole::Amplifier ||
                    dynamic_cast<const ModifiableGear*>(node.get()) != nullptr)
            << entry.descriptor->id;
    }
}

TEST(Small_ModifiableProducts, AWholePreampsGainIsTheOneOfTheChannelInUse)
{
    EXPECT_NE(played_with_gain_at("ch3_gain", 0.1f), played_with_gain_at("ch3_gain", 0.9f));
    EXPECT_EQ(played_with_gain_at("ch1_gain", 0.1f), played_with_gain_at("ch1_gain", 0.9f));
}

TEST_P(Small_ModifiableProduct, EveryPartAndSocketHasAnIdOfItsOwn)
{
    const std::unique_ptr<AudioNode> node = changed(*GetParam(), {});
    const auto& gear = dynamic_cast<const ModifiableGear&>(*node);
    std::set<std::string> parts, sockets;
    for (const Part& part : gear.parts())
    {
        EXPECT_TRUE(parts.insert(part.id).second) << part.id;
    }
    for (const SushiDSP::GearSocket& socket : gear.sockets())
    {
        EXPECT_TRUE(sockets.insert(socket.id).second) << socket.id;
    }
    EXPECT_FALSE(parts.empty());
    EXPECT_FALSE(sockets.empty());
}

TEST_P(Medium_ModifiableProduct, AnUnknownPartAndAnUnknownSocketChangeNothing)
{
    const GearModification unknown{{{"no.such_part", 2.0f}},
                                   {{"no_such_socket", TestSupport::scaling_program(0.0f)}}};

    EXPECT_EQ(played(*GetParam(), unknown), played(*GetParam(), {}));
}

TEST_P(Medium_ModifiableProduct, EveryPartMovedUpOrDownStillSounds)
{
    for (const float ratio : {0.5f, 2.0f})
    {
        EXPECT_TRUE(sounds(played(*GetParam(), every_part_moved(*GetParam(), ratio)))) << ratio;
    }
}

TEST_P(Medium_ModifiableProduct, AProgramInASocketTheSignalPassesIsHeard)
{
    const std::unique_ptr<AudioNode> stock = changed(*GetParam(), {});
    const std::vector<float> reference = played(*GetParam(), {});
    std::size_t channels = 0, heard_channels = 0;
    for (const SushiDSP::GearSocket& socket : dynamic_cast<const ModifiableGear&>(*stock).sockets())
    {
        const GearModification silenced{{},
                                        {{socket.id, TestSupport::writing_program(0.0f, true)}}};
        const bool is_heard = played(*GetParam(), silenced) != reference;
        const bool is_channel = socket.id.rfind("channel_", 0) == 0;
        channels += is_channel ? 1u : 0u;
        heard_channels += is_channel && is_heard ? 1u : 0u;
        EXPECT_TRUE(is_channel || is_heard) << socket.id;
    }

    // Only the channel the panel chooses is on the signal's way.
    EXPECT_EQ(heard_channels, std::min<std::size_t>(channels, 1u));
}

INSTANTIATE_TEST_SUITE_P(Catalogue, Small_ModifiableProduct,
                         ::testing::ValuesIn(modifiable_products()), product_name);
INSTANTIATE_TEST_SUITE_P(Catalogue, Medium_ModifiableProduct,
                         ::testing::ValuesIn(modifiable_products()), product_name);
