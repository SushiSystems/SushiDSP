/**************************************************************************/
/* path_rest.hpp                                                          */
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
 * @file path_rest.hpp
 * @brief Declares how a path that a chain type closes is put to rest and comes back.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/RIG_MODEL.md
 */

#pragma once

#include "resting_stage.hpp"
#include "rig_controller.hpp"
#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "rig_transaction.hpp"
#include "room_arranger.hpp"

/// @brief Records a stage that closed, while its slots still live in the rig.
/// @param before The chain as it was with the stage open.
/// @param hidden The hidden slots of that chain.
RestingStage rest_stage(const RigController& rig, const RigTopology& before,
                        const HiddenSlots& hidden, const ClosedStage& closed);

/// @brief Puts a resting stage back into a chain that opened it: its gear with its settings, and
/// its cabinet where it stood, with the room it had to itself and that room's microphones.
/// @param topology The chain, with the stage open and empty.
/// @param hidden Gains the cabinet's strip and the microphones of its room.
/// @param memory Gains the places the cabinet and the microphones stand at.
void wake_stage(const RestingStage& resting, RigTopology& topology, HiddenSlots& hidden,
                RigTransaction& edit, RoomMemory& memory);
