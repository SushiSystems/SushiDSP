/**************************************************************************/
/* mark2k.cpp                                                             */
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
 * @file mark2k.cpp
 * @brief Implements the Mark IIK's circuit over its amplifier chain, and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/mark2k/mark2k.hpp>

#include <utility>
#include <vector>

#include "mark2k_lead_voice.hpp"
#include "mark2k_loop_return.hpp"
#include "mark2k_parameters.hpp"
#include "mark2k_power.hpp"
#include "mark2k_rhythm_voice.hpp"

namespace SushiDSP
{
    namespace
    {
        using Mark2kParts::Control;

        static_assert(Mark2kCircuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          Mark2kCircuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          Mark2kCircuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the default panel to the library's reference level.
        /// @see modules/nodes/mark2k/README.md, "Levels"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.3235f;
    } // namespace

    const std::array<ParameterDescriptor, Mark2kCircuit::K_PARAMETER_COUNT>&
    Mark2kCircuit::descriptors()
    {
        return Mark2kParts::descriptors();
    }

    std::unique_ptr<AmplifierChain> Mark2kCircuit::make_chain(const PrepareInfo& info,
                                                              AmplifierBench& bench) const
    {
        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            // The channels stand in the order of the channel selector.
            channels.push_back(
                bench.channel<Mark2kParts::RhythmVoice>("channel_1", "Rhythm channel"));
            channels.push_back(bench.channel<Mark2kParts::LeadVoice>("channel_2", "Lead channel"));
        }

        return std::make_unique<Chain>(info.max_block, bench.selector(std::move(channels)),
                                       bench.selector(bench.loop_return<Mark2kParts::LoopReturn>()),
                                       bench.power_amplifier(Mark2kParts::power_amplifier_parts()),
                                       K_LOOP_FULL_SCALE_VOLTS, bench.inserts());
    }

    void Mark2kCircuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                               std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(values.choice(Control::K_CHANNEL), values,
                     Mark2kParts::power_amplifier_settings(values), first_frame, frames, halves);
    }

    float Mark2kCircuit::output_unity_gain() const
    {
        return K_OUTPUT_UNITY_GAIN;
    }

    const char* Mark2kCircuit::type_id() const
    {
        return mark2k_descriptor().id;
    }

    namespace
    {
        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_mark2k(const PrepareInfo&)
        {
            return std::make_unique<Mark2k>();
        }
    } // namespace

    const NodeDescriptor& mark2k_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.mark2k",
                                               "Mark IIK",
                                               Mark2k::parameters().descriptors(),
                                               Mark2k::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_mark2k};
        return descriptor;
    }
} // namespace SushiDSP
