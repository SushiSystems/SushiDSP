/**************************************************************************/
/* test_bench_built_gear.cpp                                              */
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
 * @file test_bench_built_gear.cpp
 * @brief Tests what a node keeps of the bench it was built on.
 * @author Mustafa Garip
 */

#include <atomic>
#include <memory>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/bench_built_gear.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace
{
    /// @brief A bench with one socket and a flag the test sets.
    class OneSocketBench
    {
        public:
            explicit OneSocketBench(const SushiDSP::GearModification& modification)
                : parts_(modification.parts)
            {
            }

            SushiDSP::PartBench& parts()
            {
                return parts_;
            }

            const std::vector<SushiDSP::GearSocket>& sockets() const
            {
                return sockets_;
            }

            std::shared_ptr<std::atomic<bool>> stopped() const
            {
                return stopped_;
            }

        private:
            SushiDSP::PartBench parts_;
            std::vector<SushiDSP::GearSocket> sockets_{{"channel", "Channel", false}};
            std::shared_ptr<std::atomic<bool>> stopped_ =
                std::make_shared<std::atomic<bool>>(false);
    };

    /// @brief Gear of one 100 kOhm resistor.
    class OneResistorGear final : public SushiDSP::BenchBuiltGear
    {
        public:
            /// @brief Builds the gear and returns the resistor it was built with.
            double build()
            {
                OneSocketBench bench(modification());
                const double ohms = SushiDSP::PartGroup(bench.parts(), "V1A")
                                        .resistor("plate_resistor", "Plate resistor", 100000.0);
                program_flag = bench.stopped();
                adopt(bench);
                return ohms;
            }

            std::shared_ptr<std::atomic<bool>> program_flag; ///< What a program sets.
    };
} // namespace

TEST(Small_BenchBuiltGear, ItIsBuiltWithTheChangesItWasGiven)
{
    OneResistorGear gear;
    gear.modify({{{"v1a.plate_resistor", 2.0f}}, {}});

    EXPECT_EQ(gear.build(), 200000.0);
}

TEST(Small_BenchBuiltGear, ItListsThePartsAndTheSocketsOfItsBench)
{
    OneResistorGear gear;
    gear.build();

    ASSERT_EQ(gear.parts().size(), 1u);
    EXPECT_EQ(gear.parts()[0].id, "v1a.plate_resistor");
    ASSERT_EQ(gear.sockets().size(), 1u);
    EXPECT_EQ(gear.sockets()[0].id, "channel");
}

TEST(Small_BenchBuiltGear, AProgramThatBreaksOffShowsOnTheGear)
{
    OneResistorGear gear;
    EXPECT_FALSE(gear.has_stopped_program());
    gear.build();
    EXPECT_FALSE(gear.has_stopped_program());

    gear.program_flag->store(true);

    EXPECT_TRUE(gear.has_stopped_program());
}
