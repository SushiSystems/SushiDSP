/**************************************************************************/
/* test_room_picture.cpp                                                  */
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
 * @file test_room_picture.cpp
 * @brief Checks that every shipped room has a picture inside its frame.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/room_picture.hpp"

namespace
{
    /// @brief Runs a case for one shipped room.
    class Small_RoomPicture : public ::testing::TestWithParam<std::size_t>
    {
    };
} // namespace

TEST_P(Small_RoomPicture, ARoomIsDrawnInItsFrameAlone)
{
    int before = 0;
    int after = 0;
    ImVec4 clip;
    const TestSupport::InMemoryScreen screen(
        [&](const ui::Canvas& canvas)
        {
            before = canvas.draw()->IdxBuffer.Size;
            ui::draw_room_picture(canvas, {100.0f, 50.0f, 130.0f, 80.0f},
                                  static_cast<SushiDSP::room::RoomKind>(GetParam()));
            after = canvas.draw()->IdxBuffer.Size;
            const ImVector<ImDrawCmd>& commands = canvas.draw()->CmdBuffer;
            clip = commands[std::max(0, commands.Size - 2)].ClipRect;
        });

    EXPECT_GT(after, before);
    EXPECT_EQ(clip.x, 100.0f);
    EXPECT_EQ(clip.y, 50.0f);
    EXPECT_EQ(clip.z, 230.0f);
    EXPECT_EQ(clip.w, 130.0f);
}

TEST(Small_FurniturePicture, EveryFurnishingIsDrawn)
{
    int before = 0;
    int after = 0;
    std::size_t item = 0;
    TestSupport::InMemoryScreen screen(
        [&](const ui::Canvas& canvas)
        {
            before = canvas.draw()->IdxBuffer.Size;
            ui::draw_furniture_picture(canvas, {100.0f, 50.0f, 130.0f, 80.0f},
                                       static_cast<SushiDSP::room::FurnitureId>(item));
            after = canvas.draw()->IdxBuffer.Size;
        });

    for (; item < SushiDSP::room::K_FURNITURE_COUNT; ++item)
    {
        screen.show();
        EXPECT_GT(after, before) << item;
    }
}

INSTANTIATE_TEST_SUITE_P(All, Small_RoomPicture,
                         ::testing::Range<std::size_t>(0, SushiDSP::room::K_ROOM_KIND_COUNT));
