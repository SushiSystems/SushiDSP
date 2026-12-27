/**************************************************************************/
/* mark2k_lead_voice.hpp                                                  */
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
 * @file mark2k_lead_voice.hpp
 * @brief Declares the Mark IIK's lead channel, from its input to the effects loop's send.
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

#include "mark2k_front_end.hpp"

namespace SushiDSP::Mark2kParts
{
    /// @brief The lead channel: the front end, Lead Drive, V3B and V4A beside the bridge that
    /// passes V1B around them, V2A and Lead Master.
    class LeadVoice final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit LeadVoice(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief V1A, the tone stack and V1B.
            FrontEnd front_;

            /// @brief The two lead stages and V2A, in signal order.
            BiasedTriodeStage v3b_, v4a_, v2a_;

            /// @brief The Lead Drive pot between V1B and V3B.
            GainControl lead_drive_;

            /// @brief The divider between V3B and V4A, with Lead Bright pushed in and pulled.
            std::array<CoupledDivider, 2> v4a_inputs_;

            /// @brief What V4A leaves at V2A's grid, with Lead Bright pushed in and pulled.
            std::array<CoupledDivider, 2> lead_paths_;

            /// @brief The index of the networks in circuit.
            std::size_t lead_bright_ = 0;

            /// @brief What V1B leaves at V2A's grid through the bridge.
            CoupledDivider bridge_;

            /// @brief The Lead Master rheostat inside the loop network.
            MasterControl lead_master_;
    };
} // namespace SushiDSP::Mark2kParts
