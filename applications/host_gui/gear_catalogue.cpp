/**************************************************************************/
/* gear_catalogue.cpp                                                     */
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
 * @file gear_catalogue.cpp
 * @brief Implements the list of the gear a person can place.
 * @author Mustafa Garip & Sushi Systems
 */

#include "gear_catalogue.hpp"

#include <SushiDSP/catalog/node_registry/node_registry.hpp>

namespace
{
    /// @brief Names the heading of the cabinets that belong to an amplifier.
    constexpr const char* K_MATCHED_GROUP = "Amplifier cabinets";

    /// @brief Adds a product to the list, a cabinet once per ready-made one.
    void add(std::vector<GearItem>& items, const SushiDSP::NodeEntry& entry)
    {
        GearItem item;
        item.product = entry.descriptor->id;
        item.name = entry.descriptor->name;
        item.group = entry.category.name;
        item.kind = gear_kind_of(item.product);
        item.is_offered = !is_blank_gear(item.product);
        if (item.kind == GearKind::Hidden)
        {
            return;
        }
        if (item.kind != GearKind::Cabinet)
        {
            items.push_back(item);
            return;
        }
        for (const StockCabinetFigures& figures : stock_cabinets())
        {
            item.cabinet = figures.cabinet;
            item.name = figures.name;
            item.group = figures.is_plain ? entry.category.name : K_MATCHED_GROUP;
            items.push_back(item);
        }
    }
} // namespace

const std::vector<GearItem>& gear_catalogue()
{
    static const std::vector<GearItem> K_CATALOGUE = []
    {
        std::vector<GearItem> items;
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            add(items, entry);
        }
        return items;
    }();
    return K_CATALOGUE;
}

std::optional<std::size_t> find_gear(const std::string& product,
                                     std::optional<StockCabinet> cabinet)
{
    const std::vector<GearItem>& items = gear_catalogue();
    for (std::size_t index = 0; index < items.size(); ++index)
    {
        if (items[index].product == product &&
            (!cabinet.has_value() || items[index].cabinet == cabinet))
        {
            return index;
        }
    }
    return std::nullopt;
}
