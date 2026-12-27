/**************************************************************************/
/* triple_krown.cpp                                                       */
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
 * @file triple_krown.cpp
 * @brief Implements the Triple Krown's circuit over its amplifier chain, and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/triple_krown/triple_krown.hpp>

#include <utility>
#include <vector>

#include "triple_krown_clean_channel.hpp"
#include "triple_krown_high_channel.hpp"
#include "triple_krown_loop_return.hpp"
#include "triple_krown_low_channel.hpp"
#include "triple_krown_parameters.hpp"
#include "triple_krown_power.hpp"

namespace SushiDSP
{
    namespace
    {
        using TripleKrownParts::Control;

        static_assert(TripleKrownCircuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          TripleKrownCircuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          TripleKrownCircuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the default panel to the library's reference level.
        /// @see modules/nodes/triple_krown/README.md, "Levels"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.3289f;
    } // namespace

    const std::array<ParameterDescriptor, TripleKrownCircuit::K_PARAMETER_COUNT>&
    TripleKrownCircuit::descriptors()
    {
        return TripleKrownParts::descriptors();
    }

    std::unique_ptr<AmplifierChain> TripleKrownCircuit::make_chain(const PrepareInfo& info,
                                                                   AmplifierBench& bench) const
    {
        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            // The channels stand in the order of the channel selector.
            channels.push_back(
                bench.channel<TripleKrownParts::CleanChannel>("channel_1", "Clean channel"));
            channels.push_back(
                bench.channel<TripleKrownParts::LowChannel>("channel_2", "Lo channel"));
            channels.push_back(
                bench.channel<TripleKrownParts::HighChannel>("channel_3", "Hi channel"));
        }

        return std::make_unique<Chain>(
            info.max_block, bench.selector(std::move(channels)),
            bench.selector(bench.loop_return<TripleKrownParts::LoopReturn>()),
            bench.power_amplifier(TripleKrownParts::power_amplifier_parts()),
            K_LOOP_FULL_SCALE_VOLTS, bench.inserts());
    }

    void TripleKrownCircuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                                    std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(values.choice(Control::K_CHANNEL), values,
                     TripleKrownParts::power_amplifier_settings(), first_frame, frames, halves);
    }

    float TripleKrownCircuit::output_unity_gain() const
    {
        return K_OUTPUT_UNITY_GAIN;
    }

    const char* TripleKrownCircuit::type_id() const
    {
        return triple_krown_descriptor().id;
    }

    namespace
    {
        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_triple_krown(const PrepareInfo&)
        {
            return std::make_unique<TripleKrown>();
        }
    } // namespace

    const NodeDescriptor& triple_krown_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.triple_krown",
                                               "Triple Krown",
                                               TripleKrown::parameters().descriptors(),
                                               TripleKrown::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_triple_krown};
        return descriptor;
    }
} // namespace SushiDSP
