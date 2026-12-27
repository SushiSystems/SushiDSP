/**************************************************************************/
/* koren_triode.hpp                                                       */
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
 * @file koren_triode.hpp
 * @brief Declares Koren's triode law for any set of figures.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cmath>
#include <cstddef>

#include <SushiDSP/foundation/circuits/models/soft_transition.hpp>

namespace SushiDSP
{
    /// @brief The five figures Koren's plate law describes a triode with.
    struct KorenFigures
    {
            double amplification;      ///< The amplification factor MU.
            double exponent;           ///< The plate current's exponent EX.
            double perveance_divisor;  ///< The perveance divisor KG1.
            double grid_drive;         ///< The grid drive's sharpness KP.
            double knee_volts_squared; ///< The knee's softening KVB.
    };

    /// @brief Koren's plate law with Norman's soft grid-conduction law, for the triode a set of
    /// figures describes.
    ///
    /// The two branch voltages are v[0] = Vgk and v[1] = Vpk; the two branch currents are i[0] = Ig
    /// and i[1] = Ip. Every entry point is allocation-free, throw-free and safe on the audio
    /// thread.
    class KorenTriode
    {
        public:
            /// Branch 0 is the grid, branch 1 is the plate.
            static constexpr std::size_t K_BRANCH_COUNT = 2;

            /// Norman grid-current scale IG0, in amperes (12ax7_koren.sub).
            static constexpr double K_GRID_CURRENT_SCALE = 1.0e-6;

            /// Norman grid-conduction threshold VGAMMA, in volts (12ax7_koren.sub).
            static constexpr double K_GRID_THRESHOLD_VOLTS = 0.5;

            /// Norman grid-conduction transition width VTG, in volts (12ax7_koren.sub).
            static constexpr double K_GRID_TRANSITION_VOLTS = 0.15;

            explicit constexpr KorenTriode(const KorenFigures& figures) : figures_(figures)
            {
            }

            /// @brief Evaluates both branch currents and the 2x2 Jacobian at one operating point.
            ///
            /// The current and its derivative share the root, the softplus, the logistic and
            /// E1^(kx-1). current() and jacobian() forward here.
            /// @param v Branch voltages: v[0] = Vgk, v[1] = Vpk, in volts.
            /// @param i Receives the branch currents: i[0] = Ig, i[1] = Ip, in amperes.
            /// @param j Receives the 2x2 Jacobian j[a][b] = d i_a / d v_b in siemens.
            void current_and_jacobian(const std::array<double, 2>& v, std::array<double, 2>& i,
                                      std::array<std::array<double, 2>, 2>& j) const
            {
                const double vgk = v[0];
                const double vpk = v[1];

                const double root = std::sqrt(figures_.knee_volts_squared + vpk * vpk); // root
                const double t =
                    figures_.grid_drive * (1.0 / figures_.amplification + vgk / root); // t
                double s = 0.0;                                                        // s
                double sigma = 0.0;                                                    // sigma
                models::softplus_and_logistic(t, s, sigma);
                const double e1 = vpk * s / figures_.grid_drive; // E1

                double grid_softplus = 0.0;
                double grid_logistic = 0.0;
                models::softplus_and_logistic((vgk - K_GRID_THRESHOLD_VOLTS) /
                                                  K_GRID_TRANSITION_VOLTS,
                                              grid_softplus, grid_logistic);

                const double de1_dvgk = vpk * sigma / root; // dE1/dVgk
                const double de1_dvpk = s / figures_.grid_drive -
                                        vpk * vpk * vgk * sigma / (root * root * root); // dE1/dVpk

                // kx > 1, so Ip and its derivatives vanish continuously at E1 = 0.
                const double e1_power =
                    e1 <= 0.0 ? 0.0 : std::pow(e1, figures_.exponent - 1.0); // E1^(kx-1)
                const double dip_de1 =
                    2.0 * figures_.exponent * e1_power / figures_.perveance_divisor;

                i[0] = K_GRID_CURRENT_SCALE * grid_softplus;             // Ig
                i[1] = 2.0 * e1_power * e1 / figures_.perveance_divisor; // Ip

                j[0][0] = (K_GRID_CURRENT_SCALE / K_GRID_TRANSITION_VOLTS) * grid_logistic;
                j[0][1] = 0.0;
                j[1][0] = dip_de1 * de1_dvgk; // dIp/dVgk
                j[1][1] = dip_de1 * de1_dvpk; // dIp/dVpk
            }

            /// @brief Evaluates the grid and plate currents at one operating point.
            /// @param v Branch voltages: v[0] = Vgk, v[1] = Vpk, in volts.
            /// @param i Receives the branch currents: i[0] = Ig, i[1] = Ip, in amperes.
            void current(const std::array<double, 2>& v, std::array<double, 2>& i) const
            {
                std::array<std::array<double, 2>, 2> discarded_jacobian{};
                current_and_jacobian(v, i, discarded_jacobian);
            }

            /// @brief Evaluates the branch-current Jacobian j[a][b] = d i_a / d v_b at one point.
            /// @param v Branch voltages: v[0] = Vgk, v[1] = Vpk, in volts.
            /// @param j Receives the 2x2 Jacobian in siemens; j[0][1] is exactly zero because the
            /// grid current depends on Vgk alone.
            void jacobian(const std::array<double, 2>& v,
                          std::array<std::array<double, 2>, 2>& j) const
            {
                std::array<double, 2> discarded_currents{};
                current_and_jacobian(v, discarded_currents, j);
            }

        private:
            /// @brief The tube's figures.
            KorenFigures figures_;
    };
} // namespace SushiDSP
