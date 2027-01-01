/**************************************************************************/
/* test_legacy_room_migration.cpp                                         */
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
 * @file test_legacy_room_migration.cpp
 * @brief Checks how the room of a preset older than the rooms becomes the first room.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_scene.hpp>

#include "applications/host_gui/path_rig.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "applications/host_gui/rig_products.hpp"
#include "legacy_room_migration.hpp"
#include "tolerance.hpp"

using TestSupport::PathRig;
using TestSupport::SlotId;

namespace
{
    /// @brief Holds the level the old room's microphone had, in decibels.
    constexpr float K_LEGACY_LEVEL_DB = -3.0f;

    /// @brief Furnishes a scene as the old living room was: every piece counted, none placed.
    void furnish_without_places(SushiDSP::room::RoomScene& scene)
    {
        using SushiDSP::room::FurnitureId;

        scene.furnishings[0] = {FurnitureId::BedDouble, 1.0};
        scene.furnishings[1] = {FurnitureId::Desk, 1.0};
        scene.furnishings[2] = {FurnitureId::WardrobeModule, 3.0};
        scene.furnishings[3] = {FurnitureId::ChairUpholstered, 1.0};
        scene.furnishing_count = 4;
    }

    /// @brief Describes a room of an old preset, heard by its listener or by one microphone.
    LegacyRoom legacy_room(const PathRig& built, bool ears)
    {
        LegacyRoom legacy;
        legacy.scene = TestSupport::room_scene(built.rig, *built.applier.hidden().rooms[0].room);
        furnish_without_places(legacy.scene);
        legacy.scene.dimensions = {5.0, 4.0, 2.6};
        legacy.scene.source_position = {1.0, 2.0, 0.6};
        legacy.scene.listener_position = {3.5, 2.0, 1.3};
        legacy.scene.microphone_position = {2.2, 2.1, 0.7};
        legacy.scene.microphone_pattern = SushiDSP::PolarPattern::Omni;
        legacy.ears = ears;
        legacy.level_db = K_LEGACY_LEVEL_DB;
        return legacy;
    }

    class Small_LegacyRoomMigration : public TestSupport::RigProductsInMemoryRoom
    {
    };
} // namespace

TEST_F(Small_LegacyRoomMigration, AnOldRoomHeardByItsListenerCarriesItsPosesOver)
{
    PathRig built(catalogue());
    const LegacyRoom legacy = legacy_room(built, true);

    migrate_legacy_room(legacy, built.applier, built.topology, built.rig);

    const SushiDSP::Room::Arrangement room = built.room(0);
    EXPECT_EQ(room.shell().dimensions.x, legacy.scene.dimensions.x);
    EXPECT_EQ(room.sources()[0].pose.position.x, legacy.scene.source_position.x);
    EXPECT_EQ(room.listener().position.x, legacy.scene.listener_position.x);
    EXPECT_TRUE(room.microphones().empty());
}

TEST_F(Small_LegacyRoomMigration, AnOldRoomHeardByItsListenerIsAllTheRigSoundsLike)
{
    PathRig built(catalogue());

    migrate_legacy_room(legacy_room(built, true), built.applier, built.topology, built.rig);

    const SlotId listener = *built.applier.hidden().rooms[0].listener_strip;
    EXPECT_EQ(built.rig.get_parameter(listener, "level"), K_LEGACY_LEVEL_DB);
    EXPECT_EQ(built.rig.get_parameter(built.amp_bus(), "mute_0"), 1.0f);
    EXPECT_EQ(built.rig.get_parameter(built.amp_bus(), "mute_1"), 0.0f);
    EXPECT_FALSE(built.rig.is_switched_off(listener));
    EXPECT_TRUE(built.rig.is_switched_off(*built.applier.hidden().di_strip));
}

TEST_F(Small_LegacyRoomMigration, AnOldRoomHeardByAMicrophoneIsAllTheRigSoundsLike)
{
    PathRig built(catalogue());

    migrate_legacy_room(legacy_room(built, false), built.applier, built.topology, built.rig);

    // The room's bus takes input 1, after the cabinets.
    const HiddenSlots& hidden = built.applier.hidden();
    EXPECT_EQ(built.rig.get_parameter(built.amp_bus(), "mute_0"), 1.0f);
    EXPECT_EQ(built.rig.get_parameter(built.amp_bus(), "mute_1"), 0.0f);
    EXPECT_TRUE(built.rig.is_switched_off(*hidden.rooms[0].listener_strip));
    EXPECT_TRUE(built.rig.is_switched_off(*hidden.di_strip));
}

TEST_F(Small_LegacyRoomMigration, AnOldRoomHeardByAMicrophonePlacesOneWhereItWas)
{
    PathRig built(catalogue());
    const LegacyRoom legacy = legacy_room(built, false);

    migrate_legacy_room(legacy, built.applier, built.topology, built.rig);

    const SushiDSP::Room::Arrangement room = built.room(0);
    ASSERT_EQ(room.microphones().size(), 1u);
    EXPECT_EQ(room.microphones()[0].pose.position.x, legacy.scene.microphone_position.x);
    EXPECT_EQ(room.microphones()[0].pattern, legacy.scene.microphone_pattern);
}

// The bound of the level is derived in tests/applications/host_gui/README.md.
TEST_F(Small_LegacyRoomMigration, AnOldRoomHeardByAMicrophoneRestoresItsLevelOnTheStrip)
{
    PathRig built(catalogue());

    migrate_legacy_room(legacy_room(built, false), built.applier, built.topology, built.rig);

    const SlotId strip = built.applier.hidden().rooms[0].microphones[0].strip;
    const double centring_db = 10.0 * std::log10(2.0);
    const double constant_error =
        std::fabs(3.0103 - centring_db) + TestSupport::unit_roundoff<float>() * 3.0103;
    const float level = built.rig.get_parameter(strip, "level");
    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(
        level, static_cast<double>(K_LEGACY_LEVEL_DB) + centring_db, constant_error)));
}
