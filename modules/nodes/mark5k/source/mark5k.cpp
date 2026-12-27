/**************************************************************************/
/* mark5k.cpp                                                             */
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
 * @file mark5k.cpp
 * @brief Implements the Mark VK's circuit over its amplifier chain, and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/mark5k/mark5k.hpp>

#include <vector>

#include "mark5k_first_channel.hpp"
#include "mark5k_parameters.hpp"
#include "mark5k_power.hpp"
#include "mark5k_second_channel.hpp"
#include "mark5k_third_channel.hpp"

namespace SushiDSP
{
    namespace
    {
        using Mark5kParts::ChannelControl;
        using Mark5kParts::Control;

        static_assert(Mark5kCircuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          Mark5kCircuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          Mark5kCircuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the default panel to the library's reference level.
        /// @see modules/nodes/mark5k/README.md, "Levels"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.3016f;

        /// @brief How many modes each channel has.
        constexpr std::size_t K_MODES = 3;

        /// @brief Appends one channel's three modes, in the order of its switch.
        template <typename Channel, typename Mode>
        void append_modes(std::vector<std::unique_ptr<PanelStage>>& voices, AmplifierBench& bench,
                          const char* socket, const char* label)
        {
            for (std::size_t mode = 0; mode < K_MODES; ++mode)
            {
                voices.push_back(bench.channel<Channel>(socket, label, static_cast<Mode>(mode)));
            }
        }

        /// @brief Appends one voice per channel and mode, in the order voice_index() counts.
        void append_channels(std::vector<std::unique_ptr<PanelStage>>& voices,
                             AmplifierBench& bench)
        {
            using namespace Mark5kParts;
            append_modes<FirstChannel, FirstMode>(voices, bench, "channel_1", "Channel 1");
            append_modes<SecondChannel, SecondMode>(voices, bench, "channel_2", "Channel 2");
            append_modes<ThirdChannel, ThirdMode>(voices, bench, "channel_3", "Channel 3");
        }

        /// @brief Returns the index of the voice the selector and its mode switch ask for.
        std::size_t voice_index(const PanelValues& panel)
        {
            const std::size_t channel = panel.choice(Control::K_CHANNEL);
            return channel * K_MODES +
                   panel.choice(Control::of_channel(channel, ChannelControl::K_MODE));
        }
    } // namespace

    const std::array<ParameterDescriptor, Mark5kCircuit::K_PARAMETER_COUNT>&
    Mark5kCircuit::descriptors()
    {
        return Mark5kParts::descriptors();
    }

    std::unique_ptr<AmplifierChain> Mark5kCircuit::make_chain(const PrepareInfo& info,
                                                              AmplifierBench& bench) const
    {
        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            append_channels(channels, bench);
        }

        return std::make_unique<Chain>(info.max_block, bench.selector(std::move(channels)),
                                       bench.selector({}),
                                       bench.power_amplifier(Mark5kParts::power_amplifier_parts()),
                                       K_LOOP_FULL_SCALE_VOLTS, bench.inserts());
    }

    void Mark5kCircuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                               std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(voice_index(values), values, Mark5kParts::power_amplifier_settings(values),
                     first_frame, frames, halves);
    }

    float Mark5kCircuit::output_unity_gain() const
    {
        return K_OUTPUT_UNITY_GAIN;
    }

    const char* Mark5kCircuit::type_id() const
    {
        return mark5k_descriptor().id;
    }

    namespace
    {
        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_mark5k(const PrepareInfo&)
        {
            return std::make_unique<Mark5k>();
        }
    } // namespace

    const NodeDescriptor& mark5k_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.mark5k",
                                               "Mark VK",
                                               Mark5k::parameters().descriptors(),
                                               Mark5k::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_mark5k};
        return descriptor;
    }
} // namespace SushiDSP
