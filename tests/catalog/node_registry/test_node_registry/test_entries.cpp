/**************************************************************************/
/* test_entries.cpp                                                       */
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
 * @file test_entries.cpp
 * @brief Tests that NodeRegistry lists and builds the registered nodes.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_host.hpp>
#include <SushiDSP/nodes/routing/mixer_node.hpp>
#include <SushiDSP/catalog/node_registry/node_registry.hpp>

namespace
{

    const SushiDSP::PrepareInfo kPrepare{48000.0, 256, 1};

    /** The category a product is listed under, found by its id. */
    const SushiDSP::NodeEntry* find_entry(const char* id)
    {
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            if (std::strcmp(entry.descriptor->id, id) == 0)
            {
                return &entry;
            }
        }
        return nullptr;
    }

    /** A product the registry lists, with the category it is listed under and its role in a rig. */
    struct ListedProduct
    {
            const char* id;
            const char* category;
            SushiDSP::NodeRole role;
    };

    /** A product make_node builds by id, with the ports the built node declares. */
    struct BuiltProduct
    {
            const char* id;
            std::uint32_t input_channels;
            std::uint32_t output_channels;
    };

    const ListedProduct kListedProducts[] = {
        {"sushidsp.tubedreamer", "Distortion", SushiDSP::NodeRole::Pedal},
        {"sushidsp.dt3", "Delay", SushiDSP::NodeRole::Pedal},
        {"sushidsp.noise_gate", "Dynamics", SushiDSP::NodeRole::Pedal},
        {"sushidsp.pitch_shifter", "Pitch", SushiDSP::NodeRole::Pedal},
        {"sushidsp.jmc80", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.amp5051", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.mark2k", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.hv4", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.jmc90", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.mark5k", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.dual_rektifier", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.triple_rektifier", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.triple_krown", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.blank_amplifier", "Amp", SushiDSP::NodeRole::Amplifier},
        {"sushidsp.blank_pedal", "Your own", SushiDSP::NodeRole::Pedal},
        {"sushidsp.program_eq", "Equalizer", SushiDSP::NodeRole::RackUnit},
        {"sushidsp.fet_limiter", "Dynamics", SushiDSP::NodeRole::RackUnit},
        {"sushidsp.cabinet", "Cabinet", SushiDSP::NodeRole::Cabinet},
        {"sushidsp.splitter", "Routing", SushiDSP::NodeRole::Internal},
        {"sushidsp.mixer", "Routing", SushiDSP::NodeRole::Internal},
        {"sushidsp.room", "Room", SushiDSP::NodeRole::Internal},
    };

    const BuiltProduct kBuiltProducts[] = {
        {"sushidsp.tubedreamer", 1u, 1u},
        {"sushidsp.jmc80", 1u, 1u},
        {"sushidsp.amp5051", 1u, 1u},
        {"sushidsp.mark2k", 1u, 1u},
        {"sushidsp.hv4", 1u, 1u},
        {"sushidsp.jmc90", 1u, 1u},
        {"sushidsp.mark5k", 1u, 1u},
        {"sushidsp.dual_rektifier", 1u, 1u},
        {"sushidsp.triple_rektifier", 1u, 1u},
        {"sushidsp.triple_krown", 1u, 1u},
        {"sushidsp.blank_amplifier", 1u, 1u},
        {"sushidsp.blank_pedal", 1u, 1u},
        {"sushidsp.noise_gate", 1u, 1u},
        {"sushidsp.pitch_shifter", 1u, 1u},
        {"sushidsp.dt3", 1u, 1u},
        {"sushidsp.program_eq", 1u, 1u},
        {"sushidsp.fet_limiter", 1u, 1u},
        {"sushidsp.splitter", 1u, 1u},
        {"sushidsp.mixer", static_cast<std::uint32_t>(SushiDSP::MixerNode::K_MAX_FAN_IN), 1u},
        {"sushidsp.cabinet", 1u, 1u},
        {"sushidsp.microphone", 1u, 1u},
        {"sushidsp.room", 6u, 2u},
    };

    std::string id_suffix(const char* id)
    {
        std::string name(id);
        return name.substr(name.find('.') + 1);
    }

    /** A choice of a registered product, with the name its case goes by. */
    struct NamedChoice
    {
            std::string name;
            const SushiDSP::ParameterDescriptor* choice;
    };

    /** Every parameter of every registered product that is a choice. */
    std::vector<NamedChoice> registered_choices()
    {
        std::vector<NamedChoice> choices;
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            for (std::size_t index = 0; index < entry.descriptor->parameter_count; ++index)
            {
                const SushiDSP::ParameterDescriptor& parameter =
                    entry.descriptor->parameters[index];
                if (parameter.kind == SushiDSP::ParamKind::Choice)
                {
                    choices.push_back(
                        {id_suffix(entry.descriptor->id) + "_" + parameter.id, &parameter});
                }
            }
        }
        return choices;
    }

} // namespace

