/**************************************************************************/
/* test_cabinet_page.cpp                                                  */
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
 * @file test_cabinet_page.cpp
 * @brief Checks that the page of a cabinet's responses edits its recipe.
 * @author Mustafa Garip
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "package_shelf.hpp"
#include "ui/cabinet_page.hpp"
#include "ui/directory_listing.hpp"

namespace
{
    constexpr ui::Vec2 K_PAGE{1130.0f, 490.0f};

    /// @brief Holds the page over a cabinet with two responses.
    class Small_CabinetPage : public TestSupport::RigProductsInMemoryRoomFiles
    {
        protected:
            Small_CabinetPage()
                : rig_(rig({48000.0, 64, 1})),
                  cabinet_(TestSupport::append_slot(rig_, "sushidsp.cabinet"))
            {
                std::vector<float> late(40, 0.0f);
                late[24] = 0.5f;
                add_wav("edge.wav", {0.5f, 0.25f}, 48000.0);
                add_wav("cone.wav", late, 48000.0);
                EXPECT_EQ(page_.add_file(rig_, cabinet_, "memory/edge.wav"), "");
                EXPECT_EQ(page_.add_file(rig_, cabinet_, "memory/cone.wav"), "");
                screen_.show();
            }

            /// @brief Returns the responses of the cabinet.
            std::vector<SushiDSP::CabinetResponse> responses() const
            {
                return rig_.cabinet_design(cabinet_).responses;
            }

            RigController rig_;
            RigController::SlotId cabinet_;
            ui::InMemoryDirectorySource shelf_folder_;
            PackageShelf shelf_{"addons", text_files(), shelf_folder_};
            ui::CabinetPage page_{"no such folder"};
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    page_.draw(canvas, K_PAGE, rig_, shelf_,
                                                               cabinet_);
                                                }};
    };
} // namespace

TEST_F(Small_CabinetPage, EveryResponseHasARowWithItsFile)
{
    EXPECT_TRUE(screen_.shows("edge.wav"));
    EXPECT_TRUE(screen_.shows("cone.wav"));
}

TEST_F(Small_CabinetPage, TheMuteOfARowLeavesItsResponseOut)
{
    const ui::Vec2 name = screen_.place_of("edge.wav");

    screen_.click(ui::Vec2{265.0f, name.y - 11.0f});

    EXPECT_TRUE(responses()[0].muted);
    EXPECT_FALSE(responses()[1].muted);
}

TEST_F(Small_CabinetPage, AlignDelaysTheEarlierResponse)
{
    screen_.click("Align");

    const float first = responses()[0].delay_ms - responses()[1].delay_ms;
    EXPECT_NEAR(first, 0.5f, 0.03f);
}

TEST_F(Small_CabinetPage, TheMenuOfARowTakesItsResponseOut)
{
    screen_.click("edge.wav");
    screen_.click("Remove");

    ASSERT_EQ(responses().size(), 1u);
    EXPECT_EQ(responses()[0].file, "memory/cone.wav");
}

TEST_F(Small_CabinetPage, TheMenuOfARowCopiesItsResponse)
{
    screen_.click("edge.wav");
    screen_.click("Copy");

    ASSERT_EQ(responses().size(), 3u);
    EXPECT_EQ(responses()[1], responses()[0]);
}

TEST_F(Small_CabinetPage, AFileThatIsGoneIsNamedOnItsRow)
{
    SushiDSP::CabinetDesign design = rig_.cabinet_design(cabinet_);
    design.responses.push_back(SushiDSP::cabinet_of("memory/none.wav").responses[0]);
    std::string reason;
    ASSERT_TRUE(rig_.set_cabinet_design(cabinet_, design, reason)) << reason;

    screen_.show();

    EXPECT_TRUE(screen_.shows("The file is not there"));
}

TEST_F(Small_CabinetPage, AFileThatIsNoSoundIsRefusedAndTheCabinetStays)
{
    EXPECT_NE(page_.add_file(rig_, cabinet_, "memory/none.wav"), "");

    EXPECT_EQ(responses().size(), 2u);
}

TEST_F(Small_CabinetPage, ANinthResponseIsRefused)
{
    for (int more = 0; more < 6; ++more)
    {
        ASSERT_EQ(page_.add_file(rig_, cabinet_, "memory/edge.wav"), "");
    }

    EXPECT_NE(page_.add_file(rig_, cabinet_, "memory/edge.wav"), "");

    EXPECT_EQ(responses().size(), 8u);
}

TEST_F(Small_CabinetPage, ABakedCabinetStandsOnTheShelfWithItsSounds)
{
    SushiDSP::CabinetDesign design = rig_.cabinet_design(cabinet_);
    design.name = "Old cone";
    std::string reason;
    ASSERT_TRUE(rig_.set_cabinet_design(cabinet_, design, reason)) << reason;
    screen_.click("Bake...");

    screen_.click("Bake");

    const auto package = shelf_.open("addons/Old cone.sushidsp", reason);
    ASSERT_TRUE(package.has_value()) << reason;
    EXPECT_EQ(std::get<SushiDSP::PackagedCabinet>(*package).sounds.size(), 2u);
}
