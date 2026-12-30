/**************************************************************************/
/* slot_snapshot.hpp                                                      */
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
 * @file slot_snapshot.hpp
 * @brief Declares what a rig slot is rebuilt from.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <map>
#include <optional>
#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/session/gear_package/gear_design.hpp>

/// @brief Holds what a person gave a slot. What is added here is kept with a slot that is taken out
/// and put back; slot_codec.hpp says what of it a file holds.
struct SlotState
{
        std::string descriptor_id;               ///< Holds the product's id.
        std::map<std::string, float> parameters; ///< Holds each parameter's value.
        SushiDSP::GearDesign gear;       ///< Holds what a person changed, without the knobs.
        SushiDSP::CabinetDesign cabinet; ///< Holds the cabinet's recipe.
        bool bypassed = false;           ///< Marks the slot passed by.
        bool switched_off = false;       ///< Marks the signal cut at the slot.
};

/// @brief Holds everything a slot needs to be rebuilt.
struct SlotSnapshot : SlotState
{
        /// @brief Holds what the slot's room renders, for a slot that hosts one.
        std::optional<SushiDSP::Room::Arrangement> room_arrangement;
};
