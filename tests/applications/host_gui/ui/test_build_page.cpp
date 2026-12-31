/**************************************************************************/
/* test_build_page.cpp                                                    */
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
 * @file test_build_page.cpp
 * @brief Checks that the page a cabinet is built on edits its box and its speakers.
 * @author Mustafa Garip
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/build_page.hpp"
#include "ui/panel_library.hpp"

namespace
{
    constexpr ui::Vec2 K_PAGE{1130.0f, 490.0f};

    /// @brief Points at the knobs of the distance and the open back, the fourth and the fifth of
    /// seven under the box.
    constexpr ui::Vec2 K_DISTANCE{K_PAGE.x * 3.5f / 7.0f, K_PAGE.y - 84.0f + 40.0f};
    constexpr ui::Vec2 K_BACK{K_PAGE.x * 4.5f / 7.0f, K_PAGE.y - 84.0f + 40.0f};

    /// @brief Points at the tweed, the last but one of the coverings, 30 units apart.
    constexpr ui::Vec2 K_TWEED{K_PAGE.x - 8.0f - 2.0f * 30.0f + 12.0f, 74.0f};

    /// @brief Returns a cabinet that plays a recording, so no case solves a box.
    SushiDSP::CabinetDesign
    recorded(const std::string& file,
             SushiDSP::CabinetLayout layout = SushiDSP::CabinetLayout::OneByTwelve)
    {
        SushiDSP::CabinetDesign design = SushiDSP::computed_cabinet(layout);
        design.responses[0].file = file;
        return design;
    }

    /// @brief Holds the page over a cabinet.
    class Small_BuildPage : public TestSupport::RigProductsInMemoryRoomFiles
    {
        protected:
            Small_BuildPage()
                : rig_(rig({48000.0, 64, 1})),
                  cabinet_(TestSupport::append_slot(rig_, "sushidsp.cabinet"))
            {
                install(recorded(add_wav("edge.wav", {0.5f, 0.25f}, 48000.0)));
            }

            /// @brief Gives the cabinet a recipe and shows it.
            void install(const SushiDSP::CabinetDesign& design)
            {
                std::string reason;
                EXPECT_TRUE(rig_.set_cabinet_design(cabinet_, design, reason)) << reason;
                screen_.show();
            }

            /// @brief Returns the build the rig holds.
            SushiDSP::CabinetBuild build() const
            {
                return rig_.cabinet_design(cabinet_).build.value();
            }

            RigController rig_;
            RigController::SlotId cabinet_;
            ui::BuildPage page_{"no such folder"};
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    page_.draw(canvas, K_PAGE, rig_, cabinet_,
                                                               ui::panel_table().front().skin);
                                                }};
    };
} // namespace

TEST_F(Small_BuildPage, ALayoutIsChosenFromTheListUnderItsButton)
{
    const bool closed = !screen_.shows("4x12");
    screen_.click("Speakers: 1x12...");

    screen_.click("4x12");

    EXPECT_TRUE(closed);
    EXPECT_EQ(build().layout, SushiDSP::CabinetLayout::FourByTwelve);
    EXPECT_EQ(build().speakers.size(), 4u);
}

TEST_F(Small_BuildPage, TheKnobOfTheBackOpensIt)
{
    screen_.drag(K_BACK, {K_BACK.x, K_BACK.y - 60.0f});

    EXPECT_GT(build().back_opening, 0.1f);
}

TEST_F(Small_BuildPage, AKnobIsHeardWhenItIsLetGo)
{
    screen_.point(K_BACK);
    ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    screen_.point({K_BACK.x, K_BACK.y - 60.0f});

    screen_.point({K_BACK.x, K_BACK.y - 61.0f});

    EXPECT_EQ(build().back_opening, 0.0f);
}

TEST_F(Small_BuildPage, TheMenuOfASpeakerPutsAnotherOneThere)
{
    screen_.click("Lakes");

    screen_.click("Moss 50");

    EXPECT_EQ(build().speakers[0].model, "moss50");
}

TEST_F(Small_BuildPage, ASpeakerWhoseFileIsGoneIsNamed)
{
    SushiDSP::CabinetDesign design = recorded("memory/edge.wav");
    design.build->speakers[0].file = "memory/none.wav";

    install(design);

    EXPECT_TRUE(screen_.shows("not there"));
}

TEST_F(Small_BuildPage, ACabinetOfRecordingsAloneSaysHowToBuildABox)
{
    install(SushiDSP::cabinet_of("memory/edge.wav"));

    EXPECT_TRUE(screen_.shows("made of recorded responses alone"));
}

TEST_F(Small_BuildPage, TheKnobOfTheDistanceMovesTheSpeakersApart)
{
    install(recorded("memory/edge.wav", SushiDSP::CabinetLayout::TwoByTwelve));

    screen_.drag(K_DISTANCE, {K_DISTANCE.x, K_DISTANCE.y - 20.0f});

    EXPECT_GT(build().spacing_m,
              SushiDSP::layout_figures(SushiDSP::CabinetLayout::TwoByTwelve).spacing_m);
}

TEST_F(Small_BuildPage, ASingleSpeakerHasNoDistanceToTurn)
{
    EXPECT_FALSE(screen_.shows("Speaker distance"));
    EXPECT_TRUE(screen_.shows("Depth"));
}

TEST_F(Small_BuildPage, ACoveringIsChosenByItsSwatch)
{
    screen_.click(K_TWEED);

    EXPECT_EQ(rig_.cabinet_design(cabinet_).finish, "tweed");
}
