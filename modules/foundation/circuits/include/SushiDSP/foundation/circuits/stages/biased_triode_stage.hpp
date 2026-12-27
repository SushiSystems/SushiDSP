/**************************************************************************/
/* biased_triode_stage.hpp                                                */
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
 * @file biased_triode_stage.hpp
 * @brief Declares a 12AX7 gain stage built from the resistors and capacitors around the tube.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_operating_point.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/foundation/math/newton_raphson_solver.hpp>

namespace SushiDSP
{
    /// @brief The capacitor across a cathode resistor and the resistor in series with it.
    struct CathodeBypass
    {
            double capacitor_farads = 0.0; ///< The bypass capacitor; 0 leaves the cathode bare.
            double series_ohms = 0.0;      ///< What the capacitor reaches ground through.
    };

    /// @brief How far a cathode's bypass stands from the drawing's, in every position of a switch.
    struct BypassChange
    {
            double capacitor_ratio = 1.0; ///< The capacitor over the drawing's.
            double series_ratio = 1.0;    ///< The resistor in series over the drawing's.
    };

    /// @brief Everything around one triode that shapes its transfer.
    struct BiasedTriodeComponents
    {
            TriodeCircuit circuit;         ///< The supply and the resistors.
            CathodeBypass bypass;          ///< What bypasses the cathode.
            double source_resistance_ohms; ///< What drives the grid when it conducts.
            double plate_load_ohms = 0.0;  ///< What the plate drives at 5 kHz; 0 is an open plate.
            BypassChange bypass_change;    ///< What every bypass the stage is given goes through.
    };

    /// @brief A common-cathode triode stage whose bias, gain, swing and cathode shelf all follow
    /// from its components, with TriodeStage solving the grid and the plate.
    class BiasedTriodeStage
    {
        public:
            /// @brief Solves the operating point and builds the stage. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            BiasedTriodeStage(double sample_rate, const BiasedTriodeComponents& components);

            /// @brief Swaps the cathode bypass, as a panel switch does. Audio-thread safe.
            void set_bypass(const CathodeBypass& bypass);

            /// @brief Processes one sample.
            /// @param grid_volts The open-circuit signal at the grid, its leak and capacitance
            /// already loaded.
            /// @return The plate's signal voltage, inverted.
            float process_sample(float grid_volts)
            {
                return stage_.process_sample(cathode_shelf_.process_sample(grid_volts));
            }

            /// @brief Returns the capacitance the grid presents to what drives it, with the bypass
            /// the stage was built with.
            [[nodiscard]] double input_capacitance_farads() const
            {
                return input_capacitance_farads(built_bypass_);
            }

            /// @brief Returns the capacitance the grid presents to what drives it with one cathode
            /// bypass: a bare cathode lowers the gain and follows the grid.
            /// @param grid_cathode_farads A capacitor fitted from the grid to the cathode.
            [[nodiscard]] double input_capacitance_farads(const CathodeBypass& bypass,
                                                          double grid_cathode_farads = 0.0) const;

            /// @brief Returns what the plate drives its load through with the bypass it was built
            /// with.
            [[nodiscard]] FirstOrderImpedance output_impedance() const
            {
                return output_impedance(built_bypass_);
            }

            /// @brief Returns what the plate drives its load through with one cathode bypass: less
            /// above the bypass's corner than below it.
            [[nodiscard]] FirstOrderImpedance output_impedance(const CathodeBypass& bypass) const;

            /// @brief Returns the resting point the stage was built at.
            [[nodiscard]] const TriodeOperatingPoint& operating_point() const
            {
                return point_;
            }

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
            {
                stage_.take_newton_tally(into);
            }

            /// @brief Returns the stage to rest.
            void reset();

        private:
            /// @brief Returns the gain with the cathode seeing one impedance.
            double gain_with(double cathode_impedance_ohms) const;

            /// @brief The rate the shelf is derived at.
            double sample_rate_;

            /// @brief The supply and the resistors.
            TriodeCircuit circuit_;

            /// @brief The resting point.
            TriodeOperatingPoint point_;

            /// @brief The gain the tube stage itself carries, which the shelf is relative to.
            double stage_gain_;

            /// @brief What the plate drives at 5 kHz; 0 is an open plate.
            double plate_load_ohms_;

            /// @brief Returns a bypass of the drawing's as it is fitted in this stage.
            CathodeBypass fitted(const CathodeBypass& bypass) const;

            /// @brief The bypass of the drawing's the stage was built with.
            CathodeBypass built_bypass_;

            /// @brief What every bypass goes through.
            BypassChange bypass_change_;

            /// @brief The gain the cathode network leaves at each frequency, over stage_gain_.
            Biquad cathode_shelf_;

            /// @brief The grid solve and the plate ceiling.
            TriodeStage stage_;
    };
} // namespace SushiDSP
