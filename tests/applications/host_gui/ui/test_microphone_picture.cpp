/**************************************************************************/
/* test_microphone_picture.cpp                                            */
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
 * @file test_microphone_picture.cpp
 * @brief Tests the pictures of the shipped microphones.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/microphone_picture.hpp"

namespace
{
    /// @brief Returns the bytes of the corners a picture adds to a canvas.
    std::string corners_of(const ui::Canvas& canvas, SushiDSP::room::MicrophoneKind kind)
    {
        const ImVector<ImDrawVert>& corners = canvas.draw()->VtxBuffer;
        const int before = corners.Size;
        ui::draw_microphone_picture(canvas, {100.0f, 50.0f, 64.0f, 76.0f}, kind);
        return std::string(reinterpret_cast<const char*>(corners.Data + before),
                           static_cast<std::size_t>(corners.Size - before) * sizeof(ImDrawVert));
    }
} // namespace

TEST(Small_MicrophonePicture, EveryMicrophoneHasAPictureOfItsOwn)
{
    std::set<std::string> pictures;
    const TestSupport::InMemoryScreen screen(
        [&pictures](const ui::Canvas& canvas)
        {
            for (std::size_t kind = 0; kind < SushiDSP::room::K_MICROPHONE_KIND_COUNT; ++kind)
            {
                pictures.insert(
                    corners_of(canvas, static_cast<SushiDSP::room::MicrophoneKind>(kind)));
            }
        });

    EXPECT_EQ(pictures.size(), SushiDSP::room::K_MICROPHONE_KIND_COUNT);
}

TEST(Small_MicrophonePicture, APictureStaysInsideItsRectangle)
{
    ImVec2 low(1.0e9f, 1.0e9f);
    ImVec2 high(-1.0e9f, -1.0e9f);
    const TestSupport::InMemoryScreen screen(
        [&low, &high](const ui::Canvas& canvas)
        {
            const ImVector<ImDrawVert>& corners = canvas.draw()->VtxBuffer;
            const int before = corners.Size;
            ui::draw_microphone_picture(canvas, {100.0f, 50.0f, 64.0f, 76.0f},
                                        SushiDSP::room::MicrophoneKind::Ribbon4083);
            for (int corner = before; corner < corners.Size; ++corner)
            {
                low.x = std::min(low.x, corners[corner].pos.x);
                low.y = std::min(low.y, corners[corner].pos.y);
                high.x = std::max(high.x, corners[corner].pos.x);
                high.y = std::max(high.y, corners[corner].pos.y);
            }
        });

    EXPECT_GE(low.x, 99.0f);
    EXPECT_GE(low.y, 49.0f);
    EXPECT_LE(high.x, 165.0f);
    EXPECT_LE(high.y, 127.0f);
}
