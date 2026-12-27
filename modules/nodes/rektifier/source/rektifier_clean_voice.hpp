/**************************************************************************/
/* rektifier_clean_voice.hpp                                              */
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
 * @file rektifier_clean_voice.hpp
 * @brief Declares channel 1 of the Rektifier in one of its two modes.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::Rektifiers
{
    /// @brief The two positions of channel 1's switch.
    enum class CleanMode : std::uint8_t
    {
        Clean, /**< The relay's rest position. */
        Pushed /**< The relay's 2 nF capacitors in. */
    };

    /// @brief Channel 1: V1a, the tone stack, V2a, V1b, then the presence leg and the master.
    class CleanVoice final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            CleanVoice(AmplifierBench& bench, CleanMode mode);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The coupling, treble bypass, presence, shunt and grid capacitors.
            static constexpr std::size_t K_MASTER_STATES = 5;

            /// @brief The first gain stage.
            BiasedTriodeStage v1a_;

            /// @brief The second gain stage.
            BiasedTriodeStage v2a_;

            /// @brief The third gain stage.
            BiasedTriodeStage v1b_;

            /// @brief The tone stack and the gain pot between V1a and V2a.
            LoadedToneStack tone_stack_;

            /// @brief The divider between V2a and V1b.
            CoupledDivider divider_;

            /// @brief The presence rheostat and the master pot behind V1b.
            LinearNetwork<K_MASTER_STATES> master_;
    };
} // namespace SushiDSP::Rektifiers
