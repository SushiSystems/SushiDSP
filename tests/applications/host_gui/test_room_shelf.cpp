/**************************************************************************/
/* test_room_shelf.cpp                                                    */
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
 * @file test_room_shelf.cpp
 * @brief Tests the folder of the rooms a person saved.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "room_codec.hpp"
#include "room_shelf.hpp"
#include "text_files.hpp"
#include "ui/directory_listing.hpp"

namespace
{
    using SushiDSP::Room::Arrangement;
    using SushiDSP::room::RoomKind;

    /// @brief Returns a garage of a length no shipped room has.
    Arrangement garage(double length_m)
    {
        SushiDSP::room::RoomScene scene =
            SushiDSP::room::room_preset(RoomKind::Garage).scene();
        scene.dimensions.x = length_m;
        return Arrangement::from_scene(scene);
    }

    /// @brief Returns the text of a room's file.
    std::string text_of(int version, const std::string& name)
    {
        return nlohmann::json({{"format_version", version},
                               {"name", name},
                               {"room", room_scene_to_json(scene_of(garage(9.5)))}})
            .dump();
    }

    /// @brief Holds a shelf over a folder with two rooms, one of a newer version, a broken one
    /// and a text.
    class Small_RoomShelf : public ::testing::Test
    {
        protected:
            Small_RoomShelf() : shelf_(filled())
            {
            }

            /// @brief Fills the folder before the shelf reads it.
            RoomShelf filled()
            {
                files_.add("rooms/z.sdroom", text_of(K_ROOM_FILE_VERSION, "Attic"));
                files_.add("rooms/a.sdroom", text_of(K_ROOM_FILE_VERSION, "Cellar"));
                files_.add("rooms/newer.sdroom", text_of(K_ROOM_FILE_VERSION + 1, "Later"));
                files_.add("rooms/broken.sdroom", "no room");
                source_.add_directory("rooms", {{"z.sdroom", false},
                                                {"a.sdroom", false},
                                                {"newer.sdroom", false},
                                                {"broken.sdroom", false},
                                                {"Barn.sdroom", false},
                                                {"notes.txt", false}});
                return RoomShelf("rooms", files_, source_);
            }

            SushiDSP::host::InMemoryTextFiles files_;
            ui::InMemoryDirectorySource source_;
            RoomShelf shelf_;
            std::string reason_;
    };
} // namespace

TEST_F(Small_RoomShelf, TheRoomsThatCanBeReadAreListedByTheirNames)
{
    ASSERT_EQ(shelf_.rooms().size(), 2u);
    EXPECT_EQ(shelf_.rooms()[0].name, "Attic");
    EXPECT_EQ(shelf_.rooms()[0].path, "rooms/z.sdroom");
    EXPECT_EQ(shelf_.rooms()[1].name, "Cellar");
}

TEST_F(Small_RoomShelf, ASavedRoomComesBackWithItsShellAndItsListener)
{
    Arrangement barn = garage(9.25);
    barn.set_listener({{2.0, 1.5, 1.25}, 0.5});

    ASSERT_TRUE(shelf_.put("Barn", barn, reason_)) << reason_;

    const SavedRoom* const back = saved_room_of(shelf_.rooms(), barn.shell());
    ASSERT_NE(back, nullptr);
    EXPECT_EQ(back->name, "Barn");
    EXPECT_EQ(back->arrangement.listener().position.x, 2.0);
    EXPECT_EQ(back->arrangement.listener().yaw_rad, 0.5);
}

TEST_F(Small_RoomShelf, ANameThatIsTakenIsToldWhateverItsCase)
{
    ASSERT_TRUE(shelf_.put("Barn", garage(9.25), reason_)) << reason_;

    EXPECT_TRUE(shelf_.replaces("barn"));
    EXPECT_FALSE(shelf_.replaces("Stable"));
}

TEST_F(Small_RoomShelf, ARoomWithoutANameIsNotKept)
{
    EXPECT_FALSE(shelf_.put("  ", garage(9.25), reason_));

    EXPECT_NE(reason_, "");
}

TEST_F(Small_RoomShelf, AFolderThatCannotBeWrittenSaysSo)
{
    files_.refuse_writing("rooms/Barn.sdroom");

    EXPECT_FALSE(shelf_.put("Barn", garage(9.25), reason_));

    EXPECT_NE(reason_, "");
}

TEST_F(Small_RoomShelf, ARemovedRoomIsGoneFromTheFolderAndTheList)
{
    EXPECT_EQ(shelf_.remove("rooms/z.sdroom"), "");

    EXPECT_FALSE(files_.exists("rooms/z.sdroom"));
    ASSERT_EQ(shelf_.rooms().size(), 1u);
    EXPECT_EQ(shelf_.rooms()[0].name, "Cellar");
}

TEST_F(Small_RoomShelf, ARoomOfAnotherShellIsNoSavedOne)
{
    EXPECT_EQ(saved_room_of(shelf_.rooms(), garage(8.75).shell()), nullptr);
}
