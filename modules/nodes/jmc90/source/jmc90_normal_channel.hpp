/**************************************************************************/
/* jmc90_normal_channel.hpp                                               */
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
 * @file jmc90_normal_channel.hpp
 * @brief Declares the JMC 90's channel A, from its input to the effects loop's send.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>

#include "jmc90_input_amplifier.hpp"
#include "jmc90_normal_clipper.hpp"
#include "jmc90_tone_deck.hpp"

namespace SushiDSP::Jmc90Parts
{
    /// @brief Channel A: the input op-amp, the LED drive stage and the shared tone deck.
    class NormalChannel final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit NormalChannel(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief IC1a.
            InputAmplifier input_;

            /// @brief IC4a.
            NormalClipper clipper_;

            /// @brief V1, the tone stack and the send.
            ToneDeck tone_;
    };
} // namespace SushiDSP::Jmc90Parts
