/**************************************************************************/
/* test_mixer_view.cpp                                                    */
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
 * @file test_mixer_view.cpp
 * @brief Checks that a strip of the mixer edits the slots it stands for.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <set>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/in_memory_slots.hpp"
#include "ui/mixer_view.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1130.0f, 540.0f};
    constexpr float K_MIDDLE = 0.5f * K_VIEW.x;

    /// @brief Holds the middles of a strip's lowest row of switches and of the row over it.
    constexpr float K_FLAGS_Y = 454.0f;
    constexpr float K_FAR_Y = 426.0f;

    constexpr ui::SlotId K_STRIP = 4;
    constexpr ui::SlotId K_MICROPHONE = 5;
    constexpr ui::SlotId K_BUS = 6;
    constexpr ui::SlotId K_ROOM = 7;

    /// @brief Holds half the way from one of a strip's switches to the next: the four of them stand
    /// round the strip's middle.
    constexpr float K_HALF_STEP = 13.5f;

    /// @brief Holds the place of the room's own power, at the right end of its heading.
    constexpr ui::Vec2 K_ROOM_POWER{K_MIDDLE + 79.0f - 12.0f, 18.0f};

    /// @brief Holds a desk with one microphone's strip and counts what is asked of it.
    class OneStripDesk final : public MixerDesk
    {
        public:
            std::vector<ui::MixerGroup> strips() const override
            {
                ui::MixerStrip strip;
                strip.kind = ui::MixerStripKind::Microphone;
                strip.label = "MS 57";
                strip.strip = K_STRIP;
                strip.microphone = K_MICROPHONE;
                strip.flags = ui::MixerFlags{K_BUS, 0};
                strip.power = K_STRIP;
                ui::MixerGroup group;
                group.kind = ui::MixerGroupKind::Room;
                group.power = K_ROOM;
                group.strips = {strip};
                return empty ? std::vector<ui::MixerGroup>() : std::vector<ui::MixerGroup>{group};
            }

            bool is_switched_off(ui::SlotId slot) const override
            {
                return off.count(slot) != 0;
            }

            void set_switched_off(ui::SlotId slot, bool switched_off) override
            {
                if (switched_off)
                {
                    off.insert(slot);
                }
                else
                {
                    off.erase(slot);
                }
            }

            float take_strip_peak(ui::SlotId) override
            {
                return 0.0f;
            }

            void remove_microphone(ui::SlotId microphone) override
            {
                removed = microphone;
            }

            void rewire() override
            {
                ++rewired;
            }

            std::set<ui::SlotId> off;          ///< Holds what is switched off.
            bool empty = false;                ///< True for a rig without gear.
            std::optional<ui::SlotId> removed; ///< Holds the microphone taken out.
            int rewired = 0;                   ///< Counts the rewirings.
    };

    /// @brief Holds the mixer over that desk; its one strip stands in the middle.
    class Small_MixerView : public ::testing::Test
    {
        protected:
            Small_MixerView()
            {
                slots_.add(K_STRIP, "sushidsp.channel_strip");
            }

            TestSupport::InMemorySlots slots_;
            OneStripDesk desk_;
            ui::MixerView view_;
            ui::Page page_ = ui::Page::Mixer;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    view_.draw(canvas, K_VIEW, slots_, desk_, page_);
                }};
    };
} // namespace

TEST_F(Small_MixerView, ARigWithoutGearIsSaidToHaveNone)
{
    desk_.empty = true;

    screen_.show();

    EXPECT_TRUE(screen_.shows("Put an amplifier in the chain first."));
}

