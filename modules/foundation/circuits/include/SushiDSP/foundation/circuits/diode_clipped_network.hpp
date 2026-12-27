/**************************************************************************/
/* diode_clipped_network.hpp                                              */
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
 * @file diode_clipped_network.hpp
 * @brief Defines the network that one string of diodes clips in both directions.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/circuits/models/silicon_diode.hpp>
#include <SushiDSP/foundation/circuits/stepped_network.hpp>

namespace SushiDSP
{
    /// @brief Two antiparallel strings of equal diodes as one branch of a dk::DkCircuit.
    struct DiodeStringPort
    {
            SiliconDiode diode; ///< One diode of the strings.
            double count = 1.0; ///< How many of them stand in series in each direction.

            /// @brief Evaluates the branch's current and its derivative.
            void currents_and_jacobian(const std::array<double, 1>& voltage,
                                       std::array<double, 1>& current,
                                       std::array<std::array<double, 1>, 1>& jacobian) const
            {
                const double share = voltage[0] / count;
                double forward = 0.0, forward_siemens = 0.0;
                double reverse = 0.0, reverse_siemens = 0.0;
                diode.current_and_jacobian(share, forward, forward_siemens);
                diode.current_and_jacobian(-share, reverse, reverse_siemens);
                current[0] = forward - reverse;
                jacobian[0][0] = (forward_siemens + reverse_siemens) / count;
            }
    };

    /// @brief A SteppedNetwork whose one nonlinear branch is a DiodeStringPort.
    template <std::size_t K_STATES>
    using DiodeClippedNetwork = SteppedNetwork<K_STATES, 1, DiodeStringPort>;
} // namespace SushiDSP
