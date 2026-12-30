/**************************************************************************/
/* test_room_saving.cpp                                                   */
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
 * @file test_room_saving.cpp
 * @brief Tests the field a room is saved under a name in.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "text_files.hpp"
#include "ui/directory_listing.hpp"
#include "ui/room_saving.hpp"

namespace
{
    /// @brief Holds the open field over an empty shelf.
    class Small_RoomSaving : public ::testing::Test
    {
        protected:
            /// @brief Opens the field when it is asked to, and draws it.
            void draw()
            {
                if (opens_)
                {
                    saving_.open("Attic");
                    opens_ = false;
                }
                saving_.draw({}, shelf_);
            }

            SushiDSP::host::InMemoryTextFiles files_;
            ui::InMemoryDirectorySource source_;
            RoomShelf shelf_{"rooms", files_, source_};
            bool opens_ = true;
            ui::RoomSaving saving_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas&)
                                                {
                                                    draw();
                                                }};
    };
} // namespace

TEST_F(Small_RoomSaving, TheRoomIsSavedUnderTheNameOfferedAndTheFieldCloses)
{
    screen_.press(ImGuiKey_Enter);

    EXPECT_TRUE(files_.exists("rooms/Attic.sdroom"));
    EXPECT_FALSE(screen_.shows("Save the room as"));
}

TEST_F(Small_RoomSaving, ANameThatIsTakenOffersToReplace)
{
    source_.add_directory("rooms", {{"Attic.sdroom", false}});
    std::string reason;
    ASSERT_TRUE(shelf_.put("Attic", {}, reason)) << reason;

    screen_.show();

    EXPECT_TRUE(screen_.shows("Replace"));
}

TEST_F(Small_RoomSaving, ARefusalKeepsTheFieldOpenAndIsShown)
{
    files_.refuse_writing("rooms/Attic.sdroom");

    screen_.press(ImGuiKey_Enter);

    EXPECT_TRUE(screen_.shows("Save the room as"));
    EXPECT_FALSE(files_.exists("rooms/Attic.sdroom"));
}