class Small_NodeRegistryListing : public ::testing::TestWithParam<ListedProduct>
{
};

TEST_P(Small_NodeRegistryListing, ListsTheProductUnderItsCategoryAndRole)
{
    const SushiDSP::NodeEntry* entry = find_entry(GetParam().id);
    ASSERT_NE(entry, nullptr);
    EXPECT_STREQ(entry->category.name, GetParam().category);
    EXPECT_EQ(entry->category.role, GetParam().role);
}

INSTANTIATE_TEST_SUITE_P(Products, Small_NodeRegistryListing, ::testing::ValuesIn(kListedProducts),
                         [](const ::testing::TestParamInfo<ListedProduct>& info)
                         {
                             return id_suffix(info.param.id);
                         });

class Small_NodeRegistryMake : public ::testing::TestWithParam<BuiltProduct>
{
};

TEST_P(Small_NodeRegistryMake, BuildsTheProductRegisteredUnderItsId)
{
    const BuiltProduct& product = GetParam();
    std::unique_ptr<SushiDSP::AudioNode> node = SushiDSP::make_node(product.id, kPrepare);

    ASSERT_NE(node, nullptr);
    EXPECT_STREQ(node->type_id(), product.id);
    EXPECT_EQ(node->ports().input_channels, product.input_channels);
    EXPECT_EQ(node->ports().output_channels, product.output_channels);
}

INSTANTIATE_TEST_SUITE_P(Products, Small_NodeRegistryMake, ::testing::ValuesIn(kBuiltProducts),
                         [](const ::testing::TestParamInfo<BuiltProduct>& info)
                         {
                             return id_suffix(info.param.id);
                         });

class Small_NodeRegistryChoice : public ::testing::TestWithParam<NamedChoice>
{
};

TEST_P(Small_NodeRegistryChoice, HasANameOfItsOwnForEachStep)
{
    const SushiDSP::ParameterDescriptor& choice = *GetParam().choice;
    const auto steps = static_cast<std::size_t>(choice.max - choice.min) + 1;
    ASSERT_NE(choice.choice_names, nullptr);

    const std::set<std::string> names(choice.choice_names, choice.choice_names + steps);

    EXPECT_EQ(names.size(), steps);
    EXPECT_EQ(names.count(""), 0u);
}

INSTANTIATE_TEST_SUITE_P(Products, Small_NodeRegistryChoice,
                         ::testing::ValuesIn(registered_choices()),
                         [](const ::testing::TestParamInfo<NamedChoice>& info)
                         {
                             return info.param.name;
                         });

TEST(Small_NodeRegistry, MakeNodeReturnsNullForUnknownId)
{
    EXPECT_EQ(SushiDSP::make_node("does.not.exist", kPrepare), nullptr);
}

TEST(Small_NodeRegistry, RoomBuiltByIdIsARoomHost)
{
    std::unique_ptr<SushiDSP::AudioNode> node = SushiDSP::make_node("sushidsp.room", kPrepare);

    ASSERT_NE(node, nullptr);
    EXPECT_NE(dynamic_cast<SushiDSP::room::RoomHost*>(node.get()), nullptr);
}

TEST(Small_NodeRegistry, RoomBuiltByIdReadsBackTheDirectDelayItWasSet)
{
    std::unique_ptr<SushiDSP::AudioNode> node = SushiDSP::make_node("sushidsp.room", kPrepare);
    ASSERT_NE(node, nullptr);

    node->set_parameter_for_control_thread("direct_delay", 1.0f);

    EXPECT_FLOAT_EQ(node->get_parameter("direct_delay"), 1.0f);
}
