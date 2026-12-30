/**************************************************************************/
/* amplifier_chain.hpp                                                    */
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
 * @file amplifier_chain.hpp
 * @brief Declares the oversampled chain of an amplifier: channels, loop return, power amplifier.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_inserts.hpp>
#include <SushiDSP/foundation/circuits/amplifier/host_rate_stage.hpp>
#include <SushiDSP/foundation/circuits/amplifier/open_loop_power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage_selector.hpp>
#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>
#include <SushiDSP/foundation/math/oversampler.hpp>

namespace SushiDSP
{
    /// @brief Which halves of the amplifier a chain renders.
    struct AmplifierHalves
    {
            bool preamp;    ///< From the input to the loop's send.
            bool power_amp; ///< From the loop's return to the speaker tap.
    };

    /// @brief Runs an amplifier's channels, its loop return and its power amplifier inside one
    /// eight-times oversampled region. The five steps of a block are separate calls so that a
    /// node can time each.
    /// @tparam Power The power amplifier: Settings, apply(), process() and reset(), as
    /// PowerAmplifier and OpenLoopPowerAmplifier have them.
    template <typename Power> class BasicAmplifierChain
    {
        public:
            /// @brief How much faster than the host the stages run.
            static constexpr std::uint32_t K_OVERSAMPLING_FACTOR = 8;

            /// @brief The halves a caller asks for.
            using Halves = AmplifierHalves;

            /// @param max_block The most base-rate frames one block holds.
            /// @param channels The channels a selector chooses between.
            /// @param loop_return What follows the loop's return.
            /// @param power_amplifier The power amplifier.
            /// @param loop_full_scale_volts The loop voltage a full-scale sample stands for.
            /// @param inserts The programs between the parts.
            /// @param host_rate The linear parts outside the oversampled region.
            BasicAmplifierChain(std::uint32_t max_block, PanelStageSelector channels,
                                PanelStageSelector loop_return, Power power_amplifier,
                                float loop_full_scale_volts, AmplifierInserts inserts = {},
                                HostRateStages host_rate = {});

            /// @brief Scales a block into volts: the input's, or the loop's when no preamp runs.
            /// @param input_gain Reached at the block's end, in a straight line.
            void load(const float* input, std::uint32_t frames, float input_gain,
                      const AmplifierHalves& halves);

            /// @brief Raises the loaded block to the oversampled rate.
            void upsample(std::uint32_t frames);

            /// @brief Runs the stages over a part of the raised block.
            /// @param channel The sounding channel's index.
            /// @param first_frame The part's first base-rate frame; parts follow one another.
            void render(std::size_t channel, const PanelValues& panel,
                        const typename Power::Settings& power, std::uint32_t first_frame,
                        std::uint32_t frames, const AmplifierHalves& halves);

            /// @brief Returns the rendered block to the base rate and writes it, scaled.
            /// @param gain The gain after the last tube, unused when no power amplifier runs;
            /// reached at the block's end like the input's.
            void unload(float* output, std::uint32_t frames, float gain,
                        const AmplifierHalves& halves);

            /// @brief Scales the written block and holds it inside the converter's range.
            /// @return How many samples were cut or were not a number.
            [[nodiscard]] std::uint32_t limit(float* output, std::uint32_t frames,
                                              float gain) const;

            /// @brief Returns every stage to rest.
            void reset();

            /// @brief Returns the oversampler's delay, in base-rate samples.
            [[nodiscard]] std::uint32_t latency_samples() const
            {
                return oversampler_.latency_samples();
            }

        private:
            /// @brief The one oversampled region.
            Oversampler8x oversampler_;

            /// @brief The channels.
            PanelStageSelector channels_;

            /// @brief What follows the loop's return.
            PanelStageSelector loop_return_;

            /// @brief The power amplifier.
            Power power_amplifier_;

            /// @brief The programs between the parts.
            AmplifierInserts inserts_;

            /// @brief The linear parts outside the oversampled region.
            HostRateStages host_rate_;

            /// @brief The loop voltage a full-scale sample stands for.
            float loop_full_scale_volts_;

            /// @brief The block at the base rate.
            std::vector<float> base_;

            /// @brief The block at the oversampled rate.
            std::vector<float> oversampled_;

            /// @brief The gains the last block ended on; negative before the first block.
            float input_gain_ = -1.0f, output_gain_ = -1.0f;

            /// @brief The oversampler's own raised block, valid until its next call.
            const float* raised_ = nullptr;
    };

    extern template class BasicAmplifierChain<PowerAmplifier>;
    extern template class BasicAmplifierChain<OpenLoopPowerAmplifier>;

    /// @brief The chain of an amplifier with its global feedback.
    using AmplifierChain = BasicAmplifierChain<PowerAmplifier>;

    /// @brief The chain of an amplifier modelled without its global feedback.
    using OpenLoopAmplifierChain = BasicAmplifierChain<OpenLoopPowerAmplifier>;
} // namespace SushiDSP
