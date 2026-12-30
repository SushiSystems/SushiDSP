/**************************************************************************/
/* test_furniture_tiles.cpp                                               */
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
 * @file test_furniture_tiles.cpp
 * @brief Tests the furniture and the people that are dragged into a room.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/furniture.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/furniture_tiles.hpp"
#include "ui/room_drag.hpp"

namespace
{
    /// @brief Holds the list and whether anything of it was carried.
    class Small_FurnitureTiles : public ::testing::Test
    {
        protected:
            bool carried_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::draw_furniture_tiles(canvas, {0.0f, 0.0f, 300.0f, 700.0f});
                    carried_ = carried_ || ui::current_room_load().has_value();
                }};
    };
} // namespace

TEST_F(Small_FurnitureTiles, APieceIsDraggedOutOfIt)
{
    // A tile cuts a long name short, so the piece has a name that fits.
    const char* const name = SushiDSP::room::furniture(SushiDSP::room::FurnitureId::Desk).name;

    screen_.drag(screen_.place_of(name), {600.0f, 300.0f});

    EXPECT_TRUE(carried_);
}
