/**************************************************************************/
/* test_gear_art.cpp                                                      */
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
 * @file test_gear_art.cpp
 * @brief Checks how the pictures of gear are sized and which values they read.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <set>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "gear_catalogue.hpp"
#include "ui/gear_art.hpp"

namespace
{
    using SushiDSP::room::CabinetKind;

    /// @brief Returns the catalogue entry of a product.
    const GearItem& gear(const char* product, std::optional<CabinetKind> cabinet = std::nullopt)
    {
        return gear_catalogue().at(find_gear(product, cabinet).value());
    }

    /// @brief Returns the parameters a panel has a control for.
    std::set<std::string> parameters_on(const ui::PanelDescriptor& panel)
    {
        std::set<std::string> ids;
        for (const ui::ControlPlacement& control : panel.controls)
        {
            ids.insert(control.param_id);
        }
        return ids;
    }
} // namespace

TEST(Small_GearArt, APictureReadsEveryControlOfItsPanel)
{
    const GearItem& item = gear("sushidsp.jmc80");
    std::set<std::string> read;
    ui::GearDrawing drawing;
    drawing.item = &item;
    drawing.value = [&read](const SushiDSP::ParameterDescriptor& param)
    {
        read.insert(param.id);
        return param.default_value;
    };

    const TestSupport::InMemoryScreen screen(
        [&drawing](const ui::Canvas& canvas)
        {
            ui::draw_gear(canvas, {0.0f, 0.0f, 900.0f, 400.0f}, drawing);
        });

    EXPECT_EQ(read, parameters_on(ui::panel_of(item)));
}

TEST(Small_GearArt, TheRearOfAnAmplifierHasTheTrimAndTheLevelTheFrontHasNot)
{
    ui::GearDrawing drawing;
    drawing.item = &gear("sushidsp.jmc80");
    const std::set<std::string> on_the_front = parameters_on(ui::panel_in(drawing));

    drawing.side = ui::GearSide::Rear;

    EXPECT_EQ(parameters_on(ui::panel_in(drawing)),
              (std::set<std::string>{"input_trim", "output"}));
    EXPECT_EQ(on_the_front.count("input_trim") + on_the_front.count("output"), 0u);
}

TEST(Small_GearArt, GearWithoutARearShowsItsFront)
{
    ui::GearDrawing drawing;
    drawing.item = &gear("sushidsp.tubedreamer");
    drawing.side = ui::GearSide::Rear;

    EXPECT_EQ(&ui::panel_in(drawing), &ui::panel_of(*drawing.item));
}

TEST(Small_GearArt, TwoCabinetsAreDrawnToOneScale)
{
    const char* const product = "sushidsp.cabinet";
    const ui::Vec2 small = ui::gear_size(gear(product, CabinetKind::OneByTwelve));
    const ui::Vec2 large = ui::gear_size(gear(product, CabinetKind::FourByTwelve));
    const auto width_of = [](CabinetKind kind)
    {
        return SushiDSP::room::cabinet_preset(kind).geometry.baffle_width_m;
    };

    EXPECT_NEAR(large.x / small.x,
                width_of(CabinetKind::FourByTwelve) / width_of(CabinetKind::OneByTwelve), 1.0e-5);
}

TEST(Small_GearArt, AFrontCarriesTheProductsName)
{
    ui::GearDrawing drawing;
    drawing.item = &gear("sushidsp.program_eq");

    const TestSupport::InMemoryScreen screen(
        [&drawing](const ui::Canvas& canvas)
        {
            ui::draw_gear(canvas, {0.0f, 0.0f, 1000.0f, 280.0f}, drawing);
        });

    EXPECT_TRUE(screen.shows(drawing.item->name));
}

TEST(Small_GearArt, AnUnknownParameterIsNotFound)
{
    const SushiDSP::NodeDescriptor& node = ui::descriptor_of(gear("sushidsp.jmc80"));

    EXPECT_EQ(ui::parameter_of(node, "no such knob"), nullptr);
}
