/**************************************************************************/
/* hv4_whole_channel.hpp                                                  */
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
 * @file hv4_whole_channel.hpp
 * @brief Puts a channel between the two tubes all four channels share.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>

#include "hv4_triodes.hpp"

namespace SushiDSP::Hv4Parts
{
    /// @brief Runs V1a, one channel, V4a and the send buffer, from the jack to the loop's send.
    /// @tparam Channel A PanelStage from V1a's plate to the mix node, built on a bench.
    template <typename Channel> class WholeChannel final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit WholeChannel(AmplifierBench& bench)
                : v1a_(make_triode_stage(fitted_v1a(bench.parts()))), channel_(bench),
                  v4a_(make_triode_stage(fitted_v4a(bench.parts())))
            {
            }

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override
            {
                return channel_.switch_positions(panel);
            }

            void apply_switches(const PanelValues& panel) override
            {
                channel_.apply_switches(panel);
            }

            void apply_knobs(const PanelValues& panel) override
            {
                channel_.apply_knobs(panel);
            }

            void process(const float* input, float* output, std::uint32_t samples) override
            {
                for (std::uint32_t i = 0; i < samples; ++i)
                {
                    output[i] = v1a_.process_sample(input[i]);
                }
                channel_.process(output, output, samples);
                for (std::uint32_t i = 0; i < samples; ++i)
                {
                    output[i] = v4a_.process_sample(output[i]) * K_CATHODE_FOLLOWER_GAIN;
                }
            }

            void reset() override
            {
                v1a_.reset();
                channel_.reset();
                v4a_.reset();
            }

            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override
            {
                v1a_.take_newton_tally(into);
                channel_.take_newton_tally(into);
                v4a_.take_newton_tally(into);
            }

        private:
            /// @brief The send buffer's gain; sections 3.5 and 6 of the dossier.
            static constexpr float K_CATHODE_FOLLOWER_GAIN = 0.986f;

            /// @brief The input stage.
            TriodeStage v1a_;

            /// @brief The channel.
            Channel channel_;

            /// @brief The stage behind the mix node.
            TriodeStage v4a_;
    };
} // namespace SushiDSP::Hv4Parts
