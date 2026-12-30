/**************************************************************************/
/* stiff_diode_pair_port.hpp                                              */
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
 * @file stiff_diode_pair_port.hpp
 * @brief Declares the clip stage's diode-pair port with a diode too stiff to solve.
 * @author Mustafa Garip
 */

#pragma once

#include <array>

#include <SushiDSP/foundation/circuits/models/silicon_diode.hpp>

namespace SushiDSP::tube_dreamer_circuits
{
    /// @brief A diode pair nine times stiffer than a 1N914, with the port's evaluation trail recorded.
    ///
    /// n*Vt = 5 mV instead of 45.3 mV is not a real part; it is what makes Newton run out of its
    /// eight-iteration budget on the clip block, which is the only way to reach DkCircuit's failure
    /// path. previous_voltage and last_voltage let a caller say whether the solver's returned
    /// iterate was somewhere other than its last evaluation.
    struct StiffDiodePairPort
    {
            SiliconDiode diode{2.52e-9, 1.0, 5.0e-3};

            std::array<double, 1> last_voltage{};     ///< Port voltage of the most recent call.
            std::array<double, 1> previous_voltage{}; ///< Port voltage of the call before that.

            /// @brief Evaluates the pair's current and conductance, recording the trail.
            /// @param v The voltage across the first diode, anode to cathode, in volts.
            /// @param i Receives the first diode's current less the second's, in amperes.
            /// @param j Receives the sum of the two conductances, in siemens.
            void currents_and_jacobian(const std::array<double, 1>& v, std::array<double, 1>& i,
                                       std::array<std::array<double, 1>, 1>& j)
            {
                double reverse_amps = 0.0;
                double reverse_siemens = 0.0;
                diode.current_and_jacobian(v[0], i[0], j[0][0]);
                diode.current_and_jacobian(-v[0], reverse_amps, reverse_siemens);
                i[0] -= reverse_amps;
                j[0][0] += reverse_siemens;
                previous_voltage = last_voltage;
                last_voltage = v;
            }
    };
} // namespace SushiDSP::tube_dreamer_circuits
