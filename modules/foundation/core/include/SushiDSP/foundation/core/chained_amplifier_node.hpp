/**************************************************************************/
/* chained_amplifier_node.hpp                                             */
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
 * @file chained_amplifier_node.hpp
 * @brief Defines the node of an amplifier whose circuit renders a block in five timed steps.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/core/README.md
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/calibration.hpp>
#include <SushiDSP/foundation/core/bench_built_gear.hpp>
#include <SushiDSP/foundation/core/looped_amplifier.hpp>
#include <SushiDSP/foundation/core/node_counters.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_bank.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>
#include <SushiDSP/foundation/profile/profile.hpp>

namespace SushiDSP
{
    /// @brief Runs an amplifier's chain under a smoothed panel, whole or as either half of its
    /// effects loop, and records each step's zone.
    /// @tparam Circuit A type with K_PARAMETER_COUNT, K_INPUT_TRIM, K_OUTPUT, descriptors(),
    /// a Regions struct of zone names, a Chain, a Bench, make_chain(), render(),
    /// output_unity_gain() and type_id(); modules/foundation/core/README.md lists what each owes.
    template <typename Circuit>
    class ChainedAmplifierNode final : public AudioNode,
                                       public LoopedAmplifier,
                                       public BenchBuiltGear
    {
        public:
            /// @param circuit The amplifier this node is.
            explicit ChainedAmplifierNode(const Circuit& circuit = Circuit{})
                : circuit_(circuit), bank_(Circuit::descriptors())
            {
            }

            void prepare(const PrepareInfo& info) override
            {
                bank_.prepare(info.sample_rate, K_SMOOTHING_MS);
                typename Circuit::Bench bench(
                    this->modification(), info.sample_rate * Circuit::Chain::K_OVERSAMPLING_FACTOR,
                    info.max_block * Circuit::Chain::K_OVERSAMPLING_FACTOR,
                    {Circuit::descriptors().data(), Circuit::K_PARAMETER_COUNT},
                    Circuit::K_LOOP_FULL_SCALE_VOLTS);
                chain_ = circuit_.make_chain(info, bench);
                this->adopt(bench);
            }

            void set_section(AmplifierSection section) override
            {
                section_ = section;
            }

            AmplifierSection section() const override
            {
                return section_;
            }

            void process(ProcessContext& context) override
            {
                using Regions = typename Circuit::Regions;
                float* const output = context.outputs[0];
                const std::uint32_t frames = context.frames;
                const typename Circuit::Chain::Halves halves{section_ != AmplifierSection::PowerAmp,
                                                             section_ != AmplifierSection::Preamp};
                {
                    SD_ZONE_GROUP(Regions::K_INPUT_ZONE, Regions::K_GROUP);
                    chain_->load(context.inputs[0], frames,
                                 decibels_to_gain(bank_.values()[Circuit::K_INPUT_TRIM]), halves);
                }
                {
                    SD_ZONE_GROUP(Regions::K_UPSAMPLE_ZONE, Regions::K_GROUP);
                    chain_->upsample(frames);
                }
                {
                    SD_ZONE_GROUP(Regions::K_LOOP_ZONE, Regions::K_GROUP);
                    for (std::uint32_t first = 0; first < frames; first += K_CONTROL_FRAMES)
                    {
                        const std::uint32_t part = std::min(K_CONTROL_FRAMES, frames - first);
                        bank_.advance(part);
                        circuit_.render(*chain_, bank_.values(), first, part, halves);
                    }
                }
                const auto tally = chain_->take_newton_tally();
                note_newton_solves(tally.solves, tally.iteration_caps, tally.non_finite_steps,
                                   tally.worst_iterations);
                {
                    SD_ZONE_GROUP(Regions::K_DOWNSAMPLE_ZONE, Regions::K_GROUP);
                    chain_->unload(output, frames, circuit_.output_unity_gain(), halves);
                }
                if (halves.power_amp)
                {
                    SD_ZONE_GROUP(Regions::K_CLAMP_ZONE, Regions::K_GROUP);
                    note_output_clamp(chain_->limit(
                        output, frames, decibels_to_gain(bank_.values()[Circuit::K_OUTPUT])));
                }
            }

            PortLayout ports() const override
            {
                return {1, 1};
            }

            void reset() override
            {
                if (chain_)
                {
                    chain_->reset();
                }
            }

            std::uint32_t latency_samples() const override
            {
                return chain_ ? chain_->latency_samples() : 0;
            }

            const char* type_id() const override
            {
                return circuit_.type_id();
            }

            float get_parameter(const char* id) const override
            {
                return parameters().read(*this, id);
            }

            void set_parameter_for_control_thread(const char* id, float value) override
            {
                parameters().write(*this, id, value);
            }

            void set_parameter_for_audio_thread(std::uint16_t index, float value) override
            {
                parameters().write(*this, index, value);
            }

            /// @brief Returns the panel's rows, built once on first use.
            static const ParameterTable<ChainedAmplifierNode, Circuit::K_PARAMETER_COUNT>&
            parameters()
            {
                static const ParameterTable<ChainedAmplifierNode, Circuit::K_PARAMETER_COUNT>
                    table =
                        BankedParameters<ChainedAmplifierNode, Circuit::K_PARAMETER_COUNT>::table(
                            Circuit::descriptors());
                return table;
            }

        private:
            friend class BankedParameters<ChainedAmplifierNode, Circuit::K_PARAMETER_COUNT>;

            /// @brief The time a moved control takes to reach 63 % of the way.
            static constexpr double K_SMOOTHING_MS = 20.0;

            /// @brief The frames the panel is held still for.
            static constexpr std::uint32_t K_CONTROL_FRAMES = 32;

            /// @brief Returns the panel's store.
            ParameterBank<Circuit::K_PARAMETER_COUNT>& parameter_bank()
            {
                return bank_;
            }

            /// @brief Returns the panel's store.
            const ParameterBank<Circuit::K_PARAMETER_COUNT>& parameter_bank() const
            {
                return bank_;
            }

            /// @brief The amplifier this node is.
            Circuit circuit_;

            /// @brief The part of the amplifier this node runs.
            AmplifierSection section_ = AmplifierSection::Whole;

            /// @brief The panel.
            ParameterBank<Circuit::K_PARAMETER_COUNT> bank_;

            /// @brief The stages; prepare() builds them.
            std::unique_ptr<typename Circuit::Chain> chain_;
    };
} // namespace SushiDSP
