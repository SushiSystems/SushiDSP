/**************************************************************************/
/* mark2k.hpp                                                             */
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
 * @file mark2k.hpp
 * @brief Declares the Mark IIK amplifier node and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/mark2k/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/amplifier_chain.hpp>
#include <SushiDSP/foundation/core/chained_amplifier_node.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/profile/sushidsp_profile_names.hpp>

namespace SushiDSP
{
    /// @brief The two-channel Mark IIK's circuit, from its input to its speaker tap.
    class Mark2kCircuit
    {
        public:
            using Chain = AmplifierChain;
            using Bench = AmplifierBench;

            /// @brief The size of the panel, and the two controls outside the circuit.
            static constexpr std::size_t K_PARAMETER_COUNT = 23, K_INPUT_TRIM = 13, K_OUTPUT = 14;

            /// @brief The voltage at the effects loop's send a full-scale sample stands for.
            static constexpr float K_LOOP_FULL_SCALE_VOLTS = 3.5f;

            /// @brief The names the node's zones are recorded under.
            struct Regions
            {
                    static constexpr auto K_GROUP = profile::names::mark2k::K_GROUP;
                    static constexpr auto K_INPUT_ZONE = profile::names::mark2k::K_INPUT_ZONE;
                    static constexpr auto K_UPSAMPLE_ZONE = profile::names::mark2k::K_UPSAMPLE_ZONE;
                    static constexpr auto K_LOOP_ZONE = profile::names::mark2k::K_LOOP_ZONE;
                    static constexpr auto K_DOWNSAMPLE_ZONE =
                        profile::names::mark2k::K_DOWNSAMPLE_ZONE;
                    static constexpr auto K_CLAMP_ZONE = profile::names::mark2k::K_CLAMP_ZONE;
            };

            /// @brief Returns the panel's descriptors, in index order.
            static const std::array<ParameterDescriptor, K_PARAMETER_COUNT>& descriptors();

            /// @brief Builds every stage on a bench. Control thread only.
            std::unique_ptr<Chain> make_chain(const PrepareInfo& info, Bench& bench) const;

            /// @brief Renders a part of the loaded block under one panel. Audio thread.
            void render(Chain& chain, const float* panel, std::uint32_t first_frame,
                        std::uint32_t frames, const Chain::Halves& halves) const;

            /// @brief Returns the gain that puts the default panel at the library's level.
            float output_unity_gain() const;

            /// @brief Returns "sushidsp.mark2k".
            const char* type_id() const;
    };

    /// @brief The node that runs the Mark IIK.
    using Mark2k = ChainedAmplifierNode<Mark2kCircuit>;

    /// @brief Returns the descriptor of "sushidsp.mark2k".
    const NodeDescriptor& mark2k_descriptor();
} // namespace SushiDSP
