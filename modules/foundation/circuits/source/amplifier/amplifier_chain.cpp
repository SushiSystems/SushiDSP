/**************************************************************************/
/* amplifier_chain.cpp                                                    */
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
 * @file amplifier_chain.cpp
 * @brief Implements the five steps of an amplifier's block.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/amplifier/amplifier_chain.hpp>

#include <algorithm>
#include <utility>

#include <SushiDSP/foundation/circuits/output_safety_clamp.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Scales a block with a gain that moves in a straight line to its new value.
        /// @param held The gain the last block ended on, negative for none; takes @p gain.
        void scale_with_ramp(const float* input, float* output, std::uint32_t frames, float gain,
                             float& held)
        {
            const float start = held < 0.0f ? gain : held;
            const float step = (gain - start) / static_cast<float>(frames);
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                output[i] = input[i] * (start + step * static_cast<float>(i + 1));
            }
            held = gain;
        }
    } // namespace

    template <typename Power>
    BasicAmplifierChain<Power>::BasicAmplifierChain(std::uint32_t max_block,
                                                    PanelStageSelector channels,
                                                    PanelStageSelector loop_return,
                                                    Power power_amplifier,
                                                    float loop_full_scale_volts,
                                                    AmplifierInserts inserts,
                                                    HostRateStages host_rate)
        : oversampler_(max_block), channels_(std::move(channels)),
          loop_return_(std::move(loop_return)), power_amplifier_(std::move(power_amplifier)),
          inserts_(std::move(inserts)), host_rate_(std::move(host_rate)),
          loop_full_scale_volts_(loop_full_scale_volts), base_(max_block, 0.0f),
          oversampled_(static_cast<std::size_t>(max_block) * K_OVERSAMPLING_FACTOR, 0.0f)
    {
    }

    template <typename Power>
    void BasicAmplifierChain<Power>::load(const float* input, std::uint32_t frames,
                                          float input_gain, const AmplifierHalves& halves)
    {
        scale_with_ramp(input, base_.data(), frames,
                        halves.preamp ? input_gain : loop_full_scale_volts_, input_gain_);
        if (halves.preamp && host_rate_.input_filter)
        {
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                base_[i] = host_rate_.input_filter->process_sample(base_[i]);
            }
        }
    }

    template <typename Power> void BasicAmplifierChain<Power>::upsample(std::uint32_t frames)
    {
        raised_ = oversampler_.upsample(base_.data(), frames);
    }

    template <typename Power>
    void BasicAmplifierChain<Power>::render(std::size_t channel, const PanelValues& panel,
                                            const typename Power::Settings& power,
                                            std::uint32_t first_frame, std::uint32_t frames,
                                            const AmplifierHalves& halves)
    {
        const std::uint32_t samples = frames * K_OVERSAMPLING_FACTOR;
        const std::uint32_t offset = first_frame * K_OVERSAMPLING_FACTOR;
        const float* const raised = raised_ + offset;
        float* const block = oversampled_.data() + offset;
        if (halves.preamp)
        {
            const float* const source = inserts_.input.run(panel, raised, block, samples);
            channels_.process(channel, panel, source, block, samples);
            inserts_.send.run(panel, block, block, samples);
        }
        else
        {
            std::copy_n(raised, samples, block);
        }
        if (!halves.power_amp)
        {
            return;
        }

        loop_return_.process(0, panel, block, block, samples);
        inserts_.power_stage.run(panel, block, block, samples);
        if (!inserts_.power_stage.is_filled())
        {
            // A feedback loop that opens with the new channel must not lift the old one's tail.
            if (!halves.preamp || channels_.has_settled(channel, panel))
            {
                power_amplifier_.apply(power);
            }
            power_amplifier_.process(block, samples);
        }
        inserts_.output.run(panel, block, block, samples);
        if (host_rate_.master_section != nullptr)
        {
            host_rate_.master_section->apply_knobs(panel);
        }
    }

    template <typename Power>
    void BasicAmplifierChain<Power>::unload(float* output, std::uint32_t frames, float gain,
                                            const AmplifierHalves& halves)
    {
        oversampler_.downsample(oversampled_.data(), frames * K_OVERSAMPLING_FACTOR, base_.data());
        if (halves.power_amp && host_rate_.master_section != nullptr)
        {
            host_rate_.master_section->process(base_.data(), frames);
        }
        scale_with_ramp(base_.data(), output, frames,
                        halves.power_amp ? gain : 1.0f / loop_full_scale_volts_, output_gain_);
    }

    template <typename Power>
    std::uint32_t BasicAmplifierChain<Power>::limit(float* output, std::uint32_t frames,
                                                    float gain) const
    {
        return apply_output_safety_clamp(output, frames, gain);
    }

    template <typename Power> void BasicAmplifierChain<Power>::reset()
    {
        oversampler_.reset();
        channels_.reset();
        loop_return_.reset();
        power_amplifier_.reset();
        inserts_.reset();
        if (host_rate_.input_filter)
        {
            host_rate_.input_filter->reset();
        }
        if (host_rate_.master_section != nullptr)
        {
            host_rate_.master_section->reset();
        }
        input_gain_ = -1.0f;
        output_gain_ = -1.0f;
    }

    template class BasicAmplifierChain<PowerAmplifier>;
    template class BasicAmplifierChain<OpenLoopPowerAmplifier>;
} // namespace SushiDSP
