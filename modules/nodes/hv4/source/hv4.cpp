/**************************************************************************/
/* hv4.cpp                                                                */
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
 * @file hv4.cpp
 * @brief Implements the HV-4's circuit and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/hv4/hv4.hpp>

#include <utility>
#include <vector>

#include "hv4_first_channel.hpp"
#include "hv4_fourth_channel.hpp"
#include "hv4_parameters.hpp"
#include "hv4_power.hpp"
#include "hv4_second_channel.hpp"
#include "hv4_third_channel.hpp"
#include "hv4_whole_channel.hpp"

namespace SushiDSP
{
    namespace
    {
        using Hv4Parts::Control;

        static_assert(Hv4Circuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          Hv4Circuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          Hv4Circuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the default panel to the library's reference level.
        /// @see modules/nodes/hv4/README.md, "The output's unity gain"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.2319680f;
    } // namespace

    const std::array<ParameterDescriptor, Hv4Circuit::K_PARAMETER_COUNT>& Hv4Circuit::descriptors()
    {
        return Hv4Parts::descriptors();
    }

    std::unique_ptr<OpenLoopAmplifierChain> Hv4Circuit::make_chain(const PrepareInfo& info,
                                                                   AmplifierBench& bench) const
    {
        using namespace Hv4Parts;

        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            // The channels stand in the order of the channel selector.
            channels.push_back(bench.channel<WholeChannel<FirstChannel>>("channel_1", "Channel 1"));
            channels.push_back(
                bench.channel<WholeChannel<SecondChannel>>("channel_2", "Channel 2"));
            channels.push_back(bench.channel<WholeChannel<ThirdChannel>>("channel_3", "Channel 3"));
            channels.push_back(
                bench.channel<WholeChannel<FourthChannel>>("channel_4", "Channel 4"));
        }
        OpenLoopPowerAmplifier power_amplifier = bench.power_amplifier(power_amplifier_parts());
        HostRateStages host_rate;
        host_rate.master_section =
            std::make_unique<MasterSection>(info.sample_rate, fitted_master_section(bench.parts()));
        return std::make_unique<Chain>(info.max_block, bench.selector(std::move(channels)),
                                       bench.selector({}), std::move(power_amplifier),
                                       K_LOOP_FULL_SCALE_VOLTS, bench.inserts(),
                                       std::move(host_rate));
    }

    void Hv4Circuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                            std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(values.choice(Control::K_CHANNEL), values, {}, first_frame, frames, halves);
    }

    float Hv4Circuit::output_unity_gain() const
    {
        return K_OUTPUT_UNITY_GAIN;
    }

    const char* Hv4Circuit::type_id() const
    {
        return hv4_descriptor().id;
    }

    namespace
    {
        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_hv4(const PrepareInfo&)
        {
            return std::make_unique<Hv4>();
        }
    } // namespace

    const NodeDescriptor& hv4_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.hv4",
                                               "HV-4",
                                               Hv4::parameters().descriptors(),
                                               Hv4::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_hv4};
        return descriptor;
    }
} // namespace SushiDSP
