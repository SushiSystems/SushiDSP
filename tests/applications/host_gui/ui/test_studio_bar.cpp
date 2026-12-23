/**************************************************************************/
/* test_studio_bar.cpp                                                    */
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
 * @file test_studio_bar.cpp
 * @brief Checks where the bar under the rooms sends a cabinet.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/studio_bar.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1130.0f, 490.0f};

    /// @brief Holds the bar with the starter rig's cabinet selected.
    class Small_StudioBar : public TestSupport::EditedRig
    {
        protected:
            Small_StudioBar()
            {
                editor_.select(slot_in(StageKind::Cabinet));
                screen_.show();
            }

            ui::StudioStage stage_;
            ui::StudioSelection selection_;
            ui::Page page_ = ui::Page::Gear;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    std::vector<SushiDSP::Room::Arrangement> rooms;
                    for (std::size_t room = 0; room < editor_.room_count(); ++room)
                    {
                        rooms.push_back(editor_.room(room));
                    }
                    stage_.show(std::move(rooms), std::nullopt);
                    ui::draw_studio_bar(canvas, K_VIEW, stage_, selection_,
                                        {editor_, editor_, rig_}, page_);
                }};
    };
} // namespace

TEST_F(Small_StudioBar, TheMixerButtonOpensTheMixer)
{
    screen_.click(ui::Vec2{K_VIEW.x - 37.0f, K_VIEW.y - 26.0f});

    EXPECT_EQ(page_, ui::Page::Mixer);
}

TEST_F(Small_StudioBar, ACabinetAloneInItsRoomIsNotOfferedAnotherOfItsOwn)
{
    EXPECT_TRUE(screen_.shows("Stands in"));
    EXPECT_FALSE(screen_.shows("+ Isolate"));
}

TEST_F(Small_StudioBar, IsolatingACabinetGivesItARoomOfItsOwn)
{
    editor_.place(gear("sushidsp.cabinet"), {StageKind::Cabinet, 1}, 0);
    ASSERT_EQ(editor_.room_count(), 1u) << editor_.error();
    screen_.show();

    screen_.click("+ Isolate");

    EXPECT_EQ(editor_.room_count(), 2u);
}
