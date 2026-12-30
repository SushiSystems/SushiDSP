/**************************************************************************/
/* dk_circuit.hpp                                                         */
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
 * @file dk_circuit.hpp
 * @brief Defines one discretised nonlinear circuit block of the nodal DK method.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include <SushiDSP/foundation/math/dk/damped_newton_solver.hpp>
#include <SushiDSP/foundation/math/dk/dense_lu.hpp>
#include <SushiDSP/foundation/math/dk/dk_netlist.hpp>

namespace SushiDSP::dk
{
    /// @brief Floor applied to each potentiometer section's resistance.
    ///
    /// A knob at an end stop would otherwise leave a section at exactly zero ohms, shorting two
    /// nodes and making the augmented nodal matrix singular. One ohm is one to three orders of
    /// magnitude below any real pot's wiper contact resistance, so the floor is inaudible while
    /// it keeps the derivation well posed.
    inline constexpr double K_MINIMUM_POT_OHMS = 1.0;

    namespace Detail
    {
        /// @brief Says whether a glue of N branches answers `starting_voltages`.
        template <typename System, std::size_t N, typename = void>
        struct StartsItsSolves : std::false_type
        {
        };

        /// @brief The case of a glue that answers it.
        template <typename System, std::size_t N>
        struct StartsItsSolves<System, N,
                               std::void_t<decltype(std::declval<const System&>().starting_voltages(
                                   std::declval<const std::array<double, N>&>(),
                                   std::declval<const std::array<std::array<double, N>, N>&>(),
                                   std::declval<std::array<double, N>&>()))>> : std::true_type
        {
        };
    } // namespace Detail

