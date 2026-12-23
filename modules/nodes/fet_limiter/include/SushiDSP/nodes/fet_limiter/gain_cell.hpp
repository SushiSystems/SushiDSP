/**************************************************************************/
/* gain_cell.hpp                                                          */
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
 * @file gain_cell.hpp
 * @brief Declares the limiter's circuit: a transistor's channel and the capacitor that drives it.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/fet_limiter/README.md
 */

#pragma once

namespace SushiDSP::fet_limiter
{
    inline constexpr double K_SERIES_OHMS = 27.0e3;      ///< Holds the divider's upper leg.
    inline constexpr double K_SATURATION_AMPS = 3.0e-3;  ///< Holds the transistor's I_DSS.
    inline constexpr double K_PINCH_OFF_VOLTS = 2.5;     ///< Holds its pinch-off, as a size.

    /// @brief Holds the divider's loss per volt over pinch-off: R * 2 I_DSS / V_P^2, 1/V.
    inline constexpr double K_LOSS_PER_VOLT = K_SERIES_OHMS * 2.0 * K_SATURATION_AMPS /
                                              (K_PINCH_OFF_VOLTS * K_PINCH_OFF_VOLTS);

    /// @brief Holds the peak at which the unit starts to turn down, -20 dB of full scale.
    inline constexpr double K_THRESHOLD = 0.1;

    /// @brief Holds the turn-down at which the ratio is the one chosen, as a loss: 10 dB.
    inline constexpr double K_RATED_LOSS = 3.1622776601683795;

    /// @brief Holds what the controls set in the circuit.
    struct Settings
    {
            double ratio = 4.0;        ///< Holds the ratio at K_RATED_LOSS, above 1.
            double attack_s = 2.0e-4;  ///< Holds the time constant the loop turns down with.
            double release_s = 0.25;   ///< Holds the time constant the capacitor empties with.
    };

    /// @brief Returns the bias the rectifier has to overcome for a ratio, in volts.
    double rectifier_bias(double ratio) noexcept;

    /// @brief Solves the divider and its control capacitor together, one sample at a time. The
    /// rectifier listens after the divider, so both voltages of a sample depend on each other.
    class GainCell
    {
        public:
            /// @brief Sets the rate the cell runs at, in hertz.
            void prepare(double sample_rate) noexcept;

            /// @brief Takes the controls; the capacitor keeps its charge.
            void set(const Settings& settings) noexcept;

            /// @brief Runs one sample.
            /// @param input The sample, 1 at full scale.
            /// @return The sample after the divider.
            double process_sample(double input) noexcept;

            /// @brief Empties the capacitor.
            void reset() noexcept;

        private:
            /// @brief Derives the step's shares from the settings and the rate.
            void derive() noexcept;

            Settings settings_;
            double sample_rate_ = 48000.0;
            double volts_ = 0.0;
            double bias_ = 0.0;
            double sensitivity_ = 0.0;
            double charge_share_ = 0.0;
            double drain_share_ = 0.0;
    };
} // namespace SushiDSP::fet_limiter
