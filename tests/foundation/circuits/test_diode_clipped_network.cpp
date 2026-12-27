/**************************************************************************/
/* test_diode_clipped_network.cpp                                         */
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
 * @file test_diode_clipped_network.cpp
 * @brief Tests a network clipped by two antiparallel diode strings.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>

#include <SushiDSP/foundation/circuits/diode_clipped_network.hpp>

namespace
{
    constexpr double K_RATE = 96000.0;
    constexpr double K_SERIES_OHMS = 10.0e3;

    /// @brief The 1N4148 of the tests: Is, n and Vt.
    constexpr double K_SATURATION_AMPS = 2.52e-9, K_IDEALITY = 1.752, K_THERMAL_VOLTS = 0.025864;

    using Network = SushiDSP::DiodeClippedNetwork<1>;

    /// @brief Returns 10 kilohms into the strings, with 10 nanofarads beside them.
    Network clipper(double count)
    {
        Network::Netlist netlist;
        netlist.node_count = 2;
        netlist.voltage_source(1, 0);
        netlist.resistor(1, 2, K_SERIES_OHMS);
        netlist.capacitor(2, 0, 10.0e-9);
        netlist.nonlinear(2, 0);
        netlist.output(2, 0);
        const SushiDSP::SiliconDiode diode(K_SATURATION_AMPS, K_IDEALITY, K_THERMAL_VOLTS);
        return Network(K_RATE, netlist, SushiDSP::DiodeStringPort{diode, count});
    }

    /// @brief Returns where the output rests with a steady voltage on the input.
    double resting_volts(Network& network, float input)
    {
        float output = 0.0f;
        for (int sample = 0; sample < 2000; ++sample)
        {
            output = network.process_sample(input);
        }
        return output;
    }

    /// @brief Returns Shockley's current through both strings of @p count diodes.
    double string_amps(double volts, double count)
    {
        const double share = volts / (count * K_IDEALITY * K_THERMAL_VOLTS);
        return K_SATURATION_AMPS * (std::exp(share) - std::exp(-share));
    }
} // namespace

TEST(Small_DiodeClippedNetwork, TheOutputRestsWhereTheResistorFeedsTheDiodes)
{
    for (const double count : {1.0, 2.0, 3.0})
    {
        Network network = clipper(count);
        const double output = resting_volts(network, 9.0f);
        const double fed_amps = (9.0 - output) / K_SERIES_OHMS;

        // A float output carries 6e-8 of 2 V over the 0.045 V knee: 3e-6 of the current.
        EXPECT_NEAR(string_amps(output, count) / fed_amps, 1.0, 1.0e-4) << count;
    }
}

TEST(Small_DiodeClippedNetwork, TheOutputIsTheMirrorOfAMirroredInput)
{
    Network raised = clipper(1.0);
    Network lowered = clipper(1.0);

    EXPECT_NEAR(resting_volts(raised, 4.0f), -resting_volts(lowered, -4.0f), 1.0e-6);
}
