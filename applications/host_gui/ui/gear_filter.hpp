/**************************************************************************/
/* gear_filter.hpp                                                        */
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
 * @file gear_filter.hpp
 * @brief Declares which gear a tab of the selector lists for a search term.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "gear_catalogue.hpp"
#include "package_shelf.hpp"

namespace ui
{
    /// @brief Names the tabs of the gear selector.
    enum class GearTab : std::uint8_t
    {
        Pedals,
        Amplifiers,
        Cabinets,
        Racks
    };

    /// @brief Counts the tabs.
    inline constexpr std::size_t K_GEAR_TAB_COUNT = 4;

    /// @brief Holds the gear of one heading, as places in the catalogue.
    struct GearGroup
    {
            std::string name;               ///< Holds the heading.
            std::vector<std::size_t> items; ///< Holds the catalogue indices, in its order.
    };

    /// @brief Names the tab that lists a kind of gear.
    GearTab tab_of(GearKind kind) noexcept;

    /// @brief Lists a tab's gear under its headings, in the order the catalogue first names each.
    /// @param search A part of the name in any case; an empty one matches everything.
    std::vector<GearGroup> filter_gear(const std::vector<GearItem>& items, GearTab tab,
                                       const std::string& search);

    /// @brief Names the tab that lists a package: its product's, or the cabinets'.
    GearTab tab_of(const ShelvedPackage& package);

    /// @brief Lists the packages of a tab, as places in the shelf.
    /// @param search A part of the name in any case; an empty one matches everything.
    std::vector<std::size_t> filter_packages(const std::vector<ShelvedPackage>& packages,
                                             GearTab tab, const std::string& search);
} // namespace ui
