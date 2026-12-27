/**************************************************************************/
/* amp5051_rhythm_voice.hpp                                               */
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
 * @file amp5051_rhythm_voice.hpp
 * @brief Declares the 5051's rhythm channel, from its input to the effects loop's send.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>

#include "amp5051_cascade.hpp"
#include "amp5051_input_stage.hpp"
#include "amp5051_rhythm_gain.hpp"

namespace SushiDSP::Amp5051Parts
{
    /// @brief The rhythm channel: V1A, its gain pot with the switches and the shared cascade.
    class RhythmVoice final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit RhythmVoice(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The input network and V1A.
            InputStage input_;

            /// @brief The stages behind the gain pot.
            Cascade cascade_;

            /// @brief The gain pot, one network per position of its two switches.
            std::array<RhythmGain, 4> gains_;

            /// @brief The network in circuit.
            std::size_t gain_ = 0;
    };
} // namespace SushiDSP::Amp5051Parts
