/**************************************************************************/
/* test_slider_bus_equalizer.cpp                                          */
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
 * @file test_slider_bus_equalizer.cpp
 * @brief Tests the graphic equalizer whose sliders share two buses.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>

#include <SushiDSP/foundation/circuits/slider_bus_equalizer.hpp>

#include "sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;
    constexpr double K_TRAP_OHMS = 1000.0;
    constexpr double K_BUS_OHMS = 4700.0;

    /// @brief Returns a trap of 1 kilohm that resonates at one frequency.
    SushiDSP::SliderBusTrap trap_at(double frequency_hz, double farads)
    {
        const double radians = 6.283185307179586 * frequency_hz;
        return {K_TRAP_OHMS, farads, 1.0 / (radians * radians * farads)};
    }

    /// @brief Returns an equalizer with traps at 100, 300, 1000, 3000 and 9000 Hz and equal
    /// resistors on both buses.
    SushiDSP::SliderBusEqualizer equalizer()
    {
        return SushiDSP::SliderBusEqualizer(
            K_RATE, {{{trap_at(100.0, 1.0e-6), trap_at(300.0, 330.0e-9), trap_at(1000.0, 100.0e-9),
                       trap_at(3000.0, 33.0e-9), trap_at(9000.0, 10.0e-9)}},
                     100.0e3,
                     K_BUS_OHMS,
                     K_BUS_OHMS});
    }

    /// @brief Returns the gain at 1 kHz with the middle slider at one position.
    double gain_with_middle_at(double position)
    {
        SushiDSP::SliderBusEqualizer bands = equalizer();
        bands.set_band(2, position);
        return TestSupport::sine_gain(bands, K_RATE, 1000.0, 0.1);
    }
} // namespace

TEST(Small_SliderBusEqualizer, EverySliderAtItsCentreIsFlat)
{
    for (const double frequency : {100.0, 1000.0, 8000.0})
    {
        SushiDSP::SliderBusEqualizer bands = equalizer();
        EXPECT_NEAR(TestSupport::sine_gain(bands, K_RATE, frequency, 0.1), 1.0, 1.0e-5)
            << frequency;
    }
}

TEST(Small_SliderBusEqualizer, ABoostAndTheSameCutAreReciprocal)
{
    // Equal bus resistors make the two buses mirror images of each other.
    for (const double position : {0.3, 0.7, 1.0})
    {
        EXPECT_NEAR(gain_with_middle_at(position) * gain_with_middle_at(-position), 1.0, 1.0e-3)
            << position;
    }
}

TEST(Small_SliderBusEqualizer, AFullBoostGivesTheFeedbackResistorOverTheTrap)
{
    SushiDSP::SliderBusEqualizer::Components alone{{}, 100.0e3, K_BUS_OHMS, K_BUS_OHMS};
    alone.traps.fill({1.0e12, 1.0e-6, 1.0e-3});
    alone.traps[2] = trap_at(1000.0, 100.0e-9);
    SushiDSP::SliderBusEqualizer bands(K_RATE, alone);
    bands.set_band(2, 1.0);

    EXPECT_NEAR(TestSupport::sine_gain(bands, K_RATE, 1000.0, 0.1), 1.0 + K_BUS_OHMS / K_TRAP_OHMS,
                5.0e-3);
}

TEST(Small_SliderBusEqualizer, ABandPastTheLastIsIgnored)
{
    SushiDSP::SliderBusEqualizer bands = equalizer();

    bands.set_band(SushiDSP::SliderBusEqualizer::K_BAND_COUNT, 1.0);

    EXPECT_NEAR(TestSupport::sine_gain(bands, K_RATE, 1000.0, 0.1), 1.0, 1.0e-5);
}