TEST(Small_MixerViewCatalogue, AStripOfAnUnlistedProductShowsItsNameAndNoControl)
{
    const SushiDSP::InMemoryNodeCatalogue nothing_listed;
    TestSupport::InMemorySlots slots;
    slots.add(K_STRIP, "sushidsp.channel_strip");
    OneStripDesk desk;
    ui::MixerView view(nothing_listed);
    ui::Page page = ui::Page::Mixer;
    TestSupport::InMemoryScreen screen{[&](const ui::Canvas& canvas)
                                       {
                                           view.draw(canvas, K_VIEW, slots, desk, page);
                                       }};

    screen.show();

    EXPECT_TRUE(screen.shows("MS 57"));
    EXPECT_FALSE(screen.shows("Pan"));
}

TEST_F(Small_MixerView, AStripShowsThePanItsProductHas)
{
    screen_.show();

    EXPECT_TRUE(screen_.shows("Pan"));
}

TEST_F(Small_MixerView, ThePowerOfAStripSwitchesItOffAndOnAgain)
{
    const ui::Vec2 power{K_MIDDLE - 3.0f * K_HALF_STEP, K_FLAGS_Y};

    screen_.click(power);
    const std::set<ui::SlotId> once = desk_.off;
    screen_.click(power);

    EXPECT_EQ(once, std::set<ui::SlotId>{K_STRIP});
    EXPECT_TRUE(desk_.off.empty());
}

TEST_F(Small_MixerView, ThePowerOfARoomSwitchesTheWholeRoomOff)
{
    screen_.click(K_ROOM_POWER);

    EXPECT_EQ(desk_.off, std::set<ui::SlotId>{K_ROOM});
}

TEST_F(Small_MixerView, ThePowerOfAStripLeavesItsMuteAsItWas)
{
    screen_.click(ui::Vec2{K_MIDDLE - 3.0f * K_HALF_STEP, K_FLAGS_Y});

    EXPECT_EQ(slots_.get_parameter(K_BUS, "mute_0"), 0.0f);
}

TEST_F(Small_MixerView, TheMuteOfAStripIsAParameterOfItsBus)
{
    screen_.click(ui::Vec2{K_MIDDLE - K_HALF_STEP, K_FLAGS_Y});

    EXPECT_EQ(slots_.get_parameter(K_BUS, "mute_0"), 1.0f);
}

TEST_F(Small_MixerView, TheSoloOfAStripIsAParameterOfItsBus)
{
    screen_.click(ui::Vec2{K_MIDDLE + K_HALF_STEP, K_FLAGS_Y});

    EXPECT_EQ(slots_.get_parameter(K_BUS, "solo_0"), 1.0f);
}

TEST_F(Small_MixerView, AMicrophonesPolarityIsItsOwn)
{
    screen_.click(ui::Vec2{K_MIDDLE + 3.0f * K_HALF_STEP, K_FLAGS_Y});

    EXPECT_EQ(slots_.get_parameter(K_MICROPHONE, "polarity"), 1.0f);
}

TEST_F(Small_MixerView, AFaderDraggedUpRaisesTheStripsLevel)
{
    screen_.drag({K_MIDDLE, 260.0f}, {K_MIDDLE, 230.0f});

    EXPECT_GT(slots_.get_parameter(K_STRIP, "level"), 0.0f);
}

TEST_F(Small_MixerView, SendingAMicrophoneToTheFarStripWiresTheMixerAnew)
{
    screen_.click(ui::Vec2{K_MIDDLE - 14.0f, K_FAR_Y});

    EXPECT_EQ(slots_.get_parameter(K_MICROPHONE, "room"), 1.0f);
    EXPECT_EQ(desk_.rewired, 1);
}

TEST_F(Small_MixerView, TheCrossTakesTheMicrophoneOut)
{
    screen_.click(ui::Vec2{K_MIDDLE + 3.0f * K_HALF_STEP, K_FAR_Y});

    EXPECT_EQ(desk_.removed, K_MICROPHONE);
}

TEST_F(Small_MixerView, TheBarsCrossGoesBackToTheGear)
{
    screen_.click(ui::Vec2{K_VIEW.x - 37.0f, K_VIEW.y - 26.0f});

    EXPECT_EQ(page_, ui::Page::Gear);
}
