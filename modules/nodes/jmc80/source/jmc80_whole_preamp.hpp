/**************************************************************************/
/* jmc80_whole_preamp.hpp                                                 */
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
 * @file jmc80_whole_preamp.hpp
 * @brief Declares the JMC 80's preamplifier from one of its jacks to V2a's plate.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/jmc80/README.md
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>

#include "jmc80_output_stages.hpp"

namespace SushiDSP::Jmc80Parts
{
    /// @brief Runs one jack's stages, then V1b, the tone stack and V2a.
    /// @tparam Input A PanelStage from the jack to V1b's grid, built on a bench.
    template <typename Input> class WholePreamp final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit WholePreamp(AmplifierBench& bench) : input_(bench), output_(bench)
            {
            }

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override
            {
                return input_.switch_positions(panel);
            }

            void apply_switches(const PanelValues& panel) override
            {
                input_.apply_switches(panel);
            }

            void apply_knobs(const PanelValues& panel) override
            {
                input_.apply_knobs(panel);
                output_.apply_knobs(panel);
            }

            void process(const float* input, float* output, std::uint32_t samples) override
            {
                input_.process(input, output, samples);
                output_.process(output, samples);
            }

            void reset() override
            {
                input_.reset();
                output_.reset();
            }

        private:
            /// @brief The jack up to V1b's grid.
            Input input_;

            /// @brief What both jacks run into.
            OutputStages output_;
    };
} // namespace SushiDSP::Jmc80Parts
