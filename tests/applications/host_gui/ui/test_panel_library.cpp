/**************************************************************************/
/* test_panel_library.cpp                                                 */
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
 * @file test_panel_library.cpp
 * @brief Tests that PanelLibrary returns a panel for every registered node.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <SushiDSP/catalog/node_registry/node_registry.hpp>

#include "ui/panel_library.hpp"

namespace
{
    /// @brief One node type a parameterised case runs for: a test-name-safe name and the id.
    struct NodeRow
    {
            std::string name;
            std::string id;
    };

    /// @brief Turns a node id into a name made of letters, digits and underscores.
    std::string safe_name(const std::string& id)
    {
        std::string name = id;
        for (char& letter : name)
        {
            letter = std::isalnum(static_cast<unsigned char>(letter)) != 0 ? letter : '_';
        }
        return name;
    }

    /// @brief Returns the row's name, for the parameterised test names.
    std::string row_name(const ::testing::TestParamInfo<NodeRow>& info)
    {
        return info.param.name;
    }

    /// @brief Makes a row of a node id.
    NodeRow row_of(const char* id)
    {
        return NodeRow{safe_name(id), id};
    }

    /// @brief One row per registered node whose category is the given one.
    std::vector<NodeRow> registered_rows(const char* category)
    {
        std::vector<NodeRow> rows;
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            if (category == nullptr || std::strcmp(entry.category.name, category) == 0)
            {
                rows.push_back(row_of(entry.descriptor->id));
            }
        }
        return rows;
    }

    /// @brief Makes a row of every panel drawn by hand.
    std::vector<NodeRow> panel_rows()
    {
        std::vector<NodeRow> rows;
        for (const ui::PanelDescriptor& panel : ui::panel_table())
        {
            rows.push_back(row_of(panel.descriptor_id));
        }
        return rows;
    }

    /// @brief Finds the registered descriptor of an id.
    /// @return The descriptor, or nullptr when the registry does not hold the id.
    const SushiDSP::NodeDescriptor* registered_descriptor(const std::string& id)
    {
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            if (id == entry.descriptor->id)
            {
                return entry.descriptor;
            }
        }
        return nullptr;
    }

    /// @brief Lists the parameter ids of a descriptor that a panel has no control for.
    std::vector<std::string> parameters_without_control(const ui::PanelDescriptor& panel,
                                                        const SushiDSP::NodeDescriptor& node)
    {
        std::vector<std::string> missing;
        for (std::uint16_t index = 0; index < node.parameter_count; ++index)
        {
            const char* id = node.parameters[index].id;
            bool placed = false;
            for (const ui::ControlPlacement& control : panel.controls)
            {
                placed = placed || std::strcmp(control.param_id, id) == 0;
            }
            if (!placed)
            {
                missing.push_back(id);
            }
        }
        return missing;
    }

    /// @brief Lists the control parameter ids of a panel that a descriptor does not declare.
    std::vector<std::string> controls_without_parameter(const ui::PanelDescriptor& panel,
                                                        const SushiDSP::NodeDescriptor& node)
    {
        std::vector<std::string> stray;
        for (const ui::ControlPlacement& control : panel.controls)
        {
            const char* id = control.param_id;
            bool declared = false;
            for (std::uint16_t index = 0; index < node.parameter_count; ++index)
            {
                declared = declared || std::strcmp(node.parameters[index].id, id) == 0;
            }
            if (!declared)
            {
                stray.push_back(id);
            }
        }
        return stray;
    }

    /// @brief Lists the parameter ids of the faders a panel draws, from left to right.
    std::vector<std::string> fader_ids(const ui::PanelDescriptor& panel)
    {
        std::vector<std::string> ids;
        for (const ui::ControlPlacement& control : panel.controls)
        {
            if (control.kind == ui::ControlKind::Fader)
            {
                ids.push_back(control.param_id);
            }
        }
        return ids;
    }

    /// @brief Returns half the width a control takes on its panel.
    float half_width(const ui::ControlPlacement& control)
    {
        const bool round = control.kind == ui::ControlKind::Knob ||
                           control.kind == ui::ControlKind::Selector;
        return round ? control.size : 10.0f;
    }

    /// @brief Returns half the height a control takes on its panel.
    float half_height(const ui::ControlPlacement& control)
    {
        const bool round = control.kind == ui::ControlKind::Knob ||
                           control.kind == ui::ControlKind::Selector;
        return round ? control.size : 0.5f * control.size;
    }

    /// @brief Counts the pairs of a panel's controls that cover each other.
    std::size_t overlaps(const ui::PanelDescriptor& panel)
    {
        std::size_t count = 0;
        for (std::size_t a = 0; a < panel.controls.size(); ++a)
        {
            for (std::size_t b = a + 1; b < panel.controls.size(); ++b)
            {
                const ui::ControlPlacement& left = panel.controls[a];
                const ui::ControlPlacement& right = panel.controls[b];
                const bool apart =
                    std::fabs(left.centre.x - right.centre.x) >=
                        half_width(left) + half_width(right) ||
                    std::fabs(left.centre.y - right.centre.y) >=
                        half_height(left) + half_height(right);
                count += apart ? 0u : 1u;
            }
        }
        return count;
    }

    /// @brief Counts the controls that reach past the edges of their panel.
    std::size_t outside(const ui::PanelDescriptor& panel)
    {
        std::size_t count = 0;
        for (const ui::ControlPlacement& control : panel.controls)
        {
            const bool within = control.centre.x - half_width(control) >= 0.0f &&
                                control.centre.x + half_width(control) <= panel.size.x &&
                                control.centre.y - half_height(control) >= panel.plate_y &&
                                control.caption_y <= panel.size.y;
            count += within ? 0u : 1u;
        }
        return count;
    }

    /// @brief Returns the panel drawn by hand for a node, or the one built for it.
    ui::PanelDescriptor panel_of(const SushiDSP::NodeDescriptor& node)
    {
        const ui::PanelDescriptor* drawn = ui::panel_for(node.id);
        return drawn != nullptr ? *drawn : ui::auto_panel(node);
    }
} // namespace

