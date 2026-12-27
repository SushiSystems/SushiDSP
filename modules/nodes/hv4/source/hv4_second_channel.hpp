/**************************************************************************/
/* hv4_second_channel.hpp                                                 */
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
 * @file hv4_second_channel.hpp
 * @brief Declares the HV-4's second channel, from V1a's plate to the mix node.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "hv4_output_deck.hpp"

namespace SushiDSP::Hv4Parts
{
    /// @brief Channel 2: a treble-fed gain network, V2b and V3a.
    class SecondChannel final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate process() renders at.
            explicit SecondChannel(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The coupling, series and grid capacitors.
            static constexpr std::size_t K_STATES = 3;

            /// @brief V2b.
            BiasedTriodeStage v2b_;

            /// @brief The gain network ahead of V2b.
            LinearNetwork<K_STATES> gain_;

            /// @brief The divider into V3a with the Bright switch open and closed.
            std::array<CoupledDivider, 2> dividers_;

            /// @brief The divider in circuit.
            std::size_t divider_ = 0;

            /// @brief What V1a's plate gives without a load, over its gain.
            float open_circuit_;

            /// @brief V3a onward.
            OutputDeck deck_;
    };
} // namespace SushiDSP::Hv4Parts
