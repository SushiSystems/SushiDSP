/**************************************************************************/
/* cabinet_shape.hpp                                                      */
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
 * @file cabinet_shape.hpp
 * @brief Declares how the box of a cabinet's recipe stands in a room.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>
#include <SushiDSP/nodes/room/cabinet_geometry.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>

/// @brief Returns the box a room places for a built cabinet. A new build of a shipped cabinet's
/// layout is that cabinet.
SushiDSP::room::CabinetGeometry geometry_of(const SushiDSP::CabinetBuild& build);

/// @brief Exchanges the box of a cabinet that stands in a room. One that stood on the floor stands
/// on it again.
void fit_box(SushiDSP::Room::Arrangement& room, std::uint64_t cabinet,
             const SushiDSP::room::CabinetGeometry& box);
