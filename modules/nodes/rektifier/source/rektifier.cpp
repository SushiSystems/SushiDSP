/**************************************************************************/
/* rektifier.cpp                                                          */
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
 * @file rektifier.cpp
 * @brief Implements the Rektifier's circuit over its amplifier chain, and its descriptors.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/rektifier/rektifier.hpp>

#include <vector>

#include "rektifier_clean_voice.hpp"
#include "rektifier_lead_voice.hpp"
#include "rektifier_parameters.hpp"
#include "rektifier_power.hpp"

namespace SushiDSP
{
    namespace
    {
        using Rektifiers::ChannelControl;
        using Rektifiers::Control;

        static_assert(RektifierCircuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          RektifierCircuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          RektifierCircuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the Dual's default panel to the library's reference level.
        /// @see modules/nodes/rektifier/README.md, "Levels"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.2312f;

        /// @brief The Triple's 150 W over the Dual's 100 W, as a voltage.
        constexpr float K_TRIPLE_LEVEL = 1.224745f;

        /// @brief How many modes channel 1 has, and channels 2 and 3 each.
        constexpr std::size_t K_CLEAN_MODES = 2, K_LEAD_MODES = 3;

        /// @brief Appends one voice per channel and mode, in the order voice_index() counts.
        void append_channels(std::vector<std::unique_ptr<PanelStage>>& voices,
                             AmplifierBench& bench)
        {
            using namespace Rektifiers;
            for (const CleanMode mode : {CleanMode::Clean, CleanMode::Pushed})
            {
                voices.push_back(bench.channel<CleanVoice>("channel_1", "Channel 1", mode));
            }
            for (const LeadMode mode : {LeadMode::Raw, LeadMode::Vintage, LeadMode::Modern})
            {
                voices.push_back(
                    bench.channel<LeadVoice>("channel_2", "Channel 2", LeadChannel::Two, mode));
            }
            for (const LeadMode mode : {LeadMode::Raw, LeadMode::Vintage, LeadMode::Modern})
            {
                voices.push_back(
                    bench.channel<LeadVoice>("channel_3", "Channel 3", LeadChannel::Three, mode));
            }
        }

        /// @brief Returns the index of the voice the selector and its mode switch ask for.
        std::size_t voice_index(const PanelValues& panel)
        {
            const std::size_t channel = panel.choice(Control::K_CHANNEL);
            const std::size_t mode =
                panel.choice(Control::of_channel(channel, ChannelControl::K_MODE));
            return channel == 0 ? mode : K_CLEAN_MODES + (channel - 1) * K_LEAD_MODES + mode;
        }
    } // namespace

    const std::array<ParameterDescriptor, RektifierCircuit::K_PARAMETER_COUNT>&
    RektifierCircuit::descriptors()
    {
        return Rektifiers::descriptors();
    }

    std::unique_ptr<AmplifierChain> RektifierCircuit::make_chain(const PrepareInfo& info,
                                                                 AmplifierBench& bench) const
    {
        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            append_channels(channels, bench);
        }

        return std::make_unique<Chain>(
            info.max_block, bench.selector(std::move(channels)), bench.selector({}),
            bench.power_amplifier(Rektifiers::power_amplifier_parts(model_)),
            K_LOOP_FULL_SCALE_VOLTS, bench.inserts());
    }

    void RektifierCircuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                                  std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(voice_index(values), values, Rektifiers::power_amplifier_settings(values),
                     first_frame, frames, halves);
    }

    float RektifierCircuit::output_unity_gain() const
    {
        return model_ == RektifierModel::Triple ? K_OUTPUT_UNITY_GAIN * K_TRIPLE_LEVEL
                                                : K_OUTPUT_UNITY_GAIN;
    }

    const char* RektifierCircuit::type_id() const
    {
        return model_ == RektifierModel::Triple ? triple_rektifier_descriptor().id
                                                : dual_rektifier_descriptor().id;
    }

    namespace
    {
        /// @brief Makes one model's node.
        template <RektifierModel K_MODEL>
        std::unique_ptr<AudioNode> make_rektifier(const PrepareInfo&)
        {
            return std::make_unique<Rektifier>(RektifierCircuit(K_MODEL));
        }

        /// @brief Returns one model's descriptor over the shared panel.
        template <RektifierModel K_MODEL> NodeDescriptor describe(const char* id, const char* name)
        {
            return {id,
                    name,
                    Rektifier::parameters().descriptors(),
                    Rektifier::parameters().count(),
                    PortLayout{1, 1},
                    &make_rektifier<K_MODEL>};
        }
    } // namespace

    const NodeDescriptor& dual_rektifier_descriptor()
    {
        static const NodeDescriptor descriptor =
            describe<RektifierModel::Dual>("sushidsp.dual_rektifier", "Dual Rektifier");
        return descriptor;
    }

    const NodeDescriptor& triple_rektifier_descriptor()
    {
        static const NodeDescriptor descriptor =
            describe<RektifierModel::Triple>("sushidsp.triple_rektifier", "Triple Rektifier");
        return descriptor;
    }
} // namespace SushiDSP
