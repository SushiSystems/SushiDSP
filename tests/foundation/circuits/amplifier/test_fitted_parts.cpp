/**************************************************************************/
/* test_fitted_parts.cpp                                                  */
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
 * @file test_fitted_parts.cpp
 * @brief Tests which parts of a circuit a person finds and what a change does to them.
 * @author Mustafa Garip
 */

#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp>

#include "open_loop_parts.hpp"
#include "power_parts.hpp"

namespace
{
    using SushiDSP::PartBench;
    using SushiDSP::PartValues;

    /// @brief Returns a coupling capacitor of 22 nF into a grid leak of 1 MOhm.
    SushiDSP::CoupledDividerComponents drawn_divider()
    {
        SushiDSP::CoupledDividerComponents drawn{};
        drawn.source = SushiDSP::FirstOrderImpedance::resistor(38000.0);
        drawn.coupling_farads = 22.0e-9;
        drawn.grid_leak_ohms = 1.0e6;
        drawn.grid_farads = 100.0e-12;
        return drawn;
    }

    /// @brief Returns how far the drawn power tubes' plates move, or changed ones'.
    float travel(const SushiDSP::PowerAmplifierComponents& parts)
    {
        const SushiDSP::PlateSwing& swing = parts.tube_pairs.front().tubes.plate_swing;
        return swing.headroom_to_supply_volts + swing.headroom_to_bottom_volts;
    }

    /// @brief Lists the places the parts of a bench stand at, each once.
    std::vector<std::string> places(const PartBench& bench)
    {
        std::vector<std::string> names;
        for (const SushiDSP::Part& part : bench.parts())
        {
            if (names.empty() || names.back() != part.group)
            {
                names.push_back(part.group);
            }
        }
        return names;
    }
} // namespace

TEST(Small_FittedParts, OnlyThePartsTheCircuitHasAreListed)
{
    PartBench bench;
    static_cast<void>(SushiDSP::fitted(bench, "V1A to V1B", drawn_divider()));

    ASSERT_EQ(bench.parts().size(), 2u);
    EXPECT_EQ(bench.parts()[0].label, "Coupling capacitor");
    EXPECT_EQ(bench.parts()[1].label, "Grid leak");
}

TEST(Small_FittedParts, AChangeMovesItsOwnPartOnly)
{
    PartBench bench({{"coupling.coupling_capacitor", 0.5f}});
    const SushiDSP::CoupledDividerComponents changed =
        SushiDSP::fitted(bench, "Coupling", drawn_divider());

    EXPECT_EQ(changed.coupling_farads, 11.0e-9);
    EXPECT_EQ(changed.grid_leak_ohms, 1.0e6);
}

TEST(Small_FittedParts, ACathodesBypassIsChangedInEveryPositionOfItsSwitch)
{
    SushiDSP::BiasedTriodeComponents drawn{{300.0, 100000.0, 1500.0, 0.0}, {22.0e-6}, 68000.0};
    PartBench bench({{"v1a.cathode_capacitor", 0.25f}});
    const SushiDSP::BiasedTriodeComponents changed =
        SushiDSP::fitted(bench, "V1A", std::move(drawn));

    EXPECT_EQ(changed.bypass_change.capacitor_ratio, 0.25);
    EXPECT_EQ(changed.bypass_change.series_ratio, 1.0);
}

TEST(Small_FittedParts, APowerAmplifierIsListedByItsPlaces)
{
    PartBench bench;
    static_cast<void>(SushiDSP::fitted(bench, TestSupport::power_parts(1)));

    EXPECT_EQ(places(bench),
              (std::vector<std::string>{"Phase inverter", "Power tubes", "Output transformer",
                                        "Power supply", "Speaker"}));
}

TEST(Small_FittedParts, AnOpenLoopPowerAmplifierIsListedByItsPlaces)
{
    PartBench bench;
    static_cast<void>(SushiDSP::fitted(bench, TestSupport::open_loop_parts()));

    EXPECT_EQ(places(bench), (std::vector<std::string>{"Phase inverter", "Power tubes",
                                                       "Output transformer", "Power supply"}));
}

TEST(Small_FittedParts, NewPowerTubesKeepTheOutputsVoltsPerVoltAtThePlate)
{
    const SushiDSP::PowerAmplifierComponents drawn = TestSupport::power_parts(1);
    PartBench bench({{"power_tubes.tubes", 4.0f}});
    const SushiDSP::PowerAmplifierComponents changed = SushiDSP::fitted(bench, drawn);

    EXPECT_LT(travel(changed), travel(drawn));
    EXPECT_FLOAT_EQ(changed.tube_pairs[0].output_share / travel(changed),
                    drawn.tube_pairs[0].output_share / travel(drawn));
}
