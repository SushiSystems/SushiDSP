/**************************************************************************/
/* test_gain_control.cpp                                                  */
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
 * @file test_gain_control.cpp
 * @brief Tests a volume pot with its bright network against its hand-solved ladder.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <complex>

#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>

#include "../impedances.hpp"
#include "../sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;

    /// @brief Returns a control with every part it can hold.
    SushiDSP::GainControlComponents full_control()
    {
        SushiDSP::GainControlComponents parts{};
        parts.source = SushiDSP::FirstOrderImpedance::bypassed(30000.0, 20.0e-9, 38000.0);
        parts.coupling_farads = 22.0e-9;
        parts.coupled_shunt_ohms = 2.2e6;
        parts.series_ohms = 470.0e3;
        parts.series_farads = 470.0e-12;
        parts.track_shunt_ohms = 1.5e6;
        parts.potentiometer_ohms = 1.0e6;
        parts.bright_farads = 1.0e-9;
        parts.bright_shunt_ohms = 3.3e6;
        parts.stopper_ohms = 68000.0;
        parts.grid_leak_ohms = 4.7e6;
        parts.grid_farads = 150.0e-12;
        return parts;
    }

    /// @brief Returns the ladder's gain at one wiper position, solved by hand from the grid back.
    double ladder_gain(const SushiDSP::GainControlComponents& parts, double position,
                       double frequency_hz)
    {
        using TestSupport::beside;
        using TestSupport::shunt_ohms;
        const TestSupport::LadderFrequency at(K_RATE, frequency_hz);
        const std::complex<double> grid =
            beside(shunt_ohms(parts.grid_leak_ohms), at.capacitor(parts.grid_farads));
        const std::complex<double> wiper =
            beside(position * parts.potentiometer_ohms, parts.stopper_ohms + grid);
        const std::complex<double> upper =
            beside(beside((1.0 - position) * parts.potentiometer_ohms,
                          shunt_ohms(parts.bright_shunt_ohms)),
                   at.capacitor(parts.bright_farads));
        const std::complex<double> top = beside(shunt_ohms(parts.track_shunt_ohms), upper + wiper);
        const std::complex<double> series =
            beside(parts.series_ohms, at.capacitor(parts.series_farads));
        const std::complex<double> coupled =
            beside(shunt_ohms(parts.coupled_shunt_ohms), series + top);
        return std::abs(
            coupled /
            (at.first_order(parts.source) + at.capacitor(parts.coupling_farads) + coupled) * top /
            (series + top) * wiper / (upper + wiper) * grid / (parts.stopper_ohms + grid));
    }
} // namespace

TEST(Medium_GainControl, EveryWiperPositionHasItsLaddersGain)
{
    const SushiDSP::GainControlComponents parts = full_control();
    for (const double position : {0.1, 0.5, 0.9})
    {
        for (const double frequency : {50.0, 1000.0, 8000.0})
        {
            SushiDSP::GainControl control(K_RATE, parts);
            control.set_position(position);
            EXPECT_NEAR(TestSupport::sine_gain(control, K_RATE, frequency, 0.4) /
                            ladder_gain(parts, position, frequency),
                        1.0, 1.0e-3)
                << position << " at " << frequency;
        }
    }
}

TEST(Small_GainControl, AWiperAtTheFootPassesUnderAThousandth)
{
    SushiDSP::GainControlComponents parts = full_control();
    parts.bright_farads = 0.0;
    SushiDSP::GainControl control(K_RATE, parts);

    control.set_position(0.0);

    EXPECT_LT(TestSupport::sine_gain(control, K_RATE, 1000.0, 0.01), 1.0e-3);
}
