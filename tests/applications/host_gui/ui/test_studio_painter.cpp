/**************************************************************************/
/* test_studio_painter.cpp                                                */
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
 * @file test_studio_painter.cpp
 * @brief Checks what is written over the rooms and how a selection is marked.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/studio_painter.hpp"

namespace
{
    using SushiDSP::Room::Arrangement;
    using SushiDSP::room::RoomKind;

    constexpr ui::Rect K_VIEW{0.0f, 0.0f, 1000.0f, 600.0f};

    /// @brief Returns a shipped room with one microphone in it.
    Arrangement with_a_microphone(RoomKind kind)
    {
        Arrangement room = Arrangement::from_scene(SushiDSP::room::room_preset(kind).scene());
        SushiDSP::Room::MicrophonePlacement microphone;
        microphone.id = 9;
        microphone.pose = {{1.0, 1.0, 0.5}, 0.0};
        std::string refusal;
        EXPECT_TRUE(room.add_microphone(microphone, refusal)) << refusal;
        return room;
    }

    /// @brief Holds a bathroom beside a garage.
    class Small_StudioPainter : public ::testing::Test
    {
        protected:
            Small_StudioPainter()
            {
                stage_.show({with_a_microphone(RoomKind::Bathroom),
                             with_a_microphone(RoomKind::Garage)},
                            std::nullopt);
                stage_.frame(K_VIEW, K_VIEW.inset(40.0f));
                screen_.show();
            }

            ui::StudioStage stage_;
            ui::StudioSelection selection_;
            std::optional<ui::StudioHand::Grip> hovered_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::draw_studio(canvas, K_VIEW, stage_, {selection_, hovered_, std::nullopt},
                                    std::vector<std::vector<ui::CabinetLook>>(2));
                }};
    };
} // namespace

TEST_F(Small_StudioPainter, EachOfSeveralRoomsCarriesItsNumberAndItsName)
{
    EXPECT_TRUE(screen_.shows("1  Bathroom"));
    EXPECT_TRUE(screen_.shows("2  Garage"));
}

TEST_F(Small_StudioPainter, ASelectedItemIsMarked)
{
    const int unmarked = screen_.triangles();
    selection_.item = ui::SceneItem{ui::SceneItemKind::Microphone, 9, {}, 0.0};

    screen_.show();

    EXPECT_GT(screen_.triangles(), unmarked);
}
