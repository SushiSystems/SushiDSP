/**************************************************************************/
/* amp5051.cpp                                                            */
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
 * @file amp5051.cpp
 * @brief Implements the 5051's circuit over its amplifier chain, and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/amp5051/amp5051.hpp>

#include <utility>
#include <vector>

#include "amp5051_lead_voice.hpp"
#include "amp5051_loop_return.hpp"
#include "amp5051_parameters.hpp"
#include "amp5051_power.hpp"
#include "amp5051_rhythm_voice.hpp"

namespace SushiDSP
{
    namespace
    {
        using Amp5051Parts::Control;

        static_assert(Amp5051Circuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          Amp5051Circuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          Amp5051Circuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the default panel to the library's reference level.
        /// @see modules/nodes/amp5051/README.md, "Levels"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.2289f;
    } // namespace

    const std::array<ParameterDescriptor, Amp5051Circuit::K_PARAMETER_COUNT>&
    Amp5051Circuit::descriptors()
    {
        return Amp5051Parts::descriptors();
    }

    std::unique_ptr<AmplifierChain> Amp5051Circuit::make_chain(const PrepareInfo& info,
                                                               AmplifierBench& bench) const
    {
        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            // The channels stand in the order of the channel selector.
            channels.push_back(
                bench.channel<Amp5051Parts::RhythmVoice>("channel_1", "Rhythm channel"));
            channels.push_back(bench.channel<Amp5051Parts::LeadVoice>("channel_2", "Lead channel"));
        }

        return std::make_unique<Chain>(
            info.max_block, bench.selector(std::move(channels)),
            bench.selector(bench.loop_return<Amp5051Parts::LoopReturn>()),
            bench.power_amplifier(Amp5051Parts::power_amplifier_parts()), K_LOOP_FULL_SCALE_VOLTS,
            bench.inserts());
    }

    void Amp5051Circuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                                std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(values.choice(Control::K_CHANNEL), values,
                     Amp5051Parts::power_amplifier_settings(values), first_frame, frames, halves);
    }

    float Amp5051Circuit::output_unity_gain() const
    {
        return K_OUTPUT_UNITY_GAIN;
    }

    const char* Amp5051Circuit::type_id() const
    {
        return amp5051_descriptor().id;
    }

    namespace
    {
        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_amp5051(const PrepareInfo&)
        {
            return std::make_unique<Amp5051>();
        }
    } // namespace

    const NodeDescriptor& amp5051_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.amp5051",
                                               "5051",
                                               Amp5051::parameters().descriptors(),
                                               Amp5051::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_amp5051};
        return descriptor;
    }
} // namespace SushiDSP
