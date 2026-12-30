/**************************************************************************/
/* room_codec.hpp                                                         */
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
 * @file room_codec.hpp
 * @brief Declares the functions that write a room as JSON and read it back.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <nlohmann/json_fwd.hpp>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "preset_format.hpp"

/// @brief Writes an arrangement as the "room" object of a preset's room node: the shell and the
/// listener as a scene writes them, then one row per cabinet and per microphone. A row names the
/// node it stands for when the preset holds that node.
nlohmann::json arrangement_to_json(const SushiDSP::Room::Arrangement& arrangement,
                                   const PresetIdBySlot& ids);

/// @brief Reads a "room" object written by arrangement_to_json. A row that names a node the preset
/// holds takes that node's slot as its identity; any other row keeps the identity it was written
/// with.
/// @throws std::runtime_error when the object is malformed or holds more cabinets or microphones
/// than a room takes.
SushiDSP::Room::Arrangement arrangement_from_json(const nlohmann::json& room,
                                                  const SlotByPresetId& slots);

/// @brief Returns the scene an arrangement's room object describes: its shell, its listener and its
/// first cabinet's pose.
SushiDSP::room::RoomScene scene_of(const SushiDSP::Room::Arrangement& arrangement);

/// @brief Writes a scene as a "room" object without rows for cabinets and microphones.
/// @throws std::runtime_error for a value no preset word names.
nlohmann::json room_scene_to_json(const SushiDSP::room::RoomScene& scene);

/// @brief Reads the shell, the poses and the furnishings of a "room" object. A field the object
/// omits keeps the starter scene's value, except furnishings, which an omitting object holds none
/// of, and the built room's loss, which an omitting object leaves off.
/// @throws std::runtime_error for a word or an array the codec does not read.
SushiDSP::room::RoomScene room_scene_from_json(const nlohmann::json& room);
