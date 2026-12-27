/**************************************************************************/
/* package_placing.hpp                                                    */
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
 * @file package_placing.hpp
 * @brief Declares how a package comes into the chain.
 * @author Mustafa Garip
 */

#pragma once

#include <string>

#include <SushiDSP/session/gear_package/package_file.hpp>

#include "cabinet_desk.hpp"
#include "chain_edits.hpp"
#include "gear_desk.hpp"
#include "slot_settings.hpp"

/// @brief Names the parts of a rig a package is put into.
struct PackageTarget
{
        ChainEdits& chain;     ///< Holds the chain.
        SlotSettings& slots;   ///< Holds the settings of its slots.
        GearDesk& gears;       ///< Holds what was changed inside the gear.
        CabinetDesk& cabinets; ///< Holds the cabinets' recipes.
};

/// @brief Reports why a package cannot be used in a rig, or "". A chain without a place for it says
/// so only when it is placed.
std::string refusal_of(const SushiDSP::GearPackage& package, const PackageTarget& rig);

/// @brief Puts a package into the chain where a double click means, with its knobs where its maker
/// left them, and selects it. A cabinet goes into the selected cabinet, or the first one.
/// @return Why it was refused, or ""; the chain keeps its own refusal in error().
std::string place_package(const SushiDSP::GearPackage& package, const PackageTarget& rig);
