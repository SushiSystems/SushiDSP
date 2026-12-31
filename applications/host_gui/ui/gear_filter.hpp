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
 * @brief Declares which gear of a kind a list shows for a search term.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "gear_catalogue.hpp"
#include "gear_kind.hpp"
#include "package_shelf.hpp"

namespace ui
{
    /// @brief Holds the gear of one heading, as places in the catalogue.
    struct GearGroup
    {
            std::string name;               ///< Holds the heading.
            std::vector<std::size_t> items; ///< Holds the catalogue indices, in its order.
    };

    /// @brief Reports whether a name carries a text, whatever the case of either; every name
    /// carries an empty one.
    bool carries(const std::string& name, const std::string& search);

    /// @brief Lists the gear of a kind that is offered under its headings, in the order the
    /// catalogue first names each.
    /// @param search A part of the name in any case; an empty one matches everything.
    std::vector<GearGroup> filter_gear(const std::vector<GearItem>& items, GearKind kind,
                                       const std::string& search);

    /// @brief Lists the packages made from products of a kind, as places in the shelf; one made
    /// from none is a cabinet.
    /// @param search A part of the name in any case; an empty one matches everything.
    std::vector<std::size_t> filter_packages(const std::vector<ShelvedPackage>& packages,
                                             GearKind kind, const std::string& search);
} // namespace ui
