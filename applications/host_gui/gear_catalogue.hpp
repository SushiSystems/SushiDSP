/**************************************************************************/
/* gear_catalogue.hpp                                                     */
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
 * @file gear_catalogue.hpp
 * @brief Declares the gear a person can place: the registry's products, one entry per
 * ready-made cabinet, and the amplifiers once more with the cabinet they belong to.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "gear_kind.hpp"
#include "stock_cabinets.hpp"

/// @brief Holds one piece of gear a person can place.
struct GearItem
{
        std::string product;                    ///< Holds the node type's id.
        std::string name;                       ///< Holds the name on screen.
        std::string group;                      ///< Holds the heading it is listed under.
        GearKind kind = GearKind::Pedal;        ///< Holds what it is to the rig.

        /// @brief Holds the ready-made cabinet a cabinet is; nullopt for other gear.
        std::optional<StockCabinet> cabinet;

        /// @brief Says whether a list shows it; blank gear comes with a package or a preset only.
        bool is_offered = true;
};

/// @brief Lists every piece of gear, in the registry's order; hidden elements are left
/// out.
/// @return The list, which never changes while the program runs.
const std::vector<GearItem>& gear_catalogue();

/// @brief Finds a product's place in the catalogue.
/// @param product The node type's id.
/// @param cabinet The ready-made cabinet; the product's first entry matches when it is empty.
/// @return The index, or nullopt when the catalogue does not list it.
std::optional<std::size_t> find_gear(const std::string& product,
                                     std::optional<StockCabinet> cabinet);
