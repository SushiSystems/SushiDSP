/**************************************************************************/
/* stepped_network.hpp                                                    */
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
 * @file stepped_network.hpp
 * @brief Defines a netlist with one source and one probe, solved one sample at a time.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

#include <SushiDSP/foundation/circuits/circuits_log_category.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/foundation/math/dk/dk_circuit.hpp>
#include <SushiDSP/foundation/math/dk/dk_netlist.hpp>

namespace SushiDSP
{
    /// @brief Solves a netlist with one source and one probe, one sample at a time.
    /// @tparam K_STATES How many capacitors and inductors the netlist holds.
    /// @tparam K_BRANCHES How many nonlinear branches it holds.
    /// @tparam Port What dk::DkCircuit asks for those branches' currents.
    template <std::size_t K_STATES, std::size_t K_BRANCHES, typename Port> class SteppedNetwork
    {
        public:
            /// @brief The netlist this network is built from.
            using Netlist = dk::DkNetlist<K_STATES, K_BRANCHES, 1, 1>;

            /// @brief The change of a pot below which its matrices are left alone.
            static constexpr double K_POSITION_EPSILON = 1.0e-4;

            /// @brief Builds the matrices of @p netlist. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            /// @throws std::runtime_error when the netlist has no solution at that rate.
            SteppedNetwork(double sample_rate, const Netlist& netlist, const Port& port = Port{})
                : port_(port)
            {
                if (!circuit_.prepare(netlist, sample_rate))
                {
                    SD_LOG_ERROR(K_CIRCUITS_LOG_CATEGORY,
                                 "a circuit network could not derive its matrices at {} Hz; the "
                                 "constructor throws",
                                 sample_rate);
                    throw std::runtime_error("SteppedNetwork: the netlist has no solution");
                }
                applied_.fill(0.5);
            }

            /// @brief Stores a pot's electrical position, which update() makes audible.
            /// @param index The index DkNetlist::potentiometer() returned.
            /// @param position The a-to-wiper fraction of the track, in [0, 1].
            void set_potentiometer(std::size_t index, double position)
            {
                if (index >= applied_.size() ||
                    std::fabs(position - applied_[index]) <= K_POSITION_EPSILON)
                {
                    return;
                }
                applied_[index] = position;
                circuit_.set_potentiometer(index, position);
            }

            /// @brief Rebuilds the matrices when a pot has moved. Audio-thread safe.
            void update()
            {
                circuit_.update_matrices_if_dirty();
            }

            /// @brief Processes one sample. Audio-thread safe.
            /// @param input The source voltage.
            /// @return The probed voltage. Always finite.
            float process_sample(float input)
            {
                const std::array<double, 1> inputs{static_cast<double>(input)};
                std::array<double, 1> outputs{};
                circuit_.process_sample(port_, inputs, outputs);
                return static_cast<float>(outputs[0]);
            }

            /// @brief Discharges every capacitor and inductor.
            void reset()
            {
                circuit_.reset();
            }

        private:
            /// @brief The discretised netlist.
            dk::DkCircuit<K_STATES, K_BRANCHES, 1, 1> circuit_;

            /// @brief What the circuit asks for the nonlinear branches' currents.
            Port port_;

            /// @brief The pot positions the circuit was last given.
            std::array<double, dk::K_MAXIMUM_POTENTIOMETERS> applied_{};
    };
} // namespace SushiDSP