TEST(Small_PanelLibrary, PanelLibraryRegistryListsAtLeastOneAmplifier)
{
    EXPECT_FALSE(registered_rows("Amp").empty());
}

class Small_PanelLibraryAmplifier : public ::testing::TestWithParam<NodeRow>
{
};

TEST_P(Small_PanelLibraryAmplifier, AnAmplifierHasAHeadDrawnByHand)
{
    // The registry says which products are amplifiers. See tests/applications/host_gui/ui/README.md.
    const ui::PanelDescriptor* panel = ui::panel_for(GetParam().id);

    ASSERT_NE(panel, nullptr);
    EXPECT_EQ(panel->shape, ui::PanelShape::Head);
    EXPECT_GT(panel->size.x, panel->size.y);
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_PanelLibraryAmplifier,
                         ::testing::ValuesIn(registered_rows("Amp")), row_name);

class Small_PanelLibraryRackUnit : public ::testing::TestWithParam<NodeRow>
{
};

TEST_P(Small_PanelLibraryRackUnit, ARackUnitHasAWideFrontDrawnByHand)
{
    const ui::PanelDescriptor* panel = ui::panel_for(GetParam().id);

    ASSERT_NE(panel, nullptr);
    EXPECT_EQ(panel->shape, ui::PanelShape::Rack);
    EXPECT_GT(panel->size.x, 2.0f * panel->size.y);
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_PanelLibraryRackUnit,
                         ::testing::Values(row_of("sushidsp.program_eq"),
                                           row_of("sushidsp.fet_limiter")),
                         row_name);

TEST(Small_PanelLibrary, TheMarkIIKsEqualizerBandsAreFadersFromLowToHigh)
{
    const ui::PanelDescriptor* panel = ui::panel_for("sushidsp.mark2k");
    ASSERT_NE(panel, nullptr);

    const std::vector<std::string> expected{"eq_80", "eq_240", "eq_750", "eq_2200", "eq_6600"};
    EXPECT_EQ(fader_ids(*panel), expected);
}

TEST(Small_PanelLibrary, AProductWithNoDrawnPanelIsNotFound)
{
    EXPECT_EQ(ui::panel_for("sushidsp.not_a_real_node"), nullptr);
}

class Small_PanelLibraryTableEntry : public ::testing::TestWithParam<NodeRow>
{
};

TEST_P(Small_PanelLibraryTableEntry, ADrawnPanelNamesOnlyParametersItsProductDeclares)
{
    const SushiDSP::NodeDescriptor* node = registered_descriptor(GetParam().id);
    const ui::PanelDescriptor* panel = ui::panel_for(GetParam().id);
    ASSERT_NE(node, nullptr);
    ASSERT_NE(panel, nullptr);

    EXPECT_EQ(controls_without_parameter(*panel, *node), std::vector<std::string>{});
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_PanelLibraryTableEntry, ::testing::ValuesIn(panel_rows()),
                         row_name);

TEST(Small_PanelLibrary, ABuiltPanelPicksTheControlFromTheParametersKind)
{
    constexpr SushiDSP::ParameterDescriptor K_PARAMETERS[] = {
        {"a", "A", 0.0f, 1.0f, 0.0f, SushiDSP::ParamKind::Linear, ""},
        {"b", "B", 0.0f, 1.0f, 0.0f, SushiDSP::ParamKind::Boolean, ""},
        {"c", "C", 0.0f, 3.0f, 0.0f, SushiDSP::ParamKind::Choice, ""},
    };
    const SushiDSP::NodeDescriptor node{"test.node", "Test", K_PARAMETERS, 3, {1, 1}, nullptr};

    const ui::PanelDescriptor panel = ui::auto_panel(node);

    ASSERT_EQ(panel.controls.size(), 3u);
    EXPECT_EQ(panel.shape, ui::PanelShape::Pedal);
    EXPECT_EQ(panel.controls[0].kind, ui::ControlKind::Knob);
    EXPECT_EQ(panel.controls[1].kind, ui::ControlKind::Rocker);
    EXPECT_EQ(panel.controls[2].kind, ui::ControlKind::Selector);
}

class Small_PanelLibraryRegisteredNode : public ::testing::TestWithParam<NodeRow>
{
};

TEST_P(Small_PanelLibraryRegisteredNode, EveryParameterHasAControl)
{
    const SushiDSP::NodeDescriptor* node = registered_descriptor(GetParam().id);
    ASSERT_NE(node, nullptr);

    // Every parameter of every node has a control. See tests/applications/host_gui/ui/README.md.
    EXPECT_EQ(parameters_without_control(panel_of(*node), *node), std::vector<std::string>{});
}

TEST_P(Small_PanelLibraryRegisteredNode, ItsControlsStandApartInsideItsPanel)
{
    const SushiDSP::NodeDescriptor* node = registered_descriptor(GetParam().id);
    ASSERT_NE(node, nullptr);

    const ui::PanelDescriptor panel = panel_of(*node);

    EXPECT_EQ(overlaps(panel), 0u);
    EXPECT_EQ(outside(panel), 0u);
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_PanelLibraryRegisteredNode,
                         ::testing::ValuesIn(registered_rows(nullptr)), row_name);
