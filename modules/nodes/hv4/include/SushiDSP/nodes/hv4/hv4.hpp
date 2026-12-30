/**************************************************************************/
/* hv4.hpp                                                                */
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
 * @file hv4.hpp
 * @brief Declares the HV-4's circuit and the node that runs it.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/hv4/README.md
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
    /// @brief The four-channel HV-4's circuit, from V1a to its speaker tap.
    /// @see modules/nodes/hv4/README.md, "What the class models"
    class Hv4Circuit
    {
        public:
            using Chain = OpenLoopAmplifierChain;
            using Bench = AmplifierBench;

            /// @brief The size of the panel, and the two controls outside the circuit.
            static constexpr std::size_t K_PARAMETER_COUNT = 28, K_INPUT_TRIM = 8, K_OUTPUT = 9;

            /// @brief The voltage at the send buffer's cathode a full-scale sample stands for in
            /// the effects loop.
            static constexpr float K_LOOP_FULL_SCALE_VOLTS = 100.0f;

            /// @brief The names the node's zones are recorded under.
            struct Regions
            {
                    static constexpr auto K_GROUP = profile::names::hv4::K_GROUP;
                    static constexpr auto K_INPUT_ZONE = profile::names::hv4::K_INPUT_ZONE;
                    static constexpr auto K_UPSAMPLE_ZONE = profile::names::hv4::K_UPSAMPLE_ZONE;
                    static constexpr auto K_LOOP_ZONE = profile::names::hv4::K_LOOP_ZONE;
                    static constexpr auto K_DOWNSAMPLE_ZONE =
                        profile::names::hv4::K_DOWNSAMPLE_ZONE;
                    static constexpr auto K_CLAMP_ZONE = profile::names::hv4::K_CLAMP_ZONE;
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

            /// @brief Returns "sushidsp.hv4".
            const char* type_id() const;
    };

    /// @brief The node that runs the HV-4.
    using Hv4 = ChainedAmplifierNode<Hv4Circuit>;

    /// @brief Returns the descriptor of "sushidsp.hv4".
    const NodeDescriptor& hv4_descriptor();
} // namespace SushiDSP
