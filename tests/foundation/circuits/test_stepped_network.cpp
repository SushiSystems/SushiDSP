/**************************************************************************/
/* test_stepped_network.cpp                                               */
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
 * @file test_stepped_network.cpp
 * @brief Tests a netlist run one sample at a time.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <complex>
#include <cstddef>
#include <stdexcept>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/stepped_network.hpp>

#include "impedances.hpp"
#include "sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;

    using Network = SushiDSP::LinearNetwork<1>;

    /// @brief Returns 10 kilohms into 10 nanofarads, the output across the capacitor.
    Network::Netlist low_pass()
    {
        Network::Netlist netlist;
        netlist.node_count = 2;
        netlist.voltage_source(1, 0);
        netlist.resistor(1, 2, 10.0e3);
        netlist.capacitor(2, 0, 10.0e-9);
        netlist.output(2, 0);
        return netlist;
    }

    /// @brief Returns a 10 kilohm pot across the source with a picofarad on its wiper.
    Network::Netlist divider()
    {
        Network::Netlist netlist;
        netlist.node_count = 2;
        netlist.voltage_source(1, 0);
        netlist.potentiometer(1, 2, 0, 10.0e3);
        netlist.capacitor(2, 0, 1.0e-12);
        netlist.output(2, 0);
        return netlist;
    }

    /// @brief Returns a source and a second node that nothing holds.
    Network::Netlist floating_node()
    {
        Network::Netlist netlist;
        netlist.node_count = 2;
        netlist.voltage_source(1, 0);
        netlist.capacitor(1, 0, 1.0e-9);
        netlist.output(2, 0);
        return netlist;
    }
} // namespace

TEST(Small_SteppedNetwork, ALowPassHasTheGainOfItsDivider)
{
    for (const double frequency : {100.0, 1000.0, 8000.0})
    {
        Network network(K_RATE, low_pass());
        const TestSupport::LadderFrequency at(K_RATE, frequency);
        const std::complex<double> capacitor = at.capacitor(10.0e-9);
        const double expected = std::abs(capacitor / (10.0e3 + capacitor));

        EXPECT_NEAR(TestSupport::sine_gain(network, K_RATE, frequency, 0.01), expected, 1.0e-5)
            << frequency;
    }
}

TEST(Small_SteppedNetwork, APotentiometerDividesWhereItWasSetOnceUpdated)
{
    Network network(K_RATE, divider());
    network.set_potentiometer(0, 0.25);
    network.update();

    EXPECT_NEAR(TestSupport::sine_gain(network, K_RATE, 1000.0, 0.001), 0.75, 1.0e-5);
}

TEST(Small_SteppedNetwork, ResetDischargesItsCapacitors)
{
    Network network(K_RATE, low_pass());
    TestSupport::sine_gain(network, K_RATE, 1000.0, 0.001);

    network.reset();

    EXPECT_EQ(network.process_sample(0.0f), 0.0f);
}

TEST(Small_SteppedNetwork, ANetlistWithoutASolutionIsRefused)
{
    EXPECT_THROW(Network(K_RATE, floating_node()), std::runtime_error);
}
