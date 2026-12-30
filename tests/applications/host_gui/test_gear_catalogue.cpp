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

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "gear_catalogue.hpp"
#include "gear_kind.hpp"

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

TEST(Small_GearCatalogue, TheCatalogueListsEveryShippedCabinetBoxOnce)
{
    std::multiset<SushiDSP::room::CabinetKind> boxes;
    for (const GearItem& item : gear_catalogue())
    {
        if (item.cabinet.has_value())
        {
            boxes.insert(*item.cabinet);
        }
    }

    EXPECT_EQ(boxes.size(), SushiDSP::room::K_CABINET_KIND_COUNT);
    EXPECT_EQ(std::set<SushiDSP::room::CabinetKind>(boxes.begin(), boxes.end()).size(),
              SushiDSP::room::K_CABINET_KIND_COUNT);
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
