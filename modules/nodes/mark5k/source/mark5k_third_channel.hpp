/**************************************************************************/
/* mark5k_third_channel.hpp                                               */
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
 * @file mark5k_third_channel.hpp
 * @brief Declares channel 3 of the Mark VK in one of its three modes.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>
#include <SushiDSP/foundation/circuits/networks/master_control.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "mark5k_equalizer.hpp"
#include "mark5k_tone_network.hpp"

namespace SushiDSP::Mark5kParts
{
    /// @brief The positions of channel 3's mode switch, in the panel's order.
    enum class ThirdMode : std::uint8_t
    {
        MarkTwo,  /**< V6A over 4.4 uF. */
        MarkFour, /**< V6A over 15 uF, its 3.3 kOhm stopper shorted. */
        Extreme   /**< V6A over 15 uF, the global feedback through 1 nF. */
    };

    /// @brief Channel 3: V1A, the tone stack, V1B, the lead cascade V5A and V4B beside the bridge
    /// that passes V1B around it, V3A, V6A, the shunt master and the equalizer.
    class ThirdChannel final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            ThirdChannel(AmplifierBench& bench, ThirdMode mode);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The six gain stages, in signal order.
            BiasedTriodeStage v1a_, v1b_, v5a_, v4b_, v3a_, v6a_;

            /// @brief The tone stack and its fixed divider.
            ToneNetwork tone_;

            /// @brief The gain pot between V1B and V5A.
            GainControl gain_;

            /// @brief The divider between V5A and V4B, with the Bright switch open and closed.
            std::array<CoupledDivider, 2> v4b_inputs_;

            /// @brief What V4B leaves at V3A's grid, with the Bright switch open and closed.
            std::array<CoupledDivider, 2> lead_paths_;

            /// @brief The index of the networks in circuit.
            std::size_t bright_ = 0;

            /// @brief What V1B leaves at V3A's grid through the 3.3 MOhm bridge.
            CoupledDivider bridge_;

            /// @brief The pad between V3A and V6A.
            CoupledDivider v6a_input_;

            /// @brief The master behind V6A.
            MasterControl master_;

            /// @brief The panel's equalizer.
            Equalizer equalizer_;
    };
} // namespace SushiDSP::Mark5kParts
