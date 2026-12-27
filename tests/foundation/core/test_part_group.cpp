/**************************************************************************/
/* test_part_group.cpp                                                    */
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
 * @file test_part_group.cpp
 * @brief Tests how the parts of one place are noted.
 * @author Mustafa Garip
 */

#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/part_group.hpp>

namespace
{
    using SushiDSP::PartBench;
    using SushiDSP::PartGroup;
    using SushiDSP::PartKind;
} // namespace

TEST(Small_PartGroup, APartIsNotedUnderItsPlace)
{
    PartBench bench;
    PartGroup(bench, "Tone Stack").resistor("slope_resistor", "Slope resistor", 47000.0);

    ASSERT_EQ(bench.parts().size(), 1u);
    EXPECT_EQ(bench.parts()[0].group, "Tone Stack");
    EXPECT_EQ(bench.parts()[0].label, "Slope resistor");
}

TEST(Small_PartGroup, EveryPartIsNotedAsWhatItIs)
{
    PartBench bench;
    const PartGroup fit(bench, "V1A");
    fit.resistor("a", "A", 1.0);
    fit.pot("b", "B", 1.0);
    fit.capacitor("c", "C", 1.0);
    fit.inductor("d", "D", 1.0);
    fit.figure("e", "E", PartKind::Voltage, 1.0f);

    std::vector<PartKind> kinds;
    for (const SushiDSP::Part& part : bench.parts())
    {
        kinds.push_back(part.kind);
    }
    EXPECT_EQ(kinds,
              (std::vector<PartKind>{PartKind::Resistor, PartKind::Potentiometer,
                                     PartKind::Capacitor, PartKind::Inductor, PartKind::Voltage}));
}

TEST(Small_PartGroup, AFigureMovesOverANarrowerRangeThanAPart)
{
    PartBench bench;
    const PartGroup fit(bench, "V1A");
    fit.resistor("plate_resistor", "Plate resistor", 100000.0);
    fit.figure("supply", "Supply", PartKind::Voltage, 300.0);

    EXPECT_FLOAT_EQ(bench.parts()[0].highest, PartBench::K_WIDEST);
    EXPECT_FLOAT_EQ(bench.parts()[1].highest, PartGroup::K_NARROW);
    EXPECT_FLOAT_EQ(bench.parts()[1].lowest, 1.0f / PartGroup::K_NARROW);
}

TEST(Small_PartGroup, TheRatioIsThePersonsForThatPlaceOnly)
{
    PartBench bench({{"v1a.cathode_capacitor", 0.5f}});

    EXPECT_FLOAT_EQ(PartGroup(bench, "V1A").ratio("cathode_capacitor"), 0.5f);
    EXPECT_FLOAT_EQ(PartGroup(bench, "V1B").ratio("cathode_capacitor"), 1.0f);
}
