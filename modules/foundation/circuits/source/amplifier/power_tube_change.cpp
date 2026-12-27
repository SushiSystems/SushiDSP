/**************************************************************************/
/* power_tube_change.cpp                                                  */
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
 * @file power_tube_change.cpp
 * @brief Implements what other tubes or another bias make of a power stage.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/amplifier/power_tube_change.hpp>

#include <algorithm>
#include <cmath>

namespace SushiDSP
{
    namespace
    {
        /// @brief The idle plate current of one tube in class AB, in amperes.
        constexpr double K_IDLE_AMPS = 0.035;

        /// @brief The least drive a bias leaves, in volts, where the tube is all but cut off.
        constexpr double K_LEAST_DRIVE_VOLTS = 0.5;

        /// @brief The three-halves law I = P (Vg1 + Vg2 / mu)^1.5 of one tube.
        class ThreeHalvesLaw
        {
            public:
                explicit ThreeHalvesLaw(const PowerTubeFigures& tube)
                    : amplification_(tube.screen_amplification),
                      perveance_(
                          tube.plate_amps /
                          std::pow(tube.grid_volts + tube.screen_volts / tube.screen_amplification,
                                   1.5))
                {
                }

                /// @brief Returns the drive Vg1 + Vg2 / mu at a plate current.
                double drive_at(double amps) const
                {
                    return std::pow(amps / perveance_, 2.0 / 3.0);
                }

                /// @brief Returns the plate current at a drive.
                double amps_at(double drive) const
                {
                    return perveance_ * std::pow(drive, 1.5);
                }

                /// @brief Returns the transconductance at a drive.
                double siemens_at(double drive) const
                {
                    return 1.5 * perveance_ * std::sqrt(drive);
                }

                /// @brief Returns the amplification from the grid to the screen.
                double amplification() const
                {
                    return amplification_;
                }

            private:
                double amplification_;
                double perveance_;
        };
    } // namespace

    PowerTubePreset with_power_tubes(const PowerTubePreset& drawn, PowerTubeKind drawn_kind,
                                     PowerTubeKind kind, double bias_ratio)
    {
        if (kind == drawn_kind && bias_ratio == 1.0)
        {
            return drawn;
        }
        const ThreeHalvesLaw before(power_tube_figures(drawn_kind));
        const ThreeHalvesLaw after(power_tube_figures(kind));

        // The drawing's bias and its idle current give the screen's supply, which stays.
        const double drawn_bias = std::fabs(drawn.cathode_bias_volts);
        const double drawn_drive = before.drive_at(K_IDLE_AMPS);
        const double screen_volts = before.amplification() * (drawn_bias + drawn_drive);

        const double cut_off = screen_volts / after.amplification();
        const double bias = std::min(bias_ratio * (cut_off - after.drive_at(K_IDLE_AMPS)),
                                     cut_off - K_LEAST_DRIVE_VOLTS);
        const double drive = cut_off - bias;

        PowerTubePreset changed = drawn;
        changed.cathode_bias_volts = -static_cast<float>(bias);
        changed.gain *=
            static_cast<float>(after.siemens_at(drive) / before.siemens_at(drawn_drive));
        changed.plate_swing.headroom_to_supply_volts *=
            static_cast<float>(after.amps_at(drive) / K_IDLE_AMPS);

        // The load line ends at the knee, which a stronger tube cannot pass.
        const double reach =
            after.amps_at(cut_off) / before.amps_at(screen_volts / before.amplification());
        changed.plate_swing.headroom_to_bottom_volts *= static_cast<float>(std::min(reach, 1.0));
        return changed;
    }
} // namespace SushiDSP
