/**************************************************************************/
/* mark5k_first_channel.hpp                                               */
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
 * @file mark5k_first_channel.hpp
 * @brief Declares channel 1 of the Mark VK in one of its three modes.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/master_control.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "mark5k_equalizer.hpp"
#include "mark5k_tone_network.hpp"

namespace SushiDSP::Mark5kParts
{
    /// @brief The positions of channel 1's mode switch, in the panel's order.
    enum class FirstMode : std::uint8_t
    {
        Clean, /**< The most divided path into V3A. */
        Fat,   /**< The same path with 680 kOhm to ground. */
        Tweed  /**< The 475 kOhm path, the gain pot unloaded. */
    };

    /// @brief Channel 1: V1A, the tone stack, V1B, V3A, the shunt master, V3B and the equalizer.
    class FirstChannel final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            FirstChannel(AmplifierBench& bench, FirstMode mode);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The four gain stages, in signal order.
            BiasedTriodeStage v1a_, v1b_, v3a_, v3b_;

            /// @brief The tone stack and the gain pot.
            ToneNetwork tone_;

            /// @brief The divider between V1B and V3A.
            CoupledDivider v3a_input_;

            /// @brief The master with the Bold switch open and closed.
            std::array<MasterControl, 2> masters_;

            /// @brief The master in circuit.
            std::size_t bold_ = 0;

            /// @brief The pad between V3B and the equalizer.
            CoupledDivider send_;

            /// @brief The panel's equalizer.
            Equalizer equalizer_;
    };
} // namespace SushiDSP::Mark5kParts
