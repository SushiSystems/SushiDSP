/**************************************************************************/
/* test_series_impedance.cpp                                              */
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
 * @file test_series_impedance.cpp
 * @brief Tests that an impedance placed in a netlist has its value at every frequency.
 * @author Mustafa Garip & Sushi Systems
 */

#include <complex>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/series_impedance.hpp>

#include "../impedances.hpp"
#include "../sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;

    /// @brief The resistor the impedance drives.
    constexpr double K_LOAD_OHMS = 47000.0;

    /// @brief Expects a divider of an impedance and a resistor to have its ratio over the band.
    void expect_the_divider(const SushiDSP::FirstOrderImpedance& impedance)
    {
        for (const double frequency : {50.0, 400.0, 3000.0, 12000.0})
        {
            SushiDSP::LinearNetwork<1>::Netlist netlist;
            netlist.node_count = 3;
            netlist.voltage_source(1, 0);
            SushiDSP::place_series_impedance(netlist, 1, 2, 3, impedance);
            netlist.resistor(3, 0, K_LOAD_OHMS);
            netlist.output(3, 0);
            SushiDSP::LinearNetwork<1> network(K_RATE, netlist);
            const TestSupport::LadderFrequency at(K_RATE, frequency);
            const double expected =
                std::abs(K_LOAD_OHMS / (K_LOAD_OHMS + at.first_order(impedance)));

            EXPECT_NEAR(TestSupport::sine_gain(network, K_RATE, frequency, 0.1) / expected, 1.0,
                        1.0e-3)
                << frequency;
        }
    }
} // namespace

TEST(Small_SeriesImpedance, ABypassedResistorFallsToWhatStandsInSeriesWithIt)
{
    expect_the_divider(SushiDSP::FirstOrderImpedance::bypassed(56000.0, 10.0e-9, 38000.0));
}

TEST(Small_SeriesImpedance, AResistorStaysAResistor)
{
    expect_the_divider(SushiDSP::FirstOrderImpedance::resistor(38000.0));
}
