/**************************************************************************/
/* hv4_lead_stage.hpp                                                     */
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
 * @file hv4_lead_stage.hpp
 * @brief Declares V2a and the network behind it, which channels 3 and 4 share.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/hv4/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

#include "hv4_grid_filter.hpp"
#include "hv4_triodes.hpp"

namespace SushiDSP::Hv4Parts
{
    /// @brief V2a with its cathode shelf, its coupling capacitor and the divider into V3a.
    class LeadStage
    {
        public:
            /// @param bench Hands out the parts and the rate process_sample() is called at.
            /// @param v2a The tube as it is fitted.
            /// @param grid_source_ohms See GridFilter.
            LeadStage(AmplifierBench& bench, const GridStage& v2a, double grid_source_ohms);

            /// @brief Processes one sample from V2a's grid stopper to R26.
            float process_sample(float input);

            /// @brief Returns the stage to rest.
            void reset();

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
            {
                v2a_.take_newton_tally(into);
            }

        private:
            /// @brief The corners ahead of V2a.
            GridFilter grid_;

            /// @brief V2a.
            TriodeStage v2a_;

            /// @brief The coupling capacitor behind it.
            Biquad coupling_;
    };
} // namespace SushiDSP::Hv4Parts
