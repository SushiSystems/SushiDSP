/**************************************************************************/
/* rektifier.hpp                                                          */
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
 * @file rektifier.hpp
 * @brief Declares the Dual and Triple Rektifier amplifier node and its two descriptors.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/rektifier/README.md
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
    /// @brief Names the two amplifiers that share one preamplifier.
    enum class RektifierModel : std::uint8_t
    {
        Dual,  /**< Four 6L6 and two rectifier tubes, 100 W. */
        Triple /**< Six 6L6 and three rectifier tubes, 150 W. */
    };

    /// @brief The three-channel Rektifier's circuit, from its input to its speaker tap.
    class RektifierCircuit
    {
        public:
            using Chain = AmplifierChain;
            using Bench = AmplifierBench;

            /// @brief The size of the panel, and the two controls outside the circuit.
            static constexpr std::size_t K_PARAMETER_COUNT = 31, K_INPUT_TRIM = 29, K_OUTPUT = 30;

            /// @brief The voltage at the master's wiper a full-scale sample in the loop stands for.
            static constexpr float K_LOOP_FULL_SCALE_VOLTS = 20.0f;

            /// @brief The names the node's zones are recorded under.
            struct Regions
            {
                    static constexpr auto K_GROUP = profile::names::rektifier::K_GROUP;
                    static constexpr auto K_INPUT_ZONE = profile::names::rektifier::K_INPUT_ZONE;
                    static constexpr auto K_UPSAMPLE_ZONE =
                        profile::names::rektifier::K_UPSAMPLE_ZONE;
                    static constexpr auto K_LOOP_ZONE = profile::names::rektifier::K_LOOP_ZONE;
                    static constexpr auto K_DOWNSAMPLE_ZONE =
                        profile::names::rektifier::K_DOWNSAMPLE_ZONE;
                    static constexpr auto K_CLAMP_ZONE = profile::names::rektifier::K_CLAMP_ZONE;
            };

            explicit RektifierCircuit(RektifierModel model = RektifierModel::Dual) : model_(model)
            {
            }

            /// @brief Returns the panel's descriptors, in index order.
            static const std::array<ParameterDescriptor, K_PARAMETER_COUNT>& descriptors();

            /// @brief Builds every stage on a bench. Control thread only.
            std::unique_ptr<Chain> make_chain(const PrepareInfo& info, Bench& bench) const;

            /// @brief Renders a part of the loaded block under one panel. Audio thread.
            void render(Chain& chain, const float* panel, std::uint32_t first_frame,
                        std::uint32_t frames, const Chain::Halves& halves) const;

            /// @brief Returns the gain that puts the default panel at the library's level.
            float output_unity_gain() const;

            /// @brief Returns the registered id of the model.
            const char* type_id() const;

        private:
            /// @brief The amplifier this circuit is.
            RektifierModel model_;
    };

    /// @brief The node that runs either Rektifier.
    using Rektifier = ChainedAmplifierNode<RektifierCircuit>;

    /// @brief Returns the descriptor of "sushidsp.dual_rektifier".
    const NodeDescriptor& dual_rektifier_descriptor();

    /// @brief Returns the descriptor of "sushidsp.triple_rektifier".
    const NodeDescriptor& triple_rektifier_descriptor();
} // namespace SushiDSP
