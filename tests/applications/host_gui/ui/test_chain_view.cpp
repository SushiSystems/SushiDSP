/**************************************************************************/
/* test_chain_view.cpp                                                    */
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
 * @file test_chain_view.cpp
 * @brief Checks what a click, a menu and a drop do to the chain.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/chain_layout.hpp"
#include "ui/chain_view.hpp"
#include "ui/gear_drag.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/widgets.hpp"

namespace
{
    /// @brief Holds the width of the chain types' buttons, left of the chain.
    constexpr float K_TYPES = 96.0f;

    /// @brief Holds an entry under the chain that offers a delay.
    constexpr ui::Rect K_OFFER{100.0f, 500.0f, 80.0f, 80.0f};

    /// @brief Holds the chain view as wide as the chain, which is then drawn at its own size.
    class Small_ChainView : public TestSupport::EditedRig
    {
        protected:
            /// @brief Returns where a point of the chain's layout is on the screen.
            static ui::Vec2 on_screen(ui::Vec2 point)
            {
                return {K_TYPES + point.x, point.y};
            }

            /// @brief Lays the chain out as the view does.
            ui::ChainLayout layout() const
            {
                return ui::lay_out_chain(chain_.topology(),
                                         [this](SlotId slot)
                                         {
                                             return gear_kind_of(rig_.descriptor_id(slot));
                                         });
            }

            /// @brief Returns where a slot stands on the screen.
            ui::Vec2 place_of(SlotId slot) const
            {
                const ui::ChainLayout chain = layout();
                return on_screen(std::find_if(chain.nodes.begin(), chain.nodes.end(),
                                              [slot](const ui::ChainNode& node)
                                              {
                                                  return node.slot == slot;
                                              })
                                     ->centre);
            }

            /// @brief Returns where a fixed box stands on the screen.
            ui::Vec2 place_of(ui::ChainBoxKind kind) const
            {
                const ui::ChainLayout chain = layout();
                return on_screen(std::find_if(chain.boxes.begin(), chain.boxes.end(),
                                              [kind](const ui::ChainBox& box)
                                              {
                                                  return box.kind == kind;
                                              })
                                     ->centre);
            }

            ui::Page page_ = ui::Page::Tuner;
            ui::GearFronts fronts_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const float width = layout().width;
                    ui::draw_chain_view(
                        canvas, {K_TYPES + width, ui::K_CHAIN_HEIGHT}, rig_, chain_,
                        fronts_.on(rig_),
                        [](SlotId, StockCabinet box)
                        {
                            return ui::picture_of(box);
                        },
                        page_);
                    ui::press_area(canvas, "offer", K_OFFER);
                    ui::offer_gear(canvas, find_gear("sushidsp.dt3", std::nullopt).value());
                }};
    };
} // namespace

TEST_F(Small_ChainView, AClickOnGearSelectsItAndShowsItsPage)
{
    const SlotId amplifier = slot_in(StageKind::Amplifier);

    screen_.click(place_of(amplifier));

    EXPECT_EQ(chain_.selected(), amplifier);
    EXPECT_EQ(page_, ui::Page::Gear);
}

TEST_F(Small_ChainView, TheMixerBoxOpensTheMixer)
{
    screen_.click(place_of(ui::ChainBoxKind::Mixer));

    EXPECT_EQ(page_, ui::Page::Mixer);
}

TEST_F(Small_ChainView, AClickOnTheDirectBoxLetsThePathBeHeard)
{
    ASSERT_TRUE(chain_.is_direct_muted());

    screen_.click(place_of(ui::ChainBoxKind::Direct));

    EXPECT_FALSE(chain_.is_direct_muted());
}

TEST_F(Small_ChainView, AClickOnTheDirectBoxMutesAPathThatIsHeard)
{
    chain_.toggle_direct_mute();

    screen_.click(place_of(ui::ChainBoxKind::Direct));

    EXPECT_TRUE(chain_.is_direct_muted());
}

TEST_F(Small_ChainView, TheDirectPathsCableIsDrawnOnlyWhileItIsHeard)
{
    const ui::Color glow = ui::with_opacity(ui::palette().direct_cable, 0.16f);
    const bool is_drawn_muted = screen_.paints(glow);

    chain_.toggle_direct_mute();
    screen_.show();

    EXPECT_FALSE(is_drawn_muted);
    EXPECT_TRUE(screen_.paints(glow));
}

TEST_F(Small_ChainView, TheRightButtonChoosesWhereTheDirectPathLeaves)
{
    screen_.click(place_of(ui::ChainBoxKind::Direct), ImGuiMouseButton_Right);

    screen_.click("Direct after the pedals");

    EXPECT_EQ(chain_.topology().di_tap(), DiTap::Effects);
}

TEST_F(Small_ChainView, TheMenuOfAPlaceRemovesItsGear)
{
    screen_.click(place_of(slot_in(StageKind::Preamp)), ImGuiMouseButton_Right);

    screen_.click("Remove");

    EXPECT_TRUE(chain_.topology().stage({StageKind::Preamp, 0}).empty());
}

TEST_F(Small_ChainView, TheSecondChainTypePutsASecondPathInTheRig)
{
    screen_.click(ui::Vec2{51.0f, 120.0f});

    EXPECT_EQ(chain_.topology().chain_type(), ChainType::TwoWay);
}

TEST_F(Small_ChainView, GearDroppedBetweenTwoPlacesIsPutThere)
{
    const std::vector<ui::ChainGap> gaps = layout().gaps;
    const ui::ChainGap gap = *std::find_if(gaps.begin(), gaps.end(),
                                           [](const ui::ChainGap& candidate)
                                           {
                                               return candidate.open;
                                           });

    screen_.drag(K_OFFER.centre(), on_screen(gap.centre));

    EXPECT_EQ(rig_.descriptor_id(chain_.topology().stage(gap.address).at(gap.index)),
              "sushidsp.dt3");
}

TEST_F(Small_ChainView, GearDraggedToAnEmptyPlaceLeavesTheChain)
{
    const ui::Vec2 pedal = place_of(slot_in(StageKind::Preamp));

    screen_.drag(pedal, {pedal.x, pedal.y - 100.0f});

    EXPECT_TRUE(chain_.topology().stage({StageKind::Preamp, 0}).empty());
}

TEST_F(Small_ChainView, GearLetGoOverGearItCannotReplaceStays)
{
    screen_.drag(place_of(slot_in(StageKind::Preamp)), place_of(slot_in(StageKind::Amplifier)));

    EXPECT_EQ(chain_.topology().stage({StageKind::Preamp, 0}).size(), 1u);
    EXPECT_EQ(chain_.topology().stage({StageKind::Amplifier, 0}).size(), 1u);
}

TEST_F(Small_ChainView, ARefusalIsShownUntilItIsClickedAway)
{
    chain_.place(gear("sushidsp.dt3"), {StageKind::Amplifier, 0}, 0);
    ASSERT_NE(chain_.error(), "");
    screen_.show();

    screen_.click(ui::Vec2{0.5f * (K_TYPES + layout().width), 24.0f});

    EXPECT_EQ(chain_.error(), "");
}
