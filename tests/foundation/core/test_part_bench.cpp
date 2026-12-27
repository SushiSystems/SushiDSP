/**************************************************************************/
/* test_part_bench.cpp                                                    */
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
 * @file test_part_bench.cpp
 * @brief Tests that a bench returns the drawing's parts with a person's changes.
 * @author Mustafa Garip
 */

#include <limits>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/part_group.hpp>

namespace
{
    using SushiDSP::PartBench;
    using SushiDSP::PartGroup;
    using SushiDSP::PartKind;

    enum class Fruit
    {
        Apple,
        Pear,
        Plum
    };

    /// @brief Fits one 100 kOhm resistor under a change.
    double fitted_resistor(float ratio)
    {
        PartBench bench({{"v1a.plate_resistor", ratio}});
        return PartGroup(bench, "V1A").resistor("plate_resistor", "Plate resistor", 100000.0);
    }

    /// @brief Fits one choice of three whose drawing says Pear, under a change.
    Fruit fitted_fruit(float place)
    {
        PartBench bench({{"bowl.fruit", place}});
        return PartGroup(bench, "Bowl")
            .choice("fruit", "Fruit", {"Apple", "Pear", "Plum"}, Fruit::Pear);
    }
} // namespace

TEST(Small_PartBench, AnUnchangedPartKeepsTheDrawingsValue)
{
    PartBench bench{SushiDSP::PartValues{}};

    EXPECT_EQ(PartGroup(bench, "V1A").capacitor("cap", "Capacitor", 4.7e-9), 4.7e-9);
}

TEST(Small_PartBench, AChangedPartIsTheDrawingsTimesItsRatio)
{
    EXPECT_EQ(fitted_resistor(1.5f), 150000.0);
}

TEST(Small_PartBench, ARatioPastThePartsRangeIsHeldAtItsEnd)
{
    PartBench bench({{"v1a.supply", 100.0f}});

    EXPECT_EQ(PartGroup(bench, "V1A").figure("supply", "Supply", PartKind::Voltage, 200.0),
              200.0 * PartGroup::K_NARROW);
}

TEST(Small_PartBench, AChangeThatIsNotANumberLeavesTheDrawing)
{
    EXPECT_EQ(fitted_resistor(std::numeric_limits<float>::quiet_NaN()), 100000.0);
}

TEST(Small_PartBench, APartTheDrawingLacksIsNotNoted)
{
    PartBench bench({{"v1a.bright", 2.0f}});

    EXPECT_EQ(PartGroup(bench, "V1A").capacitor("bright", "Bright capacitor", 0.0), 0.0);
    EXPECT_TRUE(bench.parts().empty());
}

TEST(Small_PartBench, APartAskedForTwiceIsNotedOnce)
{
    PartBench bench{SushiDSP::PartValues{}};
    const PartGroup fit(bench, "Tone Stack");
    fit.resistor("slope", "Slope resistor", 47000.0);
    fit.resistor("slope", "Slope resistor", 47000.0);

    ASSERT_EQ(bench.parts().size(), 1u);
    EXPECT_EQ(bench.parts()[0].id, "tone_stack.slope");
    EXPECT_EQ(bench.parts()[0].stock, 47000.0);
}

TEST(Small_PartBench, AChoiceIsTheStepAPersonNames)
{
    EXPECT_EQ(fitted_fruit(2.0f), Fruit::Plum);
}

TEST(Small_PartBench, AChoicePastItsListLeavesTheDrawing)
{
    EXPECT_EQ(fitted_fruit(3.0f), Fruit::Pear);
    EXPECT_EQ(fitted_fruit(-1.0f), Fruit::Pear);
}
