/**************************************************************************/
/* jmc80_high_input.hpp                                                   */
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
 * @file jmc80_high_input.hpp
 * @brief Declares the JMC 80's high input, from the jack to V1b's grid.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

namespace SushiDSP::Jmc80Parts
{
    /// @brief The High jack: V1a, the preamp volume and the treble peaker.
    class HighInput final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit HighInput(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief V1a.
            TriodeStage v1a_;

            /// @brief The coupling capacitor behind it.
            Biquad coupling_cap_;

            /// @brief The 470 kOhm and 470 pF ahead of V1b; see modules/nodes/jmc80/README.md.
            Biquad treble_peaker_;

            /// @brief V1b's input capacitance.
            Biquad grid_miller_;

            /// @brief What the peaker's 470 kOhm leaves at the pot in the middle of the band.
            float peaker_divider_ = 1.0f;

            /// @brief What the preamp volume passes.
            float preamp_gain_ = 0.0f;
    };
} // namespace SushiDSP::Jmc80Parts
