/**************************************************************************/
/* first_order_impedance.hpp                                              */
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
 * @file first_order_impedance.hpp
 * @brief Defines the impedance of one capacitor among resistors, as a feedback divider's arm.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

namespace SushiDSP
{
    /// @brief An impedance R (1 + s z) / (1 + s p) between two nodes.
    struct FirstOrderImpedance
    {
            double ohms = 1.0;         ///< R, the impedance at rest.
            double zero_seconds = 0.0; ///< z.
            double pole_seconds = 0.0; ///< p.

            /// @brief Returns the resistance far above both corners.
            [[nodiscard]] constexpr double ohms_above_corner() const
            {
                return pole_seconds > 0.0 ? ohms * zero_seconds / pole_seconds : ohms;
            }

            /// @brief Returns this impedance with a resistor in series.
            [[nodiscard]] constexpr FirstOrderImpedance behind(double series_ohms) const
            {
                const double total = ohms + series_ohms;
                return {total, (ohms * zero_seconds + series_ohms * pole_seconds) / total,
                        pole_seconds};
            }

            /// @brief Returns a resistor.
            static constexpr FirstOrderImpedance resistor(double ohms)
            {
                return {ohms, 0.0, 0.0};
            }

            /// @brief Returns a resistor with a capacitor across it, in series with another.
            static constexpr FirstOrderImpedance bypassed(double ohms, double farads,
                                                          double series_ohms)
            {
                const double total = ohms + series_ohms;
                return {total, farads * ohms * series_ohms / total, farads * ohms};
            }

            /// @brief Returns a resistor beside a capacitor and a resistor in series.
            static constexpr FirstOrderImpedance shunted(double ohms, double farads,
                                                         double leg_ohms)
            {
                return {ohms, farads * leg_ohms, farads * (ohms + leg_ohms)};
            }
    };
} // namespace SushiDSP
