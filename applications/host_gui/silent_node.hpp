/**************************************************************************/
/* silent_node.hpp                                                        */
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
 * @file silent_node.hpp
 * @brief Declares the node that stands where a channel that is off fed the graph.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/core/audio_node.hpp>

/// @brief Plays silence on every output port a graph allows, whatever its input. It holds the place
/// of a node that is not computed, so that what the node fed keeps the order of its inputs. It is
/// no product: it has no descriptor and no parameter.
class SilentNode final : public SushiDSP::AudioNode
{
    public:
        /// @brief Does nothing; silence needs no memory.
        void prepare(const SushiDSP::PrepareInfo& info) override;

        /// @brief Writes silence to every port something reads.
        void process(SushiDSP::ProcessContext& context) override;

        /// @brief Returns no input and one output channel.
        SushiDSP::PortLayout ports() const override;

        /// @brief Returns the most output ports a graph allows.
        std::uint32_t output_port_count() const override;

        /// @brief Returns one channel for every port.
        std::uint32_t output_port_channels(std::uint32_t port) const override;

        /// @brief Returns 0 for every id.
        float get_parameter(const char* id) const override;

        /// @brief Changes nothing.
        void set_parameter_for_control_thread(const char* id, float value) override;

        /// @brief Does nothing; the node holds no state.
        void reset() override;
};