    /// @brief Solves one discretised nonlinear circuit block by damped Newton per sample, on the
    /// nodal DK method with the trapezoidal rule (modules/foundation/math/README.md).
    ///
    /// The caller's NonlinearSystem exposes `void currents_and_jacobian(const std::array<double,
    /// N>& v, std::array<double, N>& i, std::array<std::array<double, N>, N>& j) const`; the
    /// Jacobian buffer arrives zeroed. No output is ever non-finite.
    /// @tparam N Nonlinear branch count; may be zero, in which case no solver runs.
    template <std::size_t S, std::size_t N, std::size_t I, std::size_t O> class DkCircuit
    {
        public:
            /// @brief Dimension of the augmented nodal system at the maximum supported node count.
            ///
            /// One row and one column per node, per input source and per nullor. At the worst shape
            /// that is 16 + 2 + 4 = 22, so the system and its inverse are under 8 KB together.
            static constexpr std::size_t K_MAXIMUM_SYSTEM_ORDER =
                K_MAXIMUM_NODES + I + K_MAXIMUM_NULLORS;

            /// @brief Validates a netlist, discretises it at the run rate and derives the matrices.
            ///
            /// The run rate is the oversampled rate the block will actually be stepped at, not the
            /// host rate. All potentiometers start at position 0.5. Also clears state and statistics.
            /// @param netlist The circuit description; copied, so the builder may go out of scope.
            /// @param sample_rate Run rate in hertz, strictly positive.
            /// @return False when the netlist is malformed or the nodal system is singular; the
            /// object is then not usable.
            bool prepare(const DkNetlist<S, N, I, O>& netlist, double sample_rate)
            {
                if (!(sample_rate > 0.0))
                {
                    return false;
                }
                if (netlist.node_count == 0 || netlist.node_count > K_MAXIMUM_NODES)
                {
                    return false;
                }
                if (netlist.resistor_count_ > K_MAXIMUM_RESISTORS || netlist.reactive_count_ != S ||
                    netlist.source_count_ != I || netlist.nonlinear_count_ != N ||
                    netlist.output_count_ != O ||
                    netlist.potentiometer_count_ > K_MAXIMUM_POTENTIOMETERS ||
                    netlist.nullor_count_ > K_MAXIMUM_NULLORS)
                {
                    return false;
                }

                for (std::size_t index = 0; index < netlist.resistor_count_; ++index)
                {
                    if (!in_range(netlist.resistors_[index], netlist.node_count) ||
                        !(netlist.resistors_[index].value > 0.0))
                    {
                        return false;
                    }
                }
                for (std::size_t index = 0; index < S; ++index)
                {
                    if (!in_range(netlist.reactive_[index], netlist.node_count) ||
                        !(netlist.reactive_[index].value > 0.0))
                    {
                        return false;
                    }
                }
                for (std::size_t index = 0; index < I; ++index)
                {
                    if (!in_range(netlist.sources_[index], netlist.node_count))
                    {
                        return false;
                    }
                }
                for (std::size_t index = 0; index < N; ++index)
                {
                    if (!in_range(netlist.nonlinear_[index], netlist.node_count))
                    {
                        return false;
                    }
                }
                for (std::size_t index = 0; index < O; ++index)
                {
                    if (!in_range(netlist.outputs_[index], netlist.node_count))
                    {
                        return false;
                    }
                }
                for (std::size_t index = 0; index < netlist.nullor_count_; ++index)
                {
                    if (!in_range(netlist.nullors_[index].nullator, netlist.node_count) ||
                        !in_range(netlist.nullors_[index].norator, netlist.node_count))
                    {
                        return false;
                    }
                }
                for (std::size_t index = 0; index < netlist.potentiometer_count_; ++index)
                {
                    const PotentiometerEntry& entry = netlist.potentiometers_[index];
                    if (entry.first_section_index >= netlist.resistor_count_ ||
                        entry.second_section_index >= netlist.resistor_count_ ||
                        !(entry.total_ohms > 0.0))
                    {
                        return false;
                    }
                }

                netlist_ = netlist;
                node_count_ = netlist.node_count;
                sample_rate_ = sample_rate;

                for (std::size_t index = 0; index < S; ++index)
                {
                    // Gx is 2C/T for a capacitor and T/(2L) for an inductor, with T = 1/sample_rate.
                    gx_[index] = netlist_.reactive_sign_[index] > 0.0
                                     ? 2.0 * netlist_.reactive_[index].value * sample_rate
                                     : 1.0 / (2.0 * netlist_.reactive_[index].value * sample_rate);
                }

                for (std::size_t index = 0; index < K_MAXIMUM_POTENTIOMETERS; ++index)
                {
                    pot_position_[index] = 0.5;
                }
                matrices_dirty_ = true;

                const bool derived = derive();
                reset();
                return derived;
            }

            /// @brief Advances the circuit by one sample. Newton starts from the previous sample's
            /// port voltages, or from what the glue's `starting_voltages` makes of them.
            ///
            /// Allocation-free, lock-free, syscall-free and throw-free, provided the models are.
            /// @param nonlinear The model glue instance; referenced, never stored.
            /// @param inputs Source voltages u[n], in the order the sources were added.
            /// @param outputs Probe voltages y[n], overwritten; always finite.
            template <typename NonlinearSystem>
            void process_sample(NonlinearSystem& nonlinear, const std::array<double, I>& inputs,
                                std::array<double, O>& outputs)
            {
                static_cast<void>(nonlinear);
                state_backup_ = state_;

                if constexpr (N > 0)
                {
                    // p[n] = D x[n-1] + E u[n]  (phase 7 step 2 plan, Per sample).
                    for (std::size_t row = 0; row < N; ++row)
                    {
                        double accumulator = 0.0;
                        for (std::size_t column = 0; column < S; ++column)
                        {
                            accumulator += matrix_d_[row][column] * state_[column];
                        }
                        for (std::size_t column = 0; column < I; ++column)
                        {
                            accumulator += matrix_e_[row][column] * inputs[column];
                        }
                        open_circuit_voltage_[row] = accumulator;
                    }
                    if constexpr (Detail::StartsItsSolves<NonlinearSystem, N>::value)
                    {
                        nonlinear.starting_voltages(open_circuit_voltage_, matrix_f_,
                                                    nonlinear_voltage_);
                    }

                    // The adapter holds five references and nothing else, so it allocates nothing.
                    struct NewtonAdapter
                    {
                            NonlinearSystem& system;
                            const std::array<double, N>& open_circuit;
                            const std::array<std::array<double, N>, N>& f_matrix;
                            std::array<double, N>& branch_current;
                            std::array<std::array<double, N>, N>& model_jacobian;

                            void
                            residual_and_jacobian(const std::array<double, N>& v,
                                                  std::array<double, N>& residual,
                                                  std::array<std::array<double, N>, N>& jacobian)
                            {
                                for (std::size_t row = 0; row < N; ++row)
                                {
                                    for (std::size_t column = 0; column < N; ++column)
                                    {
                                        model_jacobian[row][column] = 0.0;
                                    }
                                }
                                system.currents_and_jacobian(v, branch_current, model_jacobian);

                                // r(v) = v - p - F f(v)  (phase 7 step 2 plan, Newton on the nonlinear port).
                                for (std::size_t row = 0; row < N; ++row)
                                {
                                    double accumulator = v[row] - open_circuit[row];
                                    for (std::size_t column = 0; column < N; ++column)
                                    {
                                        accumulator -=
                                            f_matrix[row][column] * branch_current[column];
                                    }
                                    residual[row] = accumulator;
                                }

                                // J(v) = Identity - F Jf(v).
                                for (std::size_t row = 0; row < N; ++row)
                                {
                                    for (std::size_t column = 0; column < N; ++column)
                                    {
                                        double accumulator = row == column ? 1.0 : 0.0;
                                        for (std::size_t inner = 0; inner < N; ++inner)
                                        {
                                            accumulator -= f_matrix[row][inner] *
                                                           model_jacobian[inner][column];
                                        }
                                        jacobian[row][column] = accumulator;
                                    }
                                }
                            }
                    };

                    NewtonAdapter adapter{nonlinear, open_circuit_voltage_, matrix_f_,
                                          nonlinear_current_, model_jacobian_};
                    if (!solver_.solve(adapter, nonlinear_voltage_))
                    {
                        // A failed solve leaves the currents stale (modules/foundation/math/README.md).
                        ++non_converged_samples_;
                        adapter.residual_and_jacobian(nonlinear_voltage_, residual_scratch_,
                                                      jacobian_scratch_);
                    }
                }

                // y[n] = G x[n-1] + H u[n] + K i[n]  (phase 7 step 2 plan, Per sample).
                for (std::size_t row = 0; row < O; ++row)
                {
                    outputs[row] = output_from_state(row, state_, inputs, true);
                }

                // x[n] = A x[n-1] + B u[n] + C i[n]  (phase 7 step 2 plan, Per sample).
                next_state_.fill(0.0);
                accumulate_columns(state_columns_, state_);
                accumulate_columns(input_columns_, inputs);
                accumulate_columns(current_columns_, nonlinear_current_);

                // Each comparison is false for a NaN, so a NaN passes the clamp and is counted.
                std::size_t not_a_number = 0;
                for (std::size_t row = 0; row < S; ++row)
                {
                    const double value = next_state_[row];
                    const double capped = value > state_limit_ ? state_limit_ : value;
                    state_[row] = capped < -state_limit_ ? -state_limit_ : capped;
                    not_a_number += value != value ? 1 : 0;
                }
                bool finite = not_a_number == 0;
                for (std::size_t row = 0; row < O; ++row)
                {
                    finite = finite && std::isfinite(outputs[row]);
                }
                for (std::size_t row = 0; row < N; ++row)
                {
                    finite = finite && std::isfinite(nonlinear_current_[row]) &&
                             std::isfinite(nonlinear_voltage_[row]);
                }

                if (!finite)
                {
                    state_ = state_backup_;
                    for (std::size_t row = 0; row < N; ++row)
                    {
                        nonlinear_current_[row] = 0.0;
                        nonlinear_voltage_[row] = 0.0;
                    }
                    for (std::size_t row = 0; row < O; ++row)
                    {
                        outputs[row] = output_from_state(row, state_, inputs, false);
                    }
                    ++nan_fallback_samples_;
                }

                ++total_samples_;
            }

            /// @brief Sets a potentiometer's wiper position.
            ///
            /// Cheap and idempotent: an unchanged position marks nothing dirty, which is what makes
            /// calling this from a SmoothedParameter every block free while the knob is still.
            /// Cadence contract: the owning node calls update_matrices_if_dirty() once per block,
            /// after its smoothers advance and before the sample loop; never from inside the loop.
            /// @param index The index returned by DkNetlist::potentiometer; out-of-range is ignored.
            /// @param position Wiper position, clamped to [0, 1].
            void set_potentiometer(std::size_t index, double position)
            {
                if (index >= K_MAXIMUM_POTENTIOMETERS)
                {
                    return;
                }
                const double clamped = position < 0.0 ? 0.0 : (position > 1.0 ? 1.0 : position);
                if (clamped == pot_position_[index])
                {
                    return;
                }
                pot_position_[index] = clamped;
                matrices_dirty_ = true;
            }

            /// @brief Re-derives the DK matrices when a potentiometer has moved since the last call.
            ///
            /// RT-safe. Cadence contract: call once per block, after the smoothers advance and
            /// before the sample loop; never from inside the sample loop.
            /// @return True when the matrices were re-derived; false when nothing was dirty, or when
            /// the new nodal system was singular and the previous matrices were kept.
            bool update_matrices_if_dirty()
            {
                if (!matrices_dirty_)
                {
                    return false;
                }
                return derive();
            }

            /// @brief Clears state, port voltages, port currents and the statistics counters.
            ///
            /// Does not re-derive: a reset is a state clear, not a topology change.
            void reset()
            {
                for (std::size_t index = 0; index < S; ++index)
                {
                    state_[index] = 0.0;
                    state_backup_[index] = 0.0;
                    next_state_[index] = 0.0;
                }
                for (std::size_t index = 0; index < N; ++index)
                {
                    nonlinear_voltage_[index] = 0.0;
                    nonlinear_current_[index] = 0.0;
                    open_circuit_voltage_[index] = 0.0;
                }
                reset_statistics();
            }

            /// @brief The nonlinear branch currents from the most recent sample.
            ///
            /// Phase 7 step 4 reads this to feed a power-supply-sag block one sample late
            /// (phase 7 step 2 plan, ruling 7).
            /// @return i[n], in the order the nonlinear branches were added.
            const std::array<double, N>& nonlinear_currents() const
            {
                return nonlinear_current_;
            }

            /// @brief The nonlinear branch voltages from the most recent sample.
            /// @return v[n], in the order the nonlinear branches were added.
            const std::array<double, N>& nonlinear_voltages() const
            {
                return nonlinear_voltage_;
            }

            /// @brief The reactive element states after the most recent sample.
            /// @return x[n], in the order the reactive elements were added.
            const std::array<double, S>& states() const
            {
                return state_;
            }

            /// @brief Samples whose Newton iteration did not converge since the last reset.
            /// @return The non-convergence count.
            std::uint64_t non_converged_samples() const
            {
                return non_converged_samples_;
            }

            /// @brief Samples that produced a non-finite value and fell back to the previous state.
            /// @return The fallback count.
            std::uint64_t nan_fallback_samples() const
            {
                return nan_fallback_samples_;
            }

            /// @brief Samples processed since the last reset.
            /// @return The sample count.
            std::uint64_t total_samples() const
            {
                return total_samples_;
            }

            /// @brief Worst-case Newton iteration count over any single sample since the last reset.
            /// @return The worst-case iteration count.
            std::uint32_t maximum_iterations_seen() const
            {
                return solver_.maximum_iterations_seen();
            }

            /// @brief Clears the convergence, fallback and sample counters.
            void reset_statistics()
            {
                non_converged_samples_ = 0;
                nan_fallback_samples_ = 0;
                total_samples_ = 0;
                solver_.reset_statistics();
            }

            /// @brief Sets the magnitude each state is clamped to every sample.
            ///
            /// The clamp is what stops a transient from reaching the range where a device model's
            /// exponential overflows; the default of 1e4 is far outside any physical rail.
            /// @param limit Clamp magnitude; non-positive values are ignored.
            void set_state_limit(double limit)
            {
                if (limit > 0.0)
                {
                    state_limit_ = limit;
                }
            }

            /// @brief Sets the step that ends a solve, relative to one volt plus the port voltage.
            ///
            /// Newton's error after a step goes with the square of that step, so a step of 1e-5 leaves
            /// far less than 1e-5. The solver's own default holds until this is called.
            /// @param tolerance The relative step, above zero; other values are ignored.
            void set_step_tolerance(double tolerance)
            {
                if (tolerance > 0.0)
                {
                    solver_.set_relative_tolerance(tolerance);
                }
            }

        private:
            static bool in_range(const Branch& branch, std::size_t node_count)
            {
                return branch.positive_node <= node_count && branch.negative_node <= node_count;
            }

            /// Reads entry @p node of a node-indexed row, with ground reading as zero.
            static double node_value(const std::array<double, K_MAXIMUM_NODES>& row,
                                     std::size_t node)
            {
                return node == 0 ? 0.0 : row[node - 1];
            }

            /// One column of `M Nt`: the branch's positive-node column minus its negative-node one.
            static double column_difference(const std::array<double, K_MAXIMUM_NODES>& row,
                                            const Branch& branch)
            {
                return node_value(row, branch.positive_node) -
                       node_value(row, branch.negative_node);
            }

            void stamp_conductance(const Branch& branch, double conductance)
            {
                const std::size_t a = branch.positive_node;
                const std::size_t b = branch.negative_node;
                if (a != 0)
                {
                    system_[a - 1][a - 1] += conductance;
                }
                if (b != 0)
                {
                    system_[b - 1][b - 1] += conductance;
                }
                if (a != 0 && b != 0)
                {
                    system_[a - 1][b - 1] -= conductance;
                    system_[b - 1][a - 1] -= conductance;
                }
            }

            /// @brief Adds a matrix held by columns, times a vector, to the next state.
            template <std::size_t Columns>
            void accumulate_columns(const std::array<std::array<double, S>, Columns>& columns,
                                    const std::array<double, Columns>& factors)
            {
                for (std::size_t column = 0; column < Columns; ++column)
                {
                    const double factor = factors[column];
                    for (std::size_t row = 0; row < S; ++row)
                    {
                        next_state_[row] += columns[column][row] * factor;
                    }
                }
            }

            double output_from_state(std::size_t row, const std::array<double, S>& state,
                                     const std::array<double, I>& inputs,
                                     bool include_current) const
            {
                double accumulator = 0.0;
                for (std::size_t column = 0; column < S; ++column)
                {
                    accumulator += matrix_g_[row][column] * state[column];
                }
                for (std::size_t column = 0; column < I; ++column)
                {
                    accumulator += matrix_h_[row][column] * inputs[column];
                }
                if (include_current)
                {
                    for (std::size_t column = 0; column < N; ++column)
                    {
                        accumulator += matrix_k_[row][column] * nonlinear_current_[column];
                    }
                }
                return accumulator;
            }

            /// @brief Rebuilds all nine DK matrices from the netlist and the current pot positions, at
            /// the cost modules/foundation/math/README.md accounts for.
            bool derive()
            {
                const std::size_t nodes = node_count_;
                const std::size_t order = nodes + I + netlist_.nullor_count_;

                for (std::size_t row = 0; row < order; ++row)
                {
                    for (std::size_t column = 0; column < order; ++column)
                    {
                        system_[row][column] = 0.0;
                    }
                }

                for (std::size_t index = 0; index < netlist_.resistor_count_; ++index)
                {
                    resistor_ohms_[index] = netlist_.resistors_[index].value;
                }
                for (std::size_t index = 0; index < netlist_.potentiometer_count_; ++index)
                {
                    const PotentiometerEntry& entry = netlist_.potentiometers_[index];
                    const double position = pot_position_[index];
                    const double lower = entry.total_ohms * position;
                    const double upper = entry.total_ohms * (1.0 - position);
                    resistor_ohms_[entry.first_section_index] =
                        lower < K_MINIMUM_POT_OHMS ? K_MINIMUM_POT_OHMS : lower;
                    resistor_ohms_[entry.second_section_index] =
                        upper < K_MINIMUM_POT_OHMS ? K_MINIMUM_POT_OHMS : upper;
                }

                // S = Nres' Gres Nres + Nx' Gx Nx  (phase 7 step 2 plan, Nodal system).
                for (std::size_t index = 0; index < netlist_.resistor_count_; ++index)
                {
                    stamp_conductance(netlist_.resistors_[index], 1.0 / resistor_ohms_[index]);
                }
                for (std::size_t index = 0; index < S; ++index)
                {
                    stamp_conductance(netlist_.reactive_[index], gx_[index]);
                }

                // Asys = [ S Nu' ; Nu 0 ]  (phase 7 step 2 plan, Nodal system).
                for (std::size_t index = 0; index < I; ++index)
                {
                    const std::size_t row = nodes + index;
                    const std::size_t a = netlist_.sources_[index].positive_node;
                    const std::size_t b = netlist_.sources_[index].negative_node;
                    if (a != 0)
                    {
                        system_[row][a - 1] += 1.0;
                        system_[a - 1][row] += 1.0;
                    }
                    if (b != 0)
                    {
                        system_[row][b - 1] -= 1.0;
                        system_[b - 1][row] -= 1.0;
                    }
                }

                // A nullor's row is its nullator and its column its norator (modules/foundation/math/README.md).
                for (std::size_t index = 0; index < netlist_.nullor_count_; ++index)
                {
                    const std::size_t row = nodes + I + index;
                    const Branch& sense = netlist_.nullors_[index].nullator;
                    const Branch& drive = netlist_.nullors_[index].norator;
                    if (sense.positive_node != 0)
                    {
                        system_[row][sense.positive_node - 1] += 1.0;
                    }
                    if (sense.negative_node != 0)
                    {
                        system_[row][sense.negative_node - 1] -= 1.0;
                    }
                    if (drive.positive_node != 0)
                    {
                        system_[drive.positive_node - 1][row] += 1.0;
                    }
                    if (drive.negative_node != 0)
                    {
                        system_[drive.negative_node - 1][row] -= 1.0;
                    }
                }

                // Partial pivoting absorbs each nullor's zero diagonal entry (modules/foundation/math/README.md).
                if (!lu_.factorise(system_, order))
                {
                    return false;
                }

                for (std::size_t column = 0; column < order; ++column)
                {
                    for (std::size_t row = 0; row < order; ++row)
                    {
                        unit_right_hand_side_[row] = row == column ? 1.0 : 0.0;
                    }
                    lu_.solve(unit_right_hand_side_, inverse_column_, order);
                    for (std::size_t row = 0; row < order; ++row)
                    {
                        inverse_[row][column] = inverse_column_[row];
                    }
                }

                // Pleft and Pright are still the leading blocks of inverse_ (modules/foundation/math/README.md).
                build_left_and_right(netlist_.reactive_, reactive_left_, reactive_right_, nodes);
                build_left_and_right(netlist_.nonlinear_, nonlinear_left_, nonlinear_right_, nodes);
                build_left_and_right(netlist_.outputs_, output_left_, output_right_, nodes);

                // A = 2 Gx Nx Pleft Nx' Z - Z, B = 2 Gx Nx Pright, C = -2 Gx Nx Pleft Nnl'.
                for (std::size_t row = 0; row < S; ++row)
                {
                    const double twice_gx = 2.0 * gx_[row];
                    for (std::size_t column = 0; column < S; ++column)
                    {
                        state_columns_[column][row] =
                            twice_gx *
                            column_difference(reactive_left_[row], netlist_.reactive_[column]) *
                            netlist_.reactive_sign_[column];
                    }
                    state_columns_[row][row] -= netlist_.reactive_sign_[row];
                    for (std::size_t column = 0; column < I; ++column)
                    {
                        input_columns_[column][row] = twice_gx * reactive_right_[row][column];
                    }
                    for (std::size_t column = 0; column < N; ++column)
                    {
                        current_columns_[column][row] =
                            -twice_gx *
                            column_difference(reactive_left_[row], netlist_.nonlinear_[column]);
                    }
                }

                // D = Nnl Pleft Nx' Z, E = Nnl Pright, F = -Nnl Pleft Nnl'.
                for (std::size_t row = 0; row < N; ++row)
                {
                    for (std::size_t column = 0; column < S; ++column)
                    {
                        matrix_d_[row][column] =
                            column_difference(nonlinear_left_[row], netlist_.reactive_[column]) *
                            netlist_.reactive_sign_[column];
                    }
                    for (std::size_t column = 0; column < I; ++column)
                    {
                        matrix_e_[row][column] = nonlinear_right_[row][column];
                    }
                    for (std::size_t column = 0; column < N; ++column)
                    {
                        matrix_f_[row][column] =
                            -column_difference(nonlinear_left_[row], netlist_.nonlinear_[column]);
                    }
                }

                // G = No Pleft Nx' Z, H = No Pright, K = -No Pleft Nnl'.
                for (std::size_t row = 0; row < O; ++row)
                {
                    for (std::size_t column = 0; column < S; ++column)
                    {
                        matrix_g_[row][column] =
                            column_difference(output_left_[row], netlist_.reactive_[column]) *
                            netlist_.reactive_sign_[column];
                    }
                    for (std::size_t column = 0; column < I; ++column)
                    {
                        matrix_h_[row][column] = output_right_[row][column];
                    }
                    for (std::size_t column = 0; column < N; ++column)
                    {
                        matrix_k_[row][column] =
                            -column_difference(output_left_[row], netlist_.nonlinear_[column]);
                    }
                }

                matrices_dirty_ = false;
                return true;
            }

            /// Forms `Nb Pleft` and `Nb Pright` for one branch table: row k of the result is the
            /// positive node's row of P minus the negative node's, with ground rows read as zero.
            template <std::size_t Rows>
            void build_left_and_right(const std::array<Branch, Rows>& branches,
                                      std::array<std::array<double, K_MAXIMUM_NODES>, Rows>& left,
                                      std::array<std::array<double, I>, Rows>& right,
                                      std::size_t nodes)
            {
                for (std::size_t row = 0; row < Rows; ++row)
                {
                    const std::size_t a = branches[row].positive_node;
                    const std::size_t b = branches[row].negative_node;
                    for (std::size_t column = 0; column < nodes; ++column)
                    {
                        const double positive = a == 0 ? 0.0 : inverse_[a - 1][column];
                        const double negative = b == 0 ? 0.0 : inverse_[b - 1][column];
                        left[row][column] = positive - negative;
                    }
                    for (std::size_t column = 0; column < I; ++column)
                    {
                        const double positive = a == 0 ? 0.0 : inverse_[a - 1][nodes + column];
                        const double negative = b == 0 ? 0.0 : inverse_[b - 1][nodes + column];
                        right[row][column] = positive - negative;
                    }
                }
            }

            DkNetlist<S, N, I, O> netlist_{};
            std::size_t node_count_{0};
            double sample_rate_{0.0};

            std::array<double, S> gx_{};

            /// @brief A, B and C of the state update, each held by columns.
            std::array<std::array<double, S>, S> state_columns_{};
            std::array<std::array<double, S>, I> input_columns_{};
            std::array<std::array<double, S>, N> current_columns_{};
            std::array<std::array<double, S>, N> matrix_d_{};
            std::array<std::array<double, I>, N> matrix_e_{};
            std::array<std::array<double, N>, N> matrix_f_{};
            std::array<std::array<double, S>, O> matrix_g_{};
            std::array<std::array<double, I>, O> matrix_h_{};
            std::array<std::array<double, N>, O> matrix_k_{};

            std::array<double, S> state_{};
            std::array<double, S> state_backup_{};
            std::array<double, S> next_state_{};

            std::array<double, N> nonlinear_voltage_{};
            std::array<double, N> nonlinear_current_{};
            std::array<double, N> open_circuit_voltage_{};
            std::array<double, N> residual_scratch_{};

            std::array<std::array<double, N>, N> model_jacobian_{};
            std::array<std::array<double, N>, N> jacobian_scratch_{};

            DampedNewtonSolver<N> solver_{};

            std::array<std::array<double, K_MAXIMUM_SYSTEM_ORDER>, K_MAXIMUM_SYSTEM_ORDER>
                system_{};
            std::array<std::array<double, K_MAXIMUM_SYSTEM_ORDER>, K_MAXIMUM_SYSTEM_ORDER>
                inverse_{};
            std::array<double, K_MAXIMUM_SYSTEM_ORDER> unit_right_hand_side_{};
            std::array<double, K_MAXIMUM_SYSTEM_ORDER> inverse_column_{};
            DenseLu<K_MAXIMUM_SYSTEM_ORDER> lu_{};

            std::array<std::array<double, K_MAXIMUM_NODES>, S> reactive_left_{};
            std::array<std::array<double, I>, S> reactive_right_{};
            std::array<std::array<double, K_MAXIMUM_NODES>, N> nonlinear_left_{};
            std::array<std::array<double, I>, N> nonlinear_right_{};
            std::array<std::array<double, K_MAXIMUM_NODES>, O> output_left_{};
            std::array<std::array<double, I>, O> output_right_{};

            std::array<double, K_MAXIMUM_RESISTORS> resistor_ohms_{};
            std::array<double, K_MAXIMUM_POTENTIOMETERS> pot_position_{};

            bool matrices_dirty_{true};

            std::uint64_t non_converged_samples_{0};
            std::uint64_t nan_fallback_samples_{0};
            std::uint64_t total_samples_{0};

            double state_limit_{1e4};
    };
} // namespace SushiDSP::dk
