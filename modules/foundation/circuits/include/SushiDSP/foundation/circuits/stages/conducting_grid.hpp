/**************************************************************************/
/* conducting_grid.hpp                                                    */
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
 * @file conducting_grid.hpp
 * @brief Declares the grid node of a tube that draws grid current.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/grid_conduction_law.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_swing.hpp>
#include <SushiDSP/foundation/math/newton_raphson_solver.hpp>

namespace SushiDSP
{
    /// @brief A tube's grid behind a source resistance and a leak, its node solved by
    /// Newton-Raphson against a Norman grid-conduction law referenced to the cathode.
    class ConductingGrid
    {
        public:
            /// @brief Builds the node at rest.
            /// @param source_resistance_ohms Effective source resistance feeding the grid.
            /// @param grid_leak_resistance_ohms The grid-leak resistor to the bias point.
            /// @param cathode_bias_volts The grid's DC voltage against the cathode at rest.
            /// @param gain The inverting gain from the grid to the plate it drives.
            /// @param plate_swing The plate's headrooms, past which the grid's voltage is idle.
            /// @pre cathode_bias_volts < 0, gain > 0, and both plate_swing headrooms > 0.
            ConductingGrid(float source_resistance_ohms, float grid_leak_resistance_ohms,
                           float cathode_bias_volts, float gain,
                           const GridConductionLaw& grid_conduction, const PlateSwing& plate_swing);

            /// @brief Solves the node for one sample. Audio-thread safe.
            /// @param input_voltage The input signal, referenced to the bias point.
            /// @return The grid's excursion from the cathode bias, in volts. Always finite.
            float process_sample(float input_voltage);

            /// @brief Adds the Newton solves run since the last call to @p into and clears them.
            /// Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept;

            /// @brief Returns the warm start to the bias point.
            void reset();

        private:
            /// @brief Reports whether a warm start sitting on one of the grid bounds is already the
            /// solve's result, which the residual's sign there decides without the exponential.
            /// @param grid_voltage The warm start, the previous sample's root.
            /// @param source_voltage The cathode bias plus this sample's input.
            [[nodiscard]] bool root_stays_on_bound(float grid_voltage, float source_voltage) const;

            /// @brief Effective source resistance feeding the grid, in ohms.
            float source_resistance_;

            /// @brief The grid-leak resistance to the bias point, in ohms.
            float grid_leak_resistance_;

            /// @brief The grid's resting voltage relative to the cathode, in volts.
            float cathode_bias_;

            /// @brief The grid-current law the node equation carries.
            GridConductionLaw grid_conduction_;

            /// @brief The grid voltage below which the plate tanh has saturated toward the supply.
            float cutoff_grid_limit_;

            /// @brief The grid voltage above which the plate tanh has saturated toward the bottom.
            float conduction_grid_limit_;

            /// @brief The previous sample's grid voltage, the solver's warm start.
            float previous_grid_voltage_;

            /// @brief The Newton solves run since the last take_newton_tally().
            NewtonRaphsonSolver::Tally newton_tally_;
    };
} // namespace SushiDSP
