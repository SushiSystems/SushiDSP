/**************************************************************************/
/* silicon_diode.hpp                                                      */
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
 * @file silicon_diode.hpp
 * @brief Defines the Shockley-law silicon diode model for a DK-method solver.
 * @author Mustafa Garip
 */

#pragma once

#include <cmath>
#include <cstddef>

namespace SushiDSP
{
    /// @brief Models a Shockley-law silicon diode with an ideality factor as a nonlinear branch of
    /// a DK-method solver; the defaults match docs/reference/spice/models/d1n914.sub.
    ///
    /// The law is exact for |v| <= 40*n*Vt and continues on its own tangent beyond either knee,
    /// so the current is C^1 and finite everywhere (modules/foundation/circuits/README.md).
    class SiliconDiode
    {
        public:
            /// @brief The number of nonlinear branch equations this device contributes to a DK solve.
            static constexpr std::size_t K_BRANCH_COUNT = 1;

            /// @param saturation_current_amps Is, the diode's reverse saturation current.
            /// @param ideality_factor n, the Shockley ideality (emission coefficient).
            /// @param thermal_voltage_volts Vt, the thermal voltage (~0.025864 V at room temperature).
            explicit SiliconDiode(double saturation_current_amps = 2.52e-9,
                                  double ideality_factor = 1.752,
                                  double thermal_voltage_volts = 0.025864)
                : saturation_current_(saturation_current_amps),
                  scaled_thermal_voltage_(ideality_factor * thermal_voltage_volts),
                  inverse_scaled_thermal_voltage_(1.0 / scaled_thermal_voltage_),
                  knee_voltage_(K_MAX_EXPONENT_ARGUMENT * scaled_thermal_voltage_),
                  knee_current_(saturation_current_ * (std::exp(K_MAX_EXPONENT_ARGUMENT) - 1.0)),
                  knee_jacobian_(saturation_current_ * inverse_scaled_thermal_voltage_ *
                                 std::exp(K_MAX_EXPONENT_ARGUMENT)),
                  reverse_knee_current_(saturation_current_ *
                                        (std::exp(-K_MAX_EXPONENT_ARGUMENT) - 1.0)),
                  reverse_knee_jacobian_(saturation_current_ * inverse_scaled_thermal_voltage_ *
                                         std::exp(-K_MAX_EXPONENT_ARGUMENT))
            {
            }

            /// @brief Evaluates the diode current and its derivative from a single exponential.
            ///
            /// The DK solver always needs both, and current()/jacobian() each cost one exp(); this
            /// entry point costs one for the pair. current() and jacobian() forward here, so the
            /// Shockley law and its linear extrapolation exist in exactly one place.
            /// @param voltage The voltage across the diode (anode minus cathode), in volts.
            /// @param current_amps Receives the diode current in amperes. Always finite.
            /// @param conductance_siemens Receives di/dv in siemens. Always finite.
            void current_and_jacobian(double voltage, double& current_amps,
                                      double& conductance_siemens) const
            {
                if (voltage > knee_voltage_)
                {
                    current_amps = knee_current_ + knee_jacobian_ * (voltage - knee_voltage_);
                    conductance_siemens = knee_jacobian_;
                    return;
                }
                if (voltage < -knee_voltage_)
                {
                    current_amps =
                        reverse_knee_current_ + reverse_knee_jacobian_ * (voltage + knee_voltage_);
                    conductance_siemens = reverse_knee_jacobian_;
                    return;
                }

                const double exponential = std::exp(voltage * inverse_scaled_thermal_voltage_);
                current_amps = saturation_current_ * (exponential - 1.0);
                conductance_siemens =
                    saturation_current_ * inverse_scaled_thermal_voltage_ * exponential;
            }

            /// @brief Evaluates the diode current for a given branch voltage.
            /// @param voltage The voltage across the diode (anode minus cathode), in volts.
            /// @return The diode current in amperes. Always finite.
            double current(double voltage) const
            {
                double current_amps = 0.0;
                double conductance_siemens = 0.0;
                current_and_jacobian(voltage, current_amps, conductance_siemens);
                return current_amps;
            }

            /// @brief Evaluates the derivative of the diode current with respect to its voltage.
            /// @param voltage The voltage across the diode (anode minus cathode), in volts.
            /// @return di/dv in siemens. Always finite.
            double jacobian(double voltage) const
            {
                double current_amps = 0.0;
                double conductance_siemens = 0.0;
                current_and_jacobian(voltage, current_amps, conductance_siemens);
                return conductance_siemens;
            }

            /// @brief Returns the voltage that drives a forward current, the inverse of current().
            /// @param current_amps The diode current in amperes, from zero up.
            /// @return The voltage across the diode in volts.
            double voltage(double current_amps) const
            {
                if (current_amps > knee_current_)
                {
                    return knee_voltage_ + (current_amps - knee_current_) / knee_jacobian_;
                }
                return scaled_thermal_voltage_ * std::log1p(current_amps / saturation_current_);
            }

        private:
            /// @brief The exponent argument beyond which the model switches to a linear extrapolation.
            static constexpr double K_MAX_EXPONENT_ARGUMENT = 40.0;

            double saturation_current_;
            double scaled_thermal_voltage_;
            double inverse_scaled_thermal_voltage_;
            double knee_voltage_;
            double knee_current_;
            double knee_jacobian_;
            double reverse_knee_current_;
            double reverse_knee_jacobian_;
    };
} // namespace SushiDSP
