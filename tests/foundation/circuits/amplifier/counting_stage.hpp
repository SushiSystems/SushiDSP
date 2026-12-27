/**************************************************************************/
/* counting_stage.hpp                                                     */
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
 * @file counting_stage.hpp
 * @brief Declares a panel stage that counts the blocks it played.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>

namespace TestSupport
{
    /// @brief Adds to each sample the panel's first value and how many blocks it played since the
    /// last reset.
    class CountingStage final : public SushiDSP::PanelStage
    {
        public:
            std::uint32_t switch_positions(const SushiDSP::PanelValues&) const override
            {
                return 0;
            }

            void apply_switches(const SushiDSP::PanelValues&) override
            {
            }

            void apply_knobs(const SushiDSP::PanelValues& panel) override
            {
                knob_ = panel[0];
            }

            void process(const float* input, float* output, std::uint32_t samples) override
            {
                for (std::uint32_t sample = 0; sample < samples; ++sample)
                {
                    output[sample] = input[sample] + knob_ + blocks_;
                }
                blocks_ += 1.0f;
            }

            void reset() override
            {
                blocks_ = 0.0f;
            }

            void take_newton_tally(SushiDSP::NewtonRaphsonSolver::Tally&) noexcept override
            {
            }

        private:
            /// @brief The panel's first value.
            float knob_ = 0.0f;

            /// @brief The blocks played since the last reset.
            float blocks_ = 0.0f;
    };
} // namespace TestSupport
