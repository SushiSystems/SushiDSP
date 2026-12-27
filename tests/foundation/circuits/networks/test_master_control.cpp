/**************************************************************************/
/* test_master_control.cpp                                                */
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
 * @file test_master_control.cpp
 * @brief Tests a master volume of either wiring against its hand-solved ladder.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <complex>

#include <SushiDSP/foundation/circuits/networks/master_control.hpp>

#include "../impedances.hpp"
#include "../sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;

    /// @brief Returns a master with every part it can hold.
    SushiDSP::MasterControlComponents master(SushiDSP::MasterWiring wiring)
    {
        SushiDSP::MasterControlComponents parts;
        parts.wiring = wiring;
        parts.source = SushiDSP::FirstOrderImpedance::bypassed(30000.0, 20.0e-9, 38000.0);
        parts.coupling_farads = 22.0e-9;
        parts.series_ohms = 220.0e3;
        parts.leg_farads = 4.7e-9;
        parts.leg_ohms = 10000.0;
        parts.leg_pot_ohms = 100.0e3;
        parts.pot_ohms = 250.0e3;
        parts.load_series_ohms = 47000.0;
        parts.load_ohms = 1.0e6;
        parts.load_farads = 100.0e-12;
        return parts;
    }

    /// @brief Returns the ladder's gain, solved by hand from the load back to the plate.
    double ladder_gain(const SushiDSP::MasterControlComponents& parts, double position,
                       double leg_position, double frequency_hz)
    {
        using TestSupport::beside;
        const TestSupport::LadderFrequency at(K_RATE, frequency_hz);
        const bool divides = parts.wiring == SushiDSP::MasterWiring::Divider;
        const std::complex<double> load = beside(parts.load_ohms, at.capacitor(parts.load_farads));
        const std::complex<double> hung = parts.load_series_ohms + load;
        const std::complex<double> lower = beside(position * parts.pot_ohms, hung);
        const std::complex<double> upper = divides ? (1.0 - position) * parts.pot_ohms : 0.0;
        const std::complex<double> leg =
            at.capacitor(parts.leg_farads) + parts.leg_ohms + leg_position * parts.leg_pot_ohms;
        const std::complex<double> top = beside(leg, upper + lower);
        const std::complex<double> before =
            at.first_order(parts.source) + at.capacitor(parts.coupling_farads) + parts.series_ohms;
        return std::abs(top / (before + top) * lower / (upper + lower) * load / hung);
    }

    /// @brief Expects one wiring to have its ladder's gain at three settings and frequencies.
    void expect_the_ladder(SushiDSP::MasterWiring wiring)
    {
        const SushiDSP::MasterControlComponents parts = master(wiring);
        for (const double position : {0.1, 0.5, 0.9})
        {
            for (const double frequency : {50.0, 1000.0, 8000.0})
            {
                SushiDSP::MasterControl control(K_RATE, parts);
                control.set_position(position, 1.0 - position);
                EXPECT_NEAR(TestSupport::sine_gain(control, K_RATE, frequency, 0.2) /
                                ladder_gain(parts, position, 1.0 - position, frequency),
                            1.0, 1.0e-3)
                    << position << " at " << frequency;
            }
        }
    }
} // namespace

TEST(Medium_MasterControl, ADividerHasItsLaddersGain)
{
    expect_the_ladder(SushiDSP::MasterWiring::Divider);
}

TEST(Medium_MasterControl, ARheostatHasItsLaddersGain)
{
    expect_the_ladder(SushiDSP::MasterWiring::Rheostat);
}
