/**************************************************************************/
/* legacy_room_migration.hpp                                              */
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
 * @file legacy_room_migration.hpp
 * @brief Declares the turning of an old preset's room into a rig's first room.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/RIG_MODEL.md
 */

#pragma once

#include "rig_controller.hpp"
#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "topology_applier.hpp"

/// @brief Turns the room of a preset older than the rooms into the first room: its shell and poses,
/// one receiver with its level, and the cabinets' direct sound muted.
/// @param applier Holds the rig's hidden slots; it adds the microphone the old room had.
/// @throws std::runtime_error when the room refuses the arrangement or the microphone.
void migrate_legacy_room(const LegacyRoom& legacy, TopologyApplier& applier, RigTopology& topology,
                         RigController& rig);
