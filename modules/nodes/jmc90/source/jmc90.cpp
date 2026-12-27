/**************************************************************************/
/* jmc90.cpp                                                              */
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
 * @file jmc90.cpp
 * @brief Implements the JMC 90's circuit over its amplifier chain, and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/jmc90/jmc90.hpp>

#include <utility>
#include <vector>

#include "jmc90_boost_channel.hpp"
#include "jmc90_loop_return.hpp"
#include "jmc90_normal_channel.hpp"
#include "jmc90_parameters.hpp"
#include "jmc90_power.hpp"

namespace SushiDSP
{
    namespace
    {
        using Jmc90Parts::Control;

        static_assert(Jmc90Circuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          Jmc90Circuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          Jmc90Circuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the default panel to the library's reference level.
        /// @see modules/nodes/jmc90/README.md, "Levels"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.4458f;
    } // namespace

    const std::array<ParameterDescriptor, Jmc90Circuit::K_PARAMETER_COUNT>&
    Jmc90Circuit::descriptors()
    {
        return Jmc90Parts::descriptors();
    }

    std::unique_ptr<AmplifierChain> Jmc90Circuit::make_chain(const PrepareInfo& info,
                                                             AmplifierBench& bench) const
    {
        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            // The channels stand in the order of the channel selector.
            channels.push_back(bench.channel<Jmc90Parts::NormalChannel>("channel_1", "Channel A"));
            channels.push_back(bench.channel<Jmc90Parts::BoostChannel>("channel_2", "Channel B"));
        }

        return std::make_unique<Chain>(info.max_block, bench.selector(std::move(channels)),
                                       bench.selector(bench.loop_return<Jmc90Parts::LoopReturn>()),
                                       bench.power_amplifier(Jmc90Parts::power_amplifier_parts()),
                                       K_LOOP_FULL_SCALE_VOLTS, bench.inserts());
    }

    void Jmc90Circuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                              std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(values.choice(Control::K_CHANNEL), values,
                     Jmc90Parts::power_amplifier_settings(values), first_frame, frames, halves);
    }

    float Jmc90Circuit::output_unity_gain() const
    {
        return K_OUTPUT_UNITY_GAIN;
    }

    const char* Jmc90Circuit::type_id() const
    {
        return jmc90_descriptor().id;
    }

    namespace
    {
        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_jmc90(const PrepareInfo&)
        {
            return std::make_unique<Jmc90>();
        }
    } // namespace

    const NodeDescriptor& jmc90_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.jmc90",
                                               "JMC 90",
                                               Jmc90::parameters().descriptors(),
                                               Jmc90::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_jmc90};
        return descriptor;
    }
} // namespace SushiDSP
