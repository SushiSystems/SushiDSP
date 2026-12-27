/**************************************************************************/
/* plate_feedback_triode_stage.hpp                                        */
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
 * @file plate_feedback_triode_stage.hpp
 * @brief Declares a 12AX7 stage with a resistor from its plate back to its grid.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/plate_swing.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_operating_point.hpp>
#include <SushiDSP/foundation/math/newton_raphson_solver.hpp>

namespace SushiDSP
{
    /// @brief The resistors and the bare cathode of a plate-feedback stage.
    struct PlateFeedbackComponents
    {
            TriodeCircuit circuit; ///< The supply and the resistors around the tube.
            double input_ohms;     ///< From the driving source to the grid.
            double grid_leak_ohms; ///< From the grid to ground.
            double feedback_ohms;  ///< From the coupled plate to the grid.
            bool cathode_bypassed; ///< Whether a large capacitor bypasses the cathode.
    };

    /// @brief An inverting 12AX7 stage closed by plate feedback, the grid node solved with the
    /// plate it feeds, so the loop has no delay and the plate clips as it does in the circuit.
    class PlateFeedbackTriodeStage
    {
        public:
            /// @brief Solves the operating point and builds the stage. Control thread only.
            /// @pre Every resistor is positive.
            explicit PlateFeedbackTriodeStage(const PlateFeedbackComponents& components);

            /// @brief Processes one sample. Audio-thread safe.
            /// @param source_volts The voltage behind the input resistor.
            /// @return The plate's signal voltage. Always finite.
            float process_sample(float source_volts);

            /// @brief Returns the closed loop's small-signal gain, positive for an inverting stage.
            [[nodiscard]] double closed_loop_gain() const;

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept;

            /// @brief Returns the stage to rest.
            void reset();

        private:
            /// @brief The current leaving the grid node at a trial excursion, and its slope.
            struct Residual
            {
                    float amps;    ///< The sum of the branch currents.
                    float siemens; ///< Its derivative over the excursion, always positive.
            };

            /// @brief Sums every branch current leaving the grid, the plate following the grid.
            Residual grid_current(float excursion, float source_volts) const;

            /// @brief The conductances meeting at the grid, in siemens.
            float input_siemens_, leak_siemens_, feedback_siemens_;

            /// @brief The tube's transfer from grid to plate.
            TriodeTransfer transfer_;

            /// @brief The grid excursions past which the plate no longer moves.
            float lowest_excursion_, highest_excursion_;

            /// @brief The previous sample's grid excursion, the solver's warm start.
            float previous_excursion_ = 0.0f;

            /// @brief The Newton solves run since the last take_newton_tally().
            NewtonRaphsonSolver::Tally newton_tally_;
    };
} // namespace SushiDSP
