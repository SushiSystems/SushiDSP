/**************************************************************************/
/* test_coupled_divider.cpp                                               */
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
 * @file test_coupled_divider.cpp
 * @brief Tests the network between a plate and the next grid against its hand-solved ladder.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <complex>

#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>

#include "../impedances.hpp"
#include "../sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;

    /// @brief Returns a network with every part it can hold.
    SushiDSP::CoupledDividerComponents full_network()
    {
        SushiDSP::CoupledDividerComponents parts{};
        parts.source = SushiDSP::FirstOrderImpedance::bypassed(30000.0, 20.0e-9, 38000.0);
        parts.source_farads = 1.0e-9;
        parts.coupling_farads = 22.0e-9;
        parts.coupled_shunt_ohms = 1.0e6;
        parts.series_ohms = 470.0e3;
        parts.series_farads = 500.0e-12;
        parts.shunt_ohms = 470.0e3;
        parts.shunt_farads = 100.0e-12;
        parts.stopper_ohms = 68000.0;
        parts.grid_leak_ohms = 2.2e6;
        parts.grid_farads = 120.0e-12;
        return parts;
    }

    /// @brief Returns a network with only the parts it cannot be without.
    SushiDSP::CoupledDividerComponents least_network()
    {
        SushiDSP::CoupledDividerComponents parts{};
        parts.source = SushiDSP::FirstOrderImpedance::resistor(38000.0);
        parts.coupling_farads = 22.0e-9;
        parts.shunt_ohms = 1.0e6;
        parts.grid_farads = 120.0e-12;
        return parts;
    }

    /// @brief Returns the ladder's gain, solved by hand from the grid back to the plate.
    double ladder_gain(const SushiDSP::CoupledDividerComponents& parts, double frequency_hz)
    {
        using TestSupport::beside;
        using TestSupport::shunt_ohms;
        const TestSupport::LadderFrequency at(K_RATE, frequency_hz);
        const std::complex<double> grid =
            beside(shunt_ohms(parts.grid_leak_ohms), at.capacitor(parts.grid_farads));
        const std::complex<double> divided =
            beside(beside(shunt_ohms(parts.shunt_ohms), at.capacitor(parts.shunt_farads)),
                   parts.stopper_ohms + grid);
        const std::complex<double> upper =
            beside(parts.series_ohms, at.capacitor(parts.series_farads));
        const std::complex<double> coupled =
            beside(shunt_ohms(parts.coupled_shunt_ohms), upper + divided);
        const std::complex<double> behind_coupling = at.capacitor(parts.coupling_farads) + coupled;
        const std::complex<double> plate =
            beside(at.capacitor(parts.source_farads), behind_coupling);
        return std::abs(plate / (at.first_order(parts.source) + plate) * coupled / behind_coupling *
                        divided / (upper + divided) * grid / (parts.stopper_ohms + grid));
    }

    /// @brief Expects a network to have its ladder's gain over the audio band.
    void expect_the_ladder(const SushiDSP::CoupledDividerComponents& parts)
    {
        for (const double frequency : {50.0, 400.0, 3000.0, 12000.0})
        {
            SushiDSP::CoupledDivider network(K_RATE, parts);
            const double expected = ladder_gain(parts, frequency);
            EXPECT_NEAR(TestSupport::sine_gain(network, K_RATE, frequency, 0.3) / expected, 1.0,
                        1.0e-3)
                << frequency;
        }
    }
} // namespace

TEST(Small_CoupledDivider, ANetworkWithEveryPartHasItsLaddersGain)
{
    expect_the_ladder(full_network());
}

TEST(Small_CoupledDivider, ANetworkWithOnlyItsNeededPartsHasItsLaddersGain)
{
    expect_the_ladder(least_network());
}

TEST(Small_CoupledDivider, ResetDischargesTheCouplingCapacitor)
{
    SushiDSP::CoupledDivider network(K_RATE, full_network());
    network.process_sample(100.0f);

    network.reset();

    EXPECT_EQ(network.process_sample(0.0f), 0.0f);
}
