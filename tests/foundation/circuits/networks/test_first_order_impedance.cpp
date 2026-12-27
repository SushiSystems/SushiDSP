/**************************************************************************/
/* test_first_order_impedance.cpp                                         */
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
 * @file test_first_order_impedance.cpp
 * @brief Tests the one-capacitor impedances against their parts.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <complex>

#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

#include "../impedances.hpp"

namespace
{
    /// @brief Returns an impedance's value at one complex frequency.
    std::complex<double> value_at(const SushiDSP::FirstOrderImpedance& impedance,
                                  std::complex<double> s)
    {
        return impedance.ohms * (1.0 + s * impedance.zero_seconds) /
               (1.0 + s * impedance.pole_seconds);
    }

    /// @brief The frequency of the comparisons, near the corner of each network below.
    const TestSupport::LadderFrequency K_AT(1.0e6, 700.0);
} // namespace

TEST(Small_FirstOrderImpedance, AResistorIsItselfAtEveryFrequency)
{
    EXPECT_EQ(value_at(SushiDSP::FirstOrderImpedance::resistor(4700.0), K_AT.s()),
              std::complex<double>(4700.0, 0.0));
}

TEST(Small_FirstOrderImpedance, ABypassedResistorIsItsCapacitorBesideItAndTheOtherInSeries)
{
    const std::complex<double> expected =
        22.0e3 + TestSupport::beside(100.0e3, K_AT.capacitor(2.2e-9));

    EXPECT_NEAR(std::abs(value_at(SushiDSP::FirstOrderImpedance::bypassed(100.0e3, 2.2e-9, 22.0e3),
                                  K_AT.s()) /
                             expected -
                         1.0),
                0.0, 1.0e-12);
}

TEST(Small_FirstOrderImpedance, AShuntedResistorIsTheLegBesideIt)
{
    const std::complex<double> expected =
        TestSupport::beside(4700.0, 1000.0 + K_AT.capacitor(100.0e-9));

    EXPECT_NEAR(std::abs(value_at(SushiDSP::FirstOrderImpedance::shunted(4700.0, 100.0e-9, 1000.0),
                                  K_AT.s()) /
                             expected -
                         1.0),
                0.0, 1.0e-12);
}

TEST(Small_FirstOrderImpedance, AResistorBehindAnImpedanceAddsToItAtEveryFrequency)
{
    const auto impedance = SushiDSP::FirstOrderImpedance::bypassed(100.0e3, 2.2e-9, 22.0e3);

    EXPECT_NEAR(std::abs(value_at(impedance.behind(1.0e6), K_AT.s()) /
                             (value_at(impedance, K_AT.s()) + 1.0e6) -
                         1.0),
                0.0, 1.0e-12);
}
