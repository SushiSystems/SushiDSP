/**************************************************************************/
/* test_gear_filter.cpp                                                   */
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
 * @file test_gear_filter.cpp
 * @brief Checks which gear each tab of the gear selector lists and under which headings.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "gear_catalogue.hpp"
#include "ui/gear_filter.hpp"

namespace
{
    using Items = std::vector<std::size_t>;

    /// @brief Builds the list every case filters: three pedals, two amplifiers,
    /// a cabinet and a rack unit.
    std::vector<GearItem> gear()
    {
        return {{"drive", "Tube Dreamer", "Distortion", GearKind::Pedal, std::nullopt},
                {"jmc80", "JMC 80", "Amp", GearKind::Amplifier, std::nullopt},
                {"echo", "DT-3 Delay", "Delay", GearKind::Pedal, std::nullopt},
                {"5051", "5051", "Amp", GearKind::Amplifier, std::nullopt},
                {"cabinet", "Cabinet 4x12", "Cabinet", GearKind::Cabinet, std::nullopt},
                {"fuzz", "Fuzz", "Distortion", GearKind::Pedal, std::nullopt},
                {"limiter", "Limiter", "Dynamics", GearKind::Rack, std::nullopt}};
    }
} // namespace

TEST(Small_GearFilter, GearThatIsNotOfferedIsNotListed)
{
    std::vector<GearItem> items = gear();
    items[1].is_offered = false;

    const std::vector<ui::GearGroup> groups = ui::filter_gear(items, GearKind::Amplifier, "");

    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups[0].items, (Items{3}));
}

TEST(Small_GearFilter, ATabListsOnlyItsKindOfGear)
{
    const std::vector<ui::GearGroup> groups = ui::filter_gear(gear(), GearKind::Amplifier, "");

    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups[0].name, "Amp");
    EXPECT_EQ(groups[0].items, (Items{1, 3}));
}

TEST(Small_GearFilter, TheRackTabListsRackUnitsAndNoPedals)
{
    const std::vector<ui::GearGroup> groups = ui::filter_gear(gear(), GearKind::Rack, "");

    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups[0].items, (Items{6}));
}

TEST(Small_GearFilter, HeadingsKeepTheOrderTheyAreFirstSeenIn)
{
    const std::vector<ui::GearGroup> groups = ui::filter_gear(gear(), GearKind::Pedal, "");

    ASSERT_EQ(groups.size(), 2u);
    EXPECT_EQ(groups[0].name, "Distortion");
    EXPECT_EQ(groups[0].items, (Items{0, 5}));
    EXPECT_EQ(groups[1].name, "Delay");
}

TEST(Small_GearFilter, ASearchIgnoresCaseAndDropsEmptyHeadings)
{
    const std::vector<ui::GearGroup> groups = ui::filter_gear(gear(), GearKind::Pedal, "dReAm");

    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups[0].items, (Items{0}));
}

TEST(Small_GearFilter, ASearchStaysInsideItsTab)
{
    EXPECT_TRUE(ui::filter_gear(gear(), GearKind::Cabinet, "jmc").empty());
}

TEST(Small_GearFilter, APackageIsListedWithTheProductItWasMadeFrom)
{
    const std::vector<ShelvedPackage> packages = {{"a", "My amp", "", "sushidsp.jmc80"},
                                                  {"b", "My drive", "", "sushidsp.tubedreamer"},
                                                  {"c", "My cabinet", "", ""}};

    EXPECT_EQ(ui::filter_packages(packages, GearKind::Amplifier, ""), (Items{0}));
    EXPECT_EQ(ui::filter_packages(packages, GearKind::Pedal, ""), (Items{1}));
    EXPECT_EQ(ui::filter_packages(packages, GearKind::Cabinet, ""), (Items{2}));
}

TEST(Small_GearFilter, ASearchOfThePackagesIgnoresCase)
{
    const std::vector<ShelvedPackage> packages = {{"a", "Loud", "", "sushidsp.jmc80"},
                                                  {"b", "Quiet", "", "sushidsp.jmc80"}};

    EXPECT_EQ(ui::filter_packages(packages, GearKind::Amplifier, "QUI"), (Items{1}));
}
