/**************************************************************************/
/* test_gear_catalogue.cpp                                                */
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
 * @file test_gear_catalogue.cpp
 * @brief Checks what a person can place in a rig and what the rig takes each product for.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "gear_catalogue.hpp"
#include "gear_kind.hpp"
#include "stock_cabinets.hpp"

TEST(Small_GearCatalogue, TheCatalogueListsNoHiddenElement)
{
    const std::vector<GearItem>& items = gear_catalogue();

    EXPECT_FALSE(items.empty());
    EXPECT_TRUE(std::none_of(items.begin(), items.end(),
                             [](const GearItem& item)
                             {
                                 return item.kind == GearKind::Hidden;
                             }));
}

TEST(Small_GearCatalogue, TheCatalogueListsEveryReadyMadeCabinetOnce)
{
    std::multiset<StockCabinet> cabinets;
    for (const GearItem& item : gear_catalogue())
    {
        if (item.kind == GearKind::Cabinet)
        {
            cabinets.insert(*item.cabinet);
        }
    }

    EXPECT_EQ(cabinets.size(), K_STOCK_CABINET_COUNT);
    EXPECT_EQ(std::set<StockCabinet>(cabinets.begin(), cabinets.end()).size(),
              K_STOCK_CABINET_COUNT);
}

TEST(Small_GearCatalogue, BlankGearIsFoundAndNotOffered)
{
    for (const char* product : {"sushidsp.blank_pedal", "sushidsp.blank_amplifier"})
    {
        EXPECT_FALSE(gear_catalogue().at(find_gear(product, std::nullopt).value()).is_offered)
            << product;
    }
}

TEST(Small_GearCatalogue, AProductTheCatalogueDoesNotListIsNotFound)
{
    EXPECT_FALSE(find_gear("sushidsp.room", std::nullopt).has_value());
}

TEST(Small_GearCatalogue, EveryAmplifierIsListedOnce)
{
    std::multiset<std::string> amplifiers;
    for (const GearItem& item : gear_catalogue())
    {
        if (item.kind == GearKind::Amplifier)
        {
            amplifiers.insert(item.product);
        }
    }

    EXPECT_FALSE(amplifiers.empty());
    EXPECT_EQ(std::set<std::string>(amplifiers.begin(), amplifiers.end()).size(),
              amplifiers.size());
}
