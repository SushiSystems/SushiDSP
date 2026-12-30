/**************************************************************************/
/* jmc80.hpp                                                              */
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
 * @file jmc80.hpp
 * @brief Declares the JMC 80's circuit and the node that runs it.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/jmc80/README.md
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
    /// @brief The JMC 80's circuit, from its High and Low inputs to its speaker tap.
    class Jmc80Circuit
    {
        public:
            using Chain = OpenLoopAmplifierChain;
            using Bench = AmplifierBench;

            /// @brief The size of the panel, and the two controls outside the circuit.
            static constexpr std::size_t K_PARAMETER_COUNT = 9, K_INPUT_TRIM = 6, K_OUTPUT = 7;

            /// @brief The voltage on V2a's plate a full-scale sample stands for in the effects loop.
            static constexpr float K_LOOP_FULL_SCALE_VOLTS = 100.0f;

            /// @brief How much colder the second EL34 rests, in volts at its grid.
            /// @see modules/nodes/jmc80/README.md, "The EL34 pair"
            static constexpr float K_POWER_TUBE_GRID_BIAS_MISMATCH_VOLTS = 0.24f;

            /// @brief The names the node's zones are recorded under.
            struct Regions
            {
                    static constexpr auto K_GROUP = profile::names::jmc80::K_GROUP;
                    static constexpr auto K_INPUT_ZONE = profile::names::jmc80::K_INPUT_ZONE;
                    static constexpr auto K_UPSAMPLE_ZONE = profile::names::jmc80::K_UPSAMPLE_ZONE;
                    static constexpr auto K_LOOP_ZONE = profile::names::jmc80::K_LOOP_ZONE;
                    static constexpr auto K_DOWNSAMPLE_ZONE =
                        profile::names::jmc80::K_DOWNSAMPLE_ZONE;
                    static constexpr auto K_CLAMP_ZONE = profile::names::jmc80::K_CLAMP_ZONE;
            };

            /// @param grid_bias_mismatch_volts How much colder the second EL34 rests; 0 is a
            /// matched pair.
            explicit Jmc80Circuit(
                float grid_bias_mismatch_volts = K_POWER_TUBE_GRID_BIAS_MISMATCH_VOLTS);

            /// @brief Returns the panel's descriptors, in index order.
            static const std::array<ParameterDescriptor, K_PARAMETER_COUNT>& descriptors();

            /// @brief Builds every stage on a bench. Control thread only.
            std::unique_ptr<Chain> make_chain(const PrepareInfo& info, Bench& bench) const;

            /// @brief Renders a part of the loaded block under one panel. Audio thread.
            void render(Chain& chain, const float* panel, std::uint32_t first_frame,
                        std::uint32_t frames, const Chain::Halves& halves) const;

            /// @brief Returns the gain that puts the default panel at the library's level.
            float output_unity_gain() const;

            /// @brief Returns "sushidsp.jmc80".
            const char* type_id() const;

        private:
            /// @brief How much colder the second EL34 rests, in volts at its grid.
            float grid_bias_mismatch_volts_;
    };

    /// @brief The node that runs the JMC 80.
    using Jmc80 = ChainedAmplifierNode<Jmc80Circuit>;

    /// @brief Returns the descriptor of "sushidsp.jmc80".
    const NodeDescriptor& jmc80_descriptor();
} // namespace SushiDSP
