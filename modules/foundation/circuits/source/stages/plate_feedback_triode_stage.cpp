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

#include <SushiDSP/foundation/circuits/models/soft_transition.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_swing.hpp>
#include <SushiDSP/foundation/circuits/stages/stage_transfer.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Solves the tube's transfer with the cathode the parts leave it.
        TriodeTransfer transfer_of(const PlateFeedbackComponents& components)
        {
            return solve_triode_transfer(
                components.circuit, solve_triode_operating_point(components.circuit),
                components.cathode_bypassed ? 0.0 : components.circuit.cathode_resistor_ohms);
        }

        /// @brief The stage over its grid's excursion: Kirchhoff's current law at the grid gives
        /// the source's voltage in closed form.
        class PlateFeedbackTransfer final : public StageTransfer
        {
            public:
                explicit PlateFeedbackTransfer(const PlateFeedbackComponents& components)
                    : input_ohms_(components.input_ohms),
                      leak_siemens_(1.0 / components.grid_leak_ohms),
                      feedback_siemens_(1.0 / components.feedback_ohms),
                      transfer_(transfer_of(components))
                {
                }

                StagePoint at(double excursion_volts) const override
                {
                    const GridConductionLaw& law = K_TRIODE12_AX7_GRID_CONDUCTION;
                    double softplus = 0.0;
                    double logistic = 0.0;
                    models::softplus_and_logistic((excursion_volts +
                                                   transfer_.conduction_bias_volts -
                                                   law.threshold_volts) /
                                                      law.transition_volts,
                                                  softplus, logistic);
                    const double unbounded = -transfer_.gain * excursion_volts;
                    const double plate = transfer_.plate_swing.bound(unbounded);
                    const double plate_slope =
                        -transfer_.gain * transfer_.plate_swing.bound_slope(unbounded);
                    const double amps = excursion_volts * leak_siemens_ +
                                        (excursion_volts - plate) * feedback_siemens_ +
                                        law.scale_amps * softplus;
                    const double siemens =
                        leak_siemens_ + (1.0 - plate_slope) * feedback_siemens_ +
                        static_cast<double>(law.scale_amps) / law.transition_volts * logistic;
                    const double input_slope = 1.0 + input_ohms_ * siemens;
                    return {excursion_volts + input_ohms_ * amps, input_slope, plate,
                            plate_slope / input_slope};
                }

                double lowest_excursion_volts() const override
                {
                    return -PlateSwing::K_REACH * transfer_.plate_swing.headroom_to_supply_volts /
                           transfer_.gain;
                }

                double highest_excursion_volts() const override
                {
                    return PlateSwing::K_REACH * transfer_.plate_swing.headroom_to_bottom_volts /
                           transfer_.gain;
                }

                double bend_volts() const override
                {
                    return std::min({K_TRIODE12_AX7_GRID_CONDUCTION.transition_volts,
                                     transfer_.plate_swing.headroom_to_supply_volts / transfer_.gain,
                                     transfer_.plate_swing.headroom_to_bottom_volts /
                                         transfer_.gain});
                }

            private:
                /// @brief The resistor from the driving source to the grid.
                double input_ohms_;

                /// @brief The conductances from the grid to ground and to the plate.
                double leak_siemens_, feedback_siemens_;

                /// @brief The tube's transfer from grid to plate.
                TriodeTransfer transfer_;
        };

        /// @brief Returns the closed loop's small-signal gain with the grid cold.
        double closed_loop_gain_of(const PlateFeedbackComponents& components)
        {
            const double gain = transfer_of(components).gain;
            return gain / (1.0 + components.input_ohms / components.grid_leak_ohms +
                           (1.0 + gain) * components.input_ohms / components.feedback_ohms);
        }
    } // namespace

    PlateFeedbackTriodeStage::PlateFeedbackTriodeStage(const PlateFeedbackComponents& components)
        : closed_loop_gain_(closed_loop_gain_of(components)),
          table_(PlateFeedbackTransfer(components))
    {
    }

    float PlateFeedbackTriodeStage::process_sample(float source_volts) const
    {
        return static_cast<float>(table_.output(source_volts));
    }

    double PlateFeedbackTriodeStage::closed_loop_gain() const
    {
        return closed_loop_gain_;
    }
} // namespace SushiDSP
