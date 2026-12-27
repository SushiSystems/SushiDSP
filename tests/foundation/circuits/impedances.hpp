/**************************************************************************/
/* impedances.hpp                                                         */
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
 * @file impedances.hpp
 * @brief Gives the impedances of parts as the trapezoidal rule leaves them.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/foundation/circuits/README.md
 */

#pragma once

#include <cmath>
#include <complex>

#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

namespace TestSupport
{
    /// @brief Holds the frequency a ladder is solved at, moved the way the trapezoidal rule moves
    /// it, so a discretised network has to match the ladder to rounding.
    class LadderFrequency
    {
        public:
            /// @param sample_rate The rate the network runs at, in hertz.
            /// @param frequency_hz The frequency the network is measured at.
            LadderFrequency(double sample_rate, double frequency_hz)
                : s_(0.0, 2.0 * sample_rate * std::tan(K_PI * frequency_hz / sample_rate))
            {
            }

            /// @brief Returns the complex frequency.
            [[nodiscard]] std::complex<double> s() const
            {
                return s_;
            }

            /// @brief Returns a capacitor's impedance; none is an open circuit of 1e15 ohms.
            [[nodiscard]] std::complex<double> capacitor(double farads) const
            {
                return farads > 0.0 ? 1.0 / (s_ * farads) : std::complex<double>(1.0e15, 0.0);
            }

            /// @brief Returns a first-order impedance.
            [[nodiscard]] std::complex<double>
            first_order(const SushiDSP::FirstOrderImpedance& impedance) const
            {
                return impedance.ohms * (1.0 + s_ * impedance.zero_seconds) /
                       (1.0 + s_ * impedance.pole_seconds);
            }

        private:
            static constexpr double K_PI = 3.14159265358979323846;

            /// @brief The complex frequency.
            std::complex<double> s_;
    };

    /// @brief Returns two impedances side by side.
    inline std::complex<double> beside(std::complex<double> one, std::complex<double> other)
    {
        return one * other / (one + other);
    }

    /// @brief Returns a resistor for a ladder; none is an open circuit of 1e15 ohms.
    inline std::complex<double> shunt_ohms(double ohms)
    {
        return ohms > 0.0 ? ohms : 1.0e15;
    }
} // namespace TestSupport
