/**************************************************************************/
/* plate_feedback_triode_stage.cpp                                        */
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
 * @file plate_feedback_triode_stage.cpp
 * @brief Implements the joint solve of a plate-feedback stage's grid and plate.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/stages/plate_feedback_triode_stage.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <SushiDSP/foundation/circuits/models/tabulated_soft_transition.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief The tanh argument past which the plate ceiling reads 1.0 in float.
        constexpr float K_PLATE_REACH = 10.0f;

        /// @brief The most iterations one sample takes from the previous sample's root.
        constexpr std::uint32_t K_NEWTON_ITERATIONS = 16;

        /// @brief The grid step under which the solve has converged; the plate moves by it times
        /// the stage's gain.
        constexpr float K_STEP_TOLERANCE_VOLTS = 1.0e-5f;
    } // namespace

    PlateFeedbackTriodeStage::PlateFeedbackTriodeStage(const PlateFeedbackComponents& components)
        : input_siemens_(static_cast<float>(1.0 / components.input_ohms)),
          leak_siemens_(static_cast<float>(1.0 / components.grid_leak_ohms)),
          feedback_siemens_(static_cast<float>(1.0 / components.feedback_ohms)),
          transfer_(solve_triode_transfer(
              components.circuit, solve_triode_operating_point(components.circuit),
              components.cathode_bypassed ? 0.0 : components.circuit.cathode_resistor_ohms)),
          lowest_excursion_(-K_PLATE_REACH * transfer_.plate_swing.headroom_to_supply_volts /
                            transfer_.gain),
          highest_excursion_(K_PLATE_REACH * transfer_.plate_swing.headroom_to_bottom_volts /
                             transfer_.gain)
    {
    }

    PlateFeedbackTriodeStage::Residual
    PlateFeedbackTriodeStage::grid_current(float excursion, float source_volts) const
    {
        const GridConductionLaw& law = K_TRIODE12_AX7_GRID_CONDUCTION;
        const float unbounded = -transfer_.gain * excursion;
        const float headroom = unbounded > 0.0f ? transfer_.plate_swing.headroom_to_supply_volts
                                                : transfer_.plate_swing.headroom_to_bottom_volts;
        const float saturation = std::tanh(unbounded / headroom);

        double softplus = 0.0;
        double logistic = 0.0;
        models::tabulated_softplus_and_logistic((static_cast<double>(excursion) +
                                                 transfer_.conduction_bias_volts -
                                                 law.threshold_volts) /
                                                    law.transition_volts,
                                                softplus, logistic);
        return Residual{(excursion - source_volts) * input_siemens_ + excursion * leak_siemens_ +
                            (excursion - headroom * saturation) * feedback_siemens_ +
                            static_cast<float>(law.scale_amps * softplus),
                        input_siemens_ + leak_siemens_ +
                            (1.0f + transfer_.gain * (1.0f - saturation * saturation)) *
                                feedback_siemens_ +
                            static_cast<float>(law.scale_amps / law.transition_volts * logistic)};
    }

    float PlateFeedbackTriodeStage::process_sample(float source_volts)
    {
        // The residual rises with the excursion, so its sign at each trial narrows the bracket.
        float low = lowest_excursion_;
        float high = highest_excursion_;
        float excursion = previous_excursion_;
        float last_step = 0.0f;
        NewtonRaphsonSolver::Report report;
        while (report.iterations < K_NEWTON_ITERATIONS)
        {
            const Residual residual = grid_current(excursion, source_volts);
            ++report.iterations;
            (residual.amps < 0.0f ? low : high) = excursion;
            const float next = std::clamp(excursion - residual.amps / residual.siemens,
                                          lowest_excursion_, highest_excursion_);
            const float step = next - excursion;
            if (std::fabs(step) <= K_STEP_TOLERANCE_VOLTS)
            {
                excursion = next;
                report.ending = NewtonRaphsonSolver::Ending::FixedPoint;
                break;
            }
            // Steps that turn back without halving would go round the root between two flat ends.
            const bool turns_round = step * last_step < -0.5f * last_step * last_step;
            const float trial =
                next >= low && next <= high && !turns_round ? next : 0.5f * (low + high);
            last_step = trial - excursion;
            excursion = trial;
        }
        newton_tally_.note(report);
        previous_excursion_ = excursion;
        return transfer_.plate_swing.bound(-transfer_.gain * excursion);
    }

    double PlateFeedbackTriodeStage::closed_loop_gain() const
    {
        const double gain = transfer_.gain;
        return gain * input_siemens_ /
               (input_siemens_ + leak_siemens_ + (1.0 + gain) * feedback_siemens_);
    }

    void PlateFeedbackTriodeStage::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        into.take(newton_tally_);
    }

    void PlateFeedbackTriodeStage::reset()
    {
        previous_excursion_ = 0.0f;
    }
} // namespace SushiDSP
